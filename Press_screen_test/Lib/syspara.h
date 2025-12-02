/*
 * syspara.h
 *
 *  Created on: 2023年05月29日
 *      Author: bing
 */

#ifndef SYSPARA_H_
#define SYSPARA_H_

#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

#include "base.h"

#pragma pack(1)
//typedef struct _SysLimitPara
//{
//	float32		fPosMin = 0;
//	float32		fPosMax = 400;
//
//	float32		fForceMin = -10;
//	float32		fForceMax =10;
//
//	float32		fVelocityMax = 100;
//	float32		fAccMax = 1000;
//
//	float32		OverTemperatureProtect = 100;
//	float32		MoterTemperatureRecover = 80;
//}SysLimitPara;
#pragma pack()

#pragma pack(1)
typedef enum _JogMode
{
	VleocityMode	= 0,
	PositonMode		=1
}JogMode;
#pragma pack()

#pragma pack(1)
//typedef struct _SysJogPara
//{
//	float32		fRefPos;		//Ref点 点动位置
//	float32		fHomePos;		
//	float32		fCustomPos;
//
//	float32		fVelocityMax;		//Max 10
//
//	float32		fForceMax;
//	float32		fForceMin;
//
//	JogMode		eJogMoveMode	= VleocityMode;
//	float32		fVelocity		= 1;
//	float32		fStepDistance	= 0.2;
//	float32		fJogAcc;
//	float32		fJogJeck;
//}SysJogPara;
#pragma pack()

//extern SysLimitPara       sSysFactoryLimitPara;
//extern SysLimitPara       sSysSetLimitPara;
//extern SysLimitPara       sSysAvaliablePara;
//extern SysJogPara         sSysJogPara;

#ifdef __cplusplus
}
#endif // __cplusplus
#endif /* HASH_H_ */
