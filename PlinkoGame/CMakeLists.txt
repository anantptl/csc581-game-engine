cmake_minimum_required(VERSION 3.10)
project(PlinkoGame CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Default to Debug for single-config generators (Makefiles/Ninja)
if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
  message(STATUS "No build type specified; defaulting to Debug")
  set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()
set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS Debug Release RelWithDebInfo MinSizeRel)

# Set the engine paths to constants (use absolute paths)
get_filename_component(GAME_ENGINE_SOURCE_DIR "${CMAKE_SOURCE_DIR}/../MainProject/src" ABSOLUTE)
set(GAME_ENGINE_LIBRARY_DIR lib/)

# Create the path for the engine and add the sub directory
add_subdirectory(${GAME_ENGINE_LIBRARY_DIR} GameEngine)

# PlinkoGame client executable
add_executable(client
  src/client_main.cpp
)

# PlinkoGame server executable (headless server)
add_executable(server
  src/server_main.cpp
)

# Link both executables to the GameEngine library
target_link_libraries(client PRIVATE GameEngine)
target_link_libraries(server PRIVATE GameEngine)

# Debug compilation options
target_compile_options(client PRIVATE
  $<$<CONFIG:Debug>:-O0 -g3 -fno-omit-frame-pointer -fno-inline>
)
target_compile_options(server PRIVATE
  $<$<CONFIG:Debug>:-O0 -g3 -fno-omit-frame-pointer -fno-inline>
)

# Debug definitions
target_compile_definitions(client PRIVATE
  $<$<CONFIG:Debug>:DEBUG=1>
  $<$<CONFIG:Release>:NDEBUG=1>
)
target_compile_definitions(server PRIVATE
  $<$<CONFIG:Debug>:DEBUG=1>
  $<$<CONFIG:Release>:NDEBUG=1>
)

# ThreadSanitizer / AddressSanitizer setup
# On editors w/ not enough heap --> this causes rendering issues
option(ENABLE_SANITIZERS "Enable ThreadSanitizer for race detection" OFF)

if(ENABLE_SANITIZERS AND CMAKE_BUILD_TYPE STREQUAL "Debug" AND NOT WIN32)
  message(STATUS "Building with ThreadSanitizer enabled")

  set(SANITIZER_FLAGS
          -fsanitize=thread
          -fno-omit-frame-pointer
          -fno-optimize-sibling-calls
  )

  target_compile_options(client PRIVATE ${SANITIZER_FLAGS})
  target_link_options(client PRIVATE ${SANITIZER_FLAGS})
  target_compile_options(server PRIVATE ${SANITIZER_FLAGS})
  target_link_options(server PRIVATE ${SANITIZER_FLAGS})
endif()
