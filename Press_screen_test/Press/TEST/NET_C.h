//#ifndef NET_C_H_
//#define NET_C_H_
//
//#include <sys/socket.h>
////#include <stdatomic.h>
////
////typedef struct {
////    double test_time;
////    double eth1_lost_percent;
////    double eth2_lost_percent;
////    double eth3_lost_percent;
////} TestResult;
//
////typedef struct {
////    int sock;
////    struct sockaddr_in addr;
////    int sent_count;
////    int recv_count;
////    bool status;
////} EthInfo;
////
////typedef struct {
////    int sock;
////    struct sockaddr_in addr;
////    atomic_uint_least64_t sent_count;
////    atomic_uint_least64_t recv_count;
////    atomic_bool status;
////} EthInfo;
//
////void init_socket(EthInfo* eth, const char* ip, int port);
//void* send_data(void* arg);
//void* recv_data(void* arg);
//void NET_ALL_TEST();
//void NET_STOP();
//
//#endif


#ifndef NET_C_H_
#define NET_C_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <sys/socket.h>
//#include <stdatomic.h>

void* send_data(void* arg);
void* recv_data(void* arg);
void NET_ALL_TEST();
void NET_STOP();
//extern bool running_net;

#ifdef __cplusplus
}
#endif

#endif // NET_C_H_
