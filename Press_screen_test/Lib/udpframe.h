/**
 * @file udpframe.h
 * @author long
 * @brief 
 * @version 0.1.0
 * @date 2022-08-15
 * 
 * @copyright Copyright (c) 2022
 * 
 */
#ifndef UDPFRAME_H_
#define UDPFRAME_H_

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "base.h"


#define Max_Context_Size	40960
#define Max_Channel_Num		3
#define Max_Connection_Num	3
#define RX_Package_Head_Length 12
#define Tx_Package_Head_Length 12
#define Max_Tx_Data_Size	40960
#define RX_FRAME_FULL_SIZE	1412
#define TX_FRAME_FULL_SIZE	1412
#define RX_FRAME_BODY_FULL_SIZE 1400
#define TX_FRAME_BODY_FULL_SIZE 1400
#define TX_FRAME_FULL_SIZE	(TX_FRAME_BODY_FULL_SIZE + RX_Package_Head_Length)

typedef struct _sRxUdpPacket {
	unsigned short FixedPreFix = 0xFFFF;
	int subFrameIdx;
	unsigned int ChannelID;
	union {
		unsigned short FrameType;
		unsigned short ErrCode;
	};
	byte data[TX_FRAME_FULL_SIZE];
	int iFrameLength;
}__attribute__((packed)) sRxUdpPacket;

typedef struct _sTxUdpPacket {
	unsigned short FixedPreFix = 0xFFFF;
	int subFrameIdx;
	unsigned int ChannelID;
	union {
		unsigned short FrameType;
		unsigned short ErrCode;
	};
	byte data[Max_Tx_Data_Size];
	int iOverNum;
	int iFrameLength;
}__attribute__((packed)) sTxUdpPacket;

//#pragma pack(1)
//typedef struct _sRxUdpPacket {
//	unsigned short FixedPreFix;// = 0xFFFF;
//	int subFrameIdx;
//	unsigned int ChannelID;
//	union {
//		unsigned short FrameType;
//		unsigned short ErrCode;
//	};
//	byte data[RX_FRAME_BODY_FULL_SIZE];// data[TX_FRAME_FULL_SIZE];
//	int iFrameLength;
//}sRxUdpPacket;
//
//typedef struct _sTxUdpPacket {
//	unsigned short FixedPreFix;// = 0xFFFF;
//	int subFrameIdx;
//	unsigned int ChannelID;
//	union {
//		unsigned short FrameType;
//		unsigned short ErrCode;
//	};
//	byte data[TX_FRAME_BODY_FULL_SIZE];
//	int iOverNum;
//	int iFrameLength;
//}sTxUdpPacket;
//#pragma pack()

typedef struct _sChannelContext {
	bool	bInUse;
	uint32	Ip;
	uint16	Port;
	uint32	ChannelID;
	int32	iRxByteNum;
	uint64	LastUpdateTime;
	int		IdxSum;
	int		IdxInc;
	struct {
		byte Buf[Max_Context_Size];
		//int	Offset;
	}Data;
}sChannelContext;

typedef struct _sConnection {
	bool	bConnected;
	int		dgramSocket;
	uint32	Ip;
	uint16	Port;
	uint64	LastUpdateTime;  //unit is uS
}sConnection;


#endif /* UDPFRAME_H_ */
