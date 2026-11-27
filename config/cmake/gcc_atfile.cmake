#
# Copyright (c) 2026, Realtek Semiconductor Corporation
#
# SPDX-License-Identifier: LicenseRef-Realtek-5-Clause
#
# Pass compile options through a response file ('@file') instead of the command
# line: Windows caps a command line at 8191 chars and long include lists
# overflow it on deep paths. Needs project() above to know the compiler.

if(NOT CMAKE_HOST_WIN32)
    return()
endif()
if(NOT CMAKE_C_COMPILER_ID STREQUAL "GNU")
    return()
endif()

foreach(_lang C CXX ASM)
    set(CMAKE_${_lang}_USE_RESPONSE_FILE_FOR_INCLUDES 1)
    # Keep the link line short too.
    set(CMAKE_${_lang}_USE_RESPONSE_FILE_FOR_OBJECTS 1)
endforeach()

# Ninja only falls back to '@file' once the line is already too long.
if(CMAKE_GENERATOR MATCHES "Ninja")
    set(CMAKE_NINJA_FORCE_RESPONSE_FILE ON)
endif()

message(STATUS "[atfile] compile options are passed via response file")
