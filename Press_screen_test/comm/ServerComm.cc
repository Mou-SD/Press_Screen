/**
 * @file ServerComm.cc
 * @author lei.wang (lei.wang@leetx.com)
 * @brief
 * @version 0.4.0
 * @date 2022-10-18
 *
 * @copyright Copyright (c) 2022
 *
 */
#include "ServerComm.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

 //#include <vector>

#include "../core/base.h"
#include "../core/core.h"
#include "Protocol.h"
#include "errno.h"
#include "syslog.h"
#include <sys/socket.h>  
#include <netinet/udp.h>
#include <netinet/ip.h>
#include <arpa/inet.h>
#include "RingBuffer.h"


#define UDP_BUFFER_SIZE 4096 * 10

byte topicTxbuf[UDP_BUFFER_SIZE];

int maxUdpBufferUsed;
int maxTcpRecvBufferUsed;
int maxTcpSendBufferUsed;

sByteRingBuffer gRtCurveFifo = { .ByteCapacity = sizeof(topicTxbuf), .pByteBuf = topicTxbuf, .iFront = 0, .iRear = 0 };

#define MAX_TOPIC_NUM  16

SubTopic vSdoTopic[MAX_TOPIC_NUM];

int gSdoTopicNum;
int DefaultSdoTopicCount;
uint32 gSysTopicCounter = 0;

/*findTopicInList
* @param[in]     const char* topic
* @param[in]     int iSubscribe
* @return        ErrorInfo
*/
int findTopicInList(const char* topic, int iSubscribe)
{
    for (int i = 0; i < gSdoTopicNum; i++)
    {
        if (strcasecmp(topic, vSdoTopic[i].szName) == 0 && vSdoTopic[i].iSubscribeType == iSubscribe)
        {
            return i;
        }
    }
    return -1;
}

/*LockDefaultTopic
* @param[in]     NONE
* @param[Out]    NONE
* @return        NONE
*/
void LockDefaultTopic() {
    DefaultSdoTopicCount = gSdoTopicNum;
}


static byte udpTopicBuffer[1500];
static struct sockaddr_in broadcast;
byte udpChartBuffer[1500];
uint16 udpPushLen = 0;

/*RecvRealtimeBuffAndSendTopic
* @param[in]     int sock
* @return        NONE
*/
void RecvRealtimeBuffAndSendTopic(int sock)
{
    int nRecv;
    broadcast.sin_family = 2;
    broadcast.sin_addr.s_addr = inet_addr("255.255.255.255");// htonl(0xFFFFFFFF);  // broadcast address
    broadcast.sin_port = htons(5556);                        // port 5556

    uint16 indexbyte;
    uint16 indexpos;
    char sPace[200];
    uint8 sKeyLen;

    uint16 packDatalen;

    uint32 iSingalDataLen;
    while (!ByteRingBuf_IsEmpty(&gRtCurveFifo))
    {
        nRecv = ByteRingBuf_ReadFrame(&gRtCurveFifo, udpTopicBuffer, sizeof(udpTopicBuffer));
        if (nRecv <= 0) continue;

        if (udpTopicBuffer[0] != 0xff && udpTopicBuffer[1] != 0xff)
        {
            syslog(LOG_WARN, "Topic send error:FixedPreFix Error");
        }

        for (indexbyte = 2; indexbyte < nRecv; indexbyte++)
        {
            if (udpTopicBuffer[indexbyte] == 0)
            {
                memcpy(&sPace, &udpTopicBuffer[2], indexbyte + 1);
                sKeyLen = strlen(sPace);

                memcpy(&iSingalDataLen, &udpTopicBuffer[indexbyte + 1 + 3], 4);
                memcpy(&packDatalen, &udpTopicBuffer[indexbyte + 1 + 3 + 4], 2);
                // syslog(LOG_INFO, "sKeyLen: %d  iSingalDataLen:%d  packDatalen:%d", sKeyLen + 1, iSingalDataLen, packDatalen);
                break;
            }
        }

        if (sendto(sock, udpTopicBuffer, nRecv, 0, (struct sockaddr*)&broadcast, sizeof(struct sockaddr)) <= 0) {
            syslog(LOG_WARN, "Topic send error: %s", strerror(errno));
            assert(false);
        }
    }

    if (udpPushLen != 0)
    {
        if (sendto(sock, udpChartBuffer, udpPushLen, 0, (struct sockaddr*)&broadcast, sizeof(struct sockaddr)) <= 0)
        {
            syslog(LOG_WARN, "Topic send error: %s", strerror(errno));
            assert(false);
        }
        else
        {
            udpPushLen = 0;
            //dbgPrint(1, 0, "send Chart Succeed\n");
        }
    }
}



