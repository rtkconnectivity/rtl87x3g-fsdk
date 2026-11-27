#include "../mem_config.h"
#include "flash_map.h"
#include "config.h"
/* Entry Point */
ENTRY(Reset_Handler)

#if (CONFIG_REALTEK_COMPILE_BANK0 == 1)
#define APP_FLASH_ADDR                    BANK0_APP_ADDR
#define APP_FLASH_SIZE                    BANK0_APP_SIZE
#else
#define APP_FLASH_ADDR                    BANK1_APP_ADDR
#define APP_FLASH_SIZE                    BANK1_APP_SIZE
#endif

MEMORY
{

APP_FLASH (r)   : ORIGIN = APP_FLASH_ADDR, LENGTH = APP_FLASH_SIZE
APP_GLOBAL_DATA (rw) : ORIGIN = APP_GLOBAL_ADDR, LENGTH = APP_GLOBAL_SIZE
SHARE_RAM_DATA(rw) : ORIGIN = DSP_SHM_ADDR, LENGTH = DSP_SHM_SIZE
RAM_TEXT(r) : ORIGIN = APP_RAM_TEXT_ADDR, LENGTH = APP_RAM_TEXT_SIZE
APP_TRACE (r): ORIGIN = 0xE0640000, LENGTH = 0x400000

}
  /** (.start_entry)*/
/* Define output sections */
SECTIONS
{
    . = APP_FLASH_ADDR;
    dashboard.bin APP_FLASH_ADDR :
    {
        __image_base__ = .;
        KEEP(* (.flash.header))
    }AT > APP_FLASH

    FLASH_TEXT :
    {
      /* build startup_rtl87x3e_gcc.o(RESET)*/
      *.s.obj(RESET)

      /* Reset_Handler lives in .image_entry (see IMG_HEADER_SECTION in
         startup_rtl87x3g.c). Without this KEEP the section becomes an orphan
         and the reset vector ends up outside the flash window. */
      KEEP(*(.image_entry))

      KEEP(* (+RO))
      * (.isr.text)
      *(.text*)
      . = ALIGN(4);
      *(.rodata*)
      . = ALIGN(4);
      KEEP (*(.init))
      KEEP (*(.fini))
    __flash_start_load_addr__ = LOADADDR(FLASH_TEXT);
    __flash_start_exe_addr__ = ADDR(FLASH_TEXT);
    }AT > APP_FLASH

    /* Exception handling tables have to live next to .text: leaving them as
       orphans lets the linker place them in the RAM regions, which makes the
       31-bit .ARM.exidx -> .text relocation overflow. */
    .ARM.extab : { *(.ARM.extab* .gnu.linkonce.armextab.*) } > APP_FLASH
    .ARM :
    {
      __exidx_start = .;
      *(.ARM.exidx*)
      __exidx_end = .;
    } > APP_FLASH

    /* HoneyGUI's RT-Thread style init table. GUI_INIT_*_EXPORT() puts a
       function pointer in ".honeygui$init<level>", and gui_components_init()
       walks from the ".honeygui$init0" sentinel to the ".honeygui$initZ" one
       (both defined in gui_components_init.c, inside the same section range).
       The sections must be kept (otherwise --gc-sections drops them, since
       nothing references the entries directly) and sorted by name so the
       levels run 0,1..7,Z in order. Missing this is why app_init() never ran. */
    .honeygui_init :
    {
        KEEP(*(SORT(.honeygui$init*)))
    } > APP_FLASH

    /* C++ / __attribute__((constructor)) initialisers, as in the transceiver
       link script. Without these they become orphans placed outside flash. */
    .preinit_array (READONLY) :
    {
      PROVIDE_HIDDEN (__preinit_array_start = .);
      KEEP (*(.preinit_array*))
      PROVIDE_HIDDEN (__preinit_array_end = .);
    } > APP_FLASH

    .init_array (READONLY) :
    {
      _init_array = .;
        KEEP(*(SORT(.init_array.*)))
        KEEP(*(.init_array*))
      _einit_array = .;
    } > APP_FLASH

    .fini_array (READONLY) :
    {
      PROVIDE_HIDDEN (__fini_array_start = .);
      KEEP (*(SORT(.fini_array.*)))
      KEEP (*(.fini_array*))
      PROVIDE_HIDDEN (__fini_array_end = .);
    } > APP_FLASH

    RAM_VECTOR_TABLE 0x280000:
    {
        __ram_vector_table_start__ = .;
        KEEP(*(VECTOR))
        __ram_vector_table_end__ = .;
    }AT > APP_FLASH

    __ram_vector_load_ad__ = LOADADDR(RAM_VECTOR_TABLE);
    __ram_vector_table_length__ = __ram_vector_table_end__ - __ram_vector_table_start__;

    RAM_GLOBAL_DATA_SECTION :
    {
        . = ALIGN(4);
        __ram_dataon_rw_start__ = .;
        *(.data*)
        . = ALIGN(4);
        __ram_dataon_rw_end__ = .;

        . = ALIGN(4);
        __ram_dataon_zi_start__ = .;
        *(.bss*)
        . = ALIGN(4);
        __ram_dataon_zi_end__ = .;
        PROVIDE(end = .);
    }> APP_GLOBAL_DATA AT > APP_FLASH
    __ram_rw_load_addr__ = LOADADDR(RAM_GLOBAL_DATA_SECTION);
    __ram_rw_dst_addr__ = ADDR(RAM_GLOBAL_DATA_SECTION);
    __ram_dataon_rw_length__ = __ram_dataon_rw_end__ - __ram_dataon_rw_start__;
    __ram_dataon_zi_length__ = __ram_dataon_zi_end__ - __ram_dataon_zi_start__;
    __ram_global_data_length__ = __ram_dataon_zi_end__ - __ram_dataon_rw_start__;

    SHARE_RAM_DATA_SECTION :
    {
        __share_ram_data_start_addr__ = .;
        * (.shm.data)
        __share_ram_data_end_addr__ = .;
    }> SHARE_RAM_DATA AT > APP_FLASH
    __share_ram_code_length__ = __share_ram_data_end_addr__ - __share_ram_data_start_addr__;
    __share_ram_load_addr__ = LOADADDR(SHARE_RAM_DATA_SECTION);
    __share_ram_dst_addr__ = ADDR(SHARE_RAM_DATA_SECTION);

    RAM_TEXT_SECTION :
    {
        __ram_code_start_addr__ = .;
        * (.ram_text)
        __ram_code_end_addr__ = .;
    }>RAM_TEXT AT > APP_FLASH
    __ram_code_load_addr__ = LOADADDR(RAM_TEXT_SECTION);
    __ram_code_exe_addr__ = ADDR(RAM_TEXT_SECTION);
    __ram_code_length__ = __ram_code_end_addr__ - __ram_code_start_addr__;

    __image_size__ = __ram_code_load_addr__ + __ram_code_length__ - __image_base__;

    app.trace 0xE0640000:
    {
        *(.TRACE*)
    }>APP_TRACE

}
