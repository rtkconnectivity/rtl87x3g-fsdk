#
# Copyright (c) 2026, Realtek Semiconductor Corporation
#
# SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
#

message(STATUS "[library] start to add uncompiled library")

if(CONFIG_RTL87X3G_ACUT)
set(romLib_path "${CMAKE_CURRENT_SOURCE_DIR}/../rtl87x3g_acut/lib_gcc")
else()
set(romLib_path "${CMAKE_CURRENT_SOURCE_DIR}/lib_gcc")
endif()

#FOR ROM LIB
find_library(
    lib_rom
    NAMES librom.a
    PATHS ${romLib_path}
    PATH_SUFFIXES lib
    NO_DEFAULT_PATH
)

set(lib_rom  ${lib_rom} CACHE INTERNAL "for rom lib link")
message("rom lib path: ${lib_rom}")
add_library(romLib INTERFACE "")
#target_include_directories(romLib INTERFACE ./rom)

#FOR UPPERSTACK LIB
find_library(
    lib_upperstack
    NAMES libupperstack_4M.a
    PATHS ${romLib_path}
    PATH_SUFFIXES lib
    NO_DEFAULT_PATH
)
# find_library(lib_upperstack_4M NAME upperstack_4M.a
							   # PATH  ./gcc_lib
			# )
set(lib_upperstack  ${lib_upperstack} CACHE INTERNAL "for upperstack lib link")
message("upperstack lib path: ${lib_upperstack}")

add_library(upperstackLib INTERFACE "")
#target_include_directories(upperstackLib INTERFACE ./rom)
if(CONFIG_RTL87X3G_ACUT)
	target_include_directories(upperstackLib INTERFACE ../rtl87x3g_acut/upperstack_stamp)
else()
	target_include_directories(upperstackLib INTERFACE ./upperstack_stamp)
endif()

#FOR GAP LIB
find_library(
    lib_gap
    NAMES libgap_4M.a
    PATHS ${CMAKE_CURRENT_SOURCE_DIR}/lib_gcc
    PATH_SUFFIXES lib
    NO_DEFAULT_PATH
)
# find_library(lib_gap_4M NAME gap_4M.a
						# PATH  ./gcc_lib
			# )
set(lib_gap  ${lib_gap} CACHE INTERNAL "for gap lib link")
message("gap lib path: ${lib_gap}")
add_library(gapLib INTERFACE "")

#to decide weather lib to compile or only to link
if(NOT compile_lib_only)
	if(CONFIG_REALTEK_HAL)
		find_exist_library(halLib ${CONFIG_REALTEK_HAL_TARGET_NAME} ${CMAKE_CURRENT_SOURCE_DIR}/lib_gcc ${CONFIG_REALTEK_HAL})
	endif()
	
	if(CONFIG_REALTEK_BLE_AUDIO)
		find_exist_library(bleAudioLib ${CONFIG_REALTEK_BLE_AUDIO_TARGET_NAME} ${CMAKE_CURRENT_SOURCE_DIR}/lib_gcc ${CONFIG_REALTEK_BLE_AUDIO})
	endif()
	
	if(CONFIG_REALTEK_BLE_MGR)
		find_exist_library(bleMgrLib ${CONFIG_REALTEK_BLE_MGR_TARGET_NAME} ${CMAKE_CURRENT_SOURCE_DIR}/lib_gcc ${CONFIG_REALTEK_BLE_MGR})
	endif()
	
	if(CONFIG_REALTEK_BTM)
		find_exist_library(btmLib ${CONFIG_REALTEK_BTM_TARGET_NAME} ${CMAKE_CURRENT_SOURCE_DIR}/lib_gcc ${CONFIG_REALTEK_BTM})
	endif()
	
	if(CONFIG_REALTEK_AM_AUDIO)
		find_exist_library(audioLib ${CONFIG_REALTEK_AM_AUDIO_TARGET_NAME} ${CMAKE_CURRENT_SOURCE_DIR}/lib_gcc ${CONFIG_REALTEK_AM_AUDIO})
	endif()
	
	if(CONFIG_REALTEK_CONSOLE)
		find_exist_library(consoleLib ${CONFIG_REALTEK_CONSOLE_TARGET_NAME} ${CMAKE_CURRENT_SOURCE_DIR}/lib_gcc ${CONFIG_REALTEK_CONSOLE})
	endif()
	
	if(CONFIG_REALTEK_REMOTE)
		find_exist_library(remoteLib  ${CONFIG_REALTEK_REMOTE_TARGET_NAME} ${CMAKE_CURRENT_SOURCE_DIR}/lib_gcc ${CONFIG_REALTEK_REMOTE})
	endif()
	
	if(CONFIG_REALTEK_SYSM)
		find_exist_library(sysmLib ${CONFIG_REALTEK_SYSM_TARGET_NAME} ${CMAKE_CURRENT_SOURCE_DIR}/lib_gcc ${CONFIG_REALTEK_SYSM})
	endif()
	
	if(CONFIG_REALTEK_GFPS)
		find_exist_library(gfpsLib ${CONFIG_REALTEK_GFPS_TARGET_NAME} ${CMAKE_CURRENT_SOURCE_DIR}/lib_gcc ${CONFIG_REALTEK_GFPS})
	endif()
	
	if(CONFIG_REALTEK_FILESYSTEM)
		find_exist_library(filesystemLib ${CONFIG_REALTEK_FILESYSTEM_TARGET_NAME} ${CMAKE_CURRENT_SOURCE_DIR}/lib_gcc ${CONFIG_REALTEK_FILESYSTEM})
	endif()
	
	if(CONFIG_REALTEK_SD)
		find_exist_library(sdLib ${CONFIG_REALTEK_SD_TARGET_NAME} ${CMAKE_CURRENT_SOURCE_DIR}/lib_gcc ${CONFIG_REALTEK_SD})
	endif()

	find_exist_library(malluesLib libmallues ${CMAKE_CURRENT_SOURCE_DIR}/lib_gcc true)