/* RegistTopic
* @param[in]     const char* topicFullString
* @param[in]     SubTopic**ppTopic
* @return        ErrorInfo
*/
ErrorInfo RegistTopic(const char* topicFullString, SubTopic** ppTopic) {
    SDOEntryDesc* ptr;
    char* szAction;
    const char* szTopic;
    char* topicType;
    int iSize = 0, iCapcity = Topic_Send_Buffer_Size;
    uint16 uSubscribeType = 0xFFFF;
    int index = 0;
    char tmpStr[128];
    byte* pCurr;
    SubTopic* pTopic;
    ErrorInfo errorInfo;
    memset(&errorInfo, 0, sizeof(ErrorInfo));

    memset(&tmpStr[0], 0, 128);
    strcpy(tmpStr, topicFullString);
    szAction = strtok(tmpStr, " ");
    gSysTopicCounter = 0;
    dbgPrint(1, 0, "Reset gSysTopicCounter:%d szAction:%s\n", gSysTopicCounter, szAction);
    if ((strcasecmp(szAction, "add") == 0 || strcasecmp(szAction, "del") == 0 || strcasecmp(szAction, "+") == 0 || strcasecmp(szAction, "-") == 0))
    {
        szTopic = strtok(NULL, " ");
        if (szTopic)
            topicType = strtok(NULL, " ");
        if (!topicType)
            topicType = "0";

        if (strcasecmp(szTopic, "Chart") == 0)//run 过程中的 曲线
        {
            ;
        }
        else
        {
            ptr = GetEntryByKey(szTopic);
            if (ptr)
            {
                if (ptr->DataType > DT_None)
                {
                    if (strncasecmp(topicType, "0x", 2) == 0)
                    {
                        sscanf(topicType, "0x%hX", &uSubscribeType);
                    }
                    else
                    {
                        sscanf(topicType, "%hd", &uSubscribeType);
                    }
                    if (uSubscribeType == 0xFFFF)
                    {
                        syslog(LOG_WARN, "Topic manage warning(\"%s\"): monitor properity(\"%s\") not supported. ", topicFullString, topicType);
                        errorInfo.ErrCode = 12010;
                        errorInfo.eErrLever = Error;
                    }
                    if (strcasecmp(szAction, "add") == 0 || strcasecmp(szAction, "+") == 0)
                    {
                        if (findTopicInList(szTopic, uSubscribeType) < 0)
                        {
                            if (gSdoTopicNum < MAX_TOPIC_NUM - 1)
                            {
                                pTopic = &vSdoTopic[gSdoTopicNum];
                                if (!pTopic)
                                {
                                    //syslog(LOG_WARN, "No spare memery for new topic");
                                    errorInfo.ErrCode = 12011;  // nasihs 内存不足
                                    errorInfo.eErrLever = Error;
                                }
                                if (ppTopic != 0)
                                    *ppTopic = pTopic;

                                //清空 SubTopic
                                memset(pTopic, 0, sizeof(SubTopic));
                                pCurr = pTopic->SendBuffer;

                                //0xFFFF
                                memset(pCurr, 0xFF, 2);
                                pCurr += 2;  // skip head (content length)

                                //Topic1, Head, str	订阅头为字符串类型，以\0结束。
                                memcpy(pTopic->szName, szTopic, strlen(szTopic) + 1);
                                memcpy(pCurr, szTopic, strlen(szTopic) + 1);
                                pCurr += strlen(szTopic) + 1;  // skip sdo id (str)


                                pTopic->pSdoEntry = ptr;
                                pTopic->bEnable = true;
                                pTopic->iSubscribeType = uSubscribeType;

                                //Topic1, SubscribeType, u16
                                *(uint16*)pCurr = uSubscribeType;
                                pCurr += 2;  // skip sub type u16

                                //  Topic1, DataType,u8	数据的数据类型
                                pTopic->pDataType = (EDataType*)pCurr;
                                *pTopic->pDataType = ptr->DataType;                 // data type 在此赋值
                                pCurr += 1;  // skip data type u8  // data type 在后面赋值

                                errorInfo = GetValueByEntry(ptr, pTopic->SendBuffer + 100, &iCapcity, &iSize);  //+100, Jump first segment!!!
                                dbgPrint(1, 0, "RegistTopic:%s\n", pTopic->pSdoEntry->Name);
                                *(uint32*)(pCurr) = iSize;                                          // 获取单个数据的大小
                                pCurr += 4;                                                         // skip single data length

                                pTopic->pSampleCounter = (uint32*)(pCurr);
                                *pTopic->pSampleCounter = 0;
                                pCurr += 2;                           // skip num of data  // 至此为订阅消息的固定头部，之后是 time stamp1, data1, time stamp2, data2 ... 的格式

                                pTopic->nSingleDataByteSize = iSize;  // GetDataLength(ptr->DataType);
                                if ((uSubscribeType & 0x8003) != 0)
                                {
                                    pTopic->pLastData = xmalloc(pTopic->nSingleDataByteSize);  // nasihs malloc 替换为 pvPortMalloc, 替换为xmalloc
                                    memset(pTopic->pLastData, 0, pTopic->nSingleDataByteSize);
                                }
                                pTopic->iInitBufferLength = pCurr - pTopic->SendBuffer;
                                pTopic->iBufferLength = pTopic->iInitBufferLength;
                                //   syslog(LOG_INFO, "-------------pTopic->iBufferLength:%d------------------", pTopic->iBufferLength);
                                gSdoTopicNum++;

                                if (gSdoTopicNum >= 1)
                                {
                                    for (index = 0; index < gSdoTopicNum; index++)
                                    {
                                        syslog(LOG_INFO, "TopicSdoIndex:%d  szName:%s", index, vSdoTopic[index].szName);
                                    }
                                }
                            }
                            else
                            {
                                syslog(LOG_WARN, "Topic number is large than 32.");
                                errorInfo.ErrCode = 12012;
                                errorInfo.eErrLever = Error;
                            }
                        }
                        else
                        {
                            syslog(LOG_WARN,
                                "Topic manage warning: "
                                "%s"
                                " has been registered.",
                                topicFullString);
                            errorInfo.ErrCode = 12013;
                            errorInfo.eErrLever = Warm;
                        }
                    }
                    else if (strcasecmp(szAction, "del") == 0 || strcasecmp(szAction, "-") == 0)
                    {
                        index = findTopicInList(szTopic, uSubscribeType);
                        if (index >= DefaultSdoTopicCount && index <= gSdoTopicNum - 1)
                        {
                            if (vSdoTopic[index].pLastData != 0)
                            {
                                xfree(vSdoTopic[index].pLastData);  // nasihs free 替换为 vPortFree
                                vSdoTopic[index].pLastData = NULL;
                            }
                            gSdoTopicNum--;
                            if (gSdoTopicNum >= 1)
                            {
                                for (index = 0; index < gSdoTopicNum; index++)
                                {
                                    syslog(LOG_INFO, "TopicSdoIndex:%d  szName:%s", index, vSdoTopic[index].szName);
                                }
                            }
                            else
                            {
                                syslog(LOG_WARN, "TopicList NULL");
                            }
                        }
                        else if (index < DefaultSdoTopicCount)
                        {  // FIXME 当订阅列表为空时，应返回其他错误码
                            syslog(LOG_WARN, "Topic manage warning(\"%s\"): topic(%s) is registered by default, can't been removed.  FindResult:%d", topicFullString, szTopic, index);
                            errorInfo.ErrCode = 12014;
                            errorInfo.eErrLever = Warm;
                        }
                        else
                        {
                            syslog(LOG_WARN, "Topic manage warning(\"%s\"): topic(%s) hasn't been registered.", topicFullString, szTopic);
                            errorInfo.ErrCode = 12015;
                            errorInfo.eErrLever = Warm;
                        }
                    }
                }
            }
            else
            {
                syslog(LOG_WARN, "Topic manage warning(\"%s\"): No such sdo(%s).", topicFullString, szTopic);
                errorInfo.ErrCode = 12016;
                errorInfo.eErrLever = Error;
            }
        }

    }
    else
    {
        syslog(LOG_WARN, "Topic manage warning(\"%s\"): Not supported action for %s.", topicFullString, szAction);
        errorInfo.ErrCode = 12017;
    }

    ErrorInfoPack(&errorInfo, "RegistTopic", "");
    return errorInfo;
}

