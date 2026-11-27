echo off

set FROMELF_EXE=%1
set AXF_FILE=%2
set TARGET_NAME=%3
set TARGET_BANK=%4
set TARGET_DIR=%5
set IC_TYPE=%6

set TARGET_MAP_PATH=Listings
set TARGET_OBJ_PATH=Objects

set FLASH_MAP_INI=..\..\..\..\bin\%IC_TYPE%\flash_map_config\16M\flash_16M\flash_map.ini
set FLASH_MAP_H=..\..\..\..\bin\%IC_TYPE%\flash_map_config\16M\flash_16M\flash_map.h
set HEX_IMAGE=honeygui.hex
set MP_INI=mp.ini
set AES_KEY=..\..\..\..\tool\Gadgets\aes_key.bin
set RTK_RSA=..\..\..\..\tool\Gadgets\default_rsa_key.pem
set RTK_ECDSA=..\..\..\..\tool\Gadgets\ecdsa_key.pem
set BUILD_DEBUG_TABLE=..\..\..\..\tool\Gadgets\build_debug_table_tool\build_debug_table.exe

set PREPEND_HEADER=..\..\..\..\tool\Gadgets\prepend_header.exe
rem set MD5=..\..\..\tool\Gadgets\md5_generate.sh
set MD5=..\..\..\..\tool\Gadgets\md5.exe
set BIN2HEX=..\..\..\..\tool\Gadgets\bin2hex.bat
set SREC_CAT=..\..\..\..\tool\Gadgets\srec_cat.exe

rd /s /q "bin\"
mkdir "bin\"

rem generate bin and disasm from axf
%FROMELF_EXE%  --bin -o "bin/" %AXF_FILE%
REM ---------------------------------------------
REM Optional: Generate a disassembly file for debugging.
REM To enable, remove the "::" at the beginning of the command.
REM Note: The "--interleave=source" flag interleaves source code with disassembled code.
REM This helps in correlating the source with its machine code, but the file will
REM contain your source code. Make sure to protect its confidentiality.
REM ---------------------------------------------
::%FROMELF_EXE%  -acd --interleave=source --cpu=8.1-M.Main.mve -o "bin\\%TARGET_NAME%.disasm" %AXF_FILE%

rem generate MP bin for bank0

"%PREPEND_HEADER%"  /app_code "bin\\%TARGET_NAME%.bin"
REM "%PREPEND_HEADER%" /aes_key "%AES_KEY%" /app_code "bin\\%TARGET_NAME%.bin"
REM "%PREPEND_HEADER%" /rsa "%RTK_RSA%" /app_code "bin\\%TARGET_NAME%.bin"
"%PREPEND_HEADER%" /ecdsa "%RTK_ECDSA%" /app_code "bin\\%TARGET_NAME%.bin"

"%PREPEND_HEADER%" /mp_ini %MP_INI% /app_code "bin\\%TARGET_NAME%.bin"
%MD5% "bin\\%TARGET_NAME%_MP.bin"
if exist "bin\\%TARGET_NAME%_MP.bin" del "bin\\%TARGET_NAME%_MP.bin"

copy "%TARGET_OBJ_PATH%\%TARGET_NAME%.htm" "bin\\%TARGET_NAME%.htm"
copy "%TARGET_MAP_PATH%\%TARGET_NAME%.map" "bin\\%TARGET_NAME%.map"

%BUILD_DEBUG_TABLE% --debug_dir "bin" --out_dir "bin"

REM generate hex for keil download
:: Get Bank0 & Bank1 App start address
for /f "tokens=2,3" %%i in (%FLASH_MAP_H%) do (
    if %%i==BANK0_APP_ADDR set BANK0_APP_ADDR_CFG=%%j
    if %%i==BANK1_APP_ADDR set BANK1_APP_ADDR_CFG=%%j
)

:: Select right app address for bank
if %TARGET_BANK% == bank1 (
    set APP_ADDR_CFG=%BANK1_APP_ADDR_CFG%
) else (
    set APP_ADDR_CFG=%BANK0_APP_ADDR_CFG%
)

:: Convert image from binary to Intel HEX format
%SREC_CAT% "bin\\%TARGET_NAME%.bin" -binary -offset %APP_ADDR_CFG% -o "%TARGET_OBJ_PATH%\%HEX_IMAGE%" -intel

echo Output Image for Keil Download: "%TARGET_OBJ_PATH%\%HEX_IMAGE%"
echo Build Bank: %TARGET_BANK%
echo Download Address: %APP_ADDR_CFG%

echo on
