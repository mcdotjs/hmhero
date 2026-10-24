cmake_minimum_required(VERSION 4.0)
project(handmade_project)

set(CMAKE_CXX_STANDARD 20)

add_executable(handmade_project repo/code/win32_handmade.cpp
        repo/code/handmade.h)
