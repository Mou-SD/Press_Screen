/**
 * @file ServerMain.cpp
 * @author long
 * @brief
 * @version 0.4.0
 * @date 2022-10-18
 *
 * @copyright Copyright (c) 2022
 *
 */
#include "../core/base.h"
#include "../core/core.h"
#include "rttimer.h"
#include "ServerMain.h"
#include "syslog.h"
#include <stdio.h>          //printf
#include <string.h>         //memset
#include <sys/socket.h>     //socket
#include <stdlib.h>         //exit
#include <errno.h>          //errno
//#include <netinet/udp.h> 
#include <netinet/ip.h>  
#include <arpa/inet.h>   
#include <fcntl.h>
#include <unistd.h>
#include "tcpframe.h"
//#include "sqliteapi/WebApi/apistate.h"

#define TIMEOUT 6000000
#define Max_Connection_N 10

#define tcp_Mac_Init 0
#define tcp_State_Init 1
#define tcp_State_WaitSysOk 3
#define tcp_State_work 2
#define tcp_State_rLinkCheck 5

ErrorInfo	sComErrInfo;

//ErrorInfo	sComErrInfo;
bool bWriteComErrInfo = false;
//str32   NcHmiIp = "192.168.20.145";// "192.168.40.141";
str32   NcHmiIp = "192.168.40.141";
static sRxTcpPacket rxFrame;

int uAbsFrameIdx = 0;

//sChannelContext contexts[Max_Channel_Num];

sConnection connections[Max_Connection_Num];

char szResponseStr[2048 * 2];

uint32 uLastHmiIpModifyCounter;
TrigData sModifyIpRtrig;

#define TOPIC_BUFFER_SIZE (4096 * 4)

static byte topicTxbuf[TOPIC_BUFFER_SIZE];

bool bTcpServerIsWorking = false;
bool bMainInitOk = false;

int requestConnect(int sock, int32 ip, uint16 port)
{
    //先判断下 是不是已经重连上位机发了重复的数据帧。
    bool bRepeatConnect = false;
    for (int i = 0; i < Max_Connection_Num; i++) {
        if (connections[i].bConnected && connections[i].Ip == ip && connections[i].Port == port)
        {
            bRepeatConnect = true;
            dbgPrint(1, 0, "Repeat Handshake idnex:%d  Ip:%d\n", i, ip);
            return i;
        }
    }

    if (!bRepeatConnect)
    {
        for (int i = 0; i < Max_Connection_Num; i++) {
            if (!connections[i].bConnected)
            {
                connections[i].bConnected = true;
                connections[i].dgramSocket = sock;
                connections[i].Ip = ip;
                connections[i].Port = port;
                connections[i].LastUpdateTime = gSysTimestamp_uS;// GetTimeStamp_uS();

                for (int j = 0; j < Max_Channel_Num; j++)
                {
                    if (connections[i].contexts[j].bInUse)
                    {
                        releaseContext(&connections[i].contexts[j]);
                    }
                }
                return i;
            }
        }
    }
    return -1;
}


int requestContext(uint32 ip, uint16 port, int iConnectIndex, uint32 channel)
{
    int iContexId = -1;
    if (iConnectIndex < 0)
    {
        dbgPrint(1, 0, "requestContext Error  iConnectIndex < 0 \n");
        return -1;
    }
    else
    {
        for (int i = 0; i < Max_Channel_Num; i++)
        {
            if (!connections[iConnectIndex].contexts[i].bInUse)     //找到可用来缓存数据的位置
            {
                connections[iConnectIndex].contexts[i].bInUse = true;
                connections[iConnectIndex].contexts[i].Ip = ip;
                connections[iConnectIndex].contexts[i].Port = port;
                connections[iConnectIndex].contexts[i].ChannelID = channel;
                connections[iConnectIndex].contexts[i].iRxByteNum = 0;
                connections[iConnectIndex].contexts[i].IdxSum = -1;
                connections[iConnectIndex].contexts[i].IdxInc = 0;
                iContexId = i;

                connections[iConnectIndex].contexts[i].FrameSum = 0;
                memset(&connections[iConnectIndex].contexts[i].aFrameIdx[0], 0, Max_Frame_Num * sizeof(int));
                break;
            }
        }
    }

    if (iContexId < 0)
        dbgPrint(1, 0, "requestContext  defeat\n");

    return iContexId;
}


