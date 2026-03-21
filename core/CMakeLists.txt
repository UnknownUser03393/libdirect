cmake_minimum_required(VERSION 3.26)
project(untitled2)

set(CMAKE_CXX_STANDARD 20)

add_library(untitled2 core_demo.cpp
        platswap/platswap.h
        platswap/platswap_w32.hpp
        platswap/platswap_unix.hpp)
