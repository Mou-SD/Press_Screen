#pragma once
#define MIN(X, Y) ((X) < (Y) ? (X) : (Y))

//typedef struct _USB1 {
//    unsigned int Baud_Rate;
//    double Error_Rate;
//    unsigned int Test_Time;
//}USB1;

bool Write_USB2();
void Read_USB2();
void cleanup_files_usb2();
void mount_usb2();
int is_usb_mounted_usb2(const char* path);
int is_usb_device_present_usb2(const char* device);
int compare_files_usb2(const char* file1, const char* file2);
void create_source_files_usb2();

