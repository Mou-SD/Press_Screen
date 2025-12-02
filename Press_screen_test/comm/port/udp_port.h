/*
 * udp_port.h
 *
 *  Created on: 2022年8月17日
 *      Author: long
 */

#ifndef UDP_PORT_H_
#define UDP_PORT_H_


#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
#ifdef __cplusplus
extern "C" {
#endif


typedef uint8_t   u8_t;
typedef int8_t    s8_t;
typedef uint16_t  u16_t;
typedef int16_t   s16_t;
typedef uint32_t  u32_t;
typedef int32_t   s32_t;


#define SOCKET uint32_t

typedef uint32_t socklen_t;


typedef uint8_t sa_family_t;
#if !defined(in_addr_t) && !defined(IN_ADDR_T_DEFINED)
typedef uint32_t in_addr_t;
#endif
typedef u16_t in_port_t;

struct in_addr {
  in_addr_t s_addr;
};

struct sockaddr_in {
 uint8_t         sin_len;
 sa_family_t     sin_family;
 in_port_t       sin_port;
 struct in_addr  sin_addr;
#define SIN_ZERO_LEN 8
 char            sin_zero[SIN_ZERO_LEN];
};

struct sockaddr {
 uint8_t        sa_len;
 sa_family_t sa_family;
 char        sa_data[14];
};


typedef struct ethernetif_opt
{

	int (*Send)(uint8_t *p,int len);
	int (*Read)(uint8_t *p,int len);
	int (*GetRxFrameSize)(uint32_t *pLen);
	uint8_t (*link)();



}ethernetif_opt_t;

typedef struct ethernetif_buf
{
    uint8_t        buf[1600];
    uint8_t        occupy;
}ethernetif_buf_t;

#define SEND_CHANNEL_NUMBER 4
typedef struct ethernetif
{
	ethernetif_buf_t    send_buf[SEND_CHANNEL_NUMBER];
	uint8_t             send_channel_number;
    uint8_t        		read_frame[1600];
    uint8_t 	   	    udp_head[1600];
    uint8_t		   	    mac_Addr[6];
    ethernetif_opt_t  opt;
}ethernetif_t;



#ifdef __cplusplus
}
#endif


#endif /* UDP_PORT_H_ */
