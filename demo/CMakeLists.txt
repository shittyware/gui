# gui-demo: the catalog of the widgets (like a Storybook). Built on its own with the library
# (cmake -S gui) or, from a project that includes gui, with its gui-demo target.
add_executable(gui-demo WIN32 EXCLUDE_FROM_ALL main.cpp)
target_compile_options(gui-demo PRIVATE -Wall -Wextra -Wno-unused-parameter)
target_link_libraries(gui-demo PRIVATE gui)
if(WIN32)
  target_link_options(gui-demo PRIVATE -static -static-libgcc -static-libstdc++)
endif()
# Its fonts (Nunito, IBM Plex Mono and a Material Symbols subset, with their licenses), next to it.
add_custom_command(TARGET gui-demo POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_CURRENT_SOURCE_DIR}/fonts $<TARGET_FILE_DIR:gui-demo>/gui-demo-fonts)
