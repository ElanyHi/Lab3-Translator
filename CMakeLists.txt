cmake_minimum_required(VERSION 3.10)

option(BUILD_SAMPLES ON)


set(PROJECT_NAME lab3_translator)
project(${PROJECT_NAME})

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(include)

add_subdirectory(gtest)

if(BUILD_SAMPLES)
    add_subdirectory(samples)
endif()

enable_testing()
add_subdirectory(test)

add_executable(sample_translator samples/sample_translator.cpp)

add_executable(win_translator WIN32 samples/win_translator.cpp)
target_include_directories(win_translator PRIVATE include)