# session -> tutor -> gateway, as in the architecture. session may not use gateway.
cmake_minimum_required(VERSION 3.25)
project(boundaries LANGUAGES CXX)

set(CMAKE_CXX_EXTENSIONS OFF)
include(../../cmake/add_system.cmake)

add_subdirectory(types)
add_subdirectory(gateway)
add_subdirectory(tutor)

add_executable(app session_allowed.cpp)
target_link_libraries(app PRIVATE tutor)
strict_code(app)

add_library(reaches_past STATIC EXCLUDE_FROM_ALL session_forbidden.cpp)
target_link_libraries(reaches_past PRIVATE tutor)
