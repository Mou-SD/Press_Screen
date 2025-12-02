#ifndef __SYSLOG_H
#define __SYSLOG_H

#ifdef __cplusplus
extern "C"{
#endif // __cplusplus


#include "base.h"

#define LOG_INFO 0
#define LOG_WARN 1
#define LOG_ERR 2



typedef void (fun_syslog)(int, const char*);
typedef void (fun_dbgPrint)(const char*);

extern fun_syslog* _syslog;
extern fun_dbgPrint* _dbgPrint;
//extern bool gEnableRtPrint;
extern int gLogLevel;

void syslog(int type, const char* fmt, ...);
void rt_syslog(int type, const char* fmt, ...);
void dbgPrint(int lvl, int indent, const char* fmt, ...);
void rt_dbgPrint(int lvl, int indent, const char* fmt, ...);
//void dbgIndentPrint(int indent, const char* fmt, ...);
//void rt_Print(const char* fmt, ...);
int getRtLogString(char* szDestString, int iDestByteCapactity);
int rt_getRtLogString(char* szDestString, int iDestByteCapactity);
//char* FormatSeparatorString(char* buf, int iBufLength, int iOutStringLength, const char* szPaddingChar, const char* szCenterStr);



#ifdef __cplusplus
}
#endif // __cplusplus
#endif



