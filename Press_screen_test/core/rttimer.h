#ifndef RTTIMER_H_
#define RTTIMER_H_
#include "base.h"
#include "stdint.h"

#ifdef __cplusplus
	extern "C" {
#endif // __cplusplus



uint64 GetSysTick();

#define GetTimeStamp_S()	((float64)GetSysTick()/1000000)
#define GetTimeStamp_uS()	((float64)GetSysTick()/1000)
#define GetTimeStamp_nS()	((float64)GetSysTick())
#define Tick2uS(x) ((float64)(x)/1000)
#define Tick2nS(x) ((uint64)(x))



extern ThreadExecInfo rt_ThreadExecInfo;

void Dalay_uS(int delayTime_us);
void Dalay_mS(int delayTime_ms);
void Sleep_uS(int sleepTime_us);
void Sleep_mS(int sleepTime_ms);
void clock_gettime_nS(uint64* timespec);
extern struct tm* pLocalTime;
extern void GetSystemTime();		//这个必须要一直刷
extern void GetTimeStr(char* pStrTime);
//void rt_timer_init(CycleFunction* pFunc, int32 RunPeriod_uS);
void rt_timer_handle();
#ifdef __cplusplus
}
#endif // __cplusplus

	
#endif 