else()
	find_exist_library(halLib CONFIG_REALTEK_HAL_TARGET_NAME ${CMAKE_CURRENT_SOURCE_DIR}/lib_gcc ${CONFIG_REALTEK_HAL})
	find_exist_library(bleAudioLib CONFIG_REALTEK_BLE_AUDIO_TARGET_NAME ${CMAKE_CURRENT_SOURCE_DIR}/lib_gcc ${CONFIG_REALTEK_BLE_AUDIO})
	find_exist_library(bleMgrLib CONFIG_REALTEK_BLE_MGR_TARGET_NAME ${CMAKE_CURRENT_SOURCE_DIR}/lib_gcc ${CONFIG_REALTEK_BLE_MGR})
	find_exist_library(btmLib CONFIG_REALTEK_BTM_TARGET_NAME ${CMAKE_CURRENT_SOURCE_DIR}/lib_gcc ${CONFIG_REALTEK_BTM})
	find_exist_library(audioLib CONFIG_REALTEK_AM_AUDIO_TARGET_NAME ${CMAKE_CURRENT_SOURCE_DIR}/lib_gcc ${CONFIG_REALTEK_AM_AUDIO})
	find_exist_library(consoleLib CONFIG_REALTEK_CONSOLE_TARGET_NAME ${CMAKE_CURRENT_SOURCE_DIR}/lib_gcc ${CONFIG_REALTEK_CONSOLE})
	find_exist_library(remoteLib  CONFIG_REALTEK_REMOTE_TARGET_NAME ${CMAKE_CURRENT_SOURCE_DIR}/lib_gcc ${CONFIG_REALTEK_REMOTE})
	find_exist_library(sysmLib CONFIG_REALTEK_SYSM_TARGET_NAME ${CMAKE_CURRENT_SOURCE_DIR}/lib_gcc ${CONFIG_REALTEK_SYSM})
	find_exist_library(gfpsLib CONFIG_REALTEK_GFPS_TARGET_NAME ${CMAKE_CURRENT_SOURCE_DIR}/lib_gcc ${CONFIG_REALTEK_GFPS})
	find_exist_library(filesystemLib CONFIG_REALTEK_FILESYSTEM_TARGET_NAME ${CMAKE_CURRENT_SOURCE_DIR}/lib_gcc ${CONFIG_REALTEK_FILESYSTEM})
	find_exist_library(sdLib CONFIG_REALTEK_SD_TARGET_NAME ${CMAKE_CURRENT_SOURCE_DIR}/lib_gcc ${CONFIG_REALTEK_SD})
	find_exist_library(malleus libmallues ${CMAKE_CURRENT_SOURCE_DIR}/lib_gcc ${CONFIG_REALTEK_MALLEUS})
endif()

message(STATUS "[library] add library done")