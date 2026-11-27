#
# Copyright (c) 2026, Realtek Semiconductor Corporation
#
# SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
#

HEADER_DIRECTORIES(leaCAPCommander_dir ${CMAKE_CURRENT_SOURCE_DIR})
#target_include_directories(mbedtlsLib ${mbedtlsLib_public_type} ${leaCAPAcceptor_dir})
target_include_directories(leaCAPCommander PUBLIC ${leaCAPCommander_dir})

file(GLOB_RECURSE  leaCAPCommander_sources ${CMAKE_CURRENT_SOURCE_DIR}/*.c)
target_sources(leaCAPCommander PRIVATE ${leaCAPCommander_sources})




