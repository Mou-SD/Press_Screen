/**
 * @file udp_package.c
 * @author long
 * @brief 
 * @version 0.1.0
 * @date 2022-08-07
 * 
 * @copyright Copyright (c) 2022
 * 
 */
//#include "udp_package.h"
#include "udp_package.h"
#include "udp_port.h"
#include "syslog.h"
//uint8_t g_macAddr[6] = {0x02, 0x12, 0x13, 0x10, 0x15, 0x11};//源MAC
uint8_t Dst_macAdd[6] = {0x00,0xe0,0x4c,0x79,0x6c,0xcc};//目标MAC
//uint8_t Dst_macAdd[6];
uint8_t Dst_ip[] = {0xc0,0xa8,0x0A,0x0C};	//192.168.0.109		目标IP
//uint8_t Dst_ip[4];
uint8_t Src_ip[] = {0xc0,0xa8,0x0A,0xC8};	//192.168.0.102  源IP

uint8_t UDP_Port[] = {0x1f,0x90,0x1f,0x90};//8080   8080 端口号  后两位是板子端口


uint8_t Broad_head[] = {0xff,0xff,0xff,0xff,0xff,0xff};


udp_control_t udp_control;
extern ethernetif_t upd_ethernetif;//驱动接口

uint16_t udp_checkSum(unsigned char *buffer, int size) {
    //1.将checkSum置为0
    unsigned long Sum = 0;
    //循环将ip首部内容以16(2字节)为单位加在一起
    /*这里size至少为20，有可能是21,不足一个16位用0填充*/

    if(size % 2 != 0)
    {

		for(uint16_t i=0;i<size;i+=2)
		{
			Sum += ((uint16_t)buffer[i] << 8) + buffer[i+1];
		}
		Sum+=8;

		Sum =  (Sum>>16) + (Sum&0xffff);

		Sum =  (Sum>>16) + (Sum&0xffff);//可能还有溢出
		//将结果取反，返回
		return (uint16_t)(~Sum);
    }
    else
    {

    	size++;
    	buffer[size] = 0x00;

    	for(uint16_t i=0;i<size;i+=2)
		{
			Sum += ((uint16_t)buffer[i] << 8) + buffer[i+1];
		}

    	Sum+=8;

		Sum =  (Sum>>16) + (Sum&0xffff);

		Sum =  (Sum>>16) + (Sum&0xffff);//可能还有溢出

		//将结果取反，返回
		return (uint16_t)(~Sum);
    }
}

uint16_t ip_checkSum(unsigned char *buffer, int size)
{
	unsigned long Sum = 0;
	for(uint16_t i=0;i<size;i+=2)
	{
		Sum += ((uint16_t)buffer[i] << 8) + buffer[i+1];
	}

	Sum =  (Sum>>16) + (Sum&0xffff);

	Sum =  (Sum>>16) + (Sum&0xffff);//可能还有溢出
	//将结果取反，返回
	return (uint16_t)(~Sum);
}

uint8_t check_array_equal(uint8_t *arr1, uint8_t *arr2, uint16_t length)
{
	uint16_t temp=0;
	for(temp=0;temp<length;temp++)
	{
		if(arr1[temp] != arr2[temp])
			return 0;
	}
	return 1;
}

uint16_t UDP_CheckSum(uint8_t* data)
{
	uint16_t data_len = (((uint16_t)data[38] << 8 ) +  data[39] ) - 8 ;//udp长度 = UDP首部长度+数据长度
	uint8_t *udp_head =  upd_ethernetif.udp_head;
	memcpy(udp_head, &data[26], 4U);
	memcpy(udp_head+4, &data[30], 4U);
	udp_head[8] = 0x00;
	udp_head[9] = 0x11;//UDP协议
	udp_head[10] = data[38];
	udp_head[11] = data[39];	//12个伪头

	memcpy(udp_head+12, &data[34], 4U);
	udp_head[16] = data_len>>8;
	udp_head[17] = data_len&0xff;		//8个帧头
	udp_head[18] = 0x00;
	udp_head[19] = 0x00;	//校验和

	memcpy(udp_head+20, &data[42], data_len);

	uint16_t buff = udp_checkSum(udp_head,19+data_len);
	return buff;
}