char topicList[512];

/* QueryTopicList
* @param[in]     None
* @param[out]    None
* @return        char*
*/
char* QueryTopicList() {
    char tmpStr[128];
    strcpy(topicList, "");
    for (int i = 0; i < gSdoTopicNum; i++) {
        SubTopic* pTopic = vSdoTopic + i;
        memset(&tmpStr[0], 0, 128);
        snprintf(tmpStr, 128, "%s 0x%x;", pTopic->szName, pTopic->iSubscribeType);
        strcat(topicList, tmpStr);
    }

    return topicList;
}

/* RegistDefaultTopics
* @param[in]     const char** topicStringList
* @param[in]     int count
* @return        ErrorInfo
*/
ErrorInfo RegistDefaultTopics(const char** topicStringList, int count) {
    ErrorInfo errorInfo;
    memset(&errorInfo, 0, sizeof(ErrorInfo));
    gSdoTopicNum = 0;  // vSdoTopic.clear();
    int i;
    for (i = 0; i < count; i++) {
        SubTopic* pTopic = 0;
        errorInfo = RegistTopic(topicStringList[i], &pTopic);
        if (errorInfo.ErrCode)
            break;
    }

    ErrorInfoPack(&errorInfo, "RegistDefaultTopics", "Index:%s", i);
    return errorInfo;
}

