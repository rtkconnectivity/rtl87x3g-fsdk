#
# Copyright (c) 2026, Realtek Semiconductor Corporation
#
# SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
#

#app sources
file(GLOB_RECURSE  io_demo_mian  ./main.c)

file(GLOB_RECURSE  io_demo_adc  ./adc/*.c)
if(CONFIG_RTL87X3EP)
file(GLOB_RECURSE  io_demo_adc_remove_src  ./adc/adc_continuous_mode/adc_continuous_mode_demo.c)
list(REMOVE_ITEM io_demo_adc ${io_demo_adc_remove_src})
endif()

file(GLOB_RECURSE  io_demo_dlps    ./dlps/*.c)
file(GLOB_RECURSE  io_demo_gpio    ./gpio/*.c)
file(GLOB_RECURSE  io_demo_i2c     ./i2c/*.c)
file(GLOB_RECURSE  io_demo_ir     ./ir/*.c)
file(GLOB_RECURSE  io_demo_led     ./led/*.c)
file(GLOB_RECURSE  io_demo_lpc     ./lpc/*.c)
file(GLOB_RECURSE  io_demo_qdec     ./qdec/*.c)
file(GLOB_RECURSE  io_demo_sdio     ./sdio/*.c)
file(GLOB_RECURSE  io_demo_tim     ./tim/*.c)
file(GLOB_RECURSE  io_demo_uart     ./uart/*.c)

file(GLOB_RECURSE  io_demo_rtc     ./rtc/*.c)
file(GLOB_RECURSE  io_demo_rtc_remove_src  ./rtc/clock/rtc_clock_demo.c)
list(REMOVE_ITEM io_demo_rtc ${io_demo_rtc_remove_src})

file(GLOB_RECURSE  io_demo_spi     ./spi/*.c)
if(CONFIG_RTL87X3EP OR CONFIG_RTL87X3E)
file(GLOB_RECURSE  io_demo_spi_remove_src  ./spi/spi0_hs/spi0_hs_dma_demo.c)
list(REMOVE_ITEM io_demo_spi ${io_demo_spi_remove_src})
endif()


# The spi_detect_input demo needs a 32-bit SPI frame and the legacy RSVD1 alias
# of the GDMA channel struct; neither exists on rtl87x3g.
if(CONFIG_RTL87X3G)
file(GLOB_RECURSE  io_demo_spi_remove_3g  ./spi/spi_detect_input/spi_detect_input_demo.c)
list(REMOVE_ITEM io_demo_spi ${io_demo_spi_remove_3g})
endif()

file(GLOB_RECURSE  io_demo_i2s     ./i2s/*.c)
if(CONFIG_RTL87X3EP OR CONFIG_RTL87X3E)
file(GLOB_RECURSE  io_demo_i2s_remove_src  ./i2s/master_dsp_control/i2s_master_dsp_control_demo.c)
list(REMOVE_ITEM io_demo_i2s ${io_demo_i2s_remove_src})
endif()

if(CONFIG_RTL87X3E OR CONFIG_RTL87X3D)
file(GLOB_RECURSE  io_demo_keyscan_active     ./keyscan/active/keyscan_demo.c)
file(GLOB_RECURSE  io_demo_keyscan_dlps     ./keyscan/dlps/keyscan_demo_dlps.c)
file(GLOB_RECURSE  io_demo_adc_dma     ./gdma/adc_dma/*.c)
file(GLOB_RECURSE  io_demo_gpio_dma     ./gdma/multiblock_tim_gpio/*.c)
endif()

if(CONFIG_RTL87X3E)
file(GLOB_RECURSE  io_demo_captouch  ./captouch/*.c)
endif()

if(CONFIG_RTL87X3EP)
file(GLOB_RECURSE  io_demo_keyscan_sw_keyscan     ./keyscan/sw_keyscan/sw_keyscan_demo.c)
file(GLOB_RECURSE  io_demo_canbus  ./canbus/*.c)
endif()

file(GLOB_RECURSE  io_demo_i2c_dma     ./gdma/i2c_dma/*.c)
file(GLOB_RECURSE  io_demo_multiblock     ./gdma/multiblock/*.c)
file(GLOB_RECURSE  io_demo_memtomem     ./gdma/memtomem/*.c)
file(GLOB_RECURSE  io_demo_scatter_gather     ./gdma/scatter_gather/*.c)
file(GLOB_RECURSE  io_demo_spi_dma     ./gdma/spi_dma/*.c)
file(GLOB_RECURSE  io_demo_uart_idle_rx     ./gdma/uart_idle_rx/*.c)
file(GLOB_RECURSE  io_demo_uart_tx     ./gdma/uart_tx/*.c)

target_sources(ioDemo
               PRIVATE ${io_demo_mian}
               PRIVATE ${io_demo_adc}
               PRIVATE ${io_demo_dlps}
               PRIVATE ${io_demo_gpio}
               PRIVATE ${io_demo_i2c}
               PRIVATE ${io_demo_ir}
               PRIVATE ${io_demo_led}
               PRIVATE ${io_demo_lpc}
               PRIVATE ${io_demo_qdec}
               PRIVATE ${io_demo_sdio}
               PRIVATE ${io_demo_tim}
               PRIVATE ${io_demo_uart}
               PRIVATE ${io_demo_rtc}
               PRIVATE ${io_demo_spi}
               PRIVATE ${io_demo_i2s}
               PRIVATE ${io_demo_i2c_dma}
               PRIVATE ${io_demo_multiblock}
               PRIVATE ${io_demo_memtomem}
               PRIVATE ${io_demo_scatter_gather}
               PRIVATE ${io_demo_spi_dma}
               PRIVATE ${io_demo_uart_idle_rx}
               PRIVATE ${io_demo_uart_tx})
if(CONFIG_RTL87X3E)
target_sources(ioDemo
               PRIVATE ${io_demo_captouch})
endif()
if(CONFIG_RTL87X3E OR CONFIG_RTL87X3D)
target_sources(ioDemo
               PRIVATE ${io_demo_keyscan_active}
               PRIVATE ${io_demo_keyscan_dlps}
               PRIVATE ${io_demo_adc_dma}
               PRIVATE ${io_demo_gpio_dma})
endif()
if(CONFIG_RTL87X3EP)
target_sources(ioDemo
               PRIVATE ${io_demo_keyscan_sw_keyscan}
               PRIVATE ${io_demo_canbus})
endif()

HEADER_DIRECTORIES(io_demo_app_internal_headers ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(ioDemo PRIVATE ${io_demo_app_internal_headers})