//uint8_t *Build_UDP_Frame(uint8_t *udp_data,uint16_t data_length)
//{
//	uint8_t *g_frame = upd_ethernetif.send_frame;
//	uint8_t *g_macAddr = upd_ethernetif.mac_Addr;
//    uint32_t count  = 0;
//
//    uint16_t ip_length = 28+data_length;
//    uint16_t udp_length = 8+data_length;
//
//    /*******************MAC层******************************/
//    memcpy(g_frame, Dst_macAdd, 6U);		//目标MAC
//    memcpy(&g_frame[6], &g_macAddr[0], 6U);	//源MAC
//
//    g_frame[12] = 0x08;
//    g_frame[13] = 0x00;			//上层协议类型 0x0800 表示IP协议
//
//    /*****************IP层*************************************/
//
//    g_frame[14] = 0x45;		//版本，头长 0-3:IPv4 4-7:首部长度 单位：32位的数据  故IP首最长60字节
//    g_frame[15] = 0x00;		//服务类型 ？？？
//
//    g_frame[16] = ip_length>>8;
//    g_frame[17] = ip_length&0xff;		//总长 2字节   报头+数据   0x24=36 = 头20+端口4*2+数据8
//    g_frame[18] = 0x00;
//    g_frame[19] = 0x16;		//分段标识 2字节 是否属于同一数据段，IP报文的分段IP
//    						//???
//    g_frame[20] = 0x00;
//    g_frame[21] = 0x00;		//2字节    段标识、偏移
//
//    g_frame[22] = 0xff;		//存活周期
//
//    g_frame[23] = 0x11;		//上层协议		0x11:UDP 0x06:TCP
//
//    /**报头结束**/
//    g_frame[24] = 0x00;
//    g_frame[25] = 0x00;		//2字节 IP报头检验和
//
//    							//源IP   目标IP
//    memcpy(&g_frame[26], Src_ip, 4U);
//    memcpy(&g_frame[30], Dst_ip, 4U);		//IP层结束
//
//    uint16_t buff = ip_checkSum(&g_frame[14],20);	//校验包括IP和其他
////    PRINTF("IP chake:%x\n",buff);
//    g_frame[24] = buff>>8;
//    g_frame[25] = buff&0xff;
//
//    /*********************UDP层***************************/
//    memcpy(&g_frame[34], &UDP_Port[0], 4U);	//端口
//
//    g_frame[38] = udp_length>>8;
//    g_frame[39] = udp_length&0xff;		//	两个字节 udp包长度
//
//    g_frame[40] = 0x00;
//    g_frame[41] = 0x00;		//	两个字节 udp 校验和
//
//    memcpy(&g_frame[42], udp_data, data_length);		//用户数据
////    PRINTF("data len:%d\n",sizeof(UDP_data));
//
//    for (count = 0; count < 10; count++)
//    {
//        g_frame[count + 42 + data_length] = 0x00;
//    }
//
//    uint16_t b = UDP_CheckSum(g_frame);
//
//    g_frame[40] = b>>8;
//    g_frame[41] = b&0xff;		//	两个字节 校验和
//
//    return g_frame;
//}

uint8_t ARP_frame[60];

uint8_t *Build_ARP_Reply_Frame(uint8_t *d_mac,uint8_t *d_port)
{
	uint8_t *g_macAddr = upd_ethernetif.mac_Addr;

	memcpy(ARP_frame, d_mac, 6U);
	memcpy(ARP_frame+6, g_macAddr, 6U);

	ARP_frame[12] = 0x08;
	ARP_frame[13] = 0x06;	//ARP类型

	ARP_frame[14] = 0x00;
	ARP_frame[15] = 0x01;

	ARP_frame[16] = 0x08;
	ARP_frame[17] = 0x00;	//IPv4

	ARP_frame[18] = 0x06;
	ARP_frame[19] = 0x04;	//

	ARP_frame[20] = 0x00;
	ARP_frame[21] = 0x02;	//  回复 opcode:0x0002	请求 opcode:0x0001

	memcpy(ARP_frame+22, g_macAddr, 6U);//源MAC
	//28
	memcpy(ARP_frame+28, &udp_control.ip, 4U);//源IP

	memcpy(ARP_frame+32, d_mac, 6U);//源MAC
	memcpy(ARP_frame+38, d_port, 4U);//源IP

	for(char i=0; i<8;i++)
		ARP_frame[i+42]=0x00;

	return ARP_frame;

}