/*rt_pushTopicData
* @param[in]     pTopic = &vSdoTopic
* @return        ErrorInfo
*/
ErrorInfo rt_pushTopicData(SubTopic* pTopic)
{
    ErrorInfo errorInfo;
    memset(&errorInfo, 0, sizeof(ErrorInfo));
    int temp_iBufferLength = pTopic->iBufferLength, init_len = temp_iBufferLength;
    //dbgPrint(1, 0, " temp_iBufferLength = %d\n", temp_iBufferLength);

    int iSize = 0, iCapacity = 0;
    if (pTopic == 0)
    {
        ;
    }
    else
    {
        if (pTopic->iSubscribeType & 0x8000)
        {
            *(uint32*)(pTopic->SendBuffer + init_len - 6) = pTopic->nSingleDataByteSize;
        }
        (*pTopic->pSampleCounter)++;  // counter++
        *(uint32*)(pTopic->SendBuffer + temp_iBufferLength) = (uint32)((gSysTopicCounter) * (S2uS(SYS_BASE_TIME) / 10));
        // *(uint32*)(pTopic->SendBuffer + temp_iBufferLength) = (uint32)((gSysCounter & 0xFFFFFFFF) * (S2uS(SYS_BASE_TIME) / 10));

        temp_iBufferLength += 4;
        iCapacity = Topic_Send_Buffer_Size - temp_iBufferLength;
        errorInfo = GetValueByEntry(pTopic->pSdoEntry, pTopic->SendBuffer + temp_iBufferLength, &iCapacity, &iSize);
        // dbgPrint(1, 0, "rt_pushTopicData:%s\n", pTopic->pSdoEntry->Name);
        pTopic->iBufferLength = temp_iBufferLength + iSize;
    }
    ErrorInfoPack(&errorInfo, "rt_pushTopicData", "");
    return errorInfo;
}

