# zoneui.cmake: the "zoneui" target (static library) for CMake users.
#
#   include(path/to/zoneui/zoneui.cmake)
#   target_link_libraries(MyServer PRIVATE zoneui)
#   # and, in the exe's .rc:  #include "zoneui.rc2"
#
# Linking with zoneui already adds the zoneui directory to the C++ compiler and rc includes (the .rc finds
# zoneui.rc2, the fonts and res/zoneemu.ico through it), and links gdiplus and ole32 (the rest is user32 and
# gdi32, which every Win32 exe already has).
# Optional variable, before the include: ZUI_STATIC_RUNTIME (ON: /MT, like a host that uses /MT).

if(TARGET zoneui)
  return()
endif()

set(ZUI_DIR ${CMAKE_CURRENT_LIST_DIR})

add_library(zoneui STATIC ${ZUI_DIR}/zoneui.cpp ${ZUI_DIR}/zoneui.h)
target_include_directories(zoneui PUBLIC ${ZUI_DIR})
target_compile_definitions(zoneui PRIVATE _CRT_SECURE_NO_WARNINGS)
if(MSVC)
  # The files are UTF-8 with BOM; /utf-8 makes that explicit.
  target_compile_options(zoneui PRIVATE /utf-8)
endif()
target_link_libraries(zoneui PUBLIC gdiplus ole32)
if(ZUI_STATIC_RUNTIME)
  set_property(TARGET zoneui PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()