uint8_t Send_ARP_frame[60];

uint8_t *Search_Build_ARP_Reply_Frame(uint8_t *d_port)
{
	uint8_t *g_macAddr = upd_ethernetif.mac_Addr;

//	memcpy(ARP_frame, d_mac, 6U);
	memset(ARP_frame,0xff,6U);
	memcpy(ARP_frame+6, g_macAddr, 6U);

	ARP_frame[12] = 0x08;
	ARP_frame[13] = 0x06;	//ARP类型

	ARP_frame[14] = 0x00;
	ARP_frame[15] = 0x01;

	ARP_frame[16] = 0x08;
	ARP_frame[17] = 0x00;	//IPv4

	ARP_frame[18] = 0x06;
	ARP_frame[19] = 0x04;	//

	ARP_frame[20] = 0x00;
	ARP_frame[21] = 0x02;	//  回复 opcode:0x0002	请求 opcode:0x0001

	memcpy(ARP_frame+22, g_macAddr, 6U);//源MAC
	//28
	memcpy(ARP_frame+28, &udp_control.ip, 4U);//源IP

	memset(ARP_frame+32, 0xff, 6U);//源MAC
	memcpy(ARP_frame+38, d_port, 4U);//源IP

	for(char i=0; i<8;i++)
		ARP_frame[i+42]=0x00;

	return ARP_frame;

}


void Send_ARP__Search_Frame(void){
	upd_ethernetif.opt.Send(Build_ARP_Reply_Frame(Dst_macAdd,&udp_control.ip),60);
}

/*
 *回复广播帧
 */
uint8_t Wait_ARP_Reply()
{
	uint8_t data[1500];
	uint32_t rx_length=0;
	static uint16_t size=0;
	if(size==10)	size=1;


	rx_length =  upd_ethernetif.opt.Read(data, rx_length);

	if (rx_length >0)
	{

		uint16_t temp = ((uint16_t)data[12]<<8)+data[13];
		//if((data[0] == 0xff || data[0] == g_macAddr[0]) && temp == 0x0806)	//广播帧	//广播帧前6个是0xff 或者目标MAC
		if(check_array_equal(data, Broad_head, 6U) && temp == 0x0806)
		{
			 //if(data[41] == Src_ip[3] &&  data[40] == Src_ip[2] )	//判断广播是否在喊我 正常应该判断四位IP
			 if(check_array_equal(&data[38], Src_ip, 4))
			 {
				 memcpy(Dst_macAdd, data+22, 6U);		//保存目标MAC
				 memcpy(Dst_ip, data+28, 4U);		//保存目标IP
				 //for(;;)
				 {				//应答广播
				upd_ethernetif.opt.Send(Build_ARP_Reply_Frame(Dst_macAdd,Dst_ip),60);
				return 1;
				 //PRINTF("ARPB");
				 }
			 }

		}

	}

	return size;
}




/*
 * 从缓存中读出属于端口port的UDP数据
 * 返回数据个数
 * 传入端口、缓存地址
 */