/*rt_pushTopicData_index
* @param[in]     int index
* @param[in]     int len
* @return        ErrorInfo
*/
ErrorInfo rt_pushTopicData_index(int index, int len) {
    vSdoTopic[index].nSingleDataByteSize = len;
    //	dbgPrint(1, 0, "vSdoTopic[index]->nSingleDataByteSize = %d vSdoTopic[index]->pSampleCounter = %d\n",vSdoTopic[index]->nSingleDataByteSize,*vSdoTopic[index]->pSampleCounter);
    return rt_pushTopicData(&vSdoTopic[index]);
}

/*compareValue
* @param[in]     SubTopic* ptopic
* @return        1;-1
*/
int compareValue(SubTopic* ptopic) {
    switch (*ptopic->pDataType) {
    case DT_Bool: {
        bool last, now;
        if (ptopic->pSdoEntry->BitOffset == 0) {
            last = *(bool*)ptopic->pLastData;
            now = *(bool*)ptopic->pSdoEntry->pVar;
        }
        else {
            last = (*(byte*)ptopic->pLastData >> ptopic->pSdoEntry->BitOffset) & 1;
            now = (*(byte*)ptopic->pSdoEntry->pVar >> ptopic->pSdoEntry->BitOffset) & 1;
        }
        return (last == now) ? 0 : (last < now) ? -1 : 1;
        if (last == now) {
            return 0;
        }
        else if (last < now) {
            return 1;
        }
        else {
            return -1;
        }
    } break;
    case DT_I8:
        if (*(int8*)ptopic->pLastData == *(int8*)ptopic->pSdoEntry->pVar) {
            return 0;
        }
        else if (*(int8*)ptopic->pLastData < *(int8*)ptopic->pSdoEntry->pVar) {
            return 1;
        }
        else {
            return -1;
        }
        break;
    case DT_U8:
        if (*(uint8*)ptopic->pLastData == *(uint8*)ptopic->pSdoEntry->pVar) {
            return 0;
        }
        else if (*(uint8*)ptopic->pLastData < *(uint8*)ptopic->pSdoEntry->pVar) {
            return 1;
        }
        else {
            return -1;
        }
        break;
    case DT_I16:
        if (*(int16*)ptopic->pLastData == *(int16*)ptopic->pSdoEntry->pVar) {
            return 0;
        }
        else if (*(int16*)ptopic->pLastData < *(int16*)ptopic->pSdoEntry->pVar) {
            return 1;
        }
        else {
            return -1;
        }
        break;
    case DT_U16:
        if (*(uint16*)ptopic->pLastData == *(uint16*)ptopic->pSdoEntry->pVar) {
            return 0;
        }
        else if (*(uint16*)ptopic->pLastData < *(uint16*)ptopic->pSdoEntry->pVar) {
            return 1;
        }
        else {
            return -1;
        }
        break;
    case DT_I32:
        if (*(int32*)ptopic->pLastData == *(int32*)ptopic->pSdoEntry->pVar) {
            return 0;
        }
        else if (*(int32*)ptopic->pLastData < *(int32*)ptopic->pSdoEntry->pVar) {
            return 1;
        }
        else {
            return -1;
        }
        break;
    case DT_U32:
        if (*(uint32*)ptopic->pLastData == *(uint32*)ptopic->pSdoEntry->pVar) {
            return 0;
        }
        else if (*(uint32*)ptopic->pLastData < *(uint32*)ptopic->pSdoEntry->pVar) {
            return 1;
        }
        else {
            return -1;
        }
        break;
    case DT_F32:
        if (*(float32*)ptopic->pLastData == *(float32*)ptopic->pSdoEntry->pVar) {
            return 0;
        }
        else if (*(float32*)ptopic->pLastData < *(float32*)ptopic->pSdoEntry->pVar) {
            return 1;
        }
        else {
            return -1;
        }
        break;
    case DT_F64:
        if (*(float64*)ptopic->pLastData == *(float64*)ptopic->pSdoEntry->pVar) {
            return 0;
        }
        else if (*(float64*)ptopic->pLastData < *(float64*)ptopic->pSdoEntry->pVar) {
            return 1;
        }
        else {
            return -1;
        }
        break;

    default:
        return 0;
    }
}
extern bool bTcpServerIsWorking;

