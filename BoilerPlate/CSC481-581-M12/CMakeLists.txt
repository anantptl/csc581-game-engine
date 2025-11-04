cmake_minimum_required(VERSION 3.16)
project(DVDLogoEventSystem)

set(CMAKE_CXX_STANDARD 17)

find_package(SDL3 REQUIRED CONFIG)
find_package(SDL3_image REQUIRED CONFIG)

add_executable(main
    src/main.cpp
    src/EventManager.h
)

add_executable(solution
    src/solution.cpp
    src/EventManagerWithQueue.h
)

target_link_libraries(main
    PRIVATE SDL3::SDL3
)

target_link_libraries(solution
    PRIVATE SDL3::SDL3
)