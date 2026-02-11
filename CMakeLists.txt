cmake_minimum_required(VERSION 3.10)

project(d3drenderer CXX)

add_executable(dummy src/main.cpp)

target_include_directories(dummy PRIVATE
    "${CMAKE_SOURCE_DIR}/../freetype/include"
    "${CMAKE_SOURCE_DIR}/../SDL/include"
    "${CMAKE_SOURCE_DIR}/../glad/include"
    "${CMAKE_SOURCE_DIR}/../JoltPhysics-5.3.0"
    "${CMAKE_SOURCE_DIR}/../glm"
)

target_compile_definitions(dummy PRIVATE)
