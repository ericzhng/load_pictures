
cmake_minimum_required(VERSION 3.25)

project(ImageLoader
		DESCRIPTION "Load Image"
		LANGUAGES CXX)

# 1. Set C++ Standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Fix MSVC runtime library to use MultiThreadedDLL (MD) for all configurations
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
endif()

set(UTILITY_INCLUDE_DIR "${PROJECT_SOURCE_DIR}/png_loader/include")

# Find OpenGL (still needed system-wide for now)
find_package(glfw3 REQUIRED)

include_directories(${UTILITY_INCLUDE_DIR})

add_subdirectory(png_loader)

add_subdirectory(app)
