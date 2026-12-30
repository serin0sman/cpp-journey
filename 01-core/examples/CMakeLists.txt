cmake_minimum_required(VERSION 3.24)
project(quantity_example LANGUAGES CXX)

# Standalone consumer of the installed `quantity` package.
#
# It is NOT part of the library build: it only knows the installed package,
# discovered with find_package(quantity CONFIG REQUIRED). Build it after
# installing 01-core:
#
#   cmake --install build/debug --prefix build/install
#   cmake -S examples -B build/examples -G Ninja -DCMAKE_PREFIX_PATH=$PWD/build/install
#   cmake --build build/examples
#   ./build/examples/hubble
#
# CTest's `consumer_example_builds` runs the install/configure/build steps for
# you in a scratch directory under build/debug/consumer.

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(quantity CONFIG REQUIRED)

add_executable(hubble hubble.cpp)
target_link_libraries(hubble PRIVATE quantity::quantity)
