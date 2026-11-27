/*
 * Copyright (c) 2026, Realtek Semiconductor Corporation
 *
 * SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
 */

/*============================================================================*
 *                              Header Files
 *============================================================================*/
#include <string.h>
#include "rtl_ethernet.h"
#include "trace.h"
#include "rtl876x_nvic.h"
#include "vector_table.h"
#include "rtl_phy_rtl8201fr.h"
#include "os_mem.h"
#include "os_timer.h"

#define MAC_ADDR1 0x9c
#define MAC_ADDR2 0x5a
#define MAC_ADDR3 0x44
#define MAC_ADDR4 0x57
#define MAC_ADDR5 0xdb
#define MAC_ADDR6 0x60

#define USE_PHY_LOOPBACK             1

#define ETH_TX_DESC_NUM              8
#define ETH_RX_DESC_NUM              8

#define ETH_TX_BUF_SIZE              1524
#define ETH_RX_BUF_SIZE              1524
#define ETH_TX_ALLOC_BUF_SIZE        1600
#define ETH_RX_ALLOC_BUF_SIZE        1600

#define BUFFER_SIZE     (ETH_TX_BUF_SIZE * 1 - 200)


#define TEST_TIMEOUT 1000

/*============================================================================*
 *                              Local Variables
 *============================================================================*/
static uint8_t *pTmpTxDesc = NULL;
static uint8_t *pTmpRxDesc = NULL;
static uint8_t *pTmpTxPktBuf = NULL;
static uint8_t *pTmpRxPktBuf = NULL;

/*============================================================================*
 *                              Global Variables
 *============================================================================*/
ETH_InitTypeDef ETH_InitStruct;
ETHLinkStatus_Typedef link_status = ETH_LINK_DOWN;
volatile uint8_t receive_data_flag = 0;
uint8_t send_pdata[BUFFER_SIZE] = {0};
uint8_t recv_pdata[BUFFER_SIZE] = {0};

static void *eth_timer = NULL;
/*============================================================================*
 *                              Functions Declaration
 *============================================================================*/
void ethernet_handler(void);
/*============================================================================*
 *                              Local Functions
 *============================================================================*/
/******************************************************************
 * @brief  init gmac pad and pinmux
 * @param  none
 * @return none
 */
void send_data_test(void)
{
    int ret = 0;

    for (uint32_t i = 0; i < BUFFER_SIZE; i++)
    {
        send_pdata[i] = i;
    }

    if (ETH_CopyDataToTxBuffer(&ETH_InitStruct, send_pdata, BUFFER_SIZE) == ETH_TX_COPY_DATA_SUCCESS)
    {
        ETH_INTConfig(ETH_INT_TOK, ENABLE);
        ETH_SendFrame(&ETH_InitStruct, BUFFER_SIZE);
    }
}

void receive_data_test(void)
{
    uint32_t len = 0;
    uint8_t rx_serach_idx = 0;
    uint32_t i = 0;

    while (ETH_ReceiveFrame(&ETH_InitStruct) == ETH_RX_FRAME_SUCCESS)
    {
        if (ETH_CopyRxBufferToData(&ETH_InitStruct, recv_pdata, &len,
                                   BUFFER_SIZE) == ETH_RX_COPY_DATA_SUCCESS)
        {
            IO_PRINT_INFO1("[receive_data_test] len = %d\n\r", len);

            if (len != BUFFER_SIZE)
            {
                IO_PRINT_ERROR2("recv len error recv %d send %d", len, BUFFER_SIZE);
            }
            else
            {
                for (uint32_t i = 0; i < len; i++)
                {
                    if (recv_pdata[i] != send_pdata[i])
                    {
                        IO_PRINT_ERROR3("rx data error i %d recv 0x%x send 0x%x", i, recv_pdata[i], send_pdata[i]);
                        return;
                    }
                }
                IO_PRINT_INFO0("rx data right");
            }
        }
        else
        {
            IO_PRINT_ERROR0("rx data copy error");
        }
    }
}



/******************************************************************
 * @brief  init gmac related datas
 * @param  none
 * @return none
 */
