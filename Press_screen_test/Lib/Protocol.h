/**
 * @file Protocol.h
 * @author lei.wang (lei.wang@leetx.com)
 * @brief 
 * @version 0.4.0
 * @date 2022-10-18
 * 
 * @copyright Copyright (c) 2022
 * 
 */

#ifndef __Protocol_H
#define __Protocol_H

#include "base.h"
#include "udpframe.h"
#include "ServerComm.h"

//#define SOCKADDR_IN struct sockaddr



extern StrCmdCallBackFunc _fStrCmdAckCallBackFun;
extern sTxUdpPacket* GetTxFrame();

ErrorCode SendResponseFrameByFd(int fd, struct sockaddr_in* adr, sTxUdpPacket* pTxFrame);
ErrorCode SendResponseFrame(sConnection* conn, sTxUdpPacket* pTxFrame, uint32 channel, int32 frameIdx, uint16 frameType);
ErrorCode ResolverHeartbeatFrame(sConnection* pConn, byte* pSrcBuf, int iSrcBufLength, int* pAvailableLength);
ErrorCode ResolverSDOModifyFrame(sConnection* pConn, byte* pSrcBuf, int iSrcBufLength, int* pAvailableLength);
ErrorCode ResolverSDOQueryFrame(sConnection* pConn, byte* pSrcBuf, int iSrcBufLength, int* pAvailableLength);
ErrorCode ResolverObjectDictQueryFrame(sConnection* pConn, byte* pSrcBuf, int iSrcBufLength, int* pAvailableLength);
ErrorCode ResolverTopicManagerFrame(sConnection* pConn, byte* pSrcBuf, int iSrcBufLength, int* pAvailableLength);
ErrorCode ResolverTopicQueryFrame(sConnection* pConn, byte* pSrcBuf, int iSrcBufLength, int* pAvailableLength);
ErrorCode ResolverCmdStrFrame(sConnection* pConn, byte* pSrcBuf, int iSrcBufLength, int* pAvailableLength);
ErrorCode ResolverFrame(sConnection* pConn, sRxUdpPacket* pFrame, uint32 uFrameLength, int* iAvailableLength, int* iResolvedLength);

#endif
