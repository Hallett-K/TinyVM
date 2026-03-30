cmake_minimum_required(VERSION 3.10.0)
project(TVM VERSION 0.1.0 LANGUAGES C CXX)

add_executable(TVM src/cpu.cpp src/main.cpp)

target_include_directories(TVM PRIVATE include)
target_precompile_headers(TVM PRIVATE include/pch.h)