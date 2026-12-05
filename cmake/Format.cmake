# Adds `format` and `format-check` targets driven by clang-format.
find_program(CLANG_FORMAT_EXE
  NAMES clang-format clang-format-21 clang-format-20 clang-format-19 clang-format-18
  DOC "Path to clang-format")

# Only these directories hold project sources; build/ and _deps/ are never
# scanned.
set(ROCKPLC_SOURCE_DIRS
  ${CMAKE_SOURCE_DIR}
  ${CMAKE_SOURCE_DIR}/core
  ${CMAKE_SOURCE_DIR}/execution
  ${CMAKE_SOURCE_DIR}/tests)

set(ROCKPLC_FORMAT_SOURCES)
foreach(dir IN LISTS ROCKPLC_SOURCE_DIRS)
  file(GLOB files CONFIGURE_DEPENDS ${dir}/*.cpp ${dir}/*.hpp)
  list(APPEND ROCKPLC_FORMAT_SOURCES ${files})
endforeach()

if(CLANG_FORMAT_EXE)
  add_custom_target(format
    COMMAND ${CLANG_FORMAT_EXE} -i --style=file ${ROCKPLC_FORMAT_SOURCES}
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    COMMENT "Formatting sources with ${CLANG_FORMAT_EXE}"
    VERBATIM)
  add_custom_target(format-check
    COMMAND ${CLANG_FORMAT_EXE} --dry-run --Werror --style=file ${ROCKPLC_FORMAT_SOURCES}
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    COMMENT "Checking formatting with ${CLANG_FORMAT_EXE}"
    VERBATIM)
else()
  message(STATUS "clang-format not found; `format` targets unavailable")
endif()
