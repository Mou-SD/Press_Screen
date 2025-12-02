/*
 * public_port.h
 *
 *  Created on: 2022年8月25日
 *      Author: long
 */

#ifndef PORT_PUBLIC_PORT_H_
#define PORT_PUBLIC_PORT_H_

#ifdef __cplusplus
extern "C" {
#endif




int xsprintf( char *buf,const char *fmt_s, ...);
void xsnprintf(char *buf,int len,const char *fmt_s, ...);
#ifdef __cplusplus
}
#endif

#endif /* PORT_PUBLIC_PORT_H_ */
