cmake_minimum_required(VERSION 3.16)
project(tetris_logic LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR})
message(STATUS "Executable will be output to: ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}")
add_executable(tetris_logic
    src/main.cpp
    src/board.cpp
    src/piece.cpp
)

target_include_directories(tetris_logic PRIVATE
    ${CMAKE_SOURCE_DIR}/include
)

if (MSVC)
    target_compile_options(tetris_logic PRIVATE /W4)
else()
    target_compile_options(tetris_logic PRIVATE -Wall -Wextra -Wpedantic)
endif()