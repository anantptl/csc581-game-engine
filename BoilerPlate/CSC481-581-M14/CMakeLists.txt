cmake_minimum_required(VERSION 3.15)
project(InputSystem)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SDL3 REQUIRED)


add_executable(InputSystem
    src/main.cpp
    src/InputManager.cpp
)

target_include_directories(InputSystem PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

# Link libraries
target_link_libraries(InputSystem PRIVATE
    SDL3::SDL3
)
