@echo off
set flash_bank_path=%1
set flash_bank_num=%2
set ic_type=%3
set target=%4

cmd.exe /c copy ..\..\..\..\bin\%ic_type%\flash_map_config\%flash_bank_path%\flash_%flash_bank_path%\flash_map.h ..\..\..\..\bin\%ic_type%\flash_map_config\flash_map.h


 copy ..\..\..\..\bin\rtl87x3g\upperstack_stamp\%flash_bank_path%\upperstack_compile_stamp.h ..\..\..\..\bin\rtl87x3g\upperstack_stamp\upperstack_compile_stamp.h
 copy ..\..\..\..\bin\rtl87x3g\gap_lib\gap_utils.lib ..\..\..\..\bin\rtl87x3g\gap_utils.lib