/*rt_PackDatagram
* @param[in]     None
* @return        ErrorInfo
*/
ErrorInfo rt_PackDatagram()
{
    ErrorInfo errorInfo;
    memset(&errorInfo, 0, sizeof(ErrorInfo));
    if (!bTcpServerIsWorking)
    {
        ;
    }
    else
    {
        static bool topicBufferFull = false;
        SubTopic* ptopic;
        if (gSdoTopicNum > 0)
        {
            gSysTopicCounter++;
            for (int i = 0; i < gSdoTopicNum; i++)
            {
                ptopic = &vSdoTopic[i];
                if (ptopic->iSubscribeType == 0x8004)
                {
                    //        	dbgPrint(1, 0, "0x8004 \n");
                }
                else if (ptopic->iSubscribeType == 1)
                {
                    errorInfo = rt_pushTopicData(ptopic);
                }
                else if ((ptopic->iSubscribeType > 1 && ptopic->iSubscribeType < 0x8000) && (gSysTopicCounter % ptopic->iSubscribeType) == 0)
                {
                    errorInfo = rt_pushTopicData(ptopic);
                    //dbgPrint(1, 0, "gSysTopicCounter:%d\n", gSysTopicCounter);
                }
                else if ((ptopic->iSubscribeType & 0x8003) > 0 && memcmp(ptopic->pSdoEntry->pVar, ptopic->pLastData, ptopic->nSingleDataByteSize) != 0)
                {
                    if ((ptopic->iSubscribeType == 0x8001 && compareValue(ptopic) < 0) || (ptopic->iSubscribeType == 0x8002 && compareValue(ptopic) < 0) || (ptopic->iSubscribeType == 0x8003 && compareValue(ptopic) != 0))
                    {
                        errorInfo = rt_pushTopicData(ptopic);
                    }
                    memcpy(ptopic->pLastData, ptopic->pSdoEntry->pVar, ptopic->nSingleDataByteSize);
                }
                if (errorInfo.ErrCode)
                {
                    break;
                }

                if (!topicBufferFull && gSysTopicCounter % 8)
                {
                    if ((*ptopic->pSampleCounter > 0) && (ptopic->iBufferLength > ptopic->iInitBufferLength))
                    {
                        if (ByteRingBuf_WriteFrame(&gRtCurveFifo, (void*)ptopic->SendBuffer, ptopic->iBufferLength) == ptopic->iBufferLength)
                        {
                            // syslog(LOG_INFO, "ByteRingBuf_WriteFrame:%d", ptopic->iBufferLength);
                            *ptopic->pSampleCounter = 0;
                            ptopic->iBufferLength = ptopic->iInitBufferLength;
                        }
                        else
                        {
                            syslog(LOG_WARN, "Topic send buffer is full, some data will lost!");
                            errorInfo.ErrCode = 12018;
                            errorInfo.eErrLever = Error;
                            break;
                        }
                    }
                }
            }
        }
    }
    ErrorInfoPack(&errorInfo, "rt_PackDatagram", "");
    return errorInfo;
}
