cmake_minimum_required(VERSION 3.16)
project(swiz VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(swiz
    src/main.cpp
    src/map.cpp
    src/process.cpp
    src/stb_impl.cpp
)
target_include_directories(swiz PRIVATE third_party src)
set_target_properties(swiz PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
