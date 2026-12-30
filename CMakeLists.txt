cmake_minimum_required(VERSION 3.16)
project(FLTextResources LANGUAGES CXX)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR "TextResources.dll must be built as 32-bit (x86 / Win32).")
endif()

add_library(TextResources SHARED src/dllmain.cpp src/resource_hook.cpp src/text_file.cpp)
set_target_properties(TextResources PROPERTIES PREFIX "" CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
target_compile_definitions(TextResources PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

if(MSVC)
    set_property(TARGET TextResources PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded")
    target_compile_options(TextResources PRIVATE /W4)
else()
    target_compile_options(TextResources PRIVATE -Wall -Wextra -O2)
    target_link_options(TextResources PRIVATE -static -s -Wl,--no-insert-timestamp)
endif()
