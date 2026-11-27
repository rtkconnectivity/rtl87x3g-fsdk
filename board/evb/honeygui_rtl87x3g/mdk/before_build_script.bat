@echo off
set flash_bank_path=%1
set flash_bank_num=%2
set IC_TYPE=%3

cmd.exe /c copy ..\..\..\bin\rtl87x%IC_TYPE%\upperstack_stamp\%flash_bank_path%\upperstack_compile_stamp.h ..\..\..\bin\rtl87x%IC_TYPE%\upperstack_stamp\upperstack_compile_stamp.h
copy ..\..\..\bin\rtl87x%IC_TYPE%\gap_lib\gap_utils_%flash_bank_path%.lib ..\..\..\bin\rtl87x%IC_TYPE%\gap_utils.lib
cmd.exe /c copy ..\..\..\bin\rtl87x%IC_TYPE%\flash_map_config\watch_flash_32M\flash_map.h ..\..\..\bin\rtl87x%IC_TYPE%\flash_map_config\flash_map.h