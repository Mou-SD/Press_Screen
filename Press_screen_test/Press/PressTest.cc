#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <errno.h>

#include <sys/socket.h> 
#include <netinet/ip.h>  
#include <arpa/inet.h>   
#include <fcntl.h>
#include <unistd.h>
#include <rttimer.h>
#include <time.h>
#include "syslog.h"

#include "../core/base.h"
#include "../core/core.h"
#include "SysVarDefine.h"
#include "./TEST/USB1.h"
#include "./TEST/RTC.h"
#include "./TEST/USB2.h"
#include "./TEST/NET_C.h"
#include "./TEST/MIPI.h"



// Define paths
#define MOUNT_POINT "/mnt/usb"
#define SOURCE "/tmp"
#define SOURCE_FILE_1 "/tmp/source_file_1.txt"
#define SOURCE_FILE_2 "/tmp/source_file_2.txt"
#define DEST_FILE "/mnt/usb/source_file_1.txt"
#define USB_DEVICE "/dev/sda1" 
#define FILE_PATH "/userdata/software_version.txt"
#define FILENAME_hardware "/userdata/hard_ware_version.txt"
#define VERSION_INFO "Leetx_Press_Screen_V1.0"
#define MAX_LINE_LENGTH 256
#define MAX_LINES 3

#define Max_Connection_N 10
#define BUFFER_SIZE 1024

typedef enum {                                  //测试指令
    Client_Start = 1,
    All_Test_End,
    USB1_Write_Operate,
    USB1_Read_Operate,
    USB2_Write_Operate,
    USB2_Read_Operate,
    Rtc_Date_Modify,
    Set_Date_Information,
    MIPI_Screen,
    hardware_version_write
} TestEnum;


bool fileExists(const char* filename) {
    FILE* file = fopen(filename, "r");
    if (file) {
        fclose(file);
        return true;
    }
    return false;
}

bool saveToFile(const char* filename, char lines[MAX_LINES][MAX_LINE_LENGTH]) {  //写入硬件信息
    FILE* file = fopen(filename, "w");
    if (file == NULL) {
        return false; // 文件打开失败
    }

    for (int i = 0; i < MAX_LINES; i++) {
        fprintf(file, "%s\n", lines[i]);
    }

    fclose(file);
    return true; // 成功保存文件
}

void readFile(const char* filename) {
    FILE* file = fopen(filename, "w");
    if (file == NULL) {
        printf("Failed to open the file for reading.\n");
        return;
    }
    char line[MAX_LINE_LENGTH];
    printf("File contents:\n");
    while (fgets(line, sizeof(line), file)) {
        printf("%s", line);
    }

    fclose(file);
}

void hardware_version() {
    char lines[MAX_LINES][MAX_LINE_LENGTH];
    readFile(FILENAME_hardware);

    // 分割字符串
    char* token = strtok(Test_hardware_version, ",");
    int lineCount = 0;

    while (token != NULL && lineCount < MAX_LINES) {
        // 删除多余的空格
        while (*token == ' ') token++; // 跳过前导空格
        strncpy(lines[lineCount], token, MAX_LINE_LENGTH - 1);
        lines[lineCount][MAX_LINE_LENGTH - 1] = '\0'; // 确保字符串以 null 结尾
        lineCount++;
        token = strtok(NULL, ",");
    }

    // 保存到文件
    version_status = saveToFile(FILENAME_hardware, lines);

    // 输出结果状态
    if (version_status) {
        printf("Data saved successfully. version_status: true\n");
    }
    else {
        printf("Failed to save data. Status: false\n");
    }

}


