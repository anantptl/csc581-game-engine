cmake_minimum_required(VERSION 3.10)
project(GameEngine CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SDL3 REQUIRED)
find_package(SDL3_image REQUIRED)

# Create a static library from the engine source
add_library(GameEngine STATIC
    ../MainProject/src/Engine.cpp
    ../MainProject/src/Engine.h
    ../MainProject/src/IGame.h
    ../MainProject/src/entity.cpp
    ../MainProject/src/entity.h
    ../MainProject/src/entity_manager.cpp
    ../MainProject/src/entity_manager.h
    ../MainProject/src/input.cpp
    ../MainProject/src/input.h
    ../MainProject/src/window_manager.cpp
    ../MainProject/src/window_manager.h
    ../MainProject/src/physics.cpp
    ../MainProject/src/physics.h
    ../MainProject/src/structs.h
)

target_link_libraries(GameEngine PRIVATE SDL3::SDL3 SDL3_image::SDL3_image)

# Include directories for headers
target_include_directories(GameEngine PUBLIC ../MainProject/src)