void releaseContext(sChannelContext* pContext)
{
    if (!pContext) return;
    pContext->bInUse = false;
}

int findConnect(uint32 ip, uint16 port)
{
    for (int i = 0; i < Max_Connection_Num; i++)
    {
        if (connections[i].bConnected && connections[i].Port == port && connections[i].Ip == ip)
            return i;
    }
    return -1;
}

int releaseConnect(int iConnectIndex)//(uint32 ip, uint16 port)
{
    if (iConnectIndex < 0)
    {
        return -1;
    }
    else
    {
        connections[iConnectIndex].bConnected = false;
        connections[iConnectIndex].Ip = 0;
        connections[iConnectIndex].Port = 0;
        connections[iConnectIndex].LastUpdateTime = 0;
        for (int j = 0; j < Max_Channel_Num; j++)
        {
            releaseContext(&connections[iConnectIndex].contexts[j]);
        }
        return iConnectIndex;
    }
}


int findContext(uint32 ip, uint16 port, int iConnectIndex, uint32 channel)
{
    if (iConnectIndex < 0)
    {
        return -1;
    }
    else
    {
        for (int i = 0; i < Max_Channel_Num; i++)
        {
            if (connections[iConnectIndex].contexts[i].bInUse &&
                connections[iConnectIndex].bConnected &&
                connections[iConnectIndex].contexts[i].ChannelID == channel &&
                connections[iConnectIndex].contexts[i].Port == port &&
                connections[iConnectIndex].contexts[i].Ip == ip)
            {
                return i;
            }
        }

        return -1;
    }

}

uint32 uConnectCounter1 = 0;
uint8 uConnectCount = 0;
inline void checkTimeout()
{
    uConnectCount = 0;
    for (int iConnectIdx = 0; iConnectIdx < Max_Connection_Num; iConnectIdx++)
    {
        if (connections[iConnectIdx].bConnected)      //只有在 已经连接上的情况下才会检查超时
        {
            if ((gSysTimestamp_uS - connections[iConnectIdx].LastUpdateTime) > TIMEOUT)                   // 3S
            {
                releaseConnect(iConnectIdx);
                dbgPrint(1, 0, "Connection[%d] is disconnected. reason: %s\n", iConnectIdx, "timeout");
            }
            else
            {
                for (int j = 0; j < Max_Channel_Num; j++)
                {
                    if (connections[iConnectIdx].contexts[j].bInUse &&
                        (gSysTimestamp_uS - connections[iConnectIdx].contexts[j].LastUpdateTime) > TIMEOUT / 2)     // 1S
                    {
                        dbgPrint(1, 0, "Connect[%d].Context[%d] is discard. reason: %s\n", iConnectIdx, j, "timeout");

                        dbgPrint(1, 0, "ChannelID:%d  uAbsFrameIdx:%d IdxSum:%d IdxInc:%d  iRxByteNum:%d\n",
                            connections[iConnectIdx].contexts[j].ChannelID,
                            uAbsFrameIdx,
                            connections[iConnectIdx].contexts[j].IdxSum,
                            connections[iConnectIdx].contexts[j].IdxInc,
                            connections[iConnectIdx].contexts[j].iRxByteNum);

                        dbgPrint(1, 0, "FrameSum:%d\n", connections[iConnectIdx].contexts[j].FrameSum);
                        for (int k = 0; k < connections[iConnectIdx].contexts[j].FrameSum && k < Max_Frame_Num; k++)
                        {
                            dbgPrint(1, 0, "aFrameIdx[%d] = %d\n", k, connections[iConnectIdx].contexts[j].aFrameIdx[k]);
                        }
                        dbgPrint(1, 0, "\n\n\n");

                        releaseContext(&connections[iConnectIdx].contexts[j]);
                    }
                }
            }
        }
        else
        {
            for (int j = 0; j < Max_Channel_Num; j++)
            {
                if (connections[iConnectIdx].contexts[j].bInUse)
                {
                    dbgPrint(1, 0, "!bConnected  && Context bInUse\n");
                    releaseContext(&connections[iConnectIdx].contexts[j]);
                }
            }
        }
    }
}

inline ErrorCode copyContextContent(int iConnectIdx, int iContextIdx, int iChannelId, int iFrameIdx, unsigned int iAbsFrameIdx, int rxRytes)
{
    bool bRepeatFrame = false;
    connections[iConnectIdx].contexts[iContextIdx].LastUpdateTime = gSysTimestamp_uS;
    //检查是不是重复帧
    for (int i = 0; i < Max_Frame_Num; i++)
    {
        if (iFrameIdx == connections[iConnectIdx].contexts[iContextIdx].aFrameIdx[i])
        {
            dbgPrint(1, 0, "Repeat iConnectIdx[%d].iContextIdx[%d]:ChannelId[%d] FreamIdx:%d,discard\n",
                iConnectIdx,
                iContextIdx,
                iChannelId,
                iFrameIdx);

            dbgPrint(1, 0, "FrameSum:%d\n", connections[iConnectIdx].contexts[iContextIdx].FrameSum);
            for (int k = 0; k < connections[iConnectIdx].contexts[iContextIdx].FrameSum && k < Max_Frame_Num; k++)
            {
                dbgPrint(1, 0, "aFrameIdx[%d] = %d\n", k, connections[iConnectIdx].contexts[iContextIdx].aFrameIdx[k]);
            }
            dbgPrint(1, 0, "\n\n\n");
            bRepeatFrame = true;
            break;
        }
    }

    if (!bRepeatFrame)
    {
        connections[iConnectIdx].contexts[iContextIdx].FrameSum++;
        connections[iConnectIdx].contexts[iContextIdx].aFrameIdx[connections[iConnectIdx].contexts[iContextIdx].FrameSum - 1] = iFrameIdx;
        if (iAbsFrameIdx >= 3)
        {
            memcpy(connections[iConnectIdx].contexts[iContextIdx].Data.Buf + RX_FRAME_FULL_SIZE + (iAbsFrameIdx - 2) * (RX_FRAME_FULL_SIZE - RX_Package_Head_Length), rxFrame.data, rxRytes - RX_Package_Head_Length);
            connections[iConnectIdx].contexts[iContextIdx].iRxByteNum += rxRytes - RX_Package_Head_Length;
        }
        else if (iAbsFrameIdx >= 2)
        {
            memcpy(connections[iConnectIdx].contexts[iContextIdx].Data.Buf + RX_FRAME_FULL_SIZE, rxFrame.data, rxRytes - RX_Package_Head_Length);
            connections[iConnectIdx].contexts[iContextIdx].iRxByteNum += rxRytes - RX_Package_Head_Length;
            //dbgPrint(1, 0, "iAbsFrameIdx:%d start addr : %d  iRxByteNum:%d\n", iAbsFrameIdx, contexts[iContextIdx].Data.Buf + RX_FRAME_FULL_SIZE, contexts[iContextIdx].iRxByteNum);
        }
        else if (iAbsFrameIdx == 1 && iFrameIdx != -1)
        {
            memcpy(connections[iConnectIdx].contexts[iContextIdx].Data.Buf, &rxFrame.FixedPreFix, rxRytes);
            connections[iConnectIdx].contexts[iContextIdx].iRxByteNum += rxRytes;
            //dbgPrint(1, 0, "iAbsFrameIdx:%d start addr : %d  iRxByteNum:%d\n", 
            //    iAbsFrameIdx, 
            //    connections[iConnectIdx].contexts[iContextIdx].Data.Buf, 
            //    connections[iConnectIdx].contexts[iContextIdx].iRxByteNum);
        }

        if (iFrameIdx < -1)
        {
            connections[iConnectIdx].contexts[iContextIdx].IdxSum = iAbsFrameIdx * (iAbsFrameIdx + 1) / 2;
        }
        if (iAbsFrameIdx >= 1)
        {
            //dbgPrint(1, 0, "CopyContextContent[%d][%d]  CopyDeltaTime:%f \n",
            //    iConnectIdx,
            //    iConnectIdx,
            //    (float)(gSysTimestamp_uS - connections[iConnectIdx].contexts[iContextIdx].LastUpdateTime)/1000000.0);
            connections[iConnectIdx].contexts[iContextIdx].IdxInc += iAbsFrameIdx;
            // connections[iConnectIdx].contexts[iContextIdx].LastUpdateTime = gSysTimestamp_uS;
        }

        return 0;
    }
    else
    {
        return -1;
    }
}

int sock = -1;
uint8 ConnectedCount = 0;

uint8 commState = 0;

uint32 uConnectCounter = 0;
const char* SysCommStateName[] = { "tcp_Mac_Init","tcp_State_Init","tcp_State_work","tcp_State_WaitSysOk","tcp_State_LinkCheck","tcp_State_rLinkCheck" };



