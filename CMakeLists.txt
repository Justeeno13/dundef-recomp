# dundef - ReXGlue Recompiled Project
#
# The SDK package provides rexglue_project and the rexglue_setup_* functions.

cmake_minimum_required(VERSION 3.25)
project(dundef LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if (REXSDK_DIR)
  add_subdirectory("${REXSDK_DIR}" rexglue-sdk)
else ()
  find_package(rexglue 0.16.1 REQUIRED CONFIG)
endif ()
rexglue_project(dundef OUTPUT_DIR generated/default)

# Host sources. src/main.cpp stays on the executable.
set(DUNDEF_HOST_SOURCES src/dundef_hooks.cpp)

# OBJECT and never STATIC, an archive drops the REX_EXPORT symbols.
add_library(dundef_common OBJECT ${DUNDEF_HOST_SOURCES})
rexglue_setup_host_library(dundef_common)

if (WIN32)
  add_executable(dundef WIN32 src/main.cpp)
else ()
  add_executable(dundef src/main.cpp)
endif ()

rexglue_setup_target(dundef)
target_link_libraries(dundef PRIVATE dundef_common)

# RexLiveless online Guide. It must compile into the executable itself.
include(thirdparty/rexglue_guide/CMakeLists.txt)
rexglue_guide_attach(dundef)
target_link_libraries(dundef PRIVATE SDL3::SDL3)
