# Applies the project's warning set (and optional sanitizers) to a target.
function(rockplc_set_warnings target)
  set(gcc_clang_warnings
    -Wall
    -Wextra
    -Wpedantic
    -Wshadow
    -Wnon-virtual-dtor
    -Wcast-align
    -Wunused
    -Woverloaded-virtual
    -Wnull-dereference
    -Wdouble-promotion
    -Wformat=2
    -Wimplicit-fallthrough)

  set(gcc_warnings
    ${gcc_clang_warnings}
    -Wduplicated-cond
    -Wduplicated-branches
    -Wlogical-op)

  set(msvc_warnings /W4 /permissive-)

  if(ROCKPLC_WARNINGS_AS_ERRORS)
    list(APPEND gcc_clang_warnings -Werror)
    list(APPEND gcc_warnings -Werror)
    list(APPEND msvc_warnings /WX)
  endif()

  if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(${target} PRIVATE ${gcc_warnings})
  elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    target_compile_options(${target} PRIVATE ${gcc_clang_warnings})
  elseif(MSVC)
    target_compile_options(${target} PRIVATE ${msvc_warnings})
  endif()

  if(ROCKPLC_SANITIZE AND NOT MSVC)
    target_compile_options(${target} PRIVATE
      -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(${target} PRIVATE -fsanitize=address,undefined)
  endif()
endfunction()
