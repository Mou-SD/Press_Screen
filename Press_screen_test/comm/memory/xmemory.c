/*
 * xmemcpy.c
 *
 *  Created on: 2022年8月24日
 *      Author: long
 */
#include <stdint.h>
//#include "FreeRTOS.h"
#include "xmemory.h"


 void* xmalloc(size_t size)
{
//    return malloc(size);
    return pvPortMalloc(size);
}

 void xfree(void* mem)
{
//    free(mem);
    vPortFree(mem);
}

 extern void *pvPortRealloc( uint8_t *srcaddr,size_t xWantedSize );

 void *xrealloc( void *pv, size_t xWantedSize )
 {
//	 return realloc(pv,xWantedSize);
	 return pvPortRealloc(pv,xWantedSize);
 }


 uint32_t get_head_size(){
	 return xPortGetFreeHeapSize();
  }
