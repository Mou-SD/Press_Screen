#include "base.h"
#include <stdio.h>
#include <stdarg.h>
int	SYS_BASE_TIME_uS = 1000;
double SYS_BASE_TIME; // = uS2S(SYS_BASE_TIME_uS);


uint64 gSysCounter = 0;
uint64 gSysTimestamp_uS;
uint64 gSysCounter_T0 = 0;

bool gSysSimulation = false;

bool gFunctionTest = false;
bool gResetTestData = false;
bool gEthercatDeviceInOp = false;

//DT_None = 0,DT_Bool = 1,DT_I8 = 2,DT_U8 = 3,DT_I16 = 4,DT_U16 = 5,DT_I32 = 6,DT_U32 = 7,
//DT_I64 = 8,DT_U64 = 9,DT_F32 = 10,DT_F64 = 11,DT_Str = 12,DT_WStr = 13,DT_ByteArray = 14,DT_RemapArray = 15,DT_DynaValue = 16
uint16 DATATYPE_SIZE[16] = { 0, 1, 1, 1, 2, 2, 4, 4,8, 8, 4, 8, 256, 512, 256, 256 };

/*ErrorInfoPack  将函数的错误信息组包成字符串  方便排查问题
* @param[in]     ErrorInfo *pErrorInfo          ErrorInfo
* @param[in]     char *pFuncName		        调用当前接口的函数名
* @return        None
*/
TrigData errTrig;
bool bPrintErrInfo = false;
void ErrorInfoPack(ErrorInfo *pErrorInfo,char *pFuncName, const char* fmt, ...)
{
    errTrig.bTrigSignal = pErrorInfo->ErrCode > 0?true:false;
    R_Trig(&errTrig);
    if (errTrig.bTrig)
    {
        str255 sTmpPara;
        if (strlen(pErrorInfo->sErrDescribe) > 0)
        {
            memset(sTmpPara, 0, 255);
            snprintf(sTmpPara, 255, "%s[%d]", pFuncName, pErrorInfo->ErrCode);
            if (strlen(pErrorInfo->sErrDescribe) +  strlen(sTmpPara)+2 < 255)
            {
                strcat(pErrorInfo->sErrDescribe, "->");
                strcat(pErrorInfo->sErrDescribe, sTmpPara);
            }
        }
        else
            snprintf(pErrorInfo->sErrDescribe, 255, "%s[%d]", pFuncName, pErrorInfo->ErrCode);

        if (strlen(fmt) > 0)
        {
            memset(sTmpPara, 0, 255);
            va_list ap;
            va_start(ap, fmt);
            vsnprintf(sTmpPara, 255, fmt, ap);
            va_end(ap);
            if(strlen(pErrorInfo->sErrDescribe) + strlen(sTmpPara) < 255)
                strcat(pErrorInfo->sErrDescribe, sTmpPara);
            else
                dbgPrint(1, 0, "ErrOverSize:%d\n", strlen(pErrorInfo->sErrDescribe) + strlen(sTmpPara));
        }

        if(bPrintErrInfo)
            dbgPrint(1, 0, "%s\n", pErrorInfo->sErrDescribe);
    }
}

/*R_Trig		 上升沿触发器    
* @param[in]     TrigData.bTrigSignal = bTrigSignal  触发信号
* @param[in]     TrigData.bInit		  = 不需要赋值，触发器内部自己记录的数据
* @param[in]     TrigData.bLastSignal = 不需要赋值，触发器内部自己记录的数据
* @param[in]     TrigData.bTrig	      = 是否触发信号，此信号只会保持一个周期，立马会拉低
* @return        None
*/
void R_Trig(TrigData* rTrig) {
	if (rTrig->bTrig)	//触发器自动复位
	{
		rTrig->bInit = false;
		rTrig->bTrig = false;
	}

	if (rTrig->bInit == false)
	{
		rTrig->bTrig = false;
		rTrig->bInit = true;
		rTrig->bLastSignal = rTrig->bTrigSignal;
	}
	else
	{
		if (rTrig->bTrigSignal ==true && rTrig->bTrigSignal != rTrig->bLastSignal)
		{
			rTrig->bTrig = true;
			//rt_dbgPrint(1, 0, "R_Trig bTrig\n");
		}
		rTrig->bLastSignal = rTrig->bTrigSignal;
	}
}

/*F_Trig		 下降沿触发器
* @param[in]     TrigData.bTrigSignal = bTrigSignal  触发信号
* @param[in]     TrigData.bInit		  = 不需要赋值，触发器内部自己记录的数据
* @param[in]     TrigData.bLastSignal = 不需要赋值，触发器内部自己记录的数据
* @param[in]     TrigData.bTrig	      = 是否触发信号，此信号只会保持一个周期，立马会拉低
* @param[out]    None
* @return        None
*/
void F_Trig(TrigData* fTrig) {
	if (fTrig->bTrig)	//触发器自动复位
	{
		fTrig->bInit = false;
		fTrig->bTrig = false;
	}

	if (fTrig->bInit == false)  //触发器初始化
	{
		fTrig->bTrig = false;
		fTrig->bInit = true;
		fTrig->bLastSignal = fTrig->bTrigSignal;
	}
	else
	{
		if (fTrig->bTrigSignal == false && fTrig->bTrigSignal != fTrig->bLastSignal)
		{
			fTrig->bTrig = true;
			//rt_dbgPrint(1, 0, "F_Trig\n");
		}
		fTrig->bLastSignal = fTrig->bTrigSignal;
	}
}


/* DataTypeStr2Enum                   将字符串数据类型装换成 枚举值
* @param[in]     char* psDataType
* @return        EDataType
*/
EDataType DataTypeStr2Enum(char* psDataType)
{
    if (strcmp(psDataType, "NONE") == 0)
    {
       return DT_None;
    }
    else if (strcmp(psDataType, "Bool") == 0)
    {
        return  DT_Bool;
    }
    else if (strcmp(psDataType, "I8") == 0)
    {
        return  DT_I8;
    }
    else if (strcmp(psDataType, "U8") == 0)
    {
        return  DT_U8;
    }
    else if (strcmp(psDataType, "I16") == 0)
    {
        return  DT_I16;
    }
    else if (strcmp(psDataType, "U16") == 0)
    {
        return DT_U16;
    }
    else if (strcmp(psDataType, "I32") == 0)
    {
        return DT_I32;
    }
    else if (strcmp(psDataType, "U32") == 0)
    {
        return DT_U32;
    }
    else if (strcmp(psDataType, "I64") == 0)
    {
        return DT_I64;
    }
    else if (strcmp(psDataType, "U64") == 0)
    {
        return DT_U64;
    }
    else if (strcmp(psDataType, "F32") == 0)
    {
        return DT_F32;
    }
    else if (strcmp(psDataType, "F64") == 0)
    {
        return DT_F64;
    }
    else if (strcmp(psDataType, "Str") == 0)
    {
        return DT_Str;
    }
    else if (strcmp(psDataType, "WStr") == 0)
    {
        return DT_WStr;
    }
    else
        return DT_None;
}

