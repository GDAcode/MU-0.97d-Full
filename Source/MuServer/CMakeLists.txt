# GS 0.96.40: GameServer build (Win32, VS2022).
#
#   cmake --preset vs2022-win32
#   cmake --build --preset release
#
# Hotspot (docs/plano/regras.md, T02): a new .cpp in gameserver/GameServer/Source/ is picked up
# by the GLOB; this file only changes in a small PR by the owner of track A.
cmake_minimum_required(VERSION 3.21)
project(GS09640 LANGUAGES CXX RC)

if(NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
  message(FATAL_ERROR "O GS é Win32 com MSVC: use o preset vs2022-win32 (ou -A Win32).")
endif()

set(GS_DIR ${CMAKE_CURRENT_SOURCE_DIR}/gameserver/GameServer)

# Every .cpp in Source/ is included. CONFIGURE_DEPENDS redoes the list on every build: creating or deleting a
# .cpp does not change this file.
file(GLOB GS_SOURCE CONFIGURE_DEPENDS ${GS_DIR}/Source/*.cpp)
# Fora do projeto original (GameServer.vcproj).
list(REMOVE_ITEM GS_SOURCE ${GS_DIR}/Source/HitC.cpp)

# From common/ only the files the original project uses go in (the logproc.cpp from there does not:
# the one used is the one in Source/).
set(GS_COMMON
  ${GS_DIR}/common/classdef.cpp
  ${GS_DIR}/common/MyWinsockBase.cpp
  ${GS_DIR}/common/winutil.cpp
  ${GS_DIR}/common/zzzitem.cpp
)

# Compile and link order the same as the original project: alphabetical by file name,
# case-insensitive, with the common/ ones interleaved. The link order decides the order of the
# global constructors.
set(_chaves)
foreach(_f IN LISTS GS_SOURCE GS_COMMON)
  get_filename_component(_nome ${_f} NAME)
  string(TOLOWER ${_nome} _nome)
  list(APPEND _chaves "${_nome}|${_f}")
endforeach()
list(SORT _chaves)
set(GS_FONTES)
foreach(_c IN LISTS _chaves)
  string(REGEX REPLACE "^[^|]*\\|" "" _f "${_c}")
  list(APPEND GS_FONTES ${_f})
endforeach()

add_executable(GameServer WIN32 ${GS_FONTES} ${GS_DIR}/Source/GameServer.rc)

# The stdafx.h of the common/ .cpp files lives in Source/ (in the original project, the PCH resolved this include).
target_include_directories(GameServer PRIVATE ${GS_DIR}/Source)
set_property(TARGET GameServer PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
target_compile_definitions(GameServer PRIVATE
  _MBCS
  _CRT_SECURE_NO_WARNINGS
  _CRT_NONSTDC_NO_DEPRECATE
  _WINSOCK_DEPRECATED_NO_WARNINGS
)
# CharSet wing in the Webzen format, as GameServer.exe 0.96.40 builds it: only for comparing packets with
# the original GS. The default is the format the distribution's main.exe 0.97d reads (CHARSET_ASA_SPIDERMU,
# define.h).
option(GS_CHARSET_ASA_WEBZEN "Wing in the CharSet in Webzen format (parity with the original GS)" OFF)
if(GS_CHARSET_ASA_WEBZEN)
  target_compile_definitions(GameServer PRIVATE CHARSET_ASA_SPIDERMU=0)
endif()
# ZoneEmu window (#115): the new look, through the ui/zoneui library (the same one the EMU will use). Only the
# screen changes: the log file and the packets do not. When off, the old window stays as it was (safety
# fallback). zoneui is a separate lib: it does not enter the link order of the GS .obj files.
option(GS_UI_ZONEEMU "ZoneEmu window (ui/zoneui)" ON)
if(GS_UI_ZONEEMU)
  add_library(zoneui STATIC ${CMAKE_CURRENT_SOURCE_DIR}/ui/zoneui/zoneui.cpp)
  set_property(TARGET zoneui PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
  target_compile_options(zoneui PRIVATE /utf-8)
  target_compile_definitions(zoneui PRIVATE _CRT_SECURE_NO_WARNINGS)
  # The include applies to the .cpp (zoneui.h) and to the .rc (zoneui.rc2, fonts and icon).
  target_include_directories(GameServer PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/ui/zoneui)
  target_compile_definitions(GameServer PRIVATE GS_UI_ZONEEMU=1)
  target_link_libraries(GameServer PRIVATE zoneui)
endif()
target_compile_options(GameServer PRIVATE
  # Source in UTF-8 with BOM since T03; the literals still come out in CP949, with the same
  # bytes as before (docs/encoding/README.md).
  /source-charset:utf-8
  /execution-charset:.949
  # for-variable scope as in VC6.
  /Zc:forScope-
)
set_property(SOURCE ${GS_DIR}/Source/GameServer.rc PROPERTY COMPILE_OPTIONS /c949)

target_link_libraries(GameServer PRIVATE
  ${GS_DIR}/Source/SimpleModulus.lib
  ${GS_DIR}/Source/mumsg.lib
  ws2_32 odbc32 odbccp32
)
# SimpleModulus.lib is from the VC6 era and does not carry the SafeSEH table.
target_link_options(GameServer PRIVATE /NODEFAULTLIB:libc.lib /SAFESEH:NO)

# mumsg.dll next to the exe, to run straight from the build folder.
add_custom_command(TARGET GameServer POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different ${GS_DIR}/Source/mumsg.dll $<TARGET_FILE_DIR:GameServer>
)
