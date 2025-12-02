#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <errno.h>
#include <time.h>
#include <termios.h>
#include <sys/time.h>

#include "../Press/SysVarDefine.h"

// Define paths
#define MOUNT_POINT "/mnt/usb"
#define SOURCE "/tmp"
#define SOURCE_FILE_1 "/tmp/source_file_1.txt"
#define SOURCE_FILE_2 "/tmp/source_file_2.txt"
#define DEST_FILE "/mnt/usb/source_file_1.txt"
#define USB_DEVICE "/dev/sda1" 


struct timeval start_usb1, end_usb1;

void create_source_files() {                                                              //创建预定义文件
    int fd1 = open(SOURCE_FILE_1, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd1 < 0) {
        perror("Failed to create source file 1");
        exit(1);
    }

    int fd2 = open(SOURCE_FILE_2, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd2 < 0) {
        perror("Failed to create source file 2");
        close(fd1);
        exit(1);
    }

    const char* data = "This is a test file for USB1.";
    write(fd1, data, strlen(data));
    write(fd2, data, strlen(data));

    close(fd1);
    close(fd2);
}

int compare_files(const char* file1, const char* file2) {                                   //校验
    char buffer1[1024], buffer2[1024];
    int fd1 = open(file1, O_RDONLY);
    int fd2 = open(file2, O_RDONLY);
    if (fd1 < 0 || fd2 < 0) {
        perror("Failed to open files for comparison");
        return 0;
    }
    else if (fd1 > 0 && fd2 > 0) {
        printf("Files opened successfully for comparison.\n");
    }

    ssize_t read1, read2;
    int isEqual = 0;
    read1 = read(fd1, buffer1, sizeof(buffer1));
    usleep(500);
    read2 = read(fd2, buffer2, sizeof(buffer2));

    while (read1 > 0 && read2 > 0) {
        if (read1 == read2 && memcmp(buffer1, buffer2, read1) == 0) {
            isEqual = 1;
            return isEqual;
            break;
        }
    }
    if ((read1 != read2) && (read1 != 0 && read2 != 0)) {
        isEqual = 0;
    }

    close(fd1);
    close(fd2);
    return isEqual;
}

int is_usb_device_present(const char* device) {                                                //检验USB是否插入
    return access(device, F_OK) == 0;
}

int is_usb_mounted(const char* path) {                                                        //检验USB是否挂载
    return access(path, F_OK) == 0;                                                           //返回0/负数
}

void mount_usb() {                                                                          //挂载USB1
    if (mkdir(MOUNT_POINT, 0755) != 0) {
        // Check if directory already exists
        if (errno != EEXIST) {
            perror("Failed to create mount point");
            exit(1);
        }
    }
    char command[256];
    snprintf(command, sizeof(command), "mount %s %s", USB_DEVICE, MOUNT_POINT);
    if (system(command) != 0) {
        perror("Failed to mount USB1");
        exit(1);
    }
}

void cleanup_files() {                                                                       //清除文件
    if (remove(DEST_FILE) != 0) {
        perror("Failed to delete source file 1");
    }
    if (remove(SOURCE_FILE_2) != 0) {
        perror("Failed to delete source file 2");
    }
}


bool Write_USB1()                                                                                     //写操作返回写结果
{
    if (Enable_State_USB1)
    {
        clock_t start_time = clock();  //测试开始时间计算
        gettimeofday(&start_usb1, NULL);
        if (!is_usb_device_present(USB_DEVICE)) {
            fprintf(stderr, "USB1 device not detected. Please insert the USB1 and try again.\n");
            Connection_Status_USB1 = false;
            return false;
        }
        Connection_Status_USB1 = true;
        Test_Status_USB1 = true;

        // U盘是否挂载
        if (!is_usb_mounted(MOUNT_POINT)) {
            printf("USB not mounted at %s, attempting to mount...\n", MOUNT_POINT);
            mount_usb();
            printf("USB mounted at %s\n", MOUNT_POINT);
        }
        else {
            printf("USB is already mounted at %s\n", MOUNT_POINT);
        }

        // 创建预定义文件
        create_source_files();
        printf("Source files 1 and 2 created at %s and %s\n", SOURCE_FILE_1, SOURCE_FILE_2);

        int i = 0;

        // 5次来回移动
        for (i = 0; i < 2; i++) {
            char command[256];
            snprintf(command, sizeof(command), "mv %s %s", SOURCE_FILE_1, MOUNT_POINT);
            if (system(command) != 0) {
                //write_status_5001 = false;
                perror("Failed to move file to USB1");
                return false;
            }
            printf("File moved to USB1, path: %s\n", MOUNT_POINT);

            usleep(500000); // 500毫秒

            snprintf(command, sizeof(command), "mv %s %s", DEST_FILE, SOURCE);
            if (system(command) != 0) {
                //write_status_5001 = false;
                perror("Failed to move file back to original location");
                return false;
            }
            printf("File moved back to original location, path: %s\n", SOURCE_FILE_1);
        }
        Write_Status_USB1 = true;
        usleep(500000); // 500毫秒

        char command[256];
        snprintf(command, sizeof(command), "mv %s %s", SOURCE_FILE_1, MOUNT_POINT);
        if (system(command) != 0) {
            //write_status_5001 = false;
            perror("Failed to finally move file to USB1");
            return false;
        }
        printf("File finally moved to USB1, path: %s\n", MOUNT_POINT);
        //write_status_5001 = true;

        clock_t end_time = clock();  // 记录结束时间
        //Test_Time_USB1 = (float)(end_time - start_time);  // 计算运行时间:ms

        return true;
    }
    else
    {
        Crc_Result_USB1 = true;
        Test_Time_USB1 = 0;
        Connection_Status_USB1 = true;
        Test_Status_USB1 = false;
        Write_Status_USB1 = true;
        Read_Status_USB1 = true;
        return true;
    }

}

void Read_USB1()                                                 //读操作，返回校验结果
{
    if (Enable_State_USB1)
    {
        Test_Status_USB1 = true;
        clock_t start_time = clock();  //测试开始时间计算

        if (compare_files(SOURCE_FILE_2, DEST_FILE)) {
            printf("Files are identical\n");
            Crc_Result_USB1 = true;
            Read_Status_USB1 = true;
        }
        else {
            printf("Files are different\n");
            Crc_Result_USB1 = false;
        }
        // 删除两份文件
        cleanup_files();

        clock_t end_time = clock();  // 记录结束时间
        gettimeofday(&end_usb1, NULL);
        Test_Time_USB1 += (float32)((end_usb1.tv_sec - start_usb1.tv_sec) + (end_usb1.tv_usec - start_usb1.tv_usec) / 1000000.0);
        Read_Status_USB1 = true;
        return;
    }
    else
    {
        Crc_Result_USB1 = true;
        Test_Time_USB1 = 0;
        Connection_Status_USB1 = true;
        Test_Status_USB1 = false;
        Write_Status_USB1 = true;
        Read_Status_USB1 = true;
        return;
    }
    return;
}


//
//int main() {
//
//    int Write_Operate = Write_USB1();     //写操作
//    int Read_Operate = Read_USB1();       //读操作、校验结果
//    cleanup_files();                      //删除文件
//    printf("Write_Operate: %d\n", Write_Operate);
//    printf("Read_Operate: %d", Read_Operate);
//    return 0;
//}