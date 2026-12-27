cmake_minimum_required(VERSION 3.20)
project(cotParser LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)   # -std=c++20 instead of gnu++20
set(WARNINGS -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion -Wold-style-cast
        -Wuseless-cast -Wcast-align -Wnon-virtual-dtor -Woverloaded-virtual -Wnull-dereference -Wdouble-promotion
        -Wformat=2 -Wduplicated-cond -Wduplicated-branches -Wlogical-op $<$<CONFIG:Debug>:-Werror>)

enable_testing() # enabled on the root so all sub-projects register too

add_subdirectory(core)
add_subdirectory(phase1)
add_subdirectory(phase2)
