#include "base.h"
#include "ShareVar.h"
#include "ShareVar.h"


//bool running_net = false;
// entry1001
bool Enable_State_NET1 = true;
bool Test_Start_NET1 = false;
bool Test_Stop_NET1 = false;
uint8 Client_Start_NET = 1;
uint8 All_Test_End_NET = 2;
bool Connection_Status_NET1 = false;
bool Test_Status_NET1 = false;
float Packet_Loss_NET1 = 100.0f;
float32 Test_Time_NET1 = 0;

// entry1002
bool Enable_State_NET2 = true;
bool Test_Start_NET2 = false;
bool Test_Stop_NET2 = false;
bool Connection_Status_NET2 = false;
bool Test_Status_NET2 = false;
float Packet_Loss_NET2 = 100.0f;
float32 Test_Time_NET2 = 0;

// entry1003
bool Enable_State_NET3 = true;
bool Test_Start_NET3 = false;
bool Test_Stop_NET3 = false;
bool Connection_Status_NET3 = false;
bool Test_Status_NET3 = false;
float Packet_Loss_NET3 = 100.0f;
float32 Test_Time_NET3 = 0;

// entry1004
bool Enable_State_NET4 = true;
bool Test_Start_NET4 = false;
bool Test_Stop_NET4 = false;
bool Connection_Status_NET4 = false;
bool Test_Status_NET4 = false;
float Packet_Loss_NET4 = 100.0f;
float32 Test_Time_NET4 = 0;

// entry2001
bool Enable_State_USB1 = true;
bool Test_Start_USB1 = false;
bool Test_Stop_USB1 = false;
uint8 Write_Operate_USB1 = 9;
uint8 Read_Operate_USB1 = 10;
bool Connection_Status_USB1 = false;
bool Test_Status_USB1 = false;
bool Write_Status_USB1 = false;
bool Read_Status_USB1 = false;
bool Crc_Result_USB1 = false;
float32 Test_Time_USB1 = 0;

// entry2002
bool Enable_State_USB2 = true;
bool Test_Start_USB2 = false;
bool Test_Stop_USB2 = false;
uint8 Write_Operate_USB2 = 11;
uint8 Read_Operate_USB2 = 12;
bool Connection_Status_USB2 = false;
bool Test_Status_USB2 = false;
bool Write_Status_USB2 = false;
bool Read_Status_USB2 = false;
bool Crc_Result_USB2 = false;
float32 Test_Time_USB2 = 0;

// entry3001
bool Enable_State_RTC = true;
bool Test_Start_RTC = false;
bool Test_Stop_RTC = false;
uint8 Date_Modify_RTC = 13;
uint8 Date_Read_RTC = 14;
char Set_Date_Information_RTC[256] = {"2024-01-01 18:00:00"};
bool Connection_Status_RTC = false;
bool Test_Status_RTC = false;
bool Date_Modify_Status_RTC = false;
bool Date_Read_Status_RTC = false;
char Date_Information_RTC[256] = { 0 };
float32 Test_Time_RTC = 0;

// entry4001
bool Enable_State_MIPI = true;
bool Test_Start_MIPI = false;
bool Test_Stop_MIPI = false;
//uint8 Display_Test_MIPI = 15;
uint8 Touch_Test_MIPI = 15;
bool Connection_Status_MIPI = false;
bool Test_Status_MIPI = false;
bool Display_Status_MIPI = false;
uint8 Touch_Points_ALL = 0;
uint8 Touch_Points_Passed = 0;
bool Touch_Status_MIPI = false;
float32 Test_Time_MIPI = 0;

char Test_software_version[100] = { "0" };
char Test_hardware_version[100] = { "Design version number:,Date of manufacture:,Serial number:" };
bool version_status = false;

