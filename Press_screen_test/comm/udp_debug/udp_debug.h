/*
 * udp_debug.h
 *
 *  Created on: 2022年9月5日
 *      Author: long
 */

#ifndef SOURCE_UDP_DEBUG_UDP_DEBUG_H_
#define SOURCE_UDP_DEBUG_UDP_DEBUG_H_

#include "RingBuffer.h"



#define BUF_NUMBER 5

typedef struct {
	uint8_t               occupy;
	sByteRingBuffer    	  DataBuf;
}Data_Buf_Base_t;


typedef struct {
	Data_Buf_Base_t    DataBuf[BUF_NUMBER];
	uint8_t            buf_number;
}sDatethreadBuf_t;



#ifdef __cplusplus
extern "C"
{
#endif



int udp_handle();
int udp_printf(const char* fmt, ...);
void init_udp_print(int sock);


#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* SOURCE_UDP_DEBUG_UDP_DEBUG_H_ */
