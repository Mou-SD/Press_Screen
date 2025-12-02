/*
 * udp_port.c
 *
 *  Created on: 2022年8月20日
 *      Author: long
 */


#include "FreeRTOS.h"

extern void vTaskDelay( const TickType_t xTicksToDelay );


void Sleep(int time){
//	SDK_DelayAtLeastUs(time*1000, CLOCK_GetFreq(kCLOCK_CpuClk));
	vTaskDelay(time);
}
