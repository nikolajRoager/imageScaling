cmake_minimum_required(VERSION 4.0)
project(imageScaling)

set(CMAKE_CXX_STANDARD 20)


find_package(PNG REQUIRED)
link_libraries(png)


add_executable(imageScaling main.cpp)
