/*
 * Copyright (c) 2015, Freescale Semiconductor, Inc.
 * Copyright 2016-2020 NXP
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <stdlib.h>
#include "pin_mux.h"
#include "clock_config.h"
#include "board.h"
#include "fsl_debug_console.h"
#include "fsl_enet.h"
#include "fsl_phy.h"
#if defined(FSL_FEATURE_MEMORY_HAS_ADDRESS_OFFSET) && FSL_FEATURE_MEMORY_HAS_ADDRESS_OFFSET
#include "fsl_memory.h"
#endif
#include "fsl_enet_mdio.h"
#include "fsl_phyksz8081.h"

#include "fsl_gpio.h"
#include "fsl_iomuxc.h"
#include "bsp_udp.h"
#include "udp_port.h"
#include "cr_section_macros.h"
//#include "sys_pit.h"
//#include "FreeRTOS.h"

//#define USER_ENET_1G 0

#if USER_ENET_1G
#include "fsl_phyrtl8211f.h"

#endif

/*******************************************************************************
 * Definitions
 ******************************************************************************/

//#define EXAMPLE_ENET2       ENET_1G
#if USER_ENET_1G
#define EXAMPLE_ENET        ENET_1G
#define EXAMPLE_PHY_ADDRESS 0x01U
#define EXAMPLE_PHY_OPS       phyrtl8211f_ops
#else
#define EXAMPLE_PHY_ADDRESS 0x02U
#define EXAMPLE_ENET        ENET

#endif

extern const mdio_operations_t enet_ops;
extern const phy_operations_t  phyksz8081_ops;




ethernetif_t upd_ethernetif;

#define EXAMPLE_CLOCK_FREQ CLOCK_GetRootClockFreq(kCLOCK_Root_Bus)
#define ENET_RXBD_NUM          (4*16)
#define ENET_TXBD_NUM          (4*8)
#define ENET_RXBUFF_SIZE       (ENET_FRAME_MAX_FRAMELEN)
#define ENET_TXBUFF_SIZE       (ENET_FRAME_MAX_FRAMELEN)
#define ENET_DATA_LENGTH       (1000)
#define ENET_TRANSMIT_DATA_NUM (20)
#ifndef APP_ENET_BUFF_ALIGNMENT
#define APP_ENET_BUFF_ALIGNMENT ENET_BUFF_ALIGNMENT
#endif
#ifndef PHY_AUTONEGO_TIMEOUT_COUNT
#define PHY_AUTONEGO_TIMEOUT_COUNT (10000)
#endif
#ifndef PHY_STABILITY_DELAY_US
#define PHY_STABILITY_DELAY_US (0U)
#endif

#ifndef MAC_ADDRESS
#define MAC_ADDRESS {0xd4, 0xbe, 0xd9, 0x45, 0x22, 0x60}
#endif

static void ENET_BuildBroadCastFrame(void);

/*******************************************************************************
 * Variables
 ******************************************************************************/
/*! @brief Buffer descriptors should be in non-cacheable region and should be align to "ENET_BUFF_ALIGNMENT". */
AT_NONCACHEABLE_SECTION_ALIGN(enet_rx_bd_struct_t udp_g_rxBuffDescrip[ENET_RXBD_NUM], ENET_BUFF_ALIGNMENT);
AT_NONCACHEABLE_SECTION_ALIGN(enet_tx_bd_struct_t udp_g_txBuffDescrip[ENET_TXBD_NUM], ENET_BUFF_ALIGNMENT);
/*! @brief The data buffers can be in cacheable region or in non-cacheable region.
 * If use cacheable region, the alignment size should be the maximum size of "CACHE LINE SIZE" and "ENET_BUFF_ALIGNMENT"
 * If use non-cache region, the alignment size is the "ENET_BUFF_ALIGNMENT".
 */
SDK_ALIGN(uint8_t udp_g_rxDataBuff[ENET_RXBD_NUM][SDK_SIZEALIGN(ENET_RXBUFF_SIZE, APP_ENET_BUFF_ALIGNMENT)],
          APP_ENET_BUFF_ALIGNMENT);
SDK_ALIGN(uint8_t udp_g_txDataBuff[ENET_TXBD_NUM][SDK_SIZEALIGN(ENET_TXBUFF_SIZE, APP_ENET_BUFF_ALIGNMENT)],
          APP_ENET_BUFF_ALIGNMENT);


enet_handle_t udp_g_handle;
uint8_t udp_g_frame[ENET_DATA_LENGTH + 14];

/*! @brief The MAC address for ENET device. */
uint8_t udp_g_macAddr[6] = MAC_ADDRESS;

/*! @brief Enet PHY and MDIO interface handler. */
static mdio_handle_t udp_mdioHandle = {.ops = &enet_ops};
//static mdio_handle_t udp_mdioHandle2 = {.ops = &enet_ops};
#if USER_ENET_1G

