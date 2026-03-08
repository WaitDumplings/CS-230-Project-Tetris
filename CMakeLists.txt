# cmake_minimum_required(VERSION 3.16)
# project(tetris_logic LANGUAGES CXX)

# set(CMAKE_CXX_STANDARD 17)
# set(CMAKE_CXX_STANDARD_REQUIRED ON)
# set(CMAKE_CXX_EXTENSIONS OFF)

# set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR})
# message(STATUS "Executable will be output to: ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}")
# add_executable(tetris_logic
#     src/main.cpp
#     src/Board.cpp
#     src/Piece.cpp
#     src/Game.cpp
# )

# target_include_directories(tetris_logic PRIVATE
#     ${CMAKE_SOURCE_DIR}/include
# )

# if (MSVC)
#     target_compile_options(tetris_logic PRIVATE /W4)
# else()
#     target_compile_options(tetris_logic PRIVATE -Wall -Wextra -Wpedantic)
# endif()

cmake_minimum_required(VERSION 3.16)
project(TetrisGL LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(glfw3 3.3 REQUIRED)
find_package(glm REQUIRED)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR})

add_library(glad STATIC external/glad/src/glad.c)
target_include_directories(glad PUBLIC external/glad/include)

add_executable(tetris
  src/main.cpp
  src/Render.cpp
  src/Board.cpp
  src/Game.cpp
  src/Piece.cpp
)

target_include_directories(tetris PRIVATE
  src
  external/glad/include
  ${CMAKE_SOURCE_DIR}/include
)

target_link_libraries(tetris PRIVATE glfw glad glm::glm)

if(APPLE)
  target_link_libraries(tetris PRIVATE
    "-framework OpenGL"
    "-framework Cocoa"
    "-framework IOKit"
    "-framework CoreVideo"
  )
endif()