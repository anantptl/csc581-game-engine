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

# KrishGame P2P executable (based on MainProject's peer2peer)
add_executable(krish_game_p2p
  src/main.cpp
  src/KrishGame.cpp
  src/KrishGame.h
  ../MainProject/src/PeerGame.cpp
  ../MainProject/src/PeerGame.h
  ../MainProject/src/server_entry.cpp
  ../MainProject/src/server_entry.h
  ../MainProject/src/physics.cpp
  ../MainProject/src/entity.cpp
  ../MainProject/src/Client_Files/entity_manager.cpp
  ../MainProject/src/entity_pool.cpp
  ../MainProject/src/Client_Files/destruction_queue.cpp
  ../MainProject/src/input.cpp
  ../MainProject/src/Client_Files/window_manager.cpp
  ../MainProject/src/Engine.cpp
  ../MainProject/src/Client_Files/network_manager.cpp
  ../MainProject/src/Config.cpp
  ../MainProject/src/Client_Files/Timeline.cpp
  ../MainProject/src/debug_system.cpp
  ../MainProject/src/Config.h
  ../MainProject/src/Client_Files/Timeline.h
  ../MainProject/src/data_structs.h
  ../MainProject/src/Engine.h
  ../MainProject/src/IGame.h
  ../MainProject/src/entity_id.h
  ../MainProject/src/entity_pool.h
  ../MainProject/src/Client_Files/destruction_queue.h
  ../MainProject/src/Client_Files/network_manager.h
  ../MainProject/src/debug_system.h
  ../MainProject/src/Client_Files/JobSystem.cpp
  ../MainProject/src/Client_Files/JobSystem.h
  ../MainProject/debug_config.h
  ../MainProject/src/Client_Files/window_manager.cpp
  ../MainProject/src/network_structs.h
  ../MainProject/src/Server_Files/Server_Object_Manager.cpp
  ../MainProject/src/Server_Files/Server_Object_Manager.h
  ../MainProject/src/Server_Files/GameServer.cpp
  ../MainProject/src/Server_Files/GameServer.h
  ../MainProject/src/Server_Files/Server_Networking.cpp
  ../MainProject/src/Server_Files/Server_Networking.h
  ../MainProject/src/Server_Files/ServerRenderer.cpp
  ../MainProject/src/Server_Files/ServerRenderer.h
  ../MainProject/src/Server_Files/ServerEntityManager.cpp
  ../MainProject/src/Server_Files/ServerEntityManager.h
  ../MainProject/src/Server_Files/ServerJobSystem.cpp
  ../MainProject/src/Server_Files/ServerJobSystem.h
  ../MainProject/src/Server_Files/ServerDestructionQueue.cpp
  ../MainProject/src/Server_Files/ServerDestructionQueue.h
  ../MainProject/src/server_entry.h
  ../MainProject/src/PeerGameFiles/LocalMapManager.cpp
  ../MainProject/src/PeerGameFiles/LocalMapManager.h
  ../MainProject/src/camera_manager.cpp
  ../MainProject/src/camera_manager.h
  ../MainProject/src/Component.cpp
  ../MainProject/src/Component.h
  ../MainProject/src/engineComponents.cpp
  ../MainProject/src/engineComponents.h
)

# Link libraries for KrishGame P2P (SDL + 0MQ)
target_include_directories(krish_game_p2p PRIVATE 
  ${ZMQ_INCLUDE_DIRS} 
  ${CPPZMQ_INCLUDE_DIRS}
  ../MainProject/src
  ../MainProject
)
target_link_directories(krish_game_p2p PRIVATE ${ZMQ_LIBRARY_DIRS})
target_link_libraries(krish_game_p2p PRIVATE SDL3::SDL3 SDL3_image::SDL3_image ${ZMQ_LIBRARIES})

# Debug compilation options
target_compile_options(krish_game_p2p PRIVATE
  $<$<CONFIG:Debug>:-O0 -g3 -fno-omit-frame-pointer -fno-inline>
)

# Debug definitions
target_compile_definitions(krish_game_p2p PRIVATE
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

  target_compile_options(krish_game_p2p PRIVATE ${SANITIZER_FLAGS})
  target_link_options(krish_game_p2p PRIVATE ${SANITIZER_FLAGS})
endif()