uint32_t Read_UDP_Frame(uint8_t *port,uint8_t *data)
{
	uint8_t buffer[1500];
	uint32_t rx_length=0;
	uint8_t *g_macAddr = upd_ethernetif.mac_Addr;

	rx_length = upd_ethernetif.opt.Read(buffer,rx_length);
	if(rx_length >0){
		uint16_t temp = ((uint16_t)buffer[12]<<8)+buffer[13]; //帧类型
//		if(check_array_equal(buffer, g_macAddr, 6)&&check_array_equal(&buffer[34], &UDP_Port[2], 2)&&temp == 0x0800) //判断Mac地址和端口
		if(check_array_equal(buffer, g_macAddr, 6) && temp == 0x0800)//IPv4 判断是不是板子的MAC 并且是UDP帧
	//			uint16_t check = UDP_CheckSum(data);
	//			if(data[40]*255 + data[41] == check)	//接收帧不校验了
		{

			uint16_t data_len = (((uint16_t)buffer[38]<<8) + buffer[39])-8;
			memcpy((data),&buffer[42],data_len);
			return data_len;
//			PRINTF(" %d IPv4 frame received. the length %d data length:%d data in all %d", size,rx_length,len1,len2);
//			PRINTF(" Dest Address %02x:%02x:%02x:%02x:%02x:%02x \n",
//				   data[0], data[1], data[2], data[3], data[4], data[5], data[6]);
		}
	}
	return 0;
}

static uint16_t htons(uint16_t x)
{
    return ((uint16_t)((((x) & (uint16_t)0x00ffU) << 8) | (((x) & (uint16_t)0xff00U) >> 8)));
}
uint8_t *get_mac(uint32_t ip);

static uint8_t *xBuild_UDP_Frame(uint32_t des_ip ,uint16_t des_port,uint32_t src_ip ,uint16_t src_port,uint8_t *udp_data,uint16_t data_length,uint8_t *frame_buf)
{
	uint8_t *g_frame = frame_buf;
	uint8_t *g_macAddr = upd_ethernetif.mac_Addr;
    uint32_t count  = 0;
    uint16_t ip_length = 28+data_length;
    uint16_t udp_length = 8+data_length;
    uint8_t *PTemp;
    uint32_t temp_src_ip = src_ip;
    uint32_t temp_des_ip = des_ip;
    /*******************MAC层******************************/
    PTemp = get_mac(des_ip);
    if(PTemp){
        memcpy(g_frame, PTemp, 6U);		//目标MAC
    }else{
        memset(g_frame,0xff,6U);
    }


    memcpy(&g_frame[6], &g_macAddr[0], 6U);	//源MAC

    g_frame[12] = 0x08;
    g_frame[13] = 0x00;			//上层协议类型 0x0800 表示IP协议

    /*****************IP层*************************************/

    g_frame[14] = 0x45;		//版本，头长 0-3:IPv4 4-7:首部长度 单位：32位的数据  故IP首最长60字节
    g_frame[15] = 0x00;		//服务类型 ？？？

    g_frame[16] = ip_length>>8;
    g_frame[17] = ip_length&0xff;		//总长 2字节   报头+数据   0x24=36 = 头20+端口4*2+数据8
    g_frame[18] = 0x00;
    g_frame[19] = 0x16;		//分段标识 2字节 是否属于同一数据段，IP报文的分段IP
    						//???
    g_frame[20] = 0x00;
    g_frame[21] = 0x00;		//2字节    段标识、偏移

    g_frame[22] = 0xff;		//存活周期

    g_frame[23] = 0x11;		//上层协议		0x11:UDP 0x06:TCP

    /**报头结束**/
    g_frame[24] = 0x00;
    g_frame[25] = 0x00;		//2字节 IP报头检验和

    							//源IP   目标IP
    PTemp = &src_ip;
    memcpy(&g_frame[26], PTemp, 4U);

    PTemp = &des_ip;
    memcpy(&g_frame[30], PTemp, 4U);//IP层结束
    uint16_t buff = ip_checkSum(&g_frame[14],20);	//校验包括IP和其他
//    PRINTF("IP chake:%x\n",buff);
    g_frame[24] = buff>>8;
    g_frame[25] = buff&0xff;

    /*********************UDP层***************************/
//    memcpy(&g_frame[34], &UDP_Port[0], 4U);	//端口
    PTemp = &src_port; //des_port
    g_frame[34] = *(PTemp+1);
    g_frame[35] = *(PTemp);
    PTemp = &des_port; //src_port
    g_frame[36] = *(PTemp+1);
    g_frame[37] = *(PTemp);
//    memcpy(&g_frame[34], &UDP_Port[0], 4U);	//端口

    g_frame[38] = udp_length>>8;
    g_frame[39] = udp_length&0xff;		//	两个字节 udp包长度

    g_frame[40] = 0x00;
    g_frame[41] = 0x00;		//	两个字节 udp 校验和
    memcpy(&g_frame[42], udp_data, data_length);		//用户数据
    for (count = 0; count < 10; count++)
    {
        g_frame[count + 42 + data_length] = 0x00;
    }

//    uint16_t b = UDP_CheckSum(g_frame);
//
//    g_frame[40] = b>>8;
//    g_frame[41] = b&0xff;		//	两个字节 校验和


    return g_frame;
}

