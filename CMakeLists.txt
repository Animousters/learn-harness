cmake_minimum_required(VERSION 3.25)
project(learn_harness LANGUAGES CXX)

set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
option(CLANG_TIDY "Run clang-tidy on our own code while building" OFF)

enable_testing()
include(cmake/add_system.cmake)

add_subdirectory(tests)
