# gui: a widget library (gui.dll / libgui.so).
# Canvas, fonts, text, images, the text field, the widgets and the window. Built on its own (cmake -S gui) or
# from a project that includes it with add_subdirectory.
cmake_minimum_required(VERSION 3.16)
project(gui C CXX)

# Built on its own: the library and the demo in the same folder (on Windows the .exe needs gui.dll next to it).
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR AND NOT CMAKE_RUNTIME_OUTPUT_DIRECTORY)
  set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
  set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
endif()

if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 17)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(CMAKE_CXX_EXTENSIONS OFF)
endif()
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_library(gui SHARED
  src/stb_impl.cpp
  src/canvas.cpp
  src/font.cpp
  src/sysfont.cpp
  src/text.cpp
  src/image.cpp
  src/rich_text.cpp
  src/textedit.cpp
  src/widgets.cpp
  src/skin.cpp
  src/overlay.cpp
)
# The window: Win32 on Windows; X11 on Linux, loaded with dlopen when the window opens (libgui.so does not
# require libX11: only its headers are needed to build).
if(WIN32)
  target_sources(gui PRIVATE src/window_win32.cpp src/popup_win32.cpp src/overlay_win32.cpp)
  # The GCC runtime's W functions, replaced so they work on 9x (src/win9x_shims.cpp). 32-bit Windows only.
  if(CMAKE_SIZEOF_VOID_P EQUAL 4)
    target_sources(gui PRIVATE src/win9x_shims.cpp)
  endif()
  target_link_libraries(gui PRIVATE gdi32 user32 shell32 advapi32)
else()
  find_package(X11 REQUIRED)
  target_sources(gui PRIVATE src/window_x11.cpp)
  target_include_directories(gui PRIVATE ${X11_INCLUDE_DIR})
  target_link_libraries(gui PRIVATE ${CMAKE_DL_LIBS})
endif()
# include/gui/*.h is what programs see. stb goes too: the library exports its functions
# (reading images, writing PNG).
target_include_directories(gui PUBLIC include third_party)
target_compile_options(gui PRIVATE -Wall -Wextra -Wno-unused-parameter)
# Carries its own libstdc++ inside (like the .exe) and exports only its own symbols.
if(WIN32)
  set_target_properties(gui PROPERTIES PREFIX "")  # "gui.dll", not "libgui.dll"
  target_link_options(gui PRIVATE -static -static-libgcc -static-libstdc++ -Wl,--exclude-libs,ALL)
else()
  # On Linux, the system libstdc++ (one copy for the library and the program). With a copy
  # in each, CentOS 7's g++ (old std::string ABI) breaks when freeing an empty string
  # created on the other side ("free(): invalid pointer").
endif()
if(CMAKE_BUILD_TYPE STREQUAL "Release")
  target_link_options(gui PRIVATE -s)
endif()

# Built on its own: the catalog comes too (cmake --build ... --target gui-demo).
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  add_subdirectory(demo)
endif()
