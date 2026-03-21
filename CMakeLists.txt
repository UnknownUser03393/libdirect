cmake_minimum_required(VERSION 3.26)
project(untitled2)

set(CMAKE_CXX_STANDARD 20)

add_library(untitled2 core/core_demo.cpp
        core/platswap/platswap.h
        core/platswap/platswap_w32.hpp
        core/platswap/platswap_unix.hpp)