static void init_send_buf(){
	for (int i=0;i<SEND_CHANNEL_NUMBER;i++){
		upd_ethernetif.send_buf[i].occupy =0;
	}
}

static int8_t* get_send_buf(uint8_t *channel){
	*channel = -1;
	for (int i=0;i<SEND_CHANNEL_NUMBER;i++){
		if(upd_ethernetif.send_buf[i].occupy ==0){
			*channel = i;
			upd_ethernetif.send_buf[i].occupy = 1;
			return upd_ethernetif.send_buf[i].buf;
		}
	}
	return 0;
}

static void free_send_buf(uint8_t channel){
	upd_ethernetif.send_buf[channel].occupy = 0;

}

uint8_t *xBuild_UDP_Frame_add_2Byte(uint32_t des_ip ,uint16_t des_port,uint32_t src_ip ,uint16_t src_port,uint8_t *udp_data,uint16_t data_length,uint8_t *frame_buf)
{


	uint8_t *g_frame = frame_buf;
	uint8_t *g_macAddr = upd_ethernetif.mac_Addr;
    uint32_t count  = 0;
    data_length+=2;
    uint16_t ip_length = 28+data_length;
    uint16_t udp_length = 8+data_length;
    uint8_t *PTemp;
    uint32_t temp_src_ip = src_ip;
    uint32_t temp_des_ip = des_ip;
    /*******************MAC层******************************/
    PTemp = get_mac(des_ip);
    if(PTemp){
        memcpy(g_frame, PTemp, 6U);		//目标MAC
    }else{
        memset(g_frame,0xff,6U);
    }


    memcpy(&g_frame[6], &g_macAddr[0], 6U);	//源MAC

    g_frame[12] = 0x08;
    g_frame[13] = 0x00;			//上层协议类型 0x0800 表示IP协议

    /*****************IP层*************************************/

    g_frame[14] = 0x45;		//版本，头长 0-3:IPv4 4-7:首部长度 单位：32位的数据  故IP首最长60字节
    g_frame[15] = 0x00;		//服务类型 ？？？

    g_frame[16] = ip_length>>8;
    g_frame[17] = ip_length&0xff;		//总长 2字节   报头+数据   0x24=36 = 头20+端口4*2+数据8
    g_frame[18] = 0x00;
    g_frame[19] = 0x16;		//分段标识 2字节 是否属于同一数据段，IP报文的分段IP
    						//???
    g_frame[20] = 0x00;
    g_frame[21] = 0x00;		//2字节    段标识、偏移

    g_frame[22] = 0xff;		//存活周期

    g_frame[23] = 0x11;		//上层协议		0x11:UDP 0x06:TCP

    /**报头结束**/
    g_frame[24] = 0x00;
    g_frame[25] = 0x00;		//2字节 IP报头检验和

    							//源IP   目标IP
    PTemp = &src_ip;
    memcpy(&g_frame[26], PTemp, 4U);

    PTemp = &des_ip;
    memcpy(&g_frame[30], PTemp, 4U);//IP层结束
    uint16_t buff = ip_checkSum(&g_frame[14],20);	//校验包括IP和其他
//    PRINTF("IP chake:%x\n",buff);
    g_frame[24] = buff>>8;
    g_frame[25] = buff&0xff;

    /*********************UDP层***************************/
//    memcpy(&g_frame[34], &UDP_Port[0], 4U);	//端口
    PTemp = &src_port; //des_port
    g_frame[34] = *(PTemp+1);
    g_frame[35] = *(PTemp);
    PTemp = &des_port; //src_port
    g_frame[36] = *(PTemp+1);
    g_frame[37] = *(PTemp);
//    memcpy(&g_frame[34], &UDP_Port[0], 4U);	//端口

    g_frame[38] = udp_length>>8;
    g_frame[39] = udp_length&0xff;		//	两个字节 udp包长度

    g_frame[40] = 0x00;
    g_frame[41] = 0x00;		//	两个字节 udp 校验和
    memset(&g_frame[42],0xff,2);
    memcpy(&g_frame[44], udp_data, data_length - 2);		//用户数据
    for (count = 0; count < 10; count++)
    {
        g_frame[count + 42 + data_length] = 0x00;
    }

//    uint16_t b = UDP_CheckSum(g_frame);
//
//    g_frame[40] = b>>8;
//    g_frame[41] = b&0xff;		//	两个字节 校验和


    return g_frame;
}


