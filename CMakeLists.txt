cmake_minimum_required(VERSION 3.16)
project(GeometryDashFlare VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SDL2 REQUIRED)

add_executable(geometry_dash_flare src/main.cpp)
target_link_libraries(geometry_dash_flare PRIVATE SDL2::SDL2)
