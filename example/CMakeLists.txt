cmake_minimum_required(VERSION 3.16)
project(strawberry_example_plugin LANGUAGES CXX)

# ---------------------------------------------------------------------------
# Example Strawberry plugin.
#
# Requires Qt 6 and the Strawberry plugin SDK headers.
#
#   cmake -S . -B build -G Ninja \
#         -DCMAKE_PREFIX_PATH="<Qt6 CMake dir>" \
#         -DSTRAWBERRY_PLUGIN_SDK="<sdk>/include"
#   cmake --build build
#
# The result is myplugin.dll; copy it into Strawberry's "plugins" directory.
#
# IMPORTANT: the plugin must be built with the same toolchain as Strawberry
# (MinGW-w64 GCC 16.2 UCRT64, Qt 6.12.1 for the current build), otherwise it
# will fail to load.
# ---------------------------------------------------------------------------

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)

set(STRAWBERRY_PLUGIN_SDK
    "${CMAKE_CURRENT_SOURCE_DIR}/../include"
    CACHE PATH "Directory containing strawberryplugin.h")

if(NOT EXISTS "${STRAWBERRY_PLUGIN_SDK}/strawberryplugin.h")
  message(FATAL_ERROR
    "strawberryplugin.h not found in STRAWBERRY_PLUGIN_SDK (${STRAWBERRY_PLUGIN_SDK}). "
    "Pass -DSTRAWBERRY_PLUGIN_SDK=<path to include dir>.")
endif()

add_library(myplugin MODULE
  myplugin.cpp
  myplugin.h
  myplugin.json
)

target_include_directories(myplugin PRIVATE "${STRAWBERRY_PLUGIN_SDK}")
target_link_libraries(myplugin PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets)

set_target_properties(myplugin PROPERTIES
  PREFIX ""
  SUFFIX ".dll"
  OUTPUT_NAME "myplugin"
)

message(STATUS "Plugin output: $<TARGET_FILE:myplugin>")
