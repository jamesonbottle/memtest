cmake_minimum_required(VERSION 4.5.0)
project(memtest VERSION 0.1.0 LANGUAGES CXX RC)

if(NOT MSVC OR NOT CMAKE_CXX_COMPILER_VERSION MATCHES "^19\\.52\\.")
  message(FATAL_ERROR "memtest needs MSVC 14.52 (cl 19.52); found ${CMAKE_CXX_COMPILER_VERSION}")
endif()

option(MEMTEST_ANALYZE "Run MSVC static analysis" OFF)

# The language mode is passed directly: CMAKE_CXX_STANDARD 23 may map to a preview switch.
add_compile_options(/std:c++23 /W4 /WX /permissive- /utf-8 /sdl /guard:cf)
add_link_options(/WX /guard:cf)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

if(MEMTEST_ANALYZE)
  add_compile_options(/analyze /analyze:external- /external:anglebrackets /external:W0)
endif()

add_library(memtest_options INTERFACE)
target_include_directories(memtest_options INTERFACE src)
target_compile_definitions(memtest_options INTERFACE
  UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN
  _WIN32_WINNT=0x0A00 NTDDI_VERSION=0x0A000005) # Windows 10 1803

add_executable(memtest WIN32 src/main.cpp src/ui/window.cpp src/memtest.manifest)
target_link_libraries(memtest PRIVATE memtest_options user32)
target_link_options(memtest PRIVATE /MANIFESTUAC:NO)

include(CTest)
if(BUILD_TESTING)
  find_package(Catch2 3.16.1 EXACT CONFIG REQUIRED)
  include(Catch)
  add_executable(memtest_tests
    tests/config_test.cpp
    tests/kernels_test.cpp
    tests/platform_test.cpp
    tests/seeds_test.cpp
    tests/line_order_test.cpp
    tests/layout_test.cpp
    tests/coverage_test.cpp
    tests/faulty_memory_test.cpp
    src/platform/locked_region.cpp src/platform/processors.cpp)
  target_link_libraries(memtest_tests PRIVATE memtest_options Catch2::Catch2WithMain)
  catch_discover_tests(memtest_tests)
endif()
