/**
 * @file ServerCommPort.cc
 * @author nasihs (nasihs1113@google.com)
 * @brief 
 * @version 0.1.0
 * @date 2022-05-06
 * 
 * @copyright Copyright (c) 2022
 * 
 */
#include <assert.h>
#include "FreeRTOS.h"
#include "task.h"
#include "stream_buffer.h"
#include "pthread.h"
#include "ServerComm.h"
#include "Protocol.h"
#include "syslog.h"
#include "RingBuffer.h"
#include "cr_section_macros.h"
//#include "xmemory.h"

// CommunicationThreadInfo threadInfo = {.pResolverFunc = ResolverFrame};  // Must be a global virable
// pthread_t StartCommThread(int thread_priority, CommunicationThreadInfo* pCommThreadInfo) {
// 	TaskHandle_t xCreatedTask;
// 	portBASE_TYPE xResult;

// 	xResult = xTaskCreate(CommunicationServerWork, "Comm", 3000, pCommThreadInfo, 3, &xCreatedTask);
// 	if (xResult == pdTRUE)
// 		syslog(LOG_WARN, "Start Comm Thread ...");
// 	else
// 		syslog(LOG_WARN, "Failed to start Comm Thread.");
// }

void SuspendCommThread(void)
{
    vTaskDelay(pdMS_TO_TICKS(5));
}

// StreamBufferHandle_t ipcStreamBuffer;
static sByteRingBuffer ringBuffer;
static bool _inited;
/**
 * @brief Start inter-thread communication(Comm & Rt)
 * 
 * @param bufferSize 
 * @return int 0 for ok
 */
int rt_ipcInit(const size_t bufferSize)
{
    byte* pBuffer = (byte*)pvPortMalloc(bufferSize);
    if (!pBuffer) {
        dbgPrint(1, 0, "Failed to create UDP ringBuffer\n");
        return -1;
    }
    ringBuffer.pByteBuf = pBuffer;
    ByteRingBuf_Reset(&ringBuffer);
    ringBuffer.ByteCapacity = bufferSize;

    dbgPrint(1, 0, "Success to create UDP ringBuffer\n");
    _inited = true;
    return 0;
}


size_t rt_sendToCommThread(const void* const txBuffer, const size_t len)
{
    if (!_inited) return 0;
    uint32_t bodyLen = len;
    ByteRingBuf_Write(&ringBuffer, (byte*)&bodyLen, 4);
    int writtenSize = ByteRingBuf_Write(&ringBuffer, (byte*)txBuffer, len);
    return writtenSize > 0 ? writtenSize : 0;
}


size_t rt_recvFromRtThread(void* const rxBuffer, const size_t len)
{
    if (!_inited) return 0;
    int frameSize = 0;
    int totalReadSize = 0;
    do {
        if (ByteRingBuf_Read(&ringBuffer, (byte*)&frameSize, 4) != 4) break;
        if (ByteRingBuf_ActualSize(&ringBuffer) < frameSize) break;
        ByteRingBuf_Read(&ringBuffer, (byte*)rxBuffer + totalReadSize, frameSize);
        totalReadSize += frameSize > 0 ? frameSize : 0;
    } while (frameSize > 0 && frameSize + 1024 < len);
    
    return (size_t)totalReadSize;
}
