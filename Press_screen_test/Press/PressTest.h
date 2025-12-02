#pragma once
#define MIN(X, Y) ((X) < (Y) ? (X) : (Y))

typedef struct _USB1 {
	unsigned int Baud_Rate;
	double Error_Rate;
	unsigned int Test_Time;
}USB1;

typedef enum {
    Client_Start = 1,
    All_Test_End,
    RS232_Communications_Test,
    RS485_Communications_Test,
    CAN_Communications_Test,
    SPI1_Read_Write,
    SPI1_CRC_STOP,
    SPI2_Read_Write,
    USB1_Write_Operate,
    USB1_Read_Operate,
    USB2_Write_Operate,
    USB2_Read_Operate,
    Rtc_Date_Modify,
    Set_Date_Information,
    MIPI_Screen,
    SD_Status_Inquiry,
    SD_Write_Operate,
    SD_Read_Operate
} TestEnum;


void* ControlThread(void* arg);
