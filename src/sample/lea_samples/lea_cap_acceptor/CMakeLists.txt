#
# Copyright (c) 2026, Realtek Semiconductor Corporation
#
# SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
#

HEADER_DIRECTORIES(leaCAPAcceptor_dir ${CMAKE_CURRENT_SOURCE_DIR})
#target_include_directories(mbedtlsLib ${mbedtlsLib_public_type} ${leaCAPAcceptor_dir})
target_include_directories(leaCAPAcceptor PUBLIC ${leaCAPAcceptor_dir})

file(GLOB_RECURSE  leaCAPAcceptor_sources ${CMAKE_CURRENT_SOURCE_DIR}/*.c)
target_sources(leaCAPAcceptor PRIVATE ${leaCAPAcceptor_sources})




