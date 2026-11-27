/**
 * @copyright Copyright (C) 2023 Realtek Semiconductor Corporation.
 *
 * @file core_capacity.h
 * @version 1.0
 * @brief
 *
 * @note:
 */

#ifndef __CORE_CAPACITY_INT__
#define __CORE_CAPACITY_INT__
#include <stdint.h>
#include <stdbool.h>
// #define CORE_CAPACITY_ENDPOINTS_CNT     (6)

#define DMA_MODE_NA                     (0)
#define DMA_MODE_BUFFER                 (1)
#define DMA_MODE_SCATTER_GATHER         (2)

uint8_t core_capacity_dma_mode_get(void);
bool core_capacity_cont_on_bna(void);
uint8_t core_capacity_phy_speed_get(void);
uint8_t core_capacity_phy_type_get(void);
uint8_t core_capacity_phy_utmi_width_get(void);
bool core_capacity_mpi_enable(void);
uint8_t core_capacity_eps_cnt_get(void);
//bool core_capacity_dedicated_tx_fifo_enable(void);
bool core_capacity_dynamic_fifo_enable(void);
uint16_t core_capacity_total_fifo_size_get(void);
uint16_t core_capacity_ep0_tx_fifo_size_get(void);
uint16_t core_capacity_epn_tx_fifo_size_get(uint8_t ep_num);
uint16_t core_capacity_ep_rx_fifo_size_get(void);
bool core_capacity_lpm_enable(void);

uint16_t core_capacity_max_pkt_cnt_get(void);
uint16_t core_capacity_max_xfer_size_get(void);
#endif
