cmake_minimum_required(VERSION 3.10)
project(GravityGame)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(SDL3 REQUIRED)
find_package(SDL3_image REQUIRED)

add_executable(gravity_game src/main.cpp
        src/physics.cpp
        src/entity.cpp
        src/structs.h
        src/input.h
        src/entity_manager.cpp
        src/input.cpp
        src/window_manager.cpp
        src/window_manager.h
)

target_link_libraries(gravity_game
    SDL3::SDL3
    SDL3_image::SDL3_image
)
