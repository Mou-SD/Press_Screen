/**
 * @file ServerComm.h
 * @author lei.wang (lei.wang@leetx.com)
 * @brief 
 * @version 0.4.0
 * @date 2022-10-18
 * 
 * @copyright Copyright (c) 2022
 * 
 */
#ifndef __ServerComm_H
#define __ServerComm_H
#include "base.h"

typedef  ErrorCode (*StrCmdCallBackFunc)(char* szCmdStr, int CmdStringCapcity, char** szAckStr, int* AckStringCapcity);


#define Topic_Send_Buffer_Size  4096  // 65536*4;  // nasihs
typedef struct _SubTopic {
    str255              szName;
    bool                bEnable;
    SDOEntryDesc*       pSdoEntry;
    uint16              nSingleDataByteSize;
    byte                SendBuffer[Topic_Send_Buffer_Size];
    uint32*             pHead;
    EDataType*          pDataType;
    uint16              iSubscribeType;
    uint16*             pSampleCounter;
    int                 iInitBufferLength;
    int                 iBufferLength;
    void*               pLastData;
}SubTopic;

int rt_ipcInit(const size_t bufferSize);

int rt_pushTopicData(SubTopic* pTopic);
int rt_PackDatagram();
char* QueryTopicList();
ErrorCode RegistTopic(const char* topicFullString, SubTopic** ppTopic);
ErrorCode RegistDefaultTopics(const char** topicStringList, int count);
void LockDefaultTopic();

void CommunicationServerWork(void* arg);
void RecvRealtimeBuffAndSendTopic(int sock);


#endif
