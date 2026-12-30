# add_system(<name> SOURCES <files> [USES <systems>])
#
# Makes one system from docs/architecture.md. Its public headers live in
# include/<name>/, next to its CMakeLists.txt.
#
# USES is linked PRIVATE on purpose. If session uses tutor and tutor uses
# gateway, session still can't include gateway's headers. Only `types` is
# PUBLIC, because every system may use it.
function(add_system name)
  cmake_parse_arguments(PARSE_ARGV 1 arg "" "" "SOURCES;USES")
  if(arg_UNPARSED_ARGUMENTS OR NOT arg_SOURCES)
    message(FATAL_ERROR "add_system(${name}): expected SOURCES and, if needed, USES")
  endif()

  add_library(${name} STATIC ${arg_SOURCES})
  target_include_directories(${name} PUBLIC include)
  target_compile_features(${name} PUBLIC cxx_std_20)
  if(NOT name STREQUAL "types")
    target_link_libraries(${name} PUBLIC types)
  endif()
  target_link_libraries(${name} PRIVATE ${arg_USES})
  strict_code(${name})
endfunction()

# add_system_test(<system> <test>) builds tests/<test>.cpp, a Qt Test class, and
# runs it as "<system>.<test>".
function(add_system_test system test)
  add_executable(${test} tests/${test}.cpp)
  target_link_libraries(${test} PRIVATE ${system} Qt6::Test)
  set_target_properties(${test} PROPERTIES AUTOMOC ON)
  strict_code(${test})
  add_test(NAME ${system}.${test} COMMAND ${test})
endfunction()

# Warnings as errors, for our own code only, never for downloaded libraries.
function(strict_code target)
  target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
  set_target_properties(${target} PROPERTIES COMPILE_WARNING_AS_ERROR ON)
  if(CLANG_TIDY)
    set_target_properties(${target} PROPERTIES CXX_CLANG_TIDY clang-tidy)
  endif()
endfunction()
