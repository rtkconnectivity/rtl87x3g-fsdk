#
# Copyright (c) 2026, Realtek Semiconductor Corporation
#
# SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
#
################build setup#######################
#Get ic info from kconfig/cmake build command
string(REGEX MATCH "RTL8773E" CONFIG_RTL87X3EP "${kconfig_path}")
string(REGEX MATCH "RTL8763E" CONFIG_RTL87X3E "${kconfig_path}")
string(REGEX MATCH "RTL8773D" CONFIG_RTL87X3D "${kconfig_path}")
string(REGEX MATCH "RTL8763G|RTL8773G" CONFIG_RTL87X3G "${kconfig_path}")
string(REGEX MATCH "RTL8763G_ACUT|RTL8773G_ACUT" CONFIG_RTL87X3G_ACUT "${kconfig_path}")
string(REGEX MATCH "RTL8773G_BCUT" CONFIG_RTL87X3G_BCUT "${kconfig_path}")

#Set bank info from kconfig/cmake build command
string(FIND "${kconfig_path}" "_" last_underscore_pos REVERSE)
math(EXPR start_pos "${last_underscore_pos} + 1")
string(SUBSTRING "${kconfig_path}" ${start_pos} -1 build_bank)
message(STATUS "[BUILD] Build bank: ${build_bank}")

#Set lib output directory and ic macro
if(CONFIG_RTL87X3EP)
	set(lib_output_path ${CMAKE_CURRENT_SOURCE_DIR}/bin/rtl87x3ep/lib_gcc)
	add_definitions(-D IC_TYPE_RTL87X3EP)
	set(board "RTL8773E")
elseif(CONFIG_RTL87X3E)
	set(lib_output_path ${CMAKE_CURRENT_SOURCE_DIR}/bin/rtl87x3e/lib_gcc)
	add_definitions(-D IC_TYPE_RTL87X3E)
	set(board "RTL8763E")
    set(CONFIG_REALTEK_MALLEUS ON)
elseif(CONFIG_RTL87X3D)
	set(lib_output_path ${CMAKE_CURRENT_SOURCE_DIR}/bin/rtl87x3d/lib_gcc)
	add_definitions(-D IC_TYPE_RTL87X3D)
    set(board "RTL8773D")
elseif(CONFIG_RTL87X3G_ACUT)
	set(lib_output_path ${CMAKE_CURRENT_SOURCE_DIR}/bin/rtl87x3g_acut/lib_gcc)
	add_definitions(-D IC_TYPE_RTL87X3U_ACUT)
    set(board "RTL8773G")
elseif(CONFIG_RTL87X3G)
	set(lib_output_path ${CMAKE_CURRENT_SOURCE_DIR}/bin/rtl87x3g/lib_gcc)
	add_definitions(-D IC_TYPE_RTL87X3U)
    set(board "RTL8773G")
endif()
message(STATUS "[BUILD] IC type: ${board}")
message(STATUS "[BUILD] Lib output path: ${lib_output_path}")

# Directory name of the per-chip display drivers (ppe / idu / lcdc / bindings).
# Defined here, at the top-level scope, so that every subdirectory (board, mcu,
# sample, ...) sees the same value.
if(CONFIG_RTL87X3G)
	set(DISPLAY_DEVICE_DIR rtl8773g)
else()
	set(DISPLAY_DEVICE_DIR rtl8773e)
endif()
set(lib_output_path_temp_dirt ${lib_output_path}/../temp)
file(MAKE_DIRECTORY ${lib_output_path_temp_dirt})

set(REALTEK_SDK_BASE_PATH "${CMAKE_CURRENT_SOURCE_DIR}")
message(STATUS "[BUILD] Cmake build base path ${REALTEK_SDK_BASE_PATH}")

#Set boot src
set(realtek_start_up_boot_file ${CMAKE_CURRENT_SOURCE_DIR}/src/mcu/rtl87x3/system_rtl87x3.c)
if(CONFIG_RTL87X3EP)
	set(arm_start_up_boot_file ${CMAKE_CURRENT_SOURCE_DIR}/src/mcu/rtl87x3/arm/startup_rtl87x3ep_gcc.s)
elseif(CONFIG_RTL87X3E)
	set(arm_start_up_boot_file ${CMAKE_CURRENT_SOURCE_DIR}/src/mcu/rtl87x3/arm/startup_rtl87x3e_gcc.s)
elseif(CONFIG_RTL87X3D)
	set(arm_start_up_boot_file ${CMAKE_CURRENT_SOURCE_DIR}/src/mcu/rtl87x3/arm/startup_rtl87x3d_gcc.s)