SDOEntryDesc entry1001[] = {
    /*Key  **  Name  *********************, Alias* DataType * ObjAccess ************** pVar  ****************** Minimum *** Maximum ** ExtString ** BitOffset ** BitLength ***** */
    {0x00,	"Network1 Test",                "",  DT_None,    ACCESS_RW,   Save_None,  0,                        0,          0,      "","",         0,             0},
    {0x01,	"Enable_State",                 "",  DT_Bool,    ACCESS_RW,   Save_None,  &Enable_State_NET1,       0,          0,      "","",         0,             0},
    {0x02,	"Test Start",                   "",  DT_Bool,    ACCESS_RW,   Save_None,  &Test_Start_NET1,         0,          0,      "","",         0,             0},
    {0x03,	"Test Stop",                    "",  DT_Bool,    ACCESS_RW,   Save_None,  &Test_Stop_NET1,          0,          0,      "","",         0,             0},
    {0x04,	"Client Start",                 "",  DT_U8,      ACCESS_RW,   Save_None,  &Client_Start_NET,       0,          0,      "","",         0,             0},
    {0x05,	"All Test End",                 "",  DT_U8,      ACCESS_RW,   Save_None,  &All_Test_End_NET,       0,          0,      "","",         0,             0},
    {0xA1,	"Connection Status",            "",  DT_Bool,    ACCESS_RO,   Save_None,  &Connection_Status_NET1,  0,          0,      "","",         0,             0},
    {0xA2,	"Test Status",                  "",  DT_Bool,    ACCESS_RO,   Save_None,  &Test_Status_NET1,        0,          0,      "","",         0,             0},
    {0xA3,	"Packet Loss",                  "",  DT_F32,     ACCESS_RO,   Save_None,  &Packet_Loss_NET1,        0,          0,      "","",         0,             0},
    {0xA4,	"Test Time",                    "",  DT_F32,     ACCESS_RO,   Save_None,  &Test_Time_NET1,          0,          0,      "","",         0,             0},
};

SDOEntryDesc entry1002[] = {
    /*Key  **  Name  *********************, Alias* DataType * ObjAccess ************** pVar  ****************** Minimum *** Maximum ** ExtString ** BitOffset ** BitLength ***** */
    {0x00,	"Network2 Test",                "",  DT_None,    ACCESS_RW,   Save_None,  0,                        0,          0,      "","",         0,             0},
    {0x01,	"Enable_State",                 "",  DT_Bool,    ACCESS_RW,   Save_None,  &Enable_State_NET2,       0,          0,      "","",         0,             0},
    {0x02,	"Test Start",                   "",  DT_Bool,    ACCESS_RW,   Save_None,  &Test_Start_NET2,         0,          0,      "","",         0,             0},
    {0x03,	"Test Stop",                    "",  DT_Bool,    ACCESS_RW,   Save_None,  &Test_Stop_NET2,          0,          0,      "","",         0,             0},
    {0xA1,	"Connection Status",            "",  DT_Bool,    ACCESS_RO,   Save_None,  &Connection_Status_NET2,  0,          0,      "","",         0,             0},
    {0xA2,	"Test Status",                  "",  DT_Bool,    ACCESS_RO,   Save_None,  &Test_Status_NET2,        0,          0,      "","",         0,             0},
    {0xA3,	"Packet Loss",                  "",  DT_F32,     ACCESS_RO,   Save_None,  &Packet_Loss_NET2,        0,          0,      "","",         0,             0},
    {0xA4,	"Test Time",                    "",  DT_F32,     ACCESS_RO,   Save_None,  &Test_Time_NET2,          0,          0,      "","",         0,             0},
};

SDOEntryDesc entry1003[] = {
    /*Key  **  Name  *********************, Alias* DataType * ObjAccess ************** pVar  ****************** Minimum *** Maximum ** ExtString ** BitOffset ** BitLength ***** */
    {0x00,	"Network3 Test",                "",  DT_None,    ACCESS_RW,   Save_None,  0,                        0,          0,      "","",         0,             0},
    {0x01,	"Enable_State",                 "",  DT_Bool,    ACCESS_RW,   Save_None,  &Enable_State_NET3,       0,          0,      "","",         0,             0},
    {0x02,	"Test Start",                   "",  DT_Bool,    ACCESS_RW,   Save_None,  &Test_Start_NET3,         0,          0,      "","",         0,             0},
    {0x03,	"Test Stop",                    "",  DT_Bool,    ACCESS_RW,   Save_None,  &Test_Stop_NET3,          0,          0,      "","",         0,             0},
    {0xA1,	"Connection Status",            "",  DT_Bool,    ACCESS_RO,   Save_None,  &Connection_Status_NET3,  0,          0,      "","",         0,             0},
    {0xA2,	"Test Status",                  "",  DT_Bool,    ACCESS_RO,   Save_None,  &Test_Status_NET3,        0,          0,      "","",         0,             0},
    {0xA3,	"Packet Loss",                  "",  DT_F32,     ACCESS_RO,   Save_None,  &Packet_Loss_NET3,        0,          0,      "","",         0,             0},
    {0xA4,	"Test Time",                    "",  DT_F32,     ACCESS_RO,   Save_None,  &Test_Time_NET3,          0,          0,      "","",         0,             0},
};


