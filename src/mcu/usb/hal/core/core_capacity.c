#include "core_capacity_int.h"
#include "core_capacity.h"

static const uint8_t dma_mode = DMA_MODE;

static const bool mpi_enable = MPI_ENABLE;

static uint8_t phy_speed = 1;
static const uint8_t phy_type = PHY_TYPE;
static const uint8_t phy_utmi_width = PHY_UTMI_WIDTH;
static const uint8_t phy_ulpi_fs_ls = 0;

static const uint8_t eps_cnt = MAX_EPS_CHANNELS;
static const bool en_multiple_tx_fifo = MULTIPLE_TX_FIFO_ENABLE;
static const bool enable_dynamic_fifo = DYNAMIC_FIFO_ENABLE;
static const uint16_t data_fifo_size = TOTAL_DATA_FIFO_SIZE;
static const uint32_t max_transfer_size = 65535;

static const uint16_t ep_rx_fifo_size = RX_FIFO_SIZE;
static const uint16_t epn_tx_fifo_size[MAX_EPS_CHANNELS] = EPn_TX_FIFO_SIZE_ARRAY;

static const bool lpm_enable = false;

uint8_t core_capacity_dma_mode_get(void)
{
    return dma_mode;
}

uint8_t core_capacity_phy_speed_get(void)
{
    return phy_speed;
}

uint8_t core_capacity_phy_type_get(void)
{
    return phy_type;
}

uint8_t core_capacity_phy_utmi_width_get(void)
{
    return phy_utmi_width;
}

bool core_capacity_mpi_enable(void)
{
    return mpi_enable;
}

uint8_t core_capacity_eps_cnt_get(void)
{
    return eps_cnt;
}

bool core_capacity_dedicated_tx_fifo_enable(void)
{
    return en_multiple_tx_fifo;
}

uint16_t core_capacity_total_fifo_size_get(void)
{
    return data_fifo_size;
}

uint16_t core_capacity_epn_tx_fifo_size_get(uint8_t ep_num)
{
    return epn_tx_fifo_size[ep_num];
}

uint16_t core_capacity_ep_rx_fifo_size_get(void)
{
    return ep_rx_fifo_size;
}

USB_USER_SPEC_SECTION
uint32_t core_capacity_max_xfer_size_get(void)
{
    return max_transfer_size;
}

bool core_capacity_lpm_enable(void)
{
    return lpm_enable;
}

bool core_capacity_dynamic_fifo_enable(void)
{
    return enable_dynamic_fifo;
}

bool core_capacity_phy_ulpi_fs_ls(void)
{
    return phy_ulpi_fs_ls;
}

bool core_capacity_cont_on_bna(void)
{
    return false;
}

void core_capacity_speed_set(uint8_t speed)
{
    phy_speed = speed;
}
