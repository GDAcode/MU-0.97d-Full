# ZoneEditor: a separate project (not part of the GS build). See the README.md in this folder.
#
#   cmake -S tools/editor -B build/editor/obj -A Win32
#   cmake --build build/editor/obj --config Release
cmake_minimum_required(VERSION 3.20)
project(ZoneEditor CXX RC)

# /MT: the exe runs without the VC redistributable.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(ZUI_STATIC_RUNTIME ON)
include(${CMAKE_CURRENT_SOURCE_DIR}/../../ui/zoneui/zoneui.cmake)

add_executable(ZoneEditor WIN32
  ZoneEditor.cpp
  Banco.cpp Banco.h
  Controles.cpp Controles.h
  Itens.cpp Itens.h
  Modelo.cpp Modelo.h
  Render.cpp Render.h
  Dica.cpp Dica.h
  resource.h ZoneEditor.rc)
target_link_libraries(ZoneEditor PRIVATE zoneui odbc32 comctl32 uxtheme opengl32)
target_compile_features(ZoneEditor PRIVATE cxx_std_17)
target_compile_definitions(ZoneEditor PRIVATE UNICODE _UNICODE)
target_compile_options(ZoneEditor PRIVATE /utf-8 /W4)
# The manifest comes from the .rc (Common Controls 6 and per-monitor DPI).
target_link_options(ZoneEditor PRIVATE /MANIFEST:NO)
