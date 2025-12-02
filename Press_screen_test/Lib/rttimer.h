#ifndef RTTIMER_H_
#define RTTIMER_H_
#include "base.h"
#include "stdint.h"

#ifdef __cplusplus
	extern "C" {
#endif // __cplusplus



uint64 GetSysTick();
#ifdef NXP_RT1xxxx
#define PIT_SOURCE_CLOCK 	240000000  //CLOCK_GetFreq(kCLOCK_IpgClk)
#define GetTimeStamp_S() ((float64)GetSysTick()/PIT_SOURCE_CLOCK)
#define GetTimeStamp_uS() (GetTimeStamp_S()*1000000U)
#define GetTimeStamp_nS() (GetSysTick()*100/24)  //(GetSysTick()*1000000000/PIT_SOURCE_CLOCK)
#define Tick2uS(x) ((float64)(x)/240)
#define Tick2nS(x) ((uint64)(x)*100/24)
//#define NSEC_TO_TICK(ns, clockFreqInHz) (uint64_t)(((uint64_t)(ns) * (clockFreqInHz/1000000)) / 1000U)
#define NSEC_TO_TICK(ns, clockFreqInHz) (uint64_t)(((uint64_t)(ns) * 240) / 1000U)
#endif
#ifdef LINUX
#define GetTimeStamp_S()	((float64)GetSysTick()/1000000)
#define GetTimeStamp_uS()	((float64)GetSysTick()/1000)
#define GetTimeStamp_nS()	((float64)GetSysTick())
#define Tick2uS(x) ((float64)(x)/1000)
#define Tick2nS(x) ((uint64)(x))
#endif

//#define SetT0 (double tt0;)
//#define Print

extern ThreadExecInfo rt_ThreadExecInfo;

void Dalay_uS(int delayTime_us);
void Dalay_mS(int delayTime_ms);
void Sleep_uS(int sleepTime_us);
void Sleep_mS(int sleepTime_ms);
void clock_gettime_nS(uint64* timespec);

void rt_timer_init(CycleFunction* pFunc, int32 RunPeriod_uS);
void rt_timer_handle();

#ifdef __cplusplus
}
#endif // __cplusplus
#endif 
