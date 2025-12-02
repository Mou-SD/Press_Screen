
/*
 * POSIX Real Time Example
 * using a single pthread as RT thread
 */

#include <limits.h>
#include <pthread.h>
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>

#include "rttimer.h"
#include <unistd.h>

#include "ServerComm.h"
#include "ServerMain.h"
#include "SysVarDefine.h"
#include "../core/base.h"
#include "../core/core.h"
#include "PressTest.h"

//#include "gtest/gtest.h"

//#include <linux/kfifo.h>


void RealtimeFunction() 
{
    return;
}

int errno;
pthread_t StartThread(const char* szThreadName, bool bPreempt, int thread_priority, void* (*__start_routine) (void*)) {
    pthread_t tid = 0;
    struct sched_param regparam = { .sched_priority = thread_priority };
    pthread_attr_t regattr;
    pthread_attr_init(&regattr);
    pthread_attr_setdetachstate(&regattr, PTHREAD_CREATE_JOINABLE);
    pthread_attr_setinheritsched(&regattr, PTHREAD_EXPLICIT_SCHED);
#if (defined PREEMPT) || (defined XENOMAI)
    if(bPreempt)
        pthread_attr_setschedpolicy(&regattr, SCHED_FIFO);
#endif
    pthread_attr_setschedparam(&regattr, &regparam);
    errno = pthread_create(&tid, &regattr, __start_routine, 0);
    if (errno)
        syslog(LOG_ERR, "Thread %s create error: %s", szThreadName, strerror(errno));
    return tid;
}


extern ThreadExecInfo rt_ThreadExecInfo;
bool bInitSdo = false;
int main(int argc, char* argv[]) {

    //注册Sdo
    if (!bInitSdo)
    {
        bInitSdo = true;
        RegistSdoEntry(entryGroup, arraySize(entryGroup));
        //entryGroup[1].pSdoEntryList->BitLength = 2;
    }
    
    if (bInitSdo)
    {
        pthread_t  tid_comm, tid_control;

        tid_comm = StartThread("TCP_Server", false, 70, comm_thread);
        tid_control = StartThread("TEST_Server", false, 70, ControlThread);

        pthread_join(tid_comm, NULL);
        pthread_join(tid_control, NULL);
    }

}


//SetSdoValueByKey(szKey, pSrcCurr, CmdDataLength);修改值
//GetValueByKey(szKey, &CmdDatatype, pTargetCurr + 7, &capcity, &iTargetDataLength);读取值
