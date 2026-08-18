cmake_minimum_required(VERSION 3.20)
project(NeuralNoir)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

file(GLOB_RECURSE SOURCES "src/**/*.cpp" "main.cpp")

add_executable(NeuralNoir ${SOURCES})

target_include_directories(NeuralNoir PRIVATE
    src
    dependencies
)