static uint16_t xhtons(uint16_t x)
{
    return ((uint16_t)((((x) & (uint16_t)0x00ffU) << 8) | (((x) & (uint16_t)0xff00U) >> 8)));
}

unsigned long xinet_addr(const char *str)
{
    unsigned long lHost = 0;
    int i = 1, j = 1;
    const char *pstr[4] = { NULL };
    pstr[0] = strchr(str, '.');
    pstr[1] = strchr(pstr[0] + 1, '.');
    pstr[2] = strchr(pstr[1] + 1, '.');
    pstr[3] = strchr(str, '\0');

    for (j = 0; j < 4; j++)
    {
        i = 1;
        if (j == 0)
        {
            while (str != pstr[0])
            {
                lHost += (*--pstr[j] - '0') * i;
                i *= 10;
            }
        }
        else
        {
            while (*--pstr[j] != '.')
            {
                lHost += (*pstr[j] - '0') * i << 8 * j;
                i *= 10;
            }
        }
    }
    return lHost;
}



void init_udp(char *ip){
	udp_control.free = udp_control.max_number = UDP_NUMBER;
	for(int i= 0;i<UDP_NUMBER;i++){
		udp_control.udp[i].occupy = 0;
	}
	udp_control.ip = xinet_addr(ip);
	udp_control.mac_number = 0;
	init_send_buf();
}

 int creat_udp(char*ip,int port){
	if(udp_control.free >0){
		for(int i = 0; i<udp_control.max_number;i++){
			if(udp_control.udp[i].occupy == 0){
				udp_control.free--;
				udp_control.udp[i].occupy = 1;
				udp_control.udp[i].addr.sin_addr.s_addr =  xinet_addr(ip);
				udp_control.udp[i].addr.sin_port = port;
				return i;
			}
		}
	}
	return -1;
}

 uint8_t *get_mac(uint32_t ip){
	for(int i=0;i<udp_control.mac_number;i++){
		if(ip == udp_control.mac_lists[i].ip){
          return udp_control.mac_lists[i].macAdd;
		}
	}
	return NULL;
}


uint32_t sendto_udp(int s, const void *dataptr, uint32_t size, int flags, const struct sockaddr *to, uint32_t tolen){
	struct sockaddr_in *addr =to ;
	uint8_t *pSend;
	int8_t send_channel;
	if(s>-1){
		pSend = get_send_buf(&send_channel);
	    if(send_channel< -1){
	    	dbgPrint(1, 0, "Get send channel fail  \n");
	    	return 0;
	    }
	    xBuild_UDP_Frame(addr->sin_addr.s_addr,addr->sin_port,udp_control.udp[s].addr.sin_addr.s_addr,udp_control.udp[s].addr.sin_port,dataptr,size,pSend);
		upd_ethernetif.opt.Send(pSend,size+42);//头部添加两个byte
		free_send_buf(send_channel);
		return size;
	}else{
		return 0;
	}
}



