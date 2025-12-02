/**
 * @file ServerMain.h
 * @author long
 * @brief 
 * @version 0.1.0
 * @date 2022-10-18
 * 
 * @copyright Copyright (c) 2022
 * 
 */
#ifndef SERVERMAIN_H_
#define SERVERMAIN_H_

#include "Protocol.h"

typedef enum tcp_State {
	tcp_Mac_Init=0,
	tcp_State_Init,
	tcp_State_work,
	tcp_State_LinkCheck,
	tcp_State_rLinkCheck,
} tcp_State;

void* comm_thread(void* arg);
void releaseContext(sChannelContext* pContext);

extern bool bMainInitOk;
extern sConnection connections[Max_Connection_Num];
extern int sock;
extern byte udpChartBuffer[1500];
extern uint16 udpPushLen;
extern ErrorInfo	sComErrInfo;
extern bool bWriteComErrInfo;



#endif /* SERVERMAIN_H_ */
