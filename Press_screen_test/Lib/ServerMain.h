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

typedef enum udp_State {
	udp_Mac_Init=0,
	udp_State_Init,
	udp_State_work,
	udp_State_LinkCheck,
	udp_State_rLinkCheck,
} udp_State;

void* comm_thread(void* arg);

#endif /* SERVERMAIN_H_ */
