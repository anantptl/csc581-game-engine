cmake_minimum_required(VERSION 3.10)
project(FeelingLoopy CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)  # VSCode/clangd

# Default to Debug for single-config generators (Makefiles/Ninja)
if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
  message(STATUS "No build type specified; defaulting to Debug")
  set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()
set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS Debug Release RelWithDebInfo MinSizeRel)

find_package(SDL3 REQUIRED)
find_package(SDL3_image REQUIRED)

add_executable(main
  src/main.cpp
  src/physics.cpp
  src/entity.cpp
  src/entity_manager.cpp
  src/entity_pool.cpp
  src/destruction_queue.cpp
  src/input.cpp
  src/window_manager.cpp
  src/Engine.cpp
  src/Game.cpp
  src/Config.cpp
  # headers are optional to list; they don't build objects:
  src/Config.h
  src/structs.h
  src/Engine.h
  src/IGame.h
  src/entity_id.h
  src/entity_pool.h
  src/destruction_queue.h
)

target_link_libraries(main PRIVATE SDL3::SDL3 SDL3_image::SDL3_image)

# Strong debug experience (only when building Debug)
target_compile_options(main PRIVATE
        $<$<CONFIG:Debug>:-O0 -g3 -fno-omit-frame-pointer -fno-inline>
)

# (Optional) helpful defines per config
target_compile_definitions(main PRIVATE
  $<$<CONFIG:Debug>:DEBUG=1>
  $<$<CONFIG:Release>:NDEBUG=1>
)