elseif(CONFIG_RTL87X3G)
	set(arm_start_up_boot_file ${CMAKE_CURRENT_SOURCE_DIR}/src/mcu/rtl87x3/arm/startup_rtl87x3g.c)
endif()

#Set image encryption type
if(CONFIG_RTL87X3EP OR CONFIG_RTL87X3G)
	set(encryption_type "ecdsa")
	set(encryption_key  "ecdsa_key.pem")
elseif(CONFIG_RTL87X3E OR CONFIG_RTL87X3D)
	set(encryption_type "rsa")
	set(encryption_key  "default_rsa_key.pem")
endif()
message(STATUS "[BUILD] Encryption type: ${encryption_type}  encryption key: ${encryption_key}")

#Post build tools. They are shipped for Windows (.exe) and Linux, so the app
#CMakeLists only use the variables and stay platform independent.
set(realtek_tool_dir ${REALTEK_SDK_BASE_PATH}/tool/Gadgets)
if(WIN32)
	set(HEX2BIN_TOOL           ${realtek_tool_dir}/gcc_tool/Hex2Bin.exe)
	set(PREPEND_HEADER_TOOL    ${realtek_tool_dir}/gcc_tool/prepend_header.exe)
	set(BUILD_DEBUG_TABLE_TOOL ${realtek_tool_dir}/build_debug_table_tool/build_debug_table.exe)
else()
	set(HEX2BIN_TOOL           ${realtek_tool_dir}/gcc_tool_linux/Hex2Bin)
	set(PREPEND_HEADER_TOOL    ${realtek_tool_dir}/gcc_tool_linux/prepend_header)
	set(BUILD_DEBUG_TABLE_TOOL ${realtek_tool_dir}/gcc_tool_linux/build_debug_table)
endif()
message(STATUS "[BUILD] Hex2Bin: ${HEX2BIN_TOOL}")
message(STATUS "[BUILD] prepend_header: ${PREPEND_HEADER_TOOL}")

#A release package zipped on Windows loses the unix execute bit, restore it so
#the Linux tools and the version script can be run straight from the package
if(NOT WIN32 AND CMAKE_VERSION VERSION_GREATER_EQUAL 3.19)
	foreach(_tool ${HEX2BIN_TOOL} ${PREPEND_HEADER_TOOL} ${BUILD_DEBUG_TABLE_TOOL}
	              ${realtek_tool_dir}/version_generation/GitGenerateVersion.sh)
		if(EXISTS ${_tool})
			file(CHMOD ${_tool} PERMISSIONS
			     OWNER_READ OWNER_WRITE OWNER_EXECUTE
			     GROUP_READ GROUP_EXECUTE
			     WORLD_READ WORLD_EXECUTE)
		endif()
	endforeach()
endif()

################Kconfig setup#######################
#Prebuild scripts for kconconfig
#Set up kconfig parameters
string(REGEX REPLACE "\\\\" "/" kconfig_path ${kconfig_path})
string(REGEX REPLACE "/defconfig.*" "" app_path ${kconfig_path})
string(REGEX REPLACE "${app_path}/defconfig." "" bin_output_path ${kconfig_path})
set(gen_dir ${CMAKE_CURRENT_BINARY_DIR}/include/generated)
file(MAKE_DIRECTORY ${gen_dir})

if(${compile_lib_only})
set(general_kconfig_path ${CMAKE_CURRENT_SOURCE_DIR}/Kconfig)
message(STATUS "[BUILD] Compile or APP: compile lib")
else()
message(STATUS "[BUILD] Compile or APP: APP")
get_filename_component(general_kconfig_path "${app_path}/../Kconfig" ABSOLUTE BASE_DIR "${REALTEK_SDK_BASE_PATH}")
endif()

find_program(Python_EXECUTABLE python NO_CMAKE_FIND_ROOTO_PATH)
set(Python_ARGS "${CMAKE_CURRENT_SOURCE_DIR}/tool/Gadgets/gcc_tool/kconfig.py ${general_kconfig_path} ${gen_dir}/.config ${gen_dir}/config.h ${gen_dir}/config.cmake ${gen_dir}/sourcelist.txt ${kconfig_path} --board ${board}")
STRING(REPLACE " " ";" Python_ARGS ${Python_ARGS})
message(STATUS "[KCONFIG] Python_EXECUTABLE: ${Python_EXECUTABLE}")
message(STATUS "[KCONFIG] Python_ARGS: ${Python_ARGS}")
execute_process(
  COMMAND ${Python_EXECUTABLE} ${Python_ARGS}
  WORKING_DIRECTORY ${REALTEK_SDK_BASE_PATH}
)
include(${gen_dir}/config.cmake)

