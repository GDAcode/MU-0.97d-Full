# CheckSumGen: separate project (not part of the GS build). See README.md in this folder.
#
#   cmake -S tools/checksum -B build/checksum/obj -A Win32
#   cmake --build build/checksum/obj --config Release
cmake_minimum_required(VERSION 3.20)
project(CheckSumGen CXX RC)

# /MT: the exe runs without the VC redistributable.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(ZUI_STATIC_RUNTIME ON)
include(${CMAKE_CURRENT_SOURCE_DIR}/../../ui/zoneui/zoneui.cmake)

add_executable(CheckSumGen WIN32 CheckSumGen.cpp resource.h CheckSumGen.rc)
target_link_libraries(CheckSumGen PRIVATE zoneui)
target_compile_features(CheckSumGen PRIVATE cxx_std_17)
target_compile_definitions(CheckSumGen PRIVATE UNICODE _UNICODE)
target_compile_options(CheckSumGen PRIVATE /utf-8 /W4)
# The manifest comes from the .rc (Common Controls 6 and per-monitor DPI).
target_link_options(CheckSumGen PRIVATE /MANIFEST:NO)
