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