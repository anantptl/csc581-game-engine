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

find_package(SDL3 REQUIRED)
find_package(SDL3_image REQUIRED)

# Find 0MQ dependencies
find_package(PkgConfig REQUIRED)
pkg_check_modules(ZMQ REQUIRED libzmq)
pkg_check_modules(CPPZMQ REQUIRED cppzmq)

# KrishGame client-server executable (based on MainProject's client-server structure)
add_executable(krish_game
  src/main.cpp
  src/KrishGame.cpp
  src/KrishGame.h
  # Client_Files (NetworkedGame for client-server architecture)
  ../MainProject/src/Client_Files/NetworkedGame.cpp
  ../MainProject/src/Client_Files/NetworkedGame.h
  # Server_GameClient_Code files (needed for ReplayManager and serialization)
  ../MainProject/src/Server_GameClient_Code/serialize.h
  ../MainProject/src/Server_GameClient_Code/ReplayManager.cpp
  ../MainProject/src/Server_GameClient_Code/ReplayManager.h
  # Core engine files
  ../MainProject/src/physics.cpp
  ../MainProject/src/physics.h
  ../MainProject/src/entity.cpp
  ../MainProject/src/entity.h
  ../MainProject/src/entity_pool.cpp
  ../MainProject/src/entity_pool.h
  ../MainProject/src/entity_id.h
  ../MainProject/src/destruction_queue.cpp
  ../MainProject/src/destruction_queue.h
  ../MainProject/src/input.cpp
  ../MainProject/src/input.h
  ../MainProject/src/Engine.cpp
  ../MainProject/src/Engine.h
  ../MainProject/src/IGame.h
  ../MainProject/src/Config.cpp
  ../MainProject/src/Config.h
  ../MainProject/src/data_structs.h
  ../MainProject/src/debug_system.cpp
  ../MainProject/src/debug_system.h
  ../MainProject/debug_config.h
  # Client_Files
  ../MainProject/src/Client_Files/entity_manager.cpp
  ../MainProject/src/Client_Files/entity_manager.h
  ../MainProject/src/Client_Files/window_manager.cpp
  ../MainProject/src/Client_Files/window_manager.h
  ../MainProject/src/Client_Files/network_manager.cpp
  ../MainProject/src/Client_Files/network_manager.h
  ../MainProject/src/Client_Files/Timeline.cpp
  ../MainProject/src/Client_Files/Timeline.h
  ../MainProject/src/network_structs.h
  # Component system
  ../MainProject/src/Component.cpp
  ../MainProject/src/Component.h
  ../MainProject/src/engineComponents.cpp
  ../MainProject/src/engineComponents.h
  # UUID system
  ../MainProject/src/UUID.cpp
  ../MainProject/src/UUID.h
  # Camera
  ../MainProject/src/camera_manager.cpp
  ../MainProject/src/camera_manager.h
  # Job system
  ../MainProject/src/JobSystem.cpp
  ../MainProject/src/JobSystem.h
  # Render system
  ../MainProject/src/Render.cpp
  ../MainProject/src/Render.h
  # Event system
  ../MainProject/src/EventSystem/EventTypes.h
  ../MainProject/src/EventSystem/Event.h
  ../MainProject/src/EventSystem/EventHandler.h
  ../MainProject/src/EventSystem/event_handler.h
  ../MainProject/src/EventSystem/event_manager.h
  # Event delegates
  ../MainProject/src/EventDelegates/InputEvents.cpp
  ../MainProject/src/EventDelegates/InputEvents.h
  ../MainProject/src/EventDelegates/PhysicsEvents.cpp
  ../MainProject/src/EventDelegates/PhysicsEvents.h
  ../MainProject/src/EventDelegates/RenderEvents.cpp
  ../MainProject/src/EventDelegates/RenderEvents.h
  ../MainProject/src/EventDelegates/ObjectEvents.cpp
  ../MainProject/src/EventDelegates/ObjectEvents.h
)

# Link libraries for KrishGame client-server (SDL + 0MQ)
target_include_directories(krish_game PRIVATE 
  ${ZMQ_INCLUDE_DIRS} 
  ${CPPZMQ_INCLUDE_DIRS}
  ../MainProject/src
  ../MainProject
)
target_link_directories(krish_game PRIVATE ${ZMQ_LIBRARY_DIRS})
target_link_libraries(krish_game PRIVATE SDL3::SDL3 SDL3_image::SDL3_image ${ZMQ_LIBRARIES})

# Debug compilation options
target_compile_options(krish_game PRIVATE
  $<$<CONFIG:Debug>:-O0 -g3 -fno-omit-frame-pointer -fno-inline>
)

# Debug definitions
target_compile_definitions(krish_game PRIVATE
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

  target_compile_options(krish_game PRIVATE ${SANITIZER_FLAGS})
  target_link_options(krish_game PRIVATE ${SANITIZER_FLAGS})
endif()
