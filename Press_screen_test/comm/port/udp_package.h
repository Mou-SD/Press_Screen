/**
 * @file udp_package.h
 * @author long
 * @brief 
 * @version 0.1.0
 * @date 2022-08-07
 * 
 * @copyright Copyright (c) 2022
 * 
 */
#ifndef UDP_PACKAGE_H_
#define UDP_PACKAGE_H_


#include <stdint.h>
#ifdef NXP_RT1xxxx
#include "udp_port.h"
#endif 
#ifdef LINUX

#endif

#ifdef __cplusplus
extern "C" {
#endif

//typedef uint8_t sa_family_t;
//#if !defined(in_addr_t) && !defined(IN_ADDR_T_DEFINED)
//typedef uint32_t in_addr_t;
//#endif
//typedef uint16_t in_port_t;
//
//struct in_addr {
//  in_addr_t s_addr;
//};
//
//struct sockaddr_in {
// uint8_t         sin_len;
// sa_family_t     sin_family;
// in_port_t       sin_port;
// struct in_addr  sin_addr;
//#define SIN_ZERO_LEN 8
// char            sin_zero[SIN_ZERO_LEN];
//};
//
//struct sockaddr {
// uint8_t        sa_len;
// sa_family_t sa_family;
// char        sa_data[14];
//};



typedef struct udp_chunk
{
	uint8_t  occupy;
//	uint32_t port;
	struct sockaddr_in addr;

}udp_chunk_t;

#define UDP_NUMBER 2

typedef struct mac_list
{
	uint8_t macAdd[6];
	uint32_t ip;
}mac_list_t;

#define MAC_NUMBER 100
typedef struct udp_control
{
	int free ;
	udp_chunk_t  udp[UDP_NUMBER];
	uint32_t ip;
	int max_number;
	mac_list_t   mac_lists[MAC_NUMBER];
	int          mac_number;
}udp_control_t;





typedef uint32_t socklen_t;





uint8_t Wait_ARP_Reply();
uint8_t *Build_ARP_Reply_Frame(uint8_t *d_mac,uint8_t *d_port);

uint32_t Read_UDP_Frame(uint8_t *port,uint8_t *data);

uint8_t *Build_UDP_Frame(uint8_t *udp_data,uint16_t data_length);
//uint8_t *xBuild_UDP_Frame(uint32_t des_ip ,uint16_t des_port,uint32_t src_ip ,uint16_t src_port,uint8_t *udp_data,uint16_t data_length,uint8_t *frame_buf)
uint32_t sendto(int s, const void *dataptr, uint32_t size, int flags, const struct sockaddr *to, uint32_t tolen);
int recvfrom(int s, void *mem, int len, int flags,struct sockaddr *from, socklen_t *fromlen);
uint8_t check_array_equal(uint8_t *arr1, uint8_t *arr2, uint16_t length);
int creat_udp(char*ip,int port);
void init_udp(char *ip);
void Send_ARP__Search_Frame(void);

#ifdef __cplusplus
}
#endif

#endif



