/*
 * xmemory.h
 *
 *  Created on: 2022年8月24日
 *      Author: long
 */

#ifndef MEMORY_XMEMORY_H_
#define MEMORY_XMEMORY_H_
#include <stdio.h>
#ifdef __cplusplus
extern "C" {
#endif

void* xmalloc(size_t size);
void xfree(void* mem);
void *xrealloc( void *pv, size_t xWantedSize );

#ifdef __cplusplus
}
#endif
#endif /* MEMORY_XMEMORY_H_ */
