#ifndef __SysVarDefine_H
#define __SysVarDefine_H

#include "base.h"

#include "syspara.h"

extern SDOEntryGroup		entryGroup[9];

//extern bool running_net;
// entry1001
extern bool Enable_State_NET1;
extern bool Enable_State_NET1;
extern bool Enable_State_NET1;
extern bool Enable_State_NET1;
extern bool Test_Start_NET1;
extern bool Test_Stop_NET1;
extern uint8 Client_Start_NET;
extern uint8 All_Test_End_NET;
extern bool Connection_Status_NET1;
extern bool Test_Status_NET1;
extern float Packet_Loss_NET1;
extern float32 Test_Time_NET1;

// entry1002
extern bool Enable_State_NET2;
extern bool Test_Start_NET2;
extern bool Test_Stop_NET2;
extern bool Connection_Status_NET2;
extern bool Test_Status_NET2;
extern float Packet_Loss_NET2;
extern float32 Test_Time_NET2;

// entry1003
extern bool Enable_State_NET3;
extern bool Test_Start_NET3;
extern bool Test_Stop_NET3;
extern bool Connection_Status_NET3;
extern bool Test_Status_NET3;
extern float Packet_Loss_NET3;
extern float32 Test_Time_NET3;

// entry1004
extern bool Enable_State_NET4;
extern bool Test_Start_NET4;
extern bool Test_Stop_NET4;
extern bool Connection_Status_NET4;
extern bool Test_Status_NET4;
extern float Packet_Loss_NET4;
extern float32 Test_Time_NET4;

// entry2001
extern bool Enable_State_USB1;
extern bool Test_Start_USB1;
extern bool Test_Stop_USB1;
extern uint8 Write_Operate_USB1;
extern uint8 Read_Operate_USB1;
extern bool Connection_Status_USB1;
extern bool Test_Status_USB1;
extern bool Write_Status_USB1;
extern bool Read_Status_USB1;
extern bool Crc_Result_USB1;
extern float32 Test_Time_USB1;

// entry2002
extern bool Enable_State_USB2;
extern bool Test_Start_USB2;
extern bool Test_Stop_USB2;
extern uint8 Write_Operate_USB2;
extern uint8 Read_Operate_USB2;
extern bool Connection_Status_USB2;
extern bool Test_Status_USB2;
extern bool Write_Status_USB2;
extern bool Read_Status_USB2;
extern bool Crc_Result_USB2;
extern float32 Test_Time_USB2;

// entry3001
extern bool Enable_State_RTC;
extern bool Test_Start_RTC;
extern bool Test_Stop_RTC;
extern uint8 Date_Modify_RTC;
extern uint8 Date_Read_RTC;
extern char Set_Date_Information_RTC[256];
extern bool Connection_Status_RTC;
extern bool Test_Status_RTC;
extern bool Date_Modify_Status_RTC;
extern bool Date_Read_Status_RTC;
extern char Date_Information_RTC[256];
extern float32 Test_Time_RTC;

// entry4001
extern bool Enable_State_MIPI;
extern bool Test_Start_MIPI;
extern bool Test_Stop_MIPI;
//extern uint8 Display_Test_MIPI;
extern uint8 Touch_Test_MIPI;
extern bool Connection_Status_MIPI;
extern bool Test_Status_MIPI;
extern bool Display_Status_MIPI;
extern uint8 Touch_Points_ALL;
extern uint8 Touch_Points_Passed;
extern bool Touch_Status_MIPI;
extern float32 Test_Time_MIPI;

extern char Test_software_version[100];
extern char Test_hardware_version[100];
extern bool version_status;
#endif