void* comm_thread(void* arg)
{
    ErrorInfo	errorInfo;
    memset(&errorInfo, 0, sizeof(ErrorInfo));
    uint8 state = 0;
    uint8 Laststate = 0;
    int ret;
    int iret;
    int nRxBytes, nTxBytes;
    byte* pRecvBuf;// [3] ;
    int len;
    int iRecvBufLength;// [3] ;
    int iConnIdx;
    int count;
    int  resolvedLength;
    int iContextIdx;
    //struct sockaddr_in sockaddr;
    int sock;
    int sock_client = -1;
    bool bFrameIsFull;
    uint64 uStartTime;
    float fExecuteTime_ms;
    bool bRecData;
    sTxTcpPacket* pTxFrame;


    bWriteComErrInfo = false;
    bMainInitOk = true;
    nRxBytes = 0;
    nTxBytes = 0;
    count = 0;
    resolvedLength = 0;
    iContextIdx = -1;
    sock = -1;
    uStartTime = 0;
    fExecuteTime_ms = 0;
    bRecData = false;

    sock = socket(AF_INET, SOCK_STREAM, 0);                        //TCP套接字
    if (sock < 0) {
        syslog(LOG_ERR, "Create socket was failed.\n");
        return NULL;
    }
    int flags = fcntl(sock, F_GETFL, 0);                        //获取文件的flags值。
    fcntl(sock, F_SETFL, flags | O_NONBLOCK);   //设置成非阻塞模式；

    int optval = 1;//这个值一定要设置，否则可能导致sendto()失败
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &optval, sizeof(int));

    struct sockaddr_in addfrom;
    struct sockaddr_in sockaddr;

    bzero(&addfrom, sizeof(struct sockaddr_in));
    addfrom.sin_family = AF_INET;
    addfrom.sin_addr.s_addr = inet_addr("192.168.20.145"); //htonl(INADDR_ANY);
    addfrom.sin_port = htons(8080);

    len = sizeof(addfrom);
    socklen_t iaddrlen = sizeof(addfrom);
    ret = bind(sock, (struct sockaddr*)&addfrom, sizeof(addfrom));  ////bind
    if (ret < 0) {
        syslog(LOG_ERR, "Fault Error: tcp sock bind err!!!");
        return 0;
    }

    iret = listen(sock, Max_Connection_N);                      ///listen
    if (iret < 0)
    {
        syslog(LOG_ERR, "Fault Error: tcp sock listen err!!!");
        return 0;
    }

    while (1)
    {
        Sleep_mS(1);

        sock_client = accept(sock, (struct sockaddr*)&sockaddr, &iaddrlen);    ////accept 

        if (sock_client < 0) {
            syslog(LOG_ERR, "Fault Error: tcp sock accept err!!!");
            continue;
        }
        switch (state)
        {
        case tcp_Mac_Init:                  //0
        {
            uint64 uStartTime = 0;
            float fExecuteTime_ms = 0;

            bool bRecData = false;
            if (ret < 0)
            {
                syslog(LOG_ERR, "Fault Error: tcp sock bind err  ret:%d!!!", ret);
                return 0;
            }

            state = tcp_State_Init;
            iConnIdx = -1;
        }
        break;
        case tcp_State_Init:             //1
        {
            count++;
            if (count > 1)                                                   //设置太大//
            {
                for (int i = 0; i < Max_Connection_Num; i++)
                {
                    memset(connections + i, 0, sizeof(sConnection));
                }
                state = tcp_State_WaitSysOk;
            }
        } break;
        case tcp_State_WaitSysOk:             //3
        {
            if (bMainInitOk)
            {
                state = tcp_State_work;
                bTcpServerIsWorking = true;
            }
        }
        break;
        case tcp_State_work:             //2
        {
            RecvRealtimeBuffAndSendTopic(sock_client);      
            bRecData = false;
            uStartTime = gSysTimestamp_uS;

            ////Calib Info
            //sModifyIpRtrig.bTrigSignal = (uLastHmiIpModifyCounter != uHmiIpModifyCounter) ? true : false;
            //R_Trig(&sModifyIpRtrig);
            //if (sModifyIpRtrig.bTrig)
            //{
            //    dbgPrint(1, 0, "sModifyIp Rtrig Ip:%s\n", opipeth3.c_str());
            //    uLastHmiIpModifyCounter = uHmiIpModifyCounter;
            //    uint uHmiIpLen = strlen(opipeth3.c_str()) + 1;
            //    if (uHmiIpLen > 0 && uHmiIpLen < sizeof(str32))
            //    {
            //        memset(NcHmiIp, 0, sizeof(str32));
            //        memcpy(NcHmiIp, opipeth3.c_str(), strlen(opipeth3.c_str()));
            //        state = tcp_Mac_Init;
            //        break;
            //    }
            //    else
            //    {
            //        errorInfo.eErrLever = Warm;
            //        errorInfo.ErrCode = 12019;
            //    }
            //}

            do {//一次性处理所有堆积的包
                nRxBytes = recv(sock_client, (char*)&rxFrame, sizeof(sRxTcpPacket), 0);
                if (nRxBytes > 0 && nRxBytes <= 1416)
                {
                    bRecData = true;
                    pTxFrame = GetTxFrame();
                    iConnIdx = findConnect(sockaddr.sin_addr.s_addr, sockaddr.sin_port);  //是否是已经连上的数据
                }
                else
                {
                    if (nRxBytes > 1416)
                    {
                        dbgPrint(1, 0, "nRxBytes:%d  len:%d OverSize:1416\n", nRxBytes, len);
                        assert("nRxBytes OverSize");
                    }
                    continue;
                }


                if (rxFrame.subFrameIdx == -1 && rxFrame.FrameType == 0x20 && *(uint16*)rxFrame.data == 1) //请求连接
                {
                    if (!((((sockaddr.sin_addr.s_addr >> 0) & 0xFF) == 0) &&
                        (((sockaddr.sin_addr.s_addr >> 8) & 0xFF) == 0) &&
                        (((sockaddr.sin_addr.s_addr >> 16) & 0xFF) == 0) &&
                        (((sockaddr.sin_addr.s_addr >> 24) & 0xFF) == 0)))
                    {
                        //新的连接 建立连接
                        iConnIdx = requestConnect(sock_client, sockaddr.sin_addr.s_addr, sockaddr.sin_port);    //< 3通道有空位
                        if (iConnIdx >= 0)
                        {  // connection success
                            *(uint16*)pTxFrame->data = 0;
                            dbgPrint(1, 0, "Handshake %s. Connection[%d] is established. %d.%d.%d.%d:%d\n", "OK", iConnIdx, (sockaddr.sin_addr.s_addr >> 0) & 0xFF, (sockaddr.sin_addr.s_addr >> 8) & 0xFF,
                                (sockaddr.sin_addr.s_addr >> 16) & 0xFF, (sockaddr.sin_addr.s_addr >> 24) & 0xFF, htons(sockaddr.sin_port));
                        }
                        else
                        {
                            *(uint16*)pTxFrame->data = 0x2201;
                            dbgPrint(1, 0, "Handshake %s. Reason: %s. %d.%d.%d.%d:%d\n", "fail", "connection number exceed max limit.\n", (sockaddr.sin_addr.s_addr >> 0) & 0xFF, (sockaddr.sin_addr.s_addr >> 8) & 0xFF,
                                (sockaddr.sin_addr.s_addr >> 16) & 0xFF, (sockaddr.sin_addr.s_addr >> 24) & 0xFF, htons(sockaddr.sin_port));
                        }
                        pTxFrame->FixedPreFix = 0xFFFF;
                        pTxFrame->subFrameIdx = -1;
                        pTxFrame->ChannelID = rxFrame.ChannelID;
                        pTxFrame->FrameType = 0x8020;
                        pTxFrame->iFrameLength = Tx_Package_Head_Length + 2;
                        errorInfo = SendResponseFrameByFd(sock_client, &sockaddr, pTxFrame);
                        continue;
                    }
                }
                else   //没有连上 收到无用数据
                {
                    if (iConnIdx >= 0)      //已连接
                    {
                        connections[iConnIdx].LastUpdateTime = gSysTimestamp_uS;        //刷新连接时间
                        uAbsFrameIdx = Abs(rxFrame.subFrameIdx);
                        if (rxFrame.subFrameIdx == -1)      //数据短，不需要分帧
                        {
                            pRecvBuf = (byte*)&rxFrame;
                            iRecvBufLength = nRxBytes;
                        }
                        else                                //数据长，分帧处理
                        {
                            iContextIdx = -1;
                            pRecvBuf = 0;

                            iContextIdx = findContext(sockaddr.sin_addr.s_addr, sockaddr.sin_port, iConnIdx, rxFrame.ChannelID);        //查询缓存帧位置
                            if (iContextIdx < 0)
                            {
                                iContextIdx = requestContext(sockaddr.sin_addr.s_addr, sockaddr.sin_port, iConnIdx, rxFrame.ChannelID); //分配新的帧位置
                            }

                            if (iContextIdx < 0)        //缓存位置被占满
                            {
                                // syslog(LOG_WARN, "Can't allocate context!");
                                dbgPrint(1, 0, "Can't allocate context！  IP:%d.%d.%d.%d:%d  ChannelID:%d subFrameIdx:%d nRxBytes:%d\n",
                                    (sockaddr.sin_addr.s_addr >> 0) & 0xFF,
                                    (sockaddr.sin_addr.s_addr >> 8) & 0xFF,
                                    (sockaddr.sin_addr.s_addr >> 16) & 0xFF,
                                    (sockaddr.sin_addr.s_addr >> 24) & 0xFF,
                                    htons(sockaddr.sin_port),
                                    rxFrame.ChannelID,
                                    rxFrame.subFrameIdx,
                                    nRxBytes);
                            }
                            else
                            {
                                if (uAbsFrameIdx <= Max_Context_Size / RX_FRAME_BODY_FULL_SIZE)
                                    copyContextContent(iConnIdx, iContextIdx, rxFrame.ChannelID, rxFrame.subFrameIdx, uAbsFrameIdx, nRxBytes);
                                else
                                    assert("uAbsFrameIdx Out MaxSize");

                                if (connections[iConnIdx].contexts[iContextIdx].IdxSum == connections[iConnIdx].contexts[iContextIdx].IdxInc)
                                {
                                    releaseContext(&connections[iConnIdx].contexts[iContextIdx]);
                                    pRecvBuf = connections[iConnIdx].contexts[iContextIdx].Data.Buf;
                                    iRecvBufLength = connections[iConnIdx].contexts[iContextIdx].iRxByteNum;
                                }
                            }
                        }
                    }
                    else
                    {
                        dbgPrint(1, 0, "RecData But Not Connect.  IP:%d.%d.%d.%d:%d  ChannelID:%d nRxBytes:%d\n",
                            (sockaddr.sin_addr.s_addr >> 0) & 0xFF,
                            (sockaddr.sin_addr.s_addr >> 8) & 0xFF,
                            (sockaddr.sin_addr.s_addr >> 16) & 0xFF,
                            (sockaddr.sin_addr.s_addr >> 24) & 0xFF,
                            htons(sockaddr.sin_port),
                            rxFrame.ChannelID,
                            nRxBytes);

                        //for (uint i = 0; i < Max_Connection_Num; i++)
                        //{
                        //    releaseConnect(i);
                        //}
                    }
                }

                if (iConnIdx >= 0 &&
                    pRecvBuf && iRecvBufLength > 0 &&
                    connections[iConnIdx].bConnected)
                {
                    connections[iConnIdx].ConnectIndex = iConnIdx;
                    sRxTcpPacket* pCurFrame = (sRxTcpPacket*)pRecvBuf;
                    errorInfo = ResolverFrame(connections + iConnIdx, (sRxTcpPacket*)pRecvBuf, iRecvBufLength, &resolvedLength);
                }
            } while (nRxBytes > 0);

            ////超时检测
            //checkTimeout();

            //if (gSysCounter % 30000 == 0)
            //    rt_dbgPrint(1, 0, "iConnIdx:%d iRecvBufLength:%d  bConnected:%s\n",
            //        iConnIdx,
            //        iRecvBufLength,
            //        connections[iConnIdx].bConnected ? "true" : "false");

            if (errorInfo.ErrCode && !sComErrInfo.ErrCode)
            {
                memcpy(&sComErrInfo, &errorInfo, sizeof(ErrorInfo));
            }
        } break;
        case tcp_State_rLinkCheck:                   //5
            state = tcp_State_rLinkCheck;            //5
            break;
        default:
            break;
        }

        if (state != Laststate)
        {
            rt_dbgPrint(1, 0, "CommState:[%s -> %s]\n", SysCommStateName[Laststate], SysCommStateName[state]);
            Laststate = state;
        }
    }

    if (sock) {
        close(sock);
    }
    return 0;
}
