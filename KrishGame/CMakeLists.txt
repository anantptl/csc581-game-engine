cmake_minimum_required(VERSION 3.10)
project(KrishGame CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Default to Debug for single-config generators (Makefiles/Ninja)
if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
  message(STATUS "No build type specified; defaulting to Debug")
  set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()
set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS Debug Release RelWithDebInfo MinSizeRel)

# Add the engine library directory (sibling to KrishGame)
set(ENGINE_LIB_DIR ../EngineLib)

find_package(SDL3 REQUIRED)
find_package(SDL3_image REQUIRED)

# Add the engine library as a subdirectory
add_subdirectory(${ENGINE_LIB_DIR} GameEngine)

add_executable(krish_game
    src/main.cpp
    src/KrishGame.cpp
    src/KrishGame.h
)

target_link_libraries(krish_game PRIVATE GameEngine SDL3::SDL3 SDL3_image::SDL3_image)

# Strong debug experience (only when building Debug)
target_compile_options(krish_game PRIVATE
  $<$<CONFIG:Debug>:-Og -g3 -fno-omit-frame-pointer -fno-inline>
)

# (Optional) helpful defines per config
target_compile_definitions(krish_game PRIVATE
  $<$<CONFIG:Debug>:DEBUG=1>
  $<$<CONFIG:Release>:NDEBUG=1>
)