static phy_handle_t udp_phyHandle   = {.phyAddr = EXAMPLE_PHY_ADDRESS, .mdioHandle = &udp_mdioHandle, .ops = &EXAMPLE_PHY_OPS};
#else
static phy_handle_t udp_phyHandle   = {.phyAddr = EXAMPLE_PHY_ADDRESS, .mdioHandle = &udp_mdioHandle, .ops = &phyksz8081_ops};
#endif
//static phy_handle_t udp_phyHandle2   = {.phyAddr = EXAMPLE_PHY_ADDRESS, .mdioHandle = &udp_mdioHandle2, .ops = &phyksz8081_ops};

/*******************************************************************************
 * Code
 ******************************************************************************/


/*! @brief Build Frame for transmit. */
static void ENET_BuildBroadCastFrame(void) {
	uint32_t count = 0;
	uint32_t length = ENET_DATA_LENGTH - 14;

	for (count = 0; count < 6U; count++) {
		udp_g_frame[count] = 0xFFU;
	}
	memcpy(&udp_g_frame[6], &udp_g_macAddr[0], 6U);
	udp_g_frame[12] = (length >> 8) & 0xFFU;
	udp_g_frame[13] = length & 0xFFU;

	for (count = 0; count < length; count++) {
		udp_g_frame[count + 14] = count % 0xFFU;
	}
}

//bool udp_link = false;
status_t udp_status;
enet_data_error_stats_t udp_eErrStatic;
ethernetif_phy_t ethernetif_phy;


static int MAC_send(uint8_t *pTxBuf, int TxByteLength);
int MAC_GetRxFrameSize(uint32_t *rxDataLength);
static int MAC_recv(uint8_t *pRxbuf, int RxByteLength);
static bool get_udp_link(){
	bool udp_link;
	PHY_GetLinkStatus(ethernetif_phy.phy_handle, &udp_link);
	return udp_link;

}

bool udp_udp_link              = false;

extern void Sleep(int time);
int udp_bsp_init() {
	int success = 0;
	volatile uint32_t count = 0;
    enet_config_t config;
    phy_config_t phyConfig = {0};
    bool link;

    bool autonego          = false;

    phy_speed_t speed;
    phy_duplex_t duplex;
    /* Prepare the buffer configuration. */
    enet_buffer_config_t buffConfig[] = {{
        ENET_RXBD_NUM,
        ENET_TXBD_NUM,
        SDK_SIZEALIGN(ENET_RXBUFF_SIZE, APP_ENET_BUFF_ALIGNMENT),
        SDK_SIZEALIGN(ENET_TXBUFF_SIZE, APP_ENET_BUFF_ALIGNMENT),
        &udp_g_rxBuffDescrip[0],
        &udp_g_txBuffDescrip[0],
        &udp_g_rxDataBuff[0][0],
        &udp_g_txDataBuff[0][0],
        true,
        true,
        NULL,
    }};

    ENET_GetDefaultConfig(&config);

    /* The miiMode should be set according to the different PHY interfaces. */
#if USER_ENET_1G
    config.miiMode = kENET_RgmiiMode;
#else
    config.miiMode = kENET_RmiiMode;
#endif
    phyConfig.phyAddr               = EXAMPLE_PHY_ADDRESS;
    phyConfig.autoNeg               = true;
    udp_mdioHandle.resource.base        = EXAMPLE_ENET;			//选网口   1   2  即可
    udp_mdioHandle.resource.csrClock_Hz = EXAMPLE_CLOCK_FREQ;

    /* Initialize PHY and wait auto-negotiation over. */
    dbgPrint(1, 0, "Wait for PHY init...\n");
//    while(count--)
    udp_status = PHY_Init(&udp_phyHandle, &phyConfig);

    do
    {
    	 count = PHY_AUTONEGO_TIMEOUT_COUNT;
        udp_status = PHY_Init(&udp_phyHandle, &phyConfig);
        if (udp_status == kStatus_Success)
        {

        	dbgPrint(1, 0, "ENET Init Success. Wait for PHY udp_link up...\n");
            /* Wait for auto-negotiation success and udp_link up */
            do
            {
            	Sleep(100);
                PHY_GetAutoNegotiationStatus(&udp_phyHandle, &autonego);
                PHY_GetLinkStatus(&udp_phyHandle, &link);
                dbgPrint(1, 0, "count = %d\n",count);
                if (autonego && link)
                {
                	success = 1;
                    break;
                }
            } while (--count);
            if (!autonego)
            {
            	dbgPrint(1, 0, "PHY Auto-negotiation failed. Please check the cable connection and udp_link partner setting.\n");
            }
        }

    } while (!(link && autonego)&&(count));
//    if(!success) return success;

#if PHY_STABILITY_DELAY_US
    /* Wait a moment for PHY status to be stable. */
    SDK_DelayAtLeastUs(PHY_STABILITY_DELAY_US, SDK_DEVICE_MAXIMUM_CPU_CLOCK_FREQUENCY);
#endif

    /* Get the actual PHY udp_link speed. */

    PHY_GetLinkSpeedDuplex(&udp_phyHandle, &speed, &duplex);

    /* Change the MII speed and duplex for actual udp_link status. */
    config.miiSpeed  = (enet_mii_speed_t)speed;
    config.miiDuplex = (enet_mii_duplex_t)duplex;

//    config.interrupt = ENET_TX_INTERRUPT | ENET_RX_INTERRUPT;
//    config.ringNum   = 3;

    ENET_Init(EXAMPLE_ENET, &udp_g_handle, &config, &buffConfig[0], &udp_g_macAddr[0], EXAMPLE_CLOCK_FREQ);
    ENET_ActiveRead(EXAMPLE_ENET);
    /* Build broadcast for sending. */
    ENET_BuildBroadCastFrame();



//    int length,status;
//
//    while(1){
//
//        if (kStatus_Success == ENET_SendFrame(EXAMPLE_ENET, &udp_g_handle, &udp_g_frame, 1014,
//                                              0, false, NULL))
//        {
//            PRINTF("The %d frame transmitted from the ring %d !\n", 0, 0);
////                    ringId = (ringId + 1) % 3;
//        }
//
//
//    	ENET_GetRxFrameSize(&udp_g_handle, &length, 0);
//    	if(length!=0)
//    		PRINTF("recv length =%d\n",length);
//        SDK_DelayAtLeastUs(30000, CLOCK_GetFreq(kCLOCK_CpuClk));
////    	MAC_send("hellow",6);
//    }


    ethernetif_phy.pEthernetif = &upd_ethernetif;

    ethernetif_phy.base = EXAMPLE_ENET;
    ethernetif_phy.handle = &udp_g_handle;
    ethernetif_phy.phy_handle = &udp_phyHandle;
	memcpy(upd_ethernetif.mac_Addr,udp_g_macAddr,sizeof(upd_ethernetif.mac_Addr));
	upd_ethernetif.opt.Send = MAC_send;
	upd_ethernetif.opt.Read = MAC_recv;
	upd_ethernetif.opt.GetRxFrameSize = MAC_GetRxFrameSize;
	upd_ethernetif.opt.link = get_udp_link;
	return success;
}










