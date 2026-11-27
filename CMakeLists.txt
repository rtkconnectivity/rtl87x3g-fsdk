#
# Copyright (c) 2026, Realtek Semiconductor Corporation
#
# SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
#
cmake_minimum_required (VERSION 3.5)

#include cmake module 
include(./config/cmake/build.cmake)
include(./config/cmake/compile.cmake)
include(./config/cmake/version_generate.cmake)



#for window mingw32 makefile: avoid make error
set(_default_build_in_window OFF)

if (WIN32)
    set(_default_build_in_window ON)
elseif (APPLE)
    set(_default_build_in_window ON)
elseif (UNIX)
    if (CMAKE_SYSTEM_NAME STREQUAL "Linux")
        set(_default_build_in_window OFF)
    else()
        set(_default_build_in_window OFF)
    endif()
endif()

option(BUILD_IN_WINDOW "Build in window on this platform" ${_default_build_in_window})

set(CMAKE_TRY_COMPILE_TARGET_TYPE "STATIC_LIBRARY")
set(CMAKE_SYSTEM_NAME Generic)

project(bumblebeeSDK)

# Pass options via response file to avoid the Windows command line limit
include(./config/cmake/gcc_atfile.cmake)


set(compile_lib ON)
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/../hal)
	set(compile_lib OFF)
	if(${CONFIG_REALTEK_HAL})
		add_subdirectory(../ realtek_hal)
	endif()
endif()

check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/bin)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/board/evb)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/inc)
check_and_add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/src)


foreach(target IN LISTS build_target_list)
	message(STATUS "[Complie info] target: ${target}")
	get_target_property(target_include_dirs ${target} INCLUDE_DIRECTORIES)
	get_target_property(target_srcs ${target} SOURCES)
	foreach(srcs IN LISTS target_srcs)
		message("Source files for ${target}: ${srcs}")
	endforeach()
	message(STATUS "Include for ${target}: ${target_include_dirs}")
endforeach()