# The zoneui example: a "fake GameServer" that compiles on its own.
#
#   cmake -S . -B build -A Win32        (or -A x64)
#   cmake --build build --config Release
#   build\Release\exemplo.exe
cmake_minimum_required(VERSION 3.15)
project(zoneui_exemplo CXX RC)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# The library, from the kit folder (one level up).
include(${CMAKE_CURRENT_SOURCE_DIR}/../zoneui.cmake)

add_executable(exemplo WIN32 main.cpp resource.h exemplo.rc)
target_link_libraries(exemplo PRIVATE zoneui)
if(MSVC)
  target_compile_options(exemplo PRIVATE /utf-8 /W3)
endif()