uint32_t sendto(int s, const void *dataptr, uint32_t size, int flags, const struct sockaddr *to, uint32_t tolen){
	struct sockaddr_in *addr =to ;
	uint8_t *pSend;
	int8_t send_channel;
	if(size >1450) {
		dbgPrint(1, 0, "sendto len =%d\n",size);
		return 0;
	}
	if(s>-1){
		pSend = get_send_buf(&send_channel);
	    if(send_channel< -1){
	    	dbgPrint(1, 0, "Get send channel fail  \n");
	    	return 0;
	    }
		xBuild_UDP_Frame_add_2Byte(addr->sin_addr.s_addr,addr->sin_port,udp_control.udp[s].addr.sin_addr.s_addr,udp_control.udp[s].addr.sin_port,dataptr,size,pSend);
//		pSend = xBuild_UDP_Frame(addr->sin_addr.s_addr,addr->sin_port,udp_control.udp[s].addr.sin_addr.s_addr,udp_control.udp[s].addr.sin_port,dataptr,size);
		upd_ethernetif.opt.Send(pSend,size+42 +2);//头部添加两个byte
		free_send_buf(send_channel);
		return size;
	}else{
		return 0;
	}
}

int recvfrom(int s, void *mem, int len, int flags,struct sockaddr *from, socklen_t *fromlen){
	uint32_t rx_length=0;
	uint32_t *from_ip ,*pDes_ip;
	uint16_t *from_port,*des_pPort,des_port;
	uint8_t *data = upd_ethernetif.read_frame;
	struct sockaddr_in *addr =from ;
	uint32_t des_ip = 0;
	rx_length =  upd_ethernetif.opt.Read(data, len);
	memcpy(Src_ip,&udp_control.ip,4);
	if(rx_length >0){
		uint16_t temp = ((uint16_t)data[12]<<8)+data[13];
		if(check_array_equal(data, Broad_head, 6U) && temp == 0x0806)
		{
			 //if(data[41] == Src_ip[3] &&  data[40] == Src_ip[2] )	//判断广播是否在喊我 正常应该判断四位IP
			 if(check_array_equal(&data[38], Src_ip, 4))
			 {
				 uint8_t find_success = 0;
				 from_ip = data+28;
				 if(udp_control.mac_number >0){
					 for (int i=0;i<udp_control.mac_number;i++){
						 if(udp_control.mac_lists[udp_control.mac_number].ip == *from_ip){
							 memcpy(&(udp_control.mac_lists[udp_control.mac_number].macAdd), data+22, 6U);		//保存目标MAC
							 find_success = 1;
							 break;
						 }
					 }
				 }
				 if(find_success == 0){
					 udp_control.mac_lists[udp_control.mac_number].ip = *from_ip;
					 memcpy(&(udp_control.mac_lists[udp_control.mac_number].macAdd), data+22, 6U);		//保存目标MAC
					 udp_control.mac_number++;

				 }
				 memcpy(Dst_ip, data+28, 4U);		//保存目标IP
				 memcpy(Dst_macAdd, data+22, 6U);
				 //for(;;)
				 {				//应答广播
				upd_ethernetif.opt.Send(Build_ARP_Reply_Frame(Dst_macAdd,Dst_ip),60);
				return 0;
				 //PRINTF("ARPB");
				 }
			 }
		}else{
			if(temp == 0x0800){
				from_ip = &data[26];
				from_port = &data[34];
				pDes_ip = &data[30];
				des_ip = *pDes_ip;
				des_pPort = &data[36];
				des_port = xhtons(*des_pPort);
				if( udp_control.ip== des_ip){
					for (int i = 0; i<(udp_control.max_number-udp_control.free);i++){
						if(udp_control.udp[i].addr.sin_port == des_port){
							addr->sin_addr.s_addr =*from_ip;
							addr->sin_port =xhtons(*from_port);
							uint16_t data_len = (((uint16_t)data[38]<<8) + data[39])-8;
							memcpy(mem,&data[42],data_len);
							return data_len;
						}
					}
				}else{
					return 0;
				}
			}
		}

	}

	return 0;

}










