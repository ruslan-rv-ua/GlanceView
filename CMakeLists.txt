cmake_minimum_required(VERSION 3.25)

project(GlanceView VERSION 0.1.0 LANGUAGES CXX RC)

if(NOT MINGW)
  message(FATAL_ERROR "GlanceView is built with GCC from MSYS2 UCRT64; use the presets (see doc-3).")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_FLAGS_RELEASE "-Os -DNDEBUG")

# Settings shared by every target (doc-3 §3).
add_library(glanceview_options INTERFACE)
target_compile_definitions(glanceview_options INTERFACE
  UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN _WIN32_WINNT=0x0A00 WINVER=0x0A00)
target_compile_options(glanceview_options INTERFACE
  $<$<COMPILE_LANGUAGE:CXX>:-Wall;-Wextra;-Wshadow;-Wconversion>
  $<$<AND:$<COMPILE_LANGUAGE:CXX>,$<CONFIG:Release>>:-ffunction-sections;-fdata-sections>)
target_link_options(glanceview_options INTERFACE
  -static
  $<$<CONFIG:Release>:-Wl,--gc-sections;-s>)

# Pure logic, no windows and no Direct2D (decision-3).
add_library(glanceview_core STATIC
  src/core/command_map.cpp
  src/core/config.cpp
  src/core/config_saver.cpp
  src/core/decode_worker.cpp
  src/core/folder_list.cpp
  src/core/hold_zoom_controller.cpp
  src/core/hud_text.cpp
  src/core/launch_args.cpp
  src/core/orientation.cpp
  src/core/viewport.cpp
  src/core/wheel_accumulator.cpp
  src/core/wic_loader.cpp
  src/core/window_geometry.cpp)
target_include_directories(glanceview_core PUBLIC src)
target_link_libraries(glanceview_core PUBLIC glanceview_options windowscodecs ole32 shlwapi)

# The program.
add_executable(GlanceView
  src/ui/app_window.cpp
  src/ui/d2d_renderer.cpp
  src/ui/hud_renderer.cpp
  src/ui/main.cpp
  src/ui/startup_trace.cpp
  src/resources/glanceview.rc)
target_link_libraries(GlanceView PRIVATE glanceview_core d2d1 dwrite)
target_link_options(GlanceView PRIVATE -municode -mwindows)
target_include_directories(GlanceView PRIVATE src/resources)
target_compile_definitions(GlanceView PRIVATE
  GLANCEVIEW_VERSION_MAJOR=${PROJECT_VERSION_MAJOR}
  GLANCEVIEW_VERSION_MINOR=${PROJECT_VERSION_MINOR}
  GLANCEVIEW_VERSION_PATCH=${PROJECT_VERSION_PATCH})
set_source_files_properties(src/resources/glanceview.rc PROPERTIES OBJECT_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/src/resources/app.manifest;${CMAKE_CURRENT_SOURCE_DIR}/src/resources/glanceview.ico")

# Tests: every TEST_CASE(name) becomes its own CTest entry. They run in the folder of the fixtures.
enable_testing()
set(testSources
  tests/test_command_map.cpp
  tests/test_config.cpp
  tests/test_config_saver.cpp
  tests/test_decode_worker.cpp
  tests/test_folder_list.cpp
  tests/test_hold_zoom_controller.cpp
  tests/test_hud_text.cpp
  tests/test_launch_args.cpp
  tests/test_orientation.cpp
  tests/test_viewport.cpp
  tests/test_wheel_accumulator.cpp
  tests/test_wic_loader.cpp
  tests/test_window_geometry.cpp)
add_executable(glanceview_tests tests/test_main.cpp ${testSources})
target_link_libraries(glanceview_tests PRIVATE glanceview_core)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${testSources})
foreach(source IN LISTS testSources)
  file(STRINGS ${source} testLines REGEX "^TEST_CASE\\([A-Za-z0-9_]+\\)")
  foreach(line IN LISTS testLines)
    string(REGEX REPLACE "^TEST_CASE\\(([A-Za-z0-9_]+)\\).*" "\\1" testName "${line}")
    add_test(NAME ${testName} COMMAND glanceview_tests --run ${testName}
      WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/tests/data)
    # A deadlock between threads must fail the test, not stop the run.
    set_tests_properties(${testName} PROPERTIES TIMEOUT 120 SKIP_RETURN_CODE 77)
  endforeach()
endforeach()
