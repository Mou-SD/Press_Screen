#include "rttimer.h"
#include <time.h>
#include "syslog.h"

#define PIT PIT1
#define PIT_IRQn PIT1_IRQn //1176

/* GetSysTick			   获取系统的 tick
* @param[in]               None
* @return                  uint64 timeTick
*/
inline uint64 GetSysTick() 
{
	struct timespec current_time;
	clock_gettime(CLOCK_MONOTONIC, &current_time);
	return current_time.tv_sec*1000000000UL + current_time.tv_nsec;
}

/* clock_gettime_nS		   获取系统的nS
* @param[in]               uint64* timespec
* @return                  None
*/
inline void clock_gettime_nS(uint64* timespec)
{
	*timespec = GetSysTick();
}

/* Dalay_uS					
* @param[in]               None
* @return                  None
*/
void Dalay_uS(int delayTime_us)
{
	usleep(delayTime_us);
}

/* Dalay_mS
* @param[in]               int delayTime_ms
* @return                  None
*/
void Dalay_mS(int delayTime_ms)
{
	usleep(delayTime_ms*1000);
}

/* Sleep_uS
* @param[in]               int sleepTime_us
* @return                  None
*/
void Sleep_uS(int sleepTime_us) 
{
	usleep(sleepTime_us);
}

/* Sleep_mS
* @param[in]               int sleepTime_ms
* @return                  None
*/
void Sleep_mS(int sleepTime_ms) 
{
	usleep(sleepTime_ms * 1000);
}

uint64 ExeTimeOutCounter = 0;
float64 TimeOutExeTime[10];
ThreadExecInfo rt_ThreadExecInfo = {.RunPeriod_uS = 100000, .pFunc = 0};

volatile float64 waitTime ;
volatile int64 start_tick, last_tick;

time_t timep;
struct tm* pLocalTime;

/*GetSystemTime	 获取系统时间
* @param[in]     None
* @param[out]    None
* @return        None
*/
void GetSystemTime()		//这个必须要一直刷
{
	time(&timep);
	pLocalTime = localtime(&timep);
	pLocalTime->tm_year = pLocalTime->tm_year + 1900;
	pLocalTime->tm_mon = pLocalTime->tm_mon + 1;
}

/* GetTimeStr			   获取系统的时间标签 
* @param[in]               char* pStrTime
* @return                  None
*/
int last_sec = 0;
void GetTimeStr(char* pStrTime)
{
	if (pLocalTime != NULL && pLocalTime->tm_sec != last_sec)		//按照秒刷新
	{
		sprintf(pStrTime, "%04d-%02d-%02d %02d:%02d:%02d",
			pLocalTime->tm_year,
			pLocalTime->tm_mon,
			pLocalTime->tm_mday,
			pLocalTime->tm_hour,
			pLocalTime->tm_min,
			pLocalTime->tm_sec);

		last_sec = pLocalTime->tm_sec;
	}
}

TrigData rt_ThreadExecInfoReset;
/* rt_timer_handle			  
* @param[in]               None
* @return                  None
*/
void rt_timer_handle() 
{
	start_tick = GetSysTick();
	GetSystemTime();			//这个必须要一直刷
	gSysCounter++;

	gSysTimestamp_uS = GetTimeStamp_uS();
	rt_ThreadExecInfo.Jitter_uS = (gSysCounter < 500) ? 0 : (Tick2uS(start_tick - last_tick) - rt_ThreadExecInfo.RunPeriod_uS);

	if (rt_ThreadExecInfo.Jitter_uS > rt_ThreadExecInfo.MaxJitter_uS)
		rt_ThreadExecInfo.MaxJitter_uS = rt_ThreadExecInfo.Jitter_uS;

	if (rt_ThreadExecInfo.Jitter_uS < rt_ThreadExecInfo.MinJitter_uS)
		rt_ThreadExecInfo.MinJitter_uS = rt_ThreadExecInfo.Jitter_uS;

	if (rt_ThreadExecInfo.pFunc) 
		rt_ThreadExecInfo.pFunc();

	rt_ThreadExecInfo.ExecTime_uS = Tick2uS(GetSysTick() - start_tick);
	rt_ThreadExecInfo._ExecTimeAuxCalc.Sum += rt_ThreadExecInfo.ExecTime_uS;
	rt_ThreadExecInfo._ExecTimeAuxCalc.Num++;
	if (rt_ThreadExecInfo.ExecTime_uS > rt_ThreadExecInfo.MaxExecTime_uS)
		rt_ThreadExecInfo.MaxExecTime_uS = rt_ThreadExecInfo.ExecTime_uS;
	if (rt_ThreadExecInfo.ExecTime_uS < rt_ThreadExecInfo.MinExecTime_uS)
		rt_ThreadExecInfo.MinExecTime_uS = rt_ThreadExecInfo.ExecTime_uS;
	rt_ThreadExecInfo.CPULoad = rt_ThreadExecInfo.ExecTime_uS / rt_ThreadExecInfo.RunPeriod_uS;

	if (SYSTEM_MOTION_MODE)
	{
		rt_ThreadExecInfo.WaitTime_uS = rt_ThreadExecInfo.NextPeriod_uS - rt_ThreadExecInfo.ExecTime_uS;
	}
	else
	{
		rt_ThreadExecInfo.WaitTime_uS = SYS_BASE_TIME_uS - rt_ThreadExecInfo.ExecTime_uS;
	}

	if (rt_ThreadExecInfo.bResetFlag)
	{
		rt_ThreadExecInfo.MaxJitter_uS = 0;
		rt_ThreadExecInfo.MinJitter_uS = 0;
		rt_ThreadExecInfo.MaxExecTime_uS = 0;
		rt_ThreadExecInfo.MinExecTime_uS = 0;
		memset(&TimeOutExeTime[0], 0, 80);
		ExeTimeOutCounter = 0;
		rt_ThreadExecInfo.bResetFlag = false;
	}

	last_tick = start_tick;
}


