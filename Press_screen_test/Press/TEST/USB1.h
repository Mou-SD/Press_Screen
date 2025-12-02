#pragma once
#define MIN(X, Y) ((X) < (Y) ? (X) : (Y))

typedef struct _USB1 {
    unsigned int Baud_Rate;
    double Error_Rate;
    unsigned int Test_Time;
}USB1;

bool Write_USB1();
void Read_USB1();
void cleanup_files();
void mount_usb();
int is_usb_mounted(const char* path);
int is_usb_device_present(const char* device);
int compare_files(const char* file1, const char* file2);
void create_source_files();