static int MAC_send(uint8_t *pTxBuf, int TxByteLength) {
	int result = -1;
	bool udp_link = false;

	if (kStatus_Success == PHY_GetLinkStatus(&udp_phyHandle, &udp_link)) {
		if (udp_link) {
		   do
			{
			   result = ENET_SendFrame(EXAMPLE_ENET, &udp_g_handle, pTxBuf, TxByteLength, 0, false, NULL);
			} while (result == kStatus_ENET_TxFrameBusy);

		}
		if((result == kStatus_ENET_TxFrameOverLen)|(result ==kStatus_ENET_TxFrameFail)){
			PRINTF("send data error.\n");
		}

	}
	return result;
}

int MAC_GetRxFrameSize(uint32_t *rxDataLength){
	return ENET_GetRxFrameSize(&udp_g_handle, rxDataLength, 0);
}


static int MAC_recv(uint8_t *pRxbuf, int RxByteLength) {
	status_t status;
	uint32_t length = 0;
	status = ENET_GetRxFrameSize(&udp_g_handle, &length, 0);
//	if(length > 0){
//		PRINTF("MAC_recv len = %d.\n",length);
//	}
	if (length != 0) {
		status = ENET_ReadFrame(EXAMPLE_ENET, &udp_g_handle, pRxbuf, length, 0, NULL);
		if (status == kStatus_Success) {
#ifdef DEBUG_EN
				PRINTF(" A frame received. the length %d ", length);
				PRINTF(" Dest Address %02x:%02x:%02x:%02x:%02x:%02x Src Address %02x:%02x:%02x:%02x:%02x:%02x \n",
							 pbuf[0], pbuf[1], pbuf[2], pbuf[3], pbuf[4], pbuf[5], pbuf[6], pbuf[7], pbuf[8], pbuf[9],
							 pbuf[10], pbuf[11]);
#endif
		} else {
			length = 0;
		}
	} else if (status == kStatus_ENET_RxFrameError) {
		ENET_GetRxErrBeforeReadFrame(&udp_g_handle, &udp_eErrStatic, 0);
		ENET_ReadFrame(EXAMPLE_ENET, &udp_g_handle, NULL, 0, 0, NULL);
	}
	return length;
}






