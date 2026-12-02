# ZoneTool: a separate project (not part of the GS build). See the README.md in this folder.
#
#   cmake -S tools/zonetool -B build/zonetool/obj -A Win32
#   cmake --build build/zonetool/obj --config Release
#
# The controls (Controles.cpp) and what they use (Itens, Render, Modelo, Dica) come from the ZoneEditor
# (../editor), compiled again here.
cmake_minimum_required(VERSION 3.20)
project(ZoneTool CXX RC)

# /MT: the exe runs without the VC redistributable.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(ZUI_STATIC_RUNTIME ON)
include(${CMAKE_CURRENT_SOURCE_DIR}/../../ui/zoneui/zoneui.cmake)

set(ED ${CMAKE_CURRENT_SOURCE_DIR}/../editor)
add_executable(ZoneTool WIN32
  ZoneTool.cpp
  Dados.cpp Dados.h
  Teste.cpp Teste.h
  ${ED}/Controles.cpp ${ED}/Controles.h
  ${ED}/Itens.cpp ${ED}/Itens.h
  ${ED}/Render.cpp ${ED}/Render.h
  ${ED}/Modelo.cpp ${ED}/Modelo.h
  ${ED}/Dica.cpp ${ED}/Dica.h
  resource.h ZoneTool.rc)
target_include_directories(ZoneTool PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${ED})
target_link_libraries(ZoneTool PRIVATE zoneui comctl32 uxtheme opengl32)
target_compile_features(ZoneTool PRIVATE cxx_std_17)
target_compile_definitions(ZoneTool PRIVATE UNICODE _UNICODE)
target_compile_options(ZoneTool PRIVATE /utf-8 /W4)
# The manifest comes from the .rc (Common Controls 6 and per-monitor DPI).
target_link_options(ZoneTool PRIVATE /MANIFEST:NO)
