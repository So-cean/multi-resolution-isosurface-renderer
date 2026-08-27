cmake_minimum_required(VERSION 3.24)
project(isoviz LANGUAGES CXX)

include(CTest)

option(ISOVIZ_ENABLE_CUDA "Build the CUDA compute backend" OFF)
option(ISOVIZ_ENABLE_VULKAN "Build the Vulkan compute backend" OFF)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_subdirectory(native)
