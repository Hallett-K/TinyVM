cmake_minimum_required(VERSION 3.12.0)

project(TinyVM)

add_subdirectory(VM)
add_subdirectory(Assembly)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin)