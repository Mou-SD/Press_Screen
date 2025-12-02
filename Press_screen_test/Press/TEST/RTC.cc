#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <string.h>
#include <termios.h>
#include <sys/time.h>
#include "RTC.h"

#include "../SysVarDefine.h"

#define TIME_FORMAT "%Y-%m-%d %H:%M:%S"
struct timeval start_rtc, end_rtc;

int set_time() {
    // 设置硬件时间
    if (Enable_State_RTC)
    {
        Test_Start_RTC = true;
        clock_t start_time = clock();  //测试开始时间计算
        gettimeofday(&start_rtc, NULL);

        const char* new_time;
        new_time = Set_Date_Information_RTC;
        char command[100];
        char command1[100];
        snprintf(command1, sizeof(command1), "date -s \"%s\"", new_time);
        //snprintf(command, sizeof(command), "hwclock --set --date=\"%s\"", new_time);

        system(command1);
        // hwclock --set --date直接设置
        int result = system("hwclock -w");
        if (result == 0) {
            Connection_Status_RTC = true;
            Date_Modify_Status_RTC = true;
            printf("success_set: %s\n", new_time);
            return 1;
        }
        else {
            Connection_Status_RTC = false;
            Date_Modify_Status_RTC = false;
            perror("failed");
            return 0;
        }

        clock_t end_time = clock();  // 记录结束时间
        Test_Time_RTC = (float)(end_time - start_time);  // 计算运行时间:ms
    }
    else
    {
        Connection_Status_RTC = true;
        Test_Status_RTC = false;
        Date_Modify_Status_RTC = true;
        Date_Read_Status_RTC = true;
        Test_Time_RTC = 0.f;
        return 0;
    }
    return 0;
}

void get_time() {
    // 读取硬件时间
    if (Enable_State_RTC)
    {
        Test_Start_RTC = true;
        clock_t start_time = clock();  //测试开始时间计算

        char buffer[100];
        FILE* fp = popen("hwclock --show", "r");
        if (fp == NULL) {
            Connection_Status_RTC = false;
            perror("failed");
            return;
        }
        Connection_Status_RTC = true;
        fgets(buffer, sizeof(buffer), fp);
        printf("buffer: %s\n", buffer);
        pclose(fp);

        // 保存第一次读取的硬件时间
        char* first_hardware_time = strdup(buffer);

        //将系统时间同步到硬件时间
        time_t now = time(NULL);
        struct tm* lt = localtime(&now);
        char new_time[100];
        strftime(new_time, sizeof(new_time), TIME_FORMAT, lt);
        char command[100];

        snprintf(command, sizeof(command), "date -s \"%s\"", new_time);
        //snprintf(command, sizeof(command), "hwclock --set --date=\"%s\"", new_time);
        int result = system("hwclock -w");
        if (result == 0) {
            printf("success_reset: %s\n", new_time);
            Date_Read_Status_RTC = true;
        }
        else {
            perror("failed");
        }

        clock_t end_time = clock();  // 记录结束时间
        gettimeofday(&end_rtc, NULL);
        Test_Time_RTC += (float32)((end_rtc.tv_sec - start_rtc.tv_sec) + (end_rtc.tv_usec - start_rtc.tv_usec) / 1000000.0);  // 计算运行时间:ms

        strcpy(Date_Information_RTC, first_hardware_time);
        printf("success_read: %s\n", Date_Information_RTC);
        //// 返回第一次读取的硬件时间
        //return first_hardware_time;
        return;
    }
    else
    {
        Connection_Status_RTC = true;
        Test_Status_RTC = false;
        Date_Modify_Status_RTC = true;
        Date_Read_Status_RTC = true;
        Test_Time_RTC = 0.f;
        return;
    }
    return;
}

//int main() {
//    // 设置硬件时间
//    if (set_time() != 1) {
//        printf("设置硬件时间失败，程序退出。\n");
//        return 1;
//    }
//
//    // 等待40秒
//    sleep(40);
//
//    // 读取并同步硬件时间
//    char* hardware_time = get_time();
//    if (hardware_time == NULL) {
//        printf("读取硬件时间失败，程序退出。\n");
//        return 1;
//    }
//
//    // 打印返回的硬件时间
//    printf("返回的硬件时间: %s", hardware_time);
//
//    // 释放内存
//    free(hardware_time);
//
//    return 0;
//}