#Set config.h path
set(kconfig_header_dir_path "${gen_dir}")
message(STATUS "[KCONFIG] Kconfig path:${kconfig_path}")
include_directories(${CONFIG_REALTEK_FLASH_MAP_PATH})
message(STATUS "[BUILD] Flash map path: ${CONFIG_REALTEK_FLASH_MAP_PATH}")

#Flash map for app
set(CURRENT_FLASH_MAP_FULL_PATH "${REALTEK_SDK_BASE_PATH}/${CONFIG_REALTEK_FLASH_MAP_PATH}")
include_directories("${CURRENT_FLASH_MAP_FULL_PATH}")
message(STATUS "[BUILD] Flash map full path: ${CURRENT_FLASH_MAP_FULL_PATH}")


################function and macro#######################
MACRO(HEADER_DIRECTORIES return_list search_dict)
    FILE(GLOB_RECURSE new_list ${search_dict}/*.h)
    SET(dir_list "")
    FOREACH(file_path ${new_list})
        GET_FILENAME_COMPONENT(dir_path ${file_path} PATH)
        SET(dir_list ${dir_list} ${dir_path})
    ENDFOREACH()
    LIST(REMOVE_DUPLICATES dir_list)
    SET(${return_list} ${dir_list})
ENDMACRO()

MACRO(set_library_flag LIBRARY_NAME LIBRARY_PATH IS_COMPILE)
	get_filename_component(_lib_path "${LIBRARY_PATH}" ABSOLUTE)
	if(EXISTS ${_lib_path})
		if(${IS_COMPILE})
			# The library sources live outside the SDK package (only the prebuilt
			# .a is shipped), so build from source only when ../hal is present.
			if(NOT IS_CHECK_FLOW AND EXISTS ${REALTEK_SDK_BASE_PATH}/../hal)
				set(_real_lib ON)
			else()
				set(_real_lib OFF)
			endif()
		else()
			set(_real_lib OFF)
		endif()
	else()
		set(_real_lib OFF)
	endif()
	if(_real_lib)
		set(${LIBRARY_NAME}_exist ON )
		set(${LIBRARY_NAME}_private_type PRIVATE)
		set(${LIBRARY_NAME}_public_type PUBLIC )
	else()
		set(${LIBRARY_NAME}_exist OFF )
		set(${LIBRARY_NAME}_private_type INTERFACE)
		set(${LIBRARY_NAME}_public_type INTERFACE )
                if(NOT "${LIBRARY_NAME}" STREQUAL "mbedtlsLib" AND
                   NOT "${LIBRARY_NAME}" STREQUAL "lwipLib")
                    add_library(${LIBRARY_NAME} INTERFACE "")
				else()
					set(${LIBRARY_NAME}_private_type PRIVATE)
					set(${LIBRARY_NAME}_public_type PUBLIC )
                endif()
	endif()
ENDMACRO()

MACRO(find_exist_library TARGET_NAME LIBRARY_NAME LIBRARY_PATH IS_LINK)
#avoid cmake compile error
	if(${IS_LINK})
		find_library(
		${TARGET_NAME}_link
		NAMES ${LIBRARY_NAME}.a
		PATHS ${LIBRARY_PATH}
		PATH_SUFFIXES lib
		NO_DEFAULT_PATH)
		set(${TARGET_NAME}_link ${TARGET_NAME})
		message("${TARGET_NAME} is linked name:${TARGET_NAME}_link ${${TARGET_NAME}_link}")
	else()
		set(${TARGET_NAME}_link ${TARGET_NAME})
		message("${TARGET_NAME} is not linked name:${TARGET_NAME}_link")
	endif()
ENDMACRO()

MACRO(check_and_add_subdirectory  DIRECTORY_PATH)
	if(EXISTS ${DIRECTORY_PATH})
		add_subdirectory(${DIRECTORY_PATH})
	endif()
ENDMACRO()

macro(add_subdirectory_ifdef var dir)
  if(DEFINED ${var})
    add_subdirectory(${dir})
  endif()
endmacro()

FUNCTION(register_build_target target)
	set(build_target_list ${build_target_list} CACHE ${target})
ENDFUNCTION()

#preprocess app.ld, then set the output as app link option
MACRO(generate_ldscript ld_path TARGET_NAME)
    get_target_property(app_includes ${TARGET_NAME} INCLUDE_DIRECTORIES)
    add_custom_command(
        TARGET ${TARGET_NAME} PRE_LINK
        COMMAND ${CMAKE_C_COMPILER} -E -P -x c -iquote "${kconfig_header_dir_path}"
          -iquote "${CURRENT_FLASH_MAP_FULL_PATH}" ${ld_path} -o ${CMAKE_CURRENT_BINARY_DIR}/app.ld
            COMMENT "Generating link script"
            )
        target_link_options(${TARGET_NAME} PRIVATE
            -T ${CMAKE_CURRENT_BINARY_DIR}/app.ld
            )
ENDMACRO()

################Build target set up#######################
#avoid unset variable build error for cmake when  macro set_library_flag and check_and_target_include_directories was called
set(lib_target_list "HAL;USB;BLE_AUDIO;BLE_MGR;ENGAGE;BTM;AM_AUDIO;CONSOLE;REMOTE;SYSM;GFPS;FILESYSTEM;SD;USB_HAL;MALLEUS;LWIP;MBEDTLS")
set(build_target_list "" CACHE INTERNAL "build target list")
FOREACH(target IN LISTS lib_target_list)
	if(NOT CONFIG_REALTEK_${target})
		set(CONFIG_REALTEK_${target} OFF)
	endif()
endforeach()

set_library_flag(halLib ${REALTEK_SDK_BASE_PATH}/../hal ${CONFIG_REALTEK_HAL})
set_library_flag(bleAudioLib ${REALTEK_SDK_BASE_PATH}/board/evb/ble_audio_lib ${CONFIG_REALTEK_BLE_AUDIO})
set_library_flag(bleMgrLib ${REALTEK_SDK_BASE_PATH}/board/evb/ble_mgr_lib ${CONFIG_REALTEK_BLE_MGR})
set_library_flag(engageLib ${REALTEK_SDK_BASE_PATH}/board/evb/engage_lib ${CONFIG_REALTEK_ENGAGE})
set_library_flag(audioLib ${REALTEK_SDK_BASE_PATH}/board/evb/framework/audio ${CONFIG_REALTEK_AM_AUDIO})
set_library_flag(btmLib ${REALTEK_SDK_BASE_PATH}/board/evb/framework/btm ${CONFIG_REALTEK_BTM})
set_library_flag(consoleLib ${REALTEK_SDK_BASE_PATH}/board/evb/framework/console ${CONFIG_REALTEK_CONSOLE})
set_library_flag(remoteLib ${REALTEK_SDK_BASE_PATH}/board/evb/framework/remote ${CONFIG_REALTEK_REMOTE})
set_library_flag(sysmLib ${REALTEK_SDK_BASE_PATH}/board/evb/framework/sysm ${CONFIG_REALTEK_SYSM})
set_library_flag(gfpsLib ${REALTEK_SDK_BASE_PATH}/board/evb/gfps_lib ${CONFIG_REALTEK_GFPS} )
set_library_flag(filesystemLib ${REALTEK_SDK_BASE_PATH}/board/evb/filesystem_lib ${CONFIG_REALTEK_FILESYSTEM})
set_library_flag(sdLib ${REALTEK_SDK_BASE_PATH}/board/evb/sd_lib ${CONFIG_REALTEK_SD})
set_library_flag(malleusLib ${REALTEK_SDK_BASE_PATH}/board/evb/malleus_lib ${CONFIG_REALTEK_MALLEUS})
set_library_flag(lwipLib ${REALTEK_SDK_BASE_PATH}/board/evb/lwip_lib ${CONFIG_REALTEK_LWIP})
set_library_flag(mbedtlsLib ${REALTEK_SDK_BASE_PATH}/board/evb/mbedtls_lib ${CONFIG_REALTEK_MBEDTLS})

if(CONFIG_RTL87X3E OR CONFIG_RTL87X3D OR CONFIG_RTL87X3G)
set_library_flag(usbLib ${REALTEK_SDK_BASE_PATH}/board/evb/usb_lib ${CONFIG_REALTEK_USB})
set_library_flag(usbHalLib ${REALTEK_SDK_BASE_PATH}/board/evb/usb_lib/hal ${CONFIG_REALTEK_USB_HAL})
endif()



# realte_module_register
function(module_register_srcs target)

    if(NOT target)
        message(FATAL_ERROR "module_register_srcs: target name is NULl")
    endif()

	#parameters parser
	set(options)
    set(oneValueArgs)
    set(multiValueArgs SRCS)
    cmake_parse_arguments(MRS "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

	#区分下面两种情况
	#module_register_srcs(target src1 src2 ...)
	#module_register_srcs(target SRCS src1 src2 ...)
	if(MRS_SRCS)
        set(srcs ${MRS_SRCS})
    else()
        set(srcs ${ARGN})
    endif()

	#avoid srcs is NULL
	if(NOT srcs)
        message(WARNING "module_register_srcs: target='${target}' srcs is NULL")
        return()
    endif()

	if(TARGET "${target}")
        target_sources("${target}" PRIVATE ${srcs})
    else()
	    #做区分
		set(_var_name "${target}_modules_srcs")
        if(DEFINED CACHE{${_var_name}})
            set(_existing "${CACHE{${_var_name}}}")
        elseif(DEFINED ${_var_name})
            set(_existing "${${_var_name}}")
        else()
            set(_existing "")
        endif()

		#去重
        set(_merged "${_existing};${srcs}")
        list(REMOVE_DUPLICATES _merged)

		#更新 ${target}_modules_srcs
		set(${_var_name} "${_merged}" CACHE INTERNAL "Pending sources for target ${target}")


		#@jiakang 待验证这个srcs链表是否可行
		#debug 使用，待验证
		set(_all_var "module_register_srcs_all_targets")
        if(DEFINED CACHE{${_all_var}})
            set(_all_targets "${CACHE{${_all_var}}}")
        elseif(DEFINED ${_all_var})
            set(_all_targets "${${_all_var}}")
        else()
            set(_all_targets "")
        endif()

        list(FIND _all_targets "${target}" _idx)
        if(_idx EQUAL -1)
            list(APPEND _all_targets "${target}")
            set(${_all_var} "${_all_targets}" CACHE INTERNAL "All targets with pending sources")
        else()
            set(${_all_var} "${_all_targets}" CACHE INTERNAL "All targets with pending sources")
        endif()
	endif()
endfunction()


# realte_module_register
#
# @brief Register a module to the build, creating module library targets etc.
#
# @param[in] name               required, the module name (first argument)
# @param[in, optional] SRCS (multivalue)            list of source files for the module
# @param[in, optional] SRC_DIRS (multivalue)        list of source directories to look for source files
# @param[in, optional] EXCLUDE_SRCS (multivalue)    exclude certain source files
# @param[in, optional] INCLUDE_DIRS (multivalue)    public include directories
# @param[in, optional] PRIV_INCLUDE_DIRS (multivalue) private include directories
# @param[in, optional] LDFRAGMENTS (multivalue)     linker script fragments
# @param[in, optional] REQUIRES (multivalue)        required modules/libraries
# @param[in, optional] PRIV_REQUIRES (multivalue)   privately required modules
# @param[in, optional] REQUIRED_IDF_TARGETS (multivalue) only supports the listed targets
# @param[in, optional] EMBED_FILES (multivalue)     binary files to embed
# @param[in, optional] EMBED_TXTFILES (multivalue)  text files to embed
# @param[in, optional] KCONFIG (single value)       override the default Kconfig
# @param[in, optional] KCONFIG_PROJBUILD (single value) override the default Kconfig
# @param[in, optional] WHOLE_ARCHIVE (option)       link as --whole-archive
# @param[in, optional] IS_SRCS_ONLY (option)        register srcs as global
function(module_register name)
    message(STATUS "\n[Module_Register Information]")
    message(STATUS " Target name: ${name}")
    set(__REGISTERED_MODULES_VAR "build_target_list")
    #1. check if module had been registered
    if(DEFINED ${__REGISTERED_MODULES_VAR})
        set(__all_modules ${${__REGISTERED_MODULES_VAR}})
    else()
        set(__all_modules "")
    endif()

    register_build_target(${name})
    message(DEBUG "   Target ${name} arguments: ${ARGN}")


    list(FIND __all_modules ${name} __already_idx)
    if(NOT __already_idx EQUAL -1)
        message(STATUS "Module '${name}' already registered at index ${__already_idx}, skipping...")
        return()
    endif()

    string(TOUPPER "${name}" Upper_name)
    message(STATUS "   CONFIG_REALTEK_${Upper_name} value:${CONFIG_REALTEK_${Upper_name}}")

	if(DEFINED CONFIG_REALTEK_${Upper_name} AND CONFIG_REALTEK_${Upper_name})
		set("${name}_private_type" "PRIVATE" CACHE STRING "Library private type")
		set("${name}_public_type" "PUBLIC" CACHE STRING "Library public type")
	else()
		set("${name}_private_type" "INTERFACE" CACHE STRING "Library private type")
		set("${name}_public_type" "INTERFACE" CACHE STRING "Library public type")
	endif()
    message(STATUS "   ${name}_private_type value: ${${name}_private_type}")
    message(STATUS "   ${name}_public_type value: ${${name}_public_type}")

	#2. parse argv
	set(options WHOLE_ARCHIVE)
	set(single_value KCONFIG KCONFIG_PROJBUILD OUTPUT_DIR OUTPUT_NAME IS_SRCS_ONLY)
	set(multi_value REQUIRES SRCS SRC_DIRS EXCLUDE_SRCS
				   INCLUDE_DIRS PRIV_INCLUDE_DIRS LDFRAGMENTS
				   PRIV_REQUIRES EMBED_FILES EMBED_TXTFILES)
    cmake_parse_arguments(MODULE "${options}" "${single_value}" "${multi_value}" ${ARGN})

    if(NOT name)
        message(FATAL_ERROR "module_register must be called with a name as the first argument!")
    endif()

	#3. register src/headers.....
    set(sources)
    if(MODULE_SRCS)
        set(sources ${MODULE_SRCS})
    elseif(MODULE_SRC_DIRS)
        foreach(dir ${MODULE_SRC_DIRS})
            if(EXISTS "${dir}")
                file(GLOB module_srcs
                    CONFIGURE_DEPENDS
                    "${dir}/*.c"
                    "${dir}/*.cpp"
                    "${dir}/*.S"
                )
            endif()
            foreach(exclude_file ${MODULE_EXCLUDE_SRCS})
                list(REMOVE_ITEM module_srcs ${exclude_file})
            endforeach()
            list(APPEND sources ${module_srcs})
        endforeach()
    endif()

	if(${MODULE_IS_SRCS_ONLY})
        set(cache_var_name "${name}_srcs")
        if(DEFINED CACHE{${cache_var_name}})
            set(_existing "${CACHE{${cache_var_name}}}")
            set(_merged "${_existing};${sources}")
            list(REMOVE_DUPLICATES _merged)
            set(${cache_var_name} "${_merged}" CACHE INTERNAL "Collected sources for ${name}")
        else()
            set(${cache_var_name} "${sources}" CACHE INTERNAL "Collected sources for ${name}")
        endif()

        message(STATUS "${name}: SRCS ONLY mode, cached ${cache_var_name} with ${${cache_var_name}}")

        list(APPEND __all_srcs_modules ${name})
        set(${__REGISTERED_MODULES_VAR} "${__all_srcs_modules}" PARENT_SCOPE)
        #set(${cache_var_name} "${${cache_var_name}}" PARENT_SCOPE)
        return()

	else()
	    #is target
		set(module_target_name "${name}")
		set(module_lib_name "${name}")
		if(MODULE_OUTPUT_NAME)
			set(module_lib_name "${MODULE_OUTPUT_NAME}")
		endif()
		set(module_alias "module::${name}")

		if(CONFIG_REALTEK_${Upper_name})
			add_library(${module_target_name} STATIC ${sources})
			set_target_properties(${module_target_name} PROPERTIES OUTPUT_NAME ${module_lib_name} LINKER_LANGUAGE C)
			target_precompile_headers(${module_target_name} PRIVATE  ${gen_dir}/config.h)
			target_precompile_headers(${module_target_name} PRIVATE ${EXPECTED_CPU_SETTINGS_PATH})
			if(MODULE_INCLUDE_DIRS)
				target_include_directories(${module_target_name} PUBLIC ${MODULE_INCLUDE_DIRS})
			endif()
			if(Module_PRIV_INCLUDE_DIRS)
				target_include_directories(${module_target_name} PRIVATE ${MODULE_PRIV_INCLUDE_DIRS})
			endif()
		else()
			add_library(${module_target_name} INTERFACE)
			if(MODULE_INCLUDE_DIRS)
				target_include_directories(${module_target_name} INTERFACE ${MODULE_INCLUDE_DIRS})
			endif()
		endif()
		add_library(${module_alias} ALIAS ${module_target_name})

		if(MODULE_OUTPUT_DIR)
			set_target_properties(${module_target_name} PROPERTIES
				ARCHIVE_OUTPUT_DIRECTORY "${MODULE_OUTPUT_DIR}"
			)
		endif()

		message(STATUS "   ${name} requires: ${MODULE_REQUIRES}")
		message(STATUS "   ${name} private_requires: ${MODULE_PRIV_REQUIRES}")

		get_target_property(module_type ${module_target_name} TYPE)
		if(NOT (module_type STREQUAL "INTERFACE_LIBRARY"))
			if(MODULE_REQUIRES)
				foreach(lib ${MODULE_REQUIRES})
					string(TOUPPER "${lib}" require_lib_Upper_name)
					message(STATUS " Require lib: ${lib}")
					message(DEBUG "   CONFIG_REALTEK_${require_lib_Upper_name} value:${CONFIG_REALTEK_${require_lib_Upper_name}}")
					if(DEFINED CONFIG_REALTEK_${require_lib_Upper_name} AND CONFIG_REALTEK_${require_lib_Upper_name})
						target_link_libraries(${module_target_name} PUBLIC ${lib})
						message(STATUS "   target_link_libraries ${lib} PUBLIC")
					else()
						target_link_libraries(${module_target_name} PRIVATE ${lib})
						message(STATUS "   target_link_libraries ${lib} PRIVATE")
					endif()

				endforeach()
			endif()
		endif()

		if(MODULE_PRIV_REQUIRES)
			target_link_libraries(${module_target_name} PRIVATE ${MODULE_PRIV_REQUIRES})
		endif()

		if(MODULE_WHOLE_ARCHIVE)
			target_link_options(${module_target_name} PUBLIC "--whole-archive")
		endif()

		foreach(file ${MODULE_EMBED_FILES})
			if(COMMAND target_add_binary_data)
				target_add_binary_data(${module_target_name} "${file}" "BINARY")
			endif()
		endforeach()

		foreach(file ${MODULE_EMBED_TXTFILES})
			if(COMMAND target_add_binary_data)
				target_add_binary_data(${module_target_name} "${file}" "TEXT")
			endif()
		endforeach()

		set(MODULE_LIB ${module_target_name} PARENT_SCOPE)
		set(MODULE_ALIAS ${module_alias} PARENT_SCOPE)

		# 4. renew all build target list
		list(APPEND __all_modules ${name})
		set(${__REGISTERED_MODULES_VAR} "${__all_modules}" PARENT_SCOPE)
	endif()
endfunction()

# @brief Register application to the build, creating executable file.
#
# @param[in] target_name               Required. The application name (first argument).
# @param[in, optional] SRCS     (multivalue) List of source files for the application.
#                              If not specified, APP_SRC variable will be used.
# @param[in, optional] INCLUDE_DIRS (multivalue) List of include directories for the application.
#                              If not specified, APP_INCLUDE_DIRS variable will be used.
# @param[in, optional] REQUIRES (multivalue) List of required modules/libraries to link with.
#                              If not specified, APP_REQUIRES variable will be used.
# @param[in, optional] BIN_OUTPUT_DIR (single value) Output directory for the binary file.
#                              If not specified, default output directory will be used.
#
# @example
#   realtek_app_register(my_app
#       SRCS main.c app.c
#       INCLUDE_DIRS include
#       REQUIRES kernel driver
#       BIN_OUTPUT_DIR bin
#   )
function(realtek_app_register target_name)
    message(STATUS "\n[APP_Register Information]")
    message(STATUS " Target name: ${target_name}")
    set(__REGISTERED_MODULES_VAR "build_target_list")
    #check if module had been registered
    if(DEFINED ${__REGISTERED_MODULES_VAR})
        set(__all_modules ${${__REGISTERED_MODULES_VAR}})
    else()
        set(__all_modules "")
    endif()

    list(FIND __all_modules ${target_name} __already_idx)
    if(NOT __already_idx EQUAL -1)
        message(STATUS "Module '${name}' already registered at index ${__already_idx}, skipping...")
        return()
    endif()

    register_build_target(${target_name})

    set(options)
    set(oneValueArgs BIN_OUTPUT_DIR LINK_SCRIPT_FILE BIN_OUTPUT_NAME)
    set(multiValueArgs SRC INCLUDE_DIRS REQUIRES)
    cmake_parse_arguments(APP "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

    # target
    add_executable(${target_name} ${APP_SRC})

    # preinclude
    target_precompile_headers(${target_name} PRIVATE  ${gen_dir}/config.h)
    target_precompile_headers(${target_name} PRIVATE ${EXPECTED_CPU_SETTINGS_PATH})

    # header
    target_include_directories(${target_name}
        PRIVATE
        ${APP_INCLUDE_DIRS}
    )

    # lib
if(APP_REQUIRES)
    foreach(req ${APP_REQUIRES})
        if(TARGET "${req}")
            target_link_libraries(${target_name} PRIVATE ${req})
        else()

            set(_req_srcs "")
            set(_req_includes "")

            # if ${CACHE{${req}_srcs} exist
			# if ${CACHE{${req}_include_dirs}} exist
            if(DEFINED CACHE{${req}_srcs})
                set(_req_srcs "${CACHE{${req}_srcs}}")
            endif()
            if(DEFINED CACHE{${req}_include_dirs})
                set(_req_includes "${CACHE{${req}_include_dirs}}")
            endif()

            if(_req_srcs)
                target_sources(${target_name} PRIVATE ${_req_srcs})
            else()
                message(FATAL_ERROR "APP_REQUIRES: '${req}' is not target, and ${req}_srcs is not exist, please check REQUIRES parameter。")
            endif()

            if(_req_includes)
                target_include_directories(${target_name} PRIVATE ${_req_includes})
            else()
                message(FATAL_ERROR "APP_REQUIRES: '${req}' is not target, and  ${req}_include_dirs, please check REQUIRES parameter.")
            endif()
        endif()
    endforeach()
endif()
    message(STATUS "  target_link_libraries ${APP_REQUIRES} PRIVATE")

    # output direct
    if(APP_BIN_OUTPUT_DIR)
        set_target_properties(${target_name} PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY "${APP_BIN_OUTPUT_DIR}"
        )
    endif()
    message(STATUS "  RUNTIME_OUTPUT_DIRECTORY ${APP_BIN_OUTPUT_DIR}")

    # output name
    if(APP_BIN_OUTPUT_NAME)
        message(STATUS "  BIN_OUTPUT_NAME ${APP_BIN_OUTPUT_NAME}")
        set_target_properties(${target_name} PROPERTIES OUTPUT_NAME ${APP_BIN_OUTPUT_NAME})
    endif()

    if(APP_LINK_SCRIPT_FILE)
        message(STATUS "${target_name} link script file form ${APP_LINK_SCRIPT_FILE}")
        if("${COMPILER_TYPE}" STREQUAL "gcc")
            add_custom_command(
                TARGET ${target_name} PRE_LINK
                COMMAND ${CMAKE_C_COMPILER} -E -P -x c
                "-I$<JOIN:$<TARGET_PROPERTY:${target_name},INCLUDE_DIRECTORIES>,;-I>"
                        ${APP_LINK_SCRIPT_FILE} -o ${CMAKE_CURRENT_BINARY_DIR}/app.ld.gen
                COMMAND ${CMAKE_COMMAND} -E echo "Link script generated successfully"
                COMMENT "Generating link script"
            )
            target_link_options(${target_name} PRIVATE
                -T ${CMAKE_CURRENT_BINARY_DIR}/app.ld.gen
            )

        elseif("${COMPILER_TYPE}" STREQUAL "armclang"
            OR "${COMPILER_TYPE}" STREQUAL "armcc")
            target_link_options(${target_name} PRIVATE
                --scatter ${APP_LINK_SCRIPT_FILE}
                )
        endif()
    endif()

	# #after build
	# add_custom_command(${target_name}  POST_BUILD
    #         WORKING_DIRECTORY  ${APP_BIN_OUTPUT_DIR}
    #         COMMAND ${CMAKE_OBJCOPY} -O ihex   ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/${target_name}${build_bank}.elf  ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/${target_name}${build_bank}.hex
    #         COMMAND ${tool_path}/Hex2Bin.exe  ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/${target_name}${build_bank}.hex ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/${target_name}${build_bank}.bin
    #         COMMAND ${tool_path}/prepend_header.exe /app_code ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/${target_name}${build_bank}.bin   /${encryption_type} ${gcc_tool_path}/../${encryption_key}
    #         COMMAND ${tool_path}/prepend_header.exe /app_code ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/${target_name}${build_bank}.bin   /mp_ini ${CMAKE_CURRENT_SOURCE_DIR}/../mdk/mp.ini
    #         COMMAND bash ${tool_path}/md5_generate.sh ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/${target_name}${build_bank}_MP.bin ${version_path}
    #         COMMAND ${debug_table_tool_path}/build_debug_table.exe --debug_dir ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path} --su_dir ${CMAKE_CURRENT_SOURCE_DIR}/../../../../build --out_dir ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}
    #         COMMAND ${CMAKE_OBJDUMP} -D -S ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/${target_name}${build_bank}.elf > ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/${target_name}${build_bank}.disasm
    #         )
	# #before build
	# add_custom_command(${target_name}  POST_BUILD
            # WORKING_DIRECTORY  ${APP_BIN_OUTPUT_DIR}
            # COMMAND ${CMAKE_OBJCOPY} -O ihex   ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/${target_name}${build_bank}.elf  ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/${target_name}${build_bank}.hex
            # COMMAND ${tool_path}/Hex2Bin.exe  ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/${target_name}${build_bank}.hex ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/${target_name}${build_bank}.bin
            # COMMAND ${tool_path}/prepend_header.exe /app_code ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/${target_name}${build_bank}.bin   /${encryption_type} ${gcc_tool_path}/../${encryption_key}
            # COMMAND ${tool_path}/prepend_header.exe /app_code ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/${target_name}${build_bank}.bin   /mp_ini ${CMAKE_CURRENT_SOURCE_DIR}/../mdk/mp.ini
            # COMMAND bash ${tool_path}/md5_generate.sh ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/${target_name}${build_bank}_MP.bin ${version_path}
            # COMMAND ${debug_table_tool_path}/build_debug_table.exe --debug_dir ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path} --su_dir ${CMAKE_CURRENT_SOURCE_DIR}/../../../../build --out_dir ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}
            # COMMAND ${CMAKE_OBJDUMP} -D -S ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/${target_name}${build_bank}.elf > ${CMAKE_CURRENT_SOURCE_DIR}/bin/${bin_output_path}/${target_name}${build_bank}.disasm
            # )


	list(APPEND __all_modules ${name})
    set(${__REGISTERED_MODULES_VAR} "${__all_modules}" PARENT_SCOPE)
endfunction()
