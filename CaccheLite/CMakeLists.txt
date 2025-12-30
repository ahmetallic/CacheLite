cmake_minimum_required(VERSION 3.10)
project(CacheLite VERSION 1.0)

# Specify C++ Standard (C++17 required for shared_mutex)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# Add compiler warnings to ensure high code quality (Resume standard)
if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Include directory
include_directories(include)

# Create executable
add_executable(CacheLite src/main.cpp)