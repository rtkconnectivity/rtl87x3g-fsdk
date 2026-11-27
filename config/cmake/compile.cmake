#
# Copyright (c) 2026, Realtek Semiconductor Corporation
#
# SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
#
#build module
set(CMAKE_C_COMPILER arm-none-eabi-gcc)
set(CMAKE_CXX_COMPILER arm-none-eabi-g++)
set(CMAKE_ASM_COMPILER arm-none-eabi-as)
set(CMAKE_C_COMPILER_AR arm-none-eabi-ar)
set(CMAKE_OBJDUMP arm-none-eabi-objdump)
set(CMAKE_OBJCOPY arm-none-eabi-objcopy)
set(CMAKE_STATIC_LIBRARY_PREFIX "")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_SYSTEM_PROCESSOR arm)
set(CMAKE_EXECUTABLE_SUFFIX ".elf")

if(CONFIG_RTL87X3D)
	set(mcpu_arch "-mcpu=cortex-m4")
	set(mfpu_arch "-mfpu=fpv4-sp-d16")
	set(mfloat_arch "-mfloat-abi=hard")
	set(march_arch "")
	add_compile_options(
						-w
						-g0
						-Os
						-mcpu=cortex-m4
						-mfpu=fpv4-sp-d16
						-mfloat-abi=hard
						-mthumb -Wall
						-Wno-parentheses
						-Wno-unused-variable
						-Wno-return-type
						-Wno-address-of-packed-member
						-fdata-sections
						-ffunction-sections
						-std=gnu99
						-fstack-usage
						-fno-delete-null-pointer-checks
						-fshort-wchar)
elseif(CONFIG_RTL87X3EP)
	set(mcpu_arch "")
	set(mfpu_arch "-mfpu=fpv5-sp-d16")
	set(mfloat_arch "-mfloat-abi=hard")
	set(march_arch "-march=armv8-m.main+fp")
	add_compile_options(
						-w
						-g0
						-Os
						-march=armv8-m.main+fp
					    -mfloat-abi=hard
						-mfpu=fpv5-sp-d16
						-mthumb -Wall
						-Wno-parentheses
						-Wno-unused-variable
						-Wno-return-type
						-Wno-address-of-packed-member
						-Wno-unknown-pragmas
						-Wno-format-truncation
						-Wno-format
						-Wno-missing-braces
						-fdata-sections
						-ffunction-sections
						-std=gnu99
						-fstack-usage
						-fno-delete-null-pointer-checks
						-fshort-wchar)
					
elseif(CONFIG_RTL87X3E)
	set(mcpu_arch "-mcpu=cortex-m3")
	set(mfpu_arch "-mfloat-abi=soft")
	set(mfloat_arch "")
	set(march_arch "-march=armv7-m")
	add_compile_options(
						-w
						-g0
						-Os
						-march=armv7-m
						-mcpu=cortex-m3
						-mfloat-abi=soft
						-mthumb -Wall
						-Wno-parentheses
						-Wno-unused-variable
						-Wno-return-type
						-Wno-address-of-packed-member
						-Wno-unknown-pragmas
						-Wno-format-truncation
						-Wno-format
						-Wno-missing-braces
						-fdata-sections
						-ffunction-sections
						-std=gnu99
						-fstack-usage
						-fno-delete-null-pointer-checks
						-fshort-wchar)

elseif(CONFIG_RTL87X3G)
	set(mcpu_arch "-mcpu=cortex-m55" CACHE STRING "CPU architecture")
	set(mfpu_arch "-mfpu=fpv5-d16" CACHE STRING "FPU architecture")
	set(mfloat_arch "-mfloat-abi=hard" CACHE STRING "Float ABI")
	set(march_arch "-march=armv8.1-m.main+dsp+mve+fp.dp" CACHE STRING "Architecture")
	add_compile_options(
						-w
						-g0
						-Os
						-march=armv8.1-m.main+dsp+mve+fp.dp
						-mcpu=cortex-m55
					    -mabi=aapcs 
						-mfloat-abi=hard
						-mfpu=fpv5-d16
						-mthumb 
						-Wall
						-Wno-parentheses
						-Wno-unused-variable
						-Wno-return-type
						-Wno-address-of-packed-member
						-Wno-unknown-pragmas
						-Wno-format-truncation
						-Wno-format
						-Wno-missing-braces
						-fdata-sections
						-ffunction-sections
						# GCC's if-conversion2 pass materialises conditional VFP
						# instructions that the Thumb-2 IT-block encoder rejects
						# ("incorrect condition in IT block" / "thumb conditional
						# instruction should be in IT block") on armv8.1-m with
						# hard float. Hit by lvgl's lv_sprintf_builtin.c.
						-fno-if-conversion2
						-std=gnu99
						-fstack-usage
						-fno-delete-null-pointer-checks)

endif()

add_link_options(-Wl,--no-wchar-size-warning)