SDOEntryDesc entry1004[] = {
    /*Key  **  Name  *********************, Alias* DataType * ObjAccess ************** pVar  ****************** Minimum *** Maximum ** ExtString ** BitOffset ** BitLength ***** */
    {0x00,	"Network4 Test",                "",  DT_None,    ACCESS_RW,   Save_None,  0,                        0,          0,      "","",         0,             0},
    {0x01,	"Enable_State",                 "",  DT_Bool,    ACCESS_RW,   Save_None,  &Enable_State_NET4,       0,          0,      "","",         0,             0},
    {0x02,	"Test Start",                   "",  DT_Bool,    ACCESS_RW,   Save_None,  &Test_Start_NET4,         0,          0,      "","",         0,             0},
    {0x03,	"Test Stop",                    "",  DT_Bool,    ACCESS_RW,   Save_None,  &Test_Stop_NET4,          0,          0,      "","",         0,             0},
    {0xA1,	"Connection Status",            "",  DT_Bool,    ACCESS_RO,   Save_None,  &Connection_Status_NET4,  0,          0,      "","",         0,             0},
    {0xA2,	"Test Status",                  "",  DT_Bool,    ACCESS_RO,   Save_None,  &Test_Status_NET4,        0,          0,      "","",         0,             0},
    {0xA3,	"Packet Loss",                  "",  DT_F32,     ACCESS_RO,   Save_None,  &Packet_Loss_NET4,        0,          0,      "","",         0,             0},
    {0xA4,	"Test Time",                    "",  DT_F32,     ACCESS_RO,   Save_None,  &Test_Time_NET4,          0,          0,      "","",         0,             0},
};


SDOEntryDesc entry2001[] = {
    /*Key  **  Name  *********************, Alias* DataType * ObjAccess ************** pVar  ****************** Minimum *** Maximum ** ExtString ** BitOffset ** BitLength ***** */
    {0x00,	"USB1 Test",                    "",  DT_None,    ACCESS_RW,   Save_None,  0,                        0,          0,      "","",         0,             0},
    {0x01,	"Enable_State",                 "",  DT_Bool,    ACCESS_RW,   Save_None,  &Enable_State_USB1,        0,          0,      "","",         0,             0},
    {0x02,	"Test Start",                   "",  DT_Bool,    ACCESS_RW,   Save_None,  &Test_Start_USB1,          0,          0,      "","",         0,             0},
    {0x03,	"Test Stop",                    "",  DT_Bool,    ACCESS_RW,   Save_None,  &Test_Stop_USB1,           0,          0,      "","",         0,             0},
    {0x04,	"Write Operate",                "",  DT_U8,      ACCESS_RW,   Save_None,  &Write_Operate_USB1,       0,          0,      "","",         0,             0},
    {0x05,	"Read Operate",                 "",  DT_U8,      ACCESS_RW,   Save_None,  &Read_Operate_USB1,        0,          0,      "","",         0,             0},
    {0xA1,	"Connection Status",            "",  DT_Bool,    ACCESS_RO,   Save_None,  &Connection_Status_USB1,   0,          0,      "","",         0,             0},
    {0xA2,	"Test Status",                  "",  DT_Bool,    ACCESS_RO,   Save_None,  &Test_Status_USB1,         0,          0,      "","",         0,             0},
    {0xA3,	"Write Status",                 "",  DT_Bool,    ACCESS_RO,   Save_None,  &Write_Status_USB1,        0,          0,      "","",         0,             0},
    {0xA4,	"Read Status",                  "",  DT_Bool,    ACCESS_RO,   Save_None,  &Read_Status_USB1,         0,          0,      "","",         0,             0},
    {0xA5,	"Crc Result",                   "",  DT_Bool,    ACCESS_RO,   Save_None,  &Crc_Result_USB1,          0,          0,      "","",         0,             0},
    {0xA6,	"Test Time",                    "",  DT_F32,     ACCESS_RO,   Save_None,  &Test_Time_USB1,           0,          0,      "","",         0,             0},
};

