#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <termios.h>
#include <time.h>
#include <sys/time.h>

#include "../Press/SysVarDefine.h"
#include "MIPI.h"

#define BUFFER_SIZE 256
#define OUTPUT_FILE "/tmp/screenTestOutput.txt" // 输出文件路径

int exit_flag = 0; // 用于标志是否退出
char flag_mipi[10];
char points_all[10];
char points_success[10];

clock_t start_time_mipi;
clock_t end_time_mipi;
struct timeval start_mipi, end_mipi;

void* monitorOutputFile() {
    FILE* fp;
    char buffer[BUFFER_SIZE];
    Test_Status_MIPI = true;
    // 监控输出文件
    while (1) {
        fp = fopen(OUTPUT_FILE, "r");
        if (fp == NULL) {
            perror("Failed to open output file");
            Connection_Status_MIPI = false;
            return NULL;
        }
        Connection_Status_MIPI = true;
        //char buffer[BUFFER_SIZE];
        // 逐行读取
        while (fgets(buffer, sizeof(buffer), fp) != NULL) {
         //while(1){
           // int flag_screen = fgets(buffer, sizeof(buffer), fp);
            printf("Output: %s", buffer);

            // 检测特定格式输出
            if (strncmp(buffer, "qml: Click test", 15) == 0) {
                int matches = sscanf(buffer, "qml: Click test %s expect %s points, actual %s points",
                    flag_mipi, points_all, points_success);
                if (matches == 3) {
                    exit_flag = 1; // 设置退出标志
                    printf("Result: %s, Expected points: %s, Actual points: %s\n",
                        flag_mipi, points_all, points_success);

                    if (strcmp(flag_mipi, "failed,") == 0) {
                        Touch_Status_MIPI = false; // 当为"failed"时，b等于false
                    }
                    else if (strcmp(flag_mipi, "passed,") == 0) {
                        Touch_Status_MIPI = true; // 当为"passed"时，b等于true
                    }
                    Touch_Points_ALL = atoi(points_all);
                    Touch_Points_Passed = atoi(points_success);
                    memset(buffer, 0, sizeof(buffer));
                    break; 
                }
            }
            sleep(1);
        }
        fclose(fp);
        if (exit_flag) {
            break; // 如果设置了退出标志，则退出外层循环
        }
        usleep(500000); // 每500ms检查一次文件
    }
    exit_flag = 0;
    Test_Status_MIPI = false;
    return NULL;
}

void MIPI_TEST() {
    if (Enable_State_MIPI)
    {
        gettimeofday(&start_mipi, NULL);
        Test_Status_MIPI = true;
        start_time_mipi = clock();
        pthread_t thread_screen;

        // 重定向输出到文件
        //system("/root/screenTest > " OUTPUT_FILE " 2>&1 &");
        system("/root/screenTest -platform eglfs > " OUTPUT_FILE " 2>&1 &");

        sleep(2);

        // 创建监控线程
        if (pthread_create(&thread_screen, NULL, monitorOutputFile, 0) != 0) {
            perror("Failed to create thread");
            return;
        }

        // 等待线程结束
        pthread_join(thread_screen, NULL);
        //pthread_exit(NULL); 

        end_time_mipi = clock();
        gettimeofday(&end_mipi, NULL);
        Test_Time_MIPI = (float32)((end_mipi.tv_sec - start_mipi.tv_sec) + (end_mipi.tv_usec - start_mipi.tv_usec) / 1000000.0);

        // 输出结果
        printf("Final Result: %s Expected points: %s, Actual points: %s\n",
            flag_mipi, points_all, points_success);
        Test_Status_MIPI = false;
        if (remove(OUTPUT_FILE) == 0) {                   //删除记录文件
            printf("File deleted successfully\n");
        }
        else {
            perror("Error deleting the file");
        }
    }
    else
    {
        Connection_Status_MIPI = true;
        Test_Status_MIPI = false;
        Display_Status_MIPI = true;
        Touch_Status_MIPI = true;
        Test_Time_MIPI = 0;
    }


    return;
}
