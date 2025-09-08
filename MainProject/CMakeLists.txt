cmake_minimum_required(VERSION 3.10)
project(FeelingLoopy)

set(CMAKE_CXX_STANDARD 17)

find_package(SDL3 REQUIRED)
find_package(SDL3_image REQUIRED)

add_executable(main src/main.cpp
    src/physics.cpp
    src/entity.cpp
    src/structs.h
    src/entity_manager.cpp
    src/input.cpp
    src/window_manager.cpp
    src/Engine.cpp
    src/Engine.h
    src/Game.cpp
    src/IGame.h
)

target_link_libraries(main PRIVATE SDL3::SDL3 SDL3_image::SDL3_image)