SDOEntryDesc entry2002[] = {
    /*Key  **  Name  *********************, Alias* DataType * ObjAccess ************** pVar  ****************** Minimum *** Maximum ** ExtString ** BitOffset ** BitLength ***** */
    {0x00,	"USB2 Test",                    "",  DT_None,    ACCESS_RW,   Save_None,  0,                        0,          0,      "","",         0,             0},
    {0x01,	"Enable_State",                 "",  DT_Bool,    ACCESS_RW,   Save_None,  &Enable_State_USB2,        0,          0,      "","",         0,             0},
    {0x02,	"Test Start",                   "",  DT_Bool,    ACCESS_RW,   Save_None,  &Test_Start_USB2,          0,          0,      "","",         0,             0},
    {0x03,	"Test Stop",                    "",  DT_Bool,    ACCESS_RW,   Save_None,  &Test_Stop_USB2,           0,          0,      "","",         0,             0},
    {0x04,	"Write Operate",                "",  DT_U8,      ACCESS_RW,   Save_None,  &Write_Operate_USB2,       0,          0,      "","",         0,             0},
    {0x05,	"Read Operate",                 "",  DT_U8,      ACCESS_RW,   Save_None,  &Read_Operate_USB2,        0,          0,      "","",         0,             0},
    {0xA1,	"Connection Status",            "",  DT_Bool,    ACCESS_RO,   Save_None,  &Connection_Status_USB2,   0,          0,      "","",         0,             0},
    {0xA2,	"Test Status",                  "",  DT_Bool,    ACCESS_RO,   Save_None,  &Test_Status_USB2,         0,          0,      "","",         0,             0},
    {0xA3,	"Write Status",                 "",  DT_Bool,    ACCESS_RO,   Save_None,  &Write_Status_USB2,        0,          0,      "","",         0,             0},
    {0xA4,	"Read Status",                  "",  DT_Bool,    ACCESS_RO,   Save_None,  &Read_Status_USB2,         0,          0,      "","",         0,             0},
    {0xA5,	"Crc Result",                   "",  DT_Bool,    ACCESS_RO,   Save_None,  &Crc_Result_USB2,          0,          0,      "","",         0,             0},
    {0xA6,	"Test Time",                    "",  DT_F32,     ACCESS_RO,   Save_None,  &Test_Time_USB2,           0,          0,      "","",         0,             0},
};

SDOEntryDesc entry3001[] = {
    /*Key  **  Name  *********************, Alias* DataType * ObjAccess ************** pVar  ****************** Minimum *** Maximum ** ExtString ** BitOffset ** BitLength ***** */
    {0x00,	"RTC Test",                     "",  DT_None,    ACCESS_RW,   Save_None,  0,                        0,          0,      "","",         0,             0},
    {0x01,	"Enable_State",                 "",  DT_Bool,    ACCESS_RW,   Save_None,  &Enable_State_RTC,         0,          0,      "","",         0,             0},
    {0x02,	"Test Start",                   "",  DT_Bool,    ACCESS_RW,   Save_None,  &Test_Start_RTC,           0,          0,      "","",         0,             0},
    {0x03,	"Test Stop",                    "",  DT_Bool,    ACCESS_RW,   Save_None,  &Test_Stop_RTC,            0,          0,      "","",         0,             0},
    {0x04,	"Date Modify",                  "",  DT_U8,      ACCESS_RW,   Save_None,  &Date_Modify_RTC,          0,          0,      "","",         0,             0},
    {0x05,	"Date Read",                    "",  DT_U8,      ACCESS_RW,   Save_None,  &Date_Read_RTC,            0,          0,      "","",         0,             0},
    {0x06,	"Set Date Information",         "",  DT_Str,     ACCESS_RW,   Save_None,  &Set_Date_Information_RTC, 0,          256,      "","",         0,             0},
    {0xA1,	"Connection Status",            "",  DT_Bool,    ACCESS_RO,   Save_None,  &Connection_Status_RTC,    0,          0,      "","",         0,             0},
    {0xA2,	"Test Status",                  "",  DT_Bool,    ACCESS_RO,   Save_None,  &Test_Status_RTC,          0,          0,      "","",         0,             0},
    {0xA3,	"Date Modify Status",           "",  DT_Bool,    ACCESS_RO,   Save_None,  &Date_Modify_Status_RTC,   0,          0,      "","",         0,             0},
    {0xA4,	"Date Read Status",             "",  DT_Bool,    ACCESS_RO,   Save_None,  &Date_Read_Status_RTC,     0,          0,      "","",         0,             0},
    {0xA5,	"Date Information",             "",  DT_Str,     ACCESS_RO,   Save_None,  &Date_Information_RTC,     0,          0,      "","",         0,             0},
    {0xA6,	"Test Time",                    "",  DT_F32,     ACCESS_RO,   Save_None,  &Test_Time_RTC,            0,          0,      "","",         0,             0},
};