void* ControlThread(void* arg) {


    FILE* file_version = fopen(FILE_PATH, "r");                  //测试软件版本信息记录
    if (file_version) {
        char version[100];
        fgets(version, sizeof(version), file_version);
        printf("Version found: %s\n", version);
        strcpy(Test_software_version, version);
        fclose(file_version);
    }
    else {
        file_version = fopen(FILE_PATH, "w");
        if (file_version) {
            fprintf(file_version, "%s\n", VERSION_INFO);
            printf("Version file created: %s\n", VERSION_INFO);
            strcpy(Test_software_version, VERSION_INFO);
            fclose(file_version);
        }
        else {
            perror("Error creating file");
        }
    }

    int sock = socket(AF_INET, SOCK_STREAM, 0);                        //测试套接字
    if (sock < 0) {
        syslog(LOG_ERR, "Create socket was failed.\n");
        return NULL;
    }
    int flags = fcntl(sock, F_GETFL, 0);                        //获取文件的flags值。
    fcntl(sock, F_SETFL, flags | O_NONBLOCK);   //设置成非阻塞模式；

    int optval = 1;//这个值一定要设置，否则可能导致sendto()失败
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &optval, sizeof(int));

    struct sockaddr_in addfrom;
    struct sockaddr_in sockaddr;

    bzero(&addfrom, sizeof(struct sockaddr_in));
    addfrom.sin_family = AF_INET;
    addfrom.sin_addr.s_addr = inet_addr("192.168.20.145"); //htonl(INADDR_ANY);
    addfrom.sin_port = htons(6062);

    int len = sizeof(addfrom);
    socklen_t iaddrlen = sizeof(addfrom);
    int ret = bind(sock, (struct sockaddr*)&addfrom, sizeof(addfrom));  ////bind
    if (ret < 0) {
        syslog(LOG_ERR, "Fault Error: tcp sock bind err!!!");
        return 0;
    }

    int iret = listen(sock, Max_Connection_N);                      ///listen
    if (iret < 0)
    {
        syslog(LOG_ERR, "Fault Error: tcp sock listen err!!!");
        return 0;
    }

    while (1)
    {
        int sock_client = -1;
        while (sock_client == -1)
        {
            sock_client = accept(sock, (struct sockaddr*)&sockaddr, &iaddrlen);
            printf("sock_client: %d\n", sock_client);
            sleep(5);
        }

        while (1)
        {
            uint8 received_value = -1;
            int nRxBytes = recv(sock_client, &received_value, sizeof(received_value), 0);

            switch(received_value) {
                case 0:
                {
                    printf("6062_True\n");
                }
                    break;
                case Client_Start:                              //1
                {
                    Test_Start_NET1 = true;
                    Test_Start_NET2 = true;
                    Test_Start_NET3 = true;
                    Test_Start_NET4 = true;
                    Test_Stop_NET1 = false;
                    Test_Stop_NET2 = false;
                    Test_Stop_NET3 = false;
                    Test_Stop_NET4 = false;
                    NET_ALL_TEST();
                }
                    break;
                case All_Test_End:                             //2
                {
                    Test_Start_NET1 = false;
                    Test_Start_NET2 = false;
                    Test_Start_NET3 = false;
                    Test_Start_NET4 = false;
                    Test_Stop_NET1 = true;
                    Test_Stop_NET2 = true;
                    Test_Stop_NET3 = true;
                    Test_Stop_NET4 = true;
                    NET_STOP();
                    Test_Status_NET1 = false;
                    Test_Status_NET2 = false;
                    Test_Status_NET3 = false;
                    Test_Status_NET4 = false;
                }
                    break;
                case USB1_Write_Operate:                              //3      //U盘写操作
                {
                    Test_Start_USB1 = true;
                    Test_Stop_USB1 = false;
                    Write_Status_USB1 = Write_USB1();
                    Test_Start_USB1 = false;
                    Test_Stop_USB1 = true;
                    Test_Status_USB1 = false;
                }
                    break;

                case USB1_Read_Operate:                                  //4    //U盘读操作
                {
                    Test_Start_USB1 = true;
                    Test_Stop_USB1 = false;
                    Read_USB1();
                    Test_Start_USB1 = false;
                    Test_Stop_USB1 = true;
                    Test_Status_USB1 = false;
                }
                    break;
                case USB2_Write_Operate:                                 //5
                {
                    Test_Start_USB2 = true;
                    Test_Stop_USB2 = false;
                    Write_Status_USB2 = Write_USB2();
                    Test_Start_USB2 = false;
                    Test_Stop_USB2 = true;
                    Test_Status_USB2 = false;
                }
                    break;
                case USB2_Read_Operate:                                      //6
                {
                    Test_Start_USB2 = true;
                    Test_Stop_USB2 = false;
                    Read_USB2();
                    Test_Start_USB2 = false;
                    Test_Stop_USB2 = true;
                    Test_Status_USB2 = false;
                }
                    break;
                case Rtc_Date_Modify:                                       //7
                {
                    Test_Start_RTC = true;
                    Test_Stop_RTC = false;
                    set_time();
                    Test_Start_RTC = false;
                    Test_Stop_RTC = true;
                    Test_Status_RTC = false;
                }
                    break;
                case Set_Date_Information:                                      //8
                {
                    Test_Start_RTC = true;
                    Test_Stop_RTC = false;
                    get_time();
                    Test_Start_RTC = false;
                    Test_Stop_RTC = true;
                    Test_Status_RTC = false;
                }
                    break;
                case MIPI_Screen:                                     ///9
                {
                    Test_Start_MIPI = true;
                    Test_Stop_MIPI = false;
                    MIPI_TEST();
                    //Test_Start_MIPI = false;
                    Test_Stop_MIPI = true;
                    Test_Status_MIPI = false;
                }
                    break;
                case hardware_version_write:                     //10
                {
                    hardware_version();
                }
                    break;
                default:
                    break;
            }
        }
    }

    if (sock) {
        close(sock);
    }

    return 0;

}



