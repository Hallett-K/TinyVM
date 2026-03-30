cmake_minimum_required(VERSION 3.10.0)
project(TVMAssembler VERSION 0.1.0 LANGUAGES C CXX)

add_executable(TVMAssembler src/assembler.cpp src/main.cpp)

target_include_directories(TVMAssembler PRIVATE include)