void eth_init_data(void)
{
    //ethernet Tx/Rx buffer must be placed in internal ram
    pTmpTxDesc = (uint8_t *)os_mem_aligned_alloc(OS_MEM_TYPE_DATA, ETH_TX_DESC_NUM * ETH_TX_DESC_SIZE,
                                                 32);
    pTmpRxDesc = (uint8_t *)os_mem_aligned_alloc(OS_MEM_TYPE_DATA, ETH_RX_DESC_NUM * ETH_RX_DESC_SIZE,
                                                 32);
    pTmpTxPktBuf = (uint8_t *)os_mem_aligned_alloc(OS_MEM_TYPE_DATA,
                                                   ETH_TX_DESC_NUM * ETH_TX_ALLOC_BUF_SIZE, 32);
    pTmpRxPktBuf = (uint8_t *)os_mem_aligned_alloc(OS_MEM_TYPE_DATA,
                                                   ETH_RX_DESC_NUM * ETH_RX_ALLOC_BUF_SIZE, 32);

    IO_PRINT_INFO4("eth_init_data: size %d %d %d %d", ETH_TX_DESC_NUM * ETH_TX_DESC_SIZE,
                   ETH_RX_DESC_NUM * ETH_RX_DESC_SIZE,
                   ETH_TX_DESC_NUM * ETH_TX_ALLOC_BUF_SIZE, ETH_RX_DESC_NUM * ETH_RX_ALLOC_BUF_SIZE);
    IO_PRINT_INFO4("eth_init_data: addr 0x%p,0x%p,0x%p,0x%p", pTmpTxDesc, pTmpRxDesc, pTmpTxPktBuf,
                   pTmpRxPktBuf);

    if (pTmpTxDesc == NULL || pTmpRxDesc == NULL || pTmpTxPktBuf == NULL || pTmpRxPktBuf == NULL)
    {
        IO_PRINT_ERROR0("eth_init_data TX/RX descriptor malloc fail");
        return;
    }

    memset(pTmpTxDesc, 0, ETH_TX_DESC_NUM * ETH_TX_DESC_SIZE);
    memset(pTmpRxDesc, 0, ETH_RX_DESC_NUM * ETH_RX_DESC_SIZE);
    memset(pTmpTxPktBuf, 0, ETH_TX_DESC_NUM * ETH_TX_ALLOC_BUF_SIZE);
    memset(pTmpRxPktBuf, 0, ETH_RX_DESC_NUM * ETH_RX_ALLOC_BUF_SIZE);
}

/******************************************************************
 * @brief  handle gmac interrupt
 * @param  none
 * @return none
 */
void ethernet_handler(void)
{
    if (ETH_GetINTStatus(ETH_INT_ROK) && ETH_IsINTEnable(ETH_INT_ROK))
    {
        IO_PRINT_INFO0("ethernet_handler ROK cnt");
        ETH_ClearINTStatus(ETH_INT_ROK);
        receive_data_test();
    }

    if (ETH_GetINTStatus(ETH_INT_TOK) && ETH_IsINTEnable(ETH_INT_TOK))
    {
        ETH_INTConfig(ETH_INT_TOK, DISABLE);
        ETH_ClearINTStatus(ETH_INT_TOK);
        IO_PRINT_INFO0("ethernet_handler TOK cnt %d");
    }

    if (ETH_GetINTStatus(ETH_INT_LINK_CHANGE) && ETH_IsINTEnable(ETH_INT_LINK_CHANGE))
    {
        ETH_ClearINTStatus(ETH_INT_LINK_CHANGE);
        IO_PRINT_INFO0("ethernet_handler LinkChg");
        if (ETH_GetLinkStatus() == ETH_LINK_UP)
        {
            IO_PRINT_INFO0("ethernet_handler Link up");
            link_status = ETH_LINK_UP;
        }
        else
        {
            IO_PRINT_INFO0("ethernet_handler Link down");
            link_status = ETH_LINK_DOWN;
        }
    }

    if (ETH_GetINTStatus(ETH_INT_RDU) && ETH_IsINTEnable(ETH_INT_RDU))
    {
        ETH_ClearINTStatus(ETH_INT_RDU);
        IO_PRINT_INFO0("ethernet_handler ETH_INT_RDU");
        receive_data_test();
    }

    if (ETH_GetINTStatus(ETH_INT_TER) && ETH_IsINTEnable(ETH_INT_TER))
    {
        ETH_ClearINTStatus(ETH_INT_TER);
        IO_PRINT_INFO0("ethernet_handler ETH_INT_TER");
    }

    if (ETH_GetINTStatus(ETH_INT_TDU) && ETH_IsINTEnable(ETH_INT_TDU))
    {
        ETH_INTConfig(ETH_INT_TDU, DISABLE);
        ETH_ClearINTStatus(ETH_INT_TDU);
        IO_PRINT_INFO0("ethernet_handler ETH_INT_TDU");
    }
}

/******************************************************************
 * @brief  init gmac driver
 * @param  none
 * @return none
 */
void eth_init_driver(void)
{
    IO_PRINT_INFO0("eth_init_driver");

    ETH_DeInit();

    ETH_PinInit();

    ETH_ClkInit();

    ETH_StructInit(&ETH_InitStruct);

    //set local mac address
    uint8_t id[6] = {MAC_ADDR1, MAC_ADDR2, MAC_ADDR3, MAC_ADDR4, MAC_ADDR5, MAC_ADDR6};
    ETH_SetMacAddr(&ETH_InitStruct, id);

    //user code
    /*
        pTmpTxDesc = GMAC_TX_DESC_NUM * ETH_TX_DESC_SIZE
        pTmpRxDesc = GMAC_RX_DESC_NUM * ETH_RX_DESC_SIZE
    */
    ETH_SetDescNum(&ETH_InitStruct, ETH_TX_DESC_NUM, ETH_RX_DESC_NUM);
    ETH_SetDescAddr(&ETH_InitStruct, pTmpTxDesc, pTmpRxDesc);
    /*
        pTmpTxPktBuf = GMAC_TX_DESC_NUM * GMAC_TX_ALLOC_BUF_SIZE;
        pTmpRxPktBuf = GMAC_RX_DESC_NUM * GMAC_RX_ALLOC_BUF_SIZE;
    */
    ETH_SetPktBuf(&ETH_InitStruct, pTmpTxPktBuf, pTmpRxPktBuf);
    ETH_SetBufSize(&ETH_InitStruct, ETH_TX_ALLOC_BUF_SIZE, ETH_RX_ALLOC_BUF_SIZE, ETH_TX_BUF_SIZE,
                   ETH_RX_BUF_SIZE);

#if (USE_PHY_LOOPBACK == 0)
    ETH_InitStruct.ETH_Mode = ETH_LOOPBACK_T2R_MODE;
    ETH_InitStruct.ETH_ForceSpeed = ETH_LOOPBACK_FORCE_SPEED_100M;
#else
    ETH_InitStruct.ETH_PhyMode = ETH_PHY_LOOPBACK_MODE;
#endif

    ETH_InitStruct.ETH_PhyRxSetupTime = ETH_PHY_RX_SETUP_TIME_16NS;
    ETH_InitStruct.ETH_PhyTxSetupTime = ETH_PHY_TX_SETUP_TIME_6NS;

    PHY_RTL8201FRRegisterOps();
    ETH_Init(&ETH_InitStruct);

    ETH_INTConfig(ETH_INT_ROK, ENABLE);
    ETH_INTConfig(ETH_INT_LINK_CHANGE, ENABLE);
    ETH_INTConfig(ETH_INT_RDU, ENABLE);
    ETH_INTConfig(ETH_INT_TER, ENABLE);
    ETH_INTConfig(ETH_INT_TDU, ENABLE);

    RamVectorTableUpdate(IRQn_TO_VECTORn(ETHERNET_IRQn), (IRQ_Fun)ethernet_handler);

    NVIC_InitTypeDef NVIC_InitStruct;

    NVIC_InitStruct.NVIC_IRQChannel = ETHERNET_IRQn;
    NVIC_InitStruct.NVIC_IRQChannelPriority = 1;
    NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;

    NVIC_Init(&NVIC_InitStruct);

    ETH_EnableRx();
}

static void eth_test_timer_cb(void *xTimer)
{
    IO_PRINT_INFO0("eth_test_timer_cb");

    send_data_test();

    if (!os_timer_start(&eth_timer))
    {
        IO_PRINT_ERROR0("eth_test_timer_cb test_timer Start Fail");
    }
}
/*============================================================================*
*                              Global Functions
*============================================================================*/
/******************************************************************
 * @brief  init ethernet driver
 * @param  none
 * @return none
 */
void eth_demo(void)
{
    IO_PRINT_INFO0("eth_demo");

    eth_init_data();

    eth_init_driver();

    while (ETH_GetLinkStatus() != ETH_LINK_UP);

    /* Create test_timer */
    if (eth_timer == NULL)
    {
        if (!os_timer_create(&eth_timer, "ethernet timer", 1,
                             TEST_TIMEOUT, false, eth_test_timer_cb))
        {
            IO_PRINT_ERROR0("eth_demo: ethernet timer create failed");
        }
    }

    if (!os_timer_start(&eth_timer))
    {
        IO_PRINT_ERROR0("test_timer Start Fail");
    }
}

