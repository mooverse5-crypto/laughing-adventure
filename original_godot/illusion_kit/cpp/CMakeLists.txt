cmake_minimum_required(VERSION 3.18)
project(pink_manor_illusion LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(NOT DEFINED GODOT_CPP_DIR)
    message(FATAL_ERROR "Set GODOT_CPP_DIR to your godot-cpp checkout.")
endif()

add_subdirectory(${GODOT_CPP_DIR} godot-cpp)
add_library(pink_manor_illusion SHARED
    src/register_types.cpp
    src/mansion_illusion_controller.cpp
)

target_include_directories(pink_manor_illusion PRIVATE src)
target_link_libraries(pink_manor_illusion PRIVATE godot-cpp)
