#ifndef __CORE_H
#define __CORE_H

#include "base.h"
#include "syslog.h"
#include "assert.h"
#ifdef LINUX
#include <stdio.h>
#include <stdlib.h>
#endif


#ifdef LINUX
#define xsprintf(buf, fmt, ...)			sprintf(buf, fmt, ##__VA_ARGS__)
#define xsnprintf(buf, len, fmt, ...)	snprintf(buf, len, fmt, ##__VA_ARGS__)
#define xfwrite(fd, buf, len)			fwrite(buf, len, 1, (FILE*)fd)
#define xfread(fd, buf, len)			fread(buf, len, 1, (FILE*)fd)
#define xmalloc(len)					malloc(len)
#define xfree(len)						free(len)
uint32 file_len(const char* filename);
#endif


#define AxisNum 1


typedef struct sTon {
	uint64	initTimestamp;
	uint64	currTimestamp;
    uint32  duarationInUS;
}sTon;

bool TonReStart(sTon* ton, float duarationInSecond);
bool TonCheckTimeout(sTon* ton);


ErrorCode GetValueByKey(char* szKey, EDataType* dataType, byte* pTargetData, int* pTargetCapcity, int* iTargetDataLength);
ErrorCode GetValueByEntry(SDOEntryDesc* pEntry, byte* pTargetData, int* pTargetCapcity, int* iTargetDataLength);

ErrorCode SetSdoValueByKey(char* szKey, byte* pSrcData, uint32 srcDataLength) ;
ErrorCode SetSdoValueByEntry(SDOEntryDesc* pEntry,  byte* pSrcData, uint32 dataLength);

char* FormatSdoValue(SDOEntryDesc* pEntry, char* pStr, int nStrBufLength);
ErrorCode ScanfSdoValue(SDOEntryDesc* pEntry, char* pStr);
ErrorCode ScanfReadSdoValue(SDOEntryDesc* pEntry, char* pStr);
ErrorCode ScanSdoValueByKey(char* szKey, char* pStr);

int		  GetDataLength(EDataType dt);
ErrorCode RegistSdoEntry(SDOEntryGroup* sdoEntryGroup,int entryGroupNum);
ErrorCode UpdateSdoDict();
//ErrorCode InitModule_Core();
SDOEntryDesc* HashTable_First();
SDOEntryDesc* HashTable_Next();
const char* HashTable_CurrentKey();
SDOEntryDesc* GetEntryByKey(const char* szKey);
void PrintAllSdo();
ErrorCode SaveFactoryPara(const char* szFactoryParaCfgFile);
ErrorCode LoadFactoryPara(const char* szFactoryParaCfgFile);
ErrorCode SaveUserPara(const char* szUserParaCfgFile);
ErrorCode LoadUserPara(const char* szUserParaCfgFile);
ErrorCode LoadGlobalVariable(const char* szGlobalVarCfgFile);


#endif
