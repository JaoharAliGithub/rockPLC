cmake_minimum_required(VERSION 3.28)

project(rockPLC
  VERSION 0.1.0
  DESCRIPTION "Ladder-logic (L5X) parser and scanner runtime"
  LANGUAGES CXX)

# ---------------------------------------------------------------------------
# Global settings
# ---------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

option(ROCKPLC_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
option(ROCKPLC_SANITIZE "Enable Address/UB sanitizers" OFF)
option(ROCKPLC_BUILD_TESTS "Build unit tests" ON)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(CompilerWarnings)
include(Format)

# ---------------------------------------------------------------------------
# Dependencies
# ---------------------------------------------------------------------------
include(FetchContent)
FetchContent_Declare(pugixml
  GIT_REPOSITORY https://github.com/zeux/pugixml.git
  GIT_TAG        v1.15
  GIT_SHALLOW    TRUE
  EXCLUDE_FROM_ALL)
FetchContent_MakeAvailable(pugixml)

# ---------------------------------------------------------------------------
# Library: everything except main()
# ---------------------------------------------------------------------------
add_library(rockplc_lib
  execution/Instructions.cpp)
add_library(rockplc::lib ALIAS rockplc_lib)

target_include_directories(rockplc_lib PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_CURRENT_SOURCE_DIR}/execution)

target_link_libraries(rockplc_lib PUBLIC pugixml::pugixml)
rockplc_set_warnings(rockplc_lib)

# ---------------------------------------------------------------------------
# Executable
# ---------------------------------------------------------------------------
add_executable(rockplc main.cpp)
target_link_libraries(rockplc PRIVATE rockplc::lib)
rockplc_set_warnings(rockplc)

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------
if(ROCKPLC_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