SDOEntryDesc entry4001[] = {
    /*Key  **  Name  *********************, Alias* DataType * ObjAccess ************** pVar  ****************** Minimum *** Maximum ** ExtString ** BitOffset ** BitLength ***** */
    {0x00,	"MIPI Test",                    "",  DT_None,    ACCESS_RW,   Save_None,  0,                        0,          0,      "","",         0,             0},
    {0x01,	"Enable_State",                 "",  DT_Bool,    ACCESS_RW,   Save_None,  &Enable_State_MIPI,        0,          0,      "","",         0,             0},
    {0x02,	"Test Start",                   "",  DT_Bool,    ACCESS_RW,   Save_None,  &Test_Start_MIPI,          0,          0,      "","",         0,             0},
    {0x03,	"Test Stop",                    "",  DT_Bool,    ACCESS_RW,   Save_None,  &Test_Stop_MIPI,           0,          0,      "","",         0,             0},
    {0x04,	"Touch Test",                   "",  DT_U8,      ACCESS_RW,   Save_None,  &Touch_Test_MIPI,          0,          0,      "","",         0,             0},
    {0xA1,	"Connection Status",            "",  DT_Bool,    ACCESS_RO,   Save_None,  &Connection_Status_MIPI,   0,          0,      "","",         0,             0},
    {0xA2,	"Test Status",                  "",  DT_Bool,    ACCESS_RO,   Save_None,  &Test_Status_MIPI,         0,          0,      "","",         0,             0},
    {0xA3,	"Display Status",               "",  DT_Bool,    ACCESS_RW,   Save_None,  &Display_Status_MIPI,      0,          0,      "","",         0,             0},
    {0xA4,	"Touch Points ALL",             "",  DT_U8,      ACCESS_RO,   Save_None,  &Touch_Points_ALL,         0,          0,      "","",         0,             0},
    {0xA5,	"Touch Points Passed",          "",  DT_U8,      ACCESS_RO,   Save_None,  &Touch_Points_Passed,      0,          0,      "","",         0,             0},
    {0xA6,	"Touch Status",                 "",  DT_Bool,    ACCESS_RO,   Save_None,  &Touch_Status_MIPI,        0,          0,      "","",         0,             0},
    {0xA7,	"Test Time",                    "",  DT_F32,     ACCESS_RO,   Save_None,  &Test_Time_MIPI,           0,          0,      "","",         0,             0},
};

SDOEntryDesc entry5001[] = {
    /*Key  **  Name  *********************, Alias* DataType * ObjAccess ************** pVar  ****************** Minimum *** Maximum ** ExtString ** BitOffset ** BitLength ***** */
    {0x00,	"version",                      "",  DT_None,   ACCESS_RW,   Save_None,  0,                             0,          0,      "","",         0,             0},
    {0x01,	"software version",             "",  DT_Str,    ACCESS_RO,   Save_None,  &Test_software_version,        0,          0,      "","",         0,             0},
    {0x02,	"hardware version",             "",  DT_Str,    ACCESS_RW,   Save_None,  &Test_hardware_version,        0,        500,      "","",         0,             0},
    {0x03,	"version status",               "",  DT_Bool,   ACCESS_RW,   Save_None,  &version_status,               0,          0,      "","",         0,             0},

};


SDOEntryGroup entryGroup[] = {
    {0x1001, entry1001, arraySize(entry1001)},
    {0x1002, entry1002, arraySize(entry1002)},
    {0x1003, entry1003, arraySize(entry1003)},
    {0x1004, entry1004, arraySize(entry1004)},
    {0x2001, entry2001, arraySize(entry2001)},
    {0x2002, entry2002, arraySize(entry2002)},
    {0x3001, entry3001, arraySize(entry3001)},
    {0x4001, entry4001, arraySize(entry4001)},
    {0x5001, entry5001, arraySize(entry5001)},
};
