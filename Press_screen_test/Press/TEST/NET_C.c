#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdatomic.h>
#include <fcntl.h>
#include "NET_C.h"
#include "../Press/SysVarDefine.h"

#define PACKET_SIZE 10240
#define PORT_ETH1 6001
#define PORT_ETH2 6002
#define PORT_ETH3 6003
#define PORT_ETH4 6004
#define IP_ETH1 "211.254.254.250"
#define IP_ETH2 "192.168.20.144"
#define IP_ETH3 "192.168.10.144"
#define IP_ETH4 "192.168.0.144"

//typedef struct {
//    double test_time;
//    double eth1_lost_percent;
//    double eth2_lost_percent;
//    double eth3_lost_percent;
//} TestResult;
//
typedef struct {
    int sock;
    struct sockaddr_in addr;
    atomic_uint_least64_t sent_count;
    atomic_uint_least64_t recv_count;
    atomic_bool status;
} EthInfo;

EthInfo eth1, eth2, eth3, eth4;
//volatile bool running_net = false;
//volatile bool running_net1 = false;
atomic_bool running_net = false;
atomic_bool running_net1 = false;



pthread_t send_thread1_net, send_thread2_net, send_thread3_net, send_thread4_net;
pthread_t recv_thread1_net, recv_thread2_net, recv_thread3_net, recv_thread4_net;
struct timeval start_time, end_time;

void init_socket(EthInfo* eth, const char* ip, int port) {
    eth->sock = socket(AF_INET, SOCK_DGRAM, 0);
    eth->addr.sin_family = AF_INET;
    eth->addr.sin_addr.s_addr = inet_addr(ip);
    eth->addr.sin_port = htons(port);
    //eth->sent_count = 0;
    //eth->recv_count = 0;
    atomic_init(&eth->sent_count, 0);
    atomic_init(&eth->recv_count, 0);
}

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t cond = PTHREAD_COND_INITIALIZER;

void* send_data(void* arg) {
    EthInfo* eth = (EthInfo*)arg;
    char buffer[PACKET_SIZE];
    memset(buffer, 'A', PACKET_SIZE);

   // pthread_mutex_lock(&mutex);
    while (atomic_load(&running_net)) {
        sendto(eth->sock, buffer, PACKET_SIZE, 0,
            (struct sockaddr*)&eth->addr, sizeof(eth->addr));
        //eth->sent_count += 1;
        atomic_fetch_add(&eth->sent_count, 1);
        usleep(1000); // Adjust this value to control send rate
    }
   //pthread_mutex_unlock(&mutex);
    return NULL;
}

void* recv_data(void* arg) {
    EthInfo* eth = (EthInfo*)arg;
    uint64_t server_count;
    struct sockaddr_in server_addr;
    socklen_t addr_len = sizeof(server_addr);

    // 设置socket为非阻塞模式
    int flags = fcntl(eth->sock, F_GETFL, 0);
    fcntl(eth->sock, F_SETFL, flags | O_NONBLOCK);

    while (atomic_load(&running_net1)) {
        ssize_t recv_len = recvfrom(eth->sock, &server_count, sizeof(server_count), 0,
            (struct sockaddr*)&server_addr, &addr_len);
        if (recv_len > 0) {
            atomic_store(&eth->recv_count, server_count);
        }
        else {
            // 如果没有数据可接收，则可以稍微睡眠一会儿再继续循环，避免CPU占用过高
            usleep(100); // 可以根据需要调整
        }
    }
    return NULL;
}
int i_count = 0;
void NET_ALL_TEST() {
   // gettimeofday(&start_time, NULL);
    //running = true;

    if (Enable_State_NET1 && Enable_State_NET2 && Enable_State_NET3 && Enable_State_NET4) {
        //running_net = true;
        //running_net1 = true;
        atomic_store(&running_net, true);
        atomic_store(&running_net1, true);

        Test_Status_NET1 = true;
        Test_Status_NET2 = true;
        Test_Status_NET3 = true;
        Test_Status_NET4 = true;
        gettimeofday(&start_time, NULL);

        init_socket(&eth1, IP_ETH1, PORT_ETH1);
        init_socket(&eth2, IP_ETH2, PORT_ETH2);
        init_socket(&eth3, IP_ETH3, PORT_ETH3);
        init_socket(&eth4, IP_ETH4, PORT_ETH4);
        //running = true;
        gettimeofday(&start_time, NULL);

        pthread_create(&send_thread1_net, NULL, send_data, &eth1);
        pthread_create(&send_thread2_net, NULL, send_data, &eth2);
        pthread_create(&send_thread3_net, NULL, send_data, &eth3);
        pthread_create(&send_thread4_net, NULL, send_data, &eth4);

        pthread_create(&recv_thread1_net, NULL, recv_data, &eth1);
        pthread_create(&recv_thread2_net, NULL, recv_data, &eth2);
        pthread_create(&recv_thread3_net, NULL, recv_data, &eth3);
        pthread_create(&recv_thread4_net, NULL, recv_data, &eth4);

        i_count++;
        printf("start test: %d\n", i_count);
        Connection_Status_NET1 = eth1.status;
        Connection_Status_NET2 = eth2.status;
        Connection_Status_NET3 = eth3.status;
        Connection_Status_NET4 = eth4.status;

    }
    else
    {
        Connection_Status_NET1 = true;
        Test_Status_NET1 = false;
        Packet_Loss_NET1 = 0;
        Test_Time_NET1 = 0;

        Connection_Status_NET2 = true;
        Test_Status_NET2 = false;
        Packet_Loss_NET2 = 0;
        Test_Time_NET2 = 0;

        Connection_Status_NET3 = true;
        Test_Status_NET3 = false;
        Packet_Loss_NET3 = 0;
        Test_Time_NET3 = 0;

        Connection_Status_NET4 = true;
        Test_Status_NET4 = false;
        Packet_Loss_NET4 = 0;
        Test_Time_NET4 = 0;
    }

}

