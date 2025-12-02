///*
// * public_port.c
// *
// *  Created on: 2022年8月25日
// *      Author: long
// */
//
//
#include "public_port.h"
#include <stdlib.h>
#include <stdarg.h>

static void print_Callback(char *buf, int32_t *indicator, char dbgVal, int len)
{
    int i = 0;

    for (i = 0; i < len; i++)
    {

        buf[*indicator] = dbgVal;
        (*indicator)++;
    }
}

int xsprintf( char *buf,const char *fmt_s, ...)
{
    va_list ap;
    int result = 0,logLength;
    va_start(ap, fmt_s);
    logLength = StrFormatPrintf(fmt_s, ap, buf, print_Callback);
    va_end(ap);
    return logLength;
}


void xvsnprintf(char *buf, int len,va_list ap,const char *fmt_s, ...){
	memset(buf,0,len);
	StrFormatPrintf(fmt_s, ap, buf, print_Callback);
}

void xsnprintf(char *buf,int len,const char *fmt_s, ...){
	memset(buf,0,len);
    va_list ap;
    int result = 0,logLength;
    va_start(ap, fmt_s);
    logLength = StrFormatPrintf(fmt_s, ap, buf, print_Callback);
    va_end(ap);
    return logLength;
}

int xsscanf(char *str,const char *fmt_s, ...){
	va_list ap;
	va_start(ap, fmt_s);
	int result = StrFormatScanf(str,fmt_s,ap);
	va_end(ap);
	return result;
}
