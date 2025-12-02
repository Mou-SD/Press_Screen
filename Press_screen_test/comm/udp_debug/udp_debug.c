/*
 * udp_debug.c
 *
 *  Created on: 2022年9月5日
 *      Author: long
 */

#include "udp_port.h"
#include <stdlib.h>
#include "cr_section_macros.h"
#include "RingBuffer.h"
#include "udp_debug.h"
#include <stdarg.h>

static int g_udp_printf_sock=-1;
sByteRingBuffer g_udp_printf_ring_buf;
static struct sockaddr_in udp_print_broadcast;


extern void* xmalloc(size_t size);
uint16_t init_thread_buf(sDatethreadBuf_t * buf,uint8_t  thread_number,uint32 buf_size){
	buf->buf_number = thread_number;
	for (int i = 0; i < thread_number;i++){
		buf->DataBuf[i].DataBuf.pByteBuf = (byte *) xmalloc(buf_size);
		ByteRingBuf_Reset(&buf->DataBuf[i].DataBuf);
		buf->DataBuf[i].DataBuf.ByteCapacity = buf_size;
		buf->DataBuf[i].occupy = 0;
		if(buf->DataBuf[i].DataBuf.pByteBuf == 0) return -1;
	}
	return 0;
}



uint16_t append_thread_buf(sDatethreadBuf_t * buf, char *data,int len){
	uint16_t write_len = 0;
	for (int i = 0; i < buf->buf_number;i++){
		if(buf->DataBuf[i].occupy == 0){
			buf->DataBuf[i].occupy = 1;
			if(ByteRingBuf_Write(&buf->DataBuf[i].DataBuf,data,len) >0){
				buf->DataBuf[i].occupy = 0;
				write_len = len;
				break;
			}
			buf->DataBuf[i].occupy = 0;
		}
	}
	return write_len;
}

uint16_t read_thread_buf(sDatethreadBuf_t * buf, byte *data,int len){
	int offset = 0;
	for (int i = 0; i < buf->buf_number;i++){
		int size = ByteRingBuf_ActualSize(&buf->DataBuf[i].DataBuf);
		if(size >0){
			if((offset+size) > len) break;
			ByteRingBuf_Read(&buf->DataBuf[i].DataBuf,data+offset,size);
			offset+=size;
		}
	}
	return offset;
}

sDatethreadBuf_t g_udp_thread_buf;

void init_udp_print(int sock){

	init_thread_buf(&g_udp_thread_buf,3,1024);
	udp_print_broadcast.sin_addr.s_addr = 0xFFFFFFFF;  // broadcast address
	udp_print_broadcast.sin_port = 5589;               // port 5556
	g_udp_printf_sock = sock;
}

extern uint32_t sendto_udp(int s, const void *dataptr, uint32_t size, int flags, const struct sockaddr *to, uint32_t tolen);
int udp_printf(const char* fmt, ...){
	static char udp_prinrf_buf[1024];
	va_list ap;
	if(g_udp_printf_sock < 0) return 0;
	va_start(ap, fmt);
	vsnprintf(udp_prinrf_buf,  1024, fmt, ap);
	va_end(ap);
	return append_thread_buf(&g_udp_thread_buf,udp_prinrf_buf,strlen(udp_prinrf_buf));

}




int udp_handle(){
	static char temp_buf[512];
	int len = 0;
	int size  = read_thread_buf(&g_udp_thread_buf,temp_buf,512);
	if(size >0){
		sendto_udp(g_udp_printf_sock, temp_buf, size, 0, (struct sockaddr*)&udp_print_broadcast, 1);
	}

	return 0;
}