void NET_STOP() {
    //running = false;
    //gettimeofday(&end_time, NULL);         //网口测试结束

    if (Enable_State_NET1 && Enable_State_NET2 && Enable_State_NET3 && Enable_State_NET4) {

        pthread_mutex_lock(&mutex);

        Connection_Status_NET1 = true;
        Connection_Status_NET2 = true;
        Connection_Status_NET3 = true;
        Connection_Status_NET4 = true;

        //running_net = false;
        //running_net1 = false;
        atomic_store(&running_net, false);
        atomic_store(&running_net1, false);

        pthread_cond_broadcast(&cond); // 唤醒所有等待的线程
        pthread_mutex_unlock(&mutex);

        gettimeofday(&end_time, NULL);         //网口测试结束

        pthread_join(send_thread1_net, NULL);
        pthread_join(send_thread2_net, NULL);
        pthread_join(send_thread3_net, NULL);
        pthread_join(send_thread4_net, NULL);
        pthread_join(recv_thread1_net, NULL);
        pthread_join(recv_thread2_net, NULL);
        pthread_join(recv_thread3_net, NULL);
        pthread_join(recv_thread4_net, NULL);
        printf("test stop");
        //TestResult result;
        Test_Time_NET1 = (float32)((end_time.tv_sec - start_time.tv_sec) +
            (end_time.tv_usec - start_time.tv_usec) / 1000000.0);

        Test_Time_NET2 = Test_Time_NET1;
        Test_Time_NET3 = Test_Time_NET1;
        Test_Time_NET4 = Test_Time_NET1;

        uint64_t sent1 = atomic_load(&eth1.sent_count);
        uint64_t sent2 = atomic_load(&eth2.sent_count);
        uint64_t sent3 = atomic_load(&eth3.sent_count);
        uint64_t sent4 = atomic_load(&eth4.sent_count);
        uint64_t recv1 = atomic_load(&eth1.recv_count);
        uint64_t recv2 = atomic_load(&eth2.recv_count);
        uint64_t recv3 = atomic_load(&eth3.recv_count);
        uint64_t recv4 = atomic_load(&eth4.recv_count);

        Packet_Loss_NET1 = (float32)((sent1 > recv1) ? (sent1 - recv1) * 100.0 / sent1 : 0);
        Packet_Loss_NET2 = (float32)((sent2 > recv2) ? (sent2 - recv2) * 100.0 / sent2 : 0);
        Packet_Loss_NET3 = (float32)((sent3 > recv3) ? (sent3 - recv3) * 100.0 / sent3 : 0);
        Packet_Loss_NET4 = (float32)((sent4 > recv4) ? (sent4 - recv4) * 100.0 / sent4 : 0);

        printf("Sent packets: ETH1=%lu, ETH2=%lu, ETH3=%lu, ETH4=%lu\n", sent1, sent2, sent3, sent4);
        printf("Received packets: ETH1=%lu, ETH2=%lu, ETH3=%lu, ETH4=%lu\n", recv1, recv2, recv3, recv4);

        printf("ETH1 Lost Percent: %.2f%%\n", Packet_Loss_NET1);
        printf("ETH2 Lost Percent: %.2f%%\n", Packet_Loss_NET2);
        printf("ETH3 Lost Percent: %.2f%%\n", Packet_Loss_NET3);
        printf("ETH4 Lost Percent: %.2f%%\n", Packet_Loss_NET4);
       // printf("ruing: %d\n", running_net);


        //running_net = false;
        //running_net1 = false;


         //发送重置消息到所有服务端
        const char* reset_message = "RESET_COUNTERS";
        sendto(eth1.sock, reset_message, strlen(reset_message), 0,
            (struct sockaddr*)&eth1.addr, sizeof(eth1.addr));
        sendto(eth2.sock, reset_message, strlen(reset_message), 0,
            (struct sockaddr*)&eth2.addr, sizeof(eth2.addr));
        sendto(eth3.sock, reset_message, strlen(reset_message), 0,
            (struct sockaddr*)&eth3.addr, sizeof(eth3.addr));
        sendto(eth4.sock, reset_message, strlen(reset_message), 0,
            (struct sockaddr*)&eth4.addr, sizeof(eth4.addr));
        close(eth1.sock);
        close(eth2.sock);
        close(eth3.sock);
        close(eth4.sock);

        printf("Reset message sent to all servers\n");

    }

    else
    {
        Connection_Status_NET1 = true;
        Test_Status_NET1 = false;
        Packet_Loss_NET1 = 0;
        Test_Time_NET1 = 0;

        Connection_Status_NET2 = true;
        Test_Status_NET2 = false;
        Packet_Loss_NET2 = 0;
        Test_Time_NET2 = 0;

        Connection_Status_NET3 = true;
        Test_Status_NET3 = false;
        Packet_Loss_NET3 = 0;
        Test_Time_NET3 = 0;

        Connection_Status_NET4 = true;
        Test_Status_NET4 = false;
        Packet_Loss_NET4 = 0;
        Test_Time_NET4 = 0;
    }

    return;
}

//int main() {
//
//    NET_ALL_TEST();
//    sleep(30);
//    NET_STOP();
//
//    printf("Test Time: %.2f seconds\n", result.test_time);
//    printf("ETH1 Lost Percent: %.2f%%\n", result.eth1_lost_percent);
//    printf("ETH2 Lost Percent: %.2f%%\n", result.eth2_lost_percent);
//    printf("ETH3 Lost Percent: %.2f%%\n", result.eth3_lost_percent);
//
//    return 0;
//}