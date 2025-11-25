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

# Find 0MQ dependencies
find_package(PkgConfig REQUIRED)
pkg_check_modules(ZMQ REQUIRED libzmq)
pkg_check_modules(CPPZMQ REQUIRED cppzmq)

# Server executable (headless)
add_executable(server
        src/Server_GameClient_Code/server_entry.cpp
        src/Server_GameClient_Code/server_entry.h
        src/Server_GameClient_Code/GameServer.cpp
        src/Server_GameClient_Code/Server_Object_Manager.cpp
 src/physics.cpp
 src/entity.cpp
 src/entity_pool.cpp
 src/Config.cpp
 src/debug_system.cpp
 src/Config.h
 src/data_structs.h
 src/IGame.h
 src/entity_id.h
 src/entity_pool.h
 src/debug_system.h
 debug_config.h
 src/Server_Files/Server_Networking.cpp
 src/Server_Files/Server_Networking.h
 src/Server_Files/ServerRenderer.cpp
 src/Server_Files/ServerRenderer.h
 src/Server_Files/ServerEntityManager.cpp
 src/Server_Files/ServerEntityManager.h
  src/JobSystem.cpp
  src/JobSystem.h
  src/destruction_queue.cpp
  src/destruction_queue.h
  src/Server_GameClient_Code/server_main.cpp
 src/camera_manager.cpp
 src/camera_manager.h
        src/ComponentSystem/Component.h
        src/ComponentSystem/engineComponents.cpp
        src/ComponentSystem/engineComponents.h
        src/UUID.cpp
        src/UUID.h
        src/Render.cpp
        src/Render.h
  src/EventEngineDelegates/ObjectEvents.cpp
  src/EventEngineDelegates/ObjectEvents.h
        src/EventEngineDelegates/EngineNetworkEvents.cpp
        src/EventEngineDelegates/EngineNetworkEvents.h
        src/ComponentSystem/ComponentPool.h
)

# Client executable (with SDL)
add_executable(client
        src/Client_Files/client_main.cpp
 src/physics.cpp
 src/entity.cpp
       src/Client_Files/entity_manager.cpp
 src/entity_pool.cpp
        src/destruction_queue.cpp
        src/InputSystem.cpp
       src/Client_Files/window_manager.cpp
 src/Engine.cpp
    #    src/Legacy_Code/Game.cpp
       src/Client_Files/network_manager.cpp
 src/Config.cpp
        src/Timeline.cpp
 src/debug_system.cpp
 src/Config.h
        src/Timeline.h
       src/data_structs.h
 src/Engine.h
 src/IGame.h
 src/entity_id.h
 src/entity_pool.h
        src/destruction_queue.h
       src/Client_Files/network_manager.h
 src/debug_system.h
        src/JobSystem.cpp
        src/JobSystem.h
 debug_config.h
       src/Client_Files/window_manager.cpp
       src/network_structs.h
        src/Client_Files/NetworkedGame.cpp
        src/Client_Files/NetworkedGame.h
 src/camera_manager.cpp
 src/camera_manager.h
        src/ComponentSystem/Component.h
        src/ComponentSystem/engineComponents.cpp
        src/ComponentSystem/engineComponents.h
        src/UUID.cpp
        src/UUID.h
        src/EventSystem/EventTypes.h
        src/EventSystem/Event.h
        src/EventSystem/EventHandler.h
        src/EventEngineDelegates/PhysicsEvents.cpp
        src/EventEngineDelegates/PhysicsEvents.h
        src/Render.cpp
        src/Render.h
        src/EventEngineDelegates/InputEvents.cpp
        src/EventEngineDelegates/InputEvents.h
        src/EventEngineDelegates/RenderEvents.cpp
        src/EventEngineDelegates/RenderEvents.h
        src/EventEngineDelegates/ObjectEvents.cpp
        src/EventEngineDelegates/ObjectEvents.h
 src/Server_GameClient_Code/serialize.h
 src/Server_GameClient_Code/ReplayManager.cpp
        src/Cient_Game_Files/PlayerController.cpp
        src/Cient_Game_Files/PlayerController.h
        src/EventEngineDelegates/ClientNetworkEvents.cpp
        src/EventEngineDelegates/ClientNetworkEvents.h
        src/EventEngineDelegates/ReplayEvents.cpp
        src/EventEngineDelegates/ReplayEvents.h
        src/ComponentSystem/ComponentPool.h
)

## Single player executable (with SDL, no networking)
#add_executable(main
#  src/main.cpp
#  src/physics.cpp
#  src/entity.cpp
#        src/Client_Files/entity_manager.cpp
#  src/entity_pool.cpp
#        src/Client_Files/destruction_queue.cpp
#  src/input.cpp
#        src/Client_Files/window_manager.cpp
#  src/Engine.cpp
#        src/Legacy_Code/Game.cpp
#  src/Config.cpp
#        src/Client_Files/Timeline.cpp
#  src/debug_system.cpp
#  src/Config.h
#        src/Client_Files/Timeline.h
#        src/data_structs.h
#  src/Engine.h
#  src/IGame.h
#  src/entity_id.h
#  src/entity_pool.h
#        src/Client_Files/destruction_queue.h
#  src/debug_system.h
#        src/Client_Files/JobSystem.cpp
#        src/Client_Files/JobSystem.h
#  debug_config.h
#  src/ComponentTypes.hpp
#  src/ComponentManager.hpp
#  src/ComponentManager.cpp
#  src/ComponentSystems.hpp
#  src/ComponentSystems.cpp
#  src/ComponentEntity.hpp
#  src/ComponentEntity.cpp
#  src/EntityComponentBridge.hpp
#  src/EntityComponentBridge.cpp
#  src/camera_manager.cpp
#  src/camera_manager.h
#)

# Peer2Peer executable (DISABLED - PeerGame is deprecated)
#add_executable(peer2peer
#        src/Peer2Peer_GameClient_Files/peer2peer_main.cpp
#        src/Peer2Peer_GameClient_Files/PeerGame.cpp
#        src/Peer2Peer_GameClient_Files/PeerGame.h
#        src/Server_GameClient_Code/server_entry.cpp
#        src/Server_GameClient_Code/server_entry.h
#  src/physics.cpp
#  src/entity.cpp
#  src/Client_Files/entity_manager.cpp
#  src/entity_pool.cpp
#        src/destruction_queue.cpp
#  src/input.cpp
#  src/Client_Files/window_manager.cpp
#  src/Engine.cpp
#  src/Client_Files/network_manager.cpp
#  src/Config.cpp
#  src/Client_Files/Timeline.cpp
#  src/debug_system.cpp
#  src/Config.h
#  src/Client_Files/Timeline.h
#  src/data_structs.h
#  src/Engine.h
#  src/IGame.h
#  src/entity_id.h
#  src/entity_pool.h
#        src/destruction_queue.h
#  src/Client_Files/network_manager.h
#  src/debug_system.h
#        src/JobSystem.cpp
#        src/JobSystem.h
#  debug_config.h
#  src/Client_Files/window_manager.cpp
#  src/network_structs.h
#        src/Server_GameClient_Code/Server_Object_Manager.cpp
#        src/Server_GameClient_Code/Server_Object_Manager.h
#        src/Server_GameClient_Code/GameServer.cpp
#        src/Server_GameClient_Code/GameServer.h
#  src/Server_Files/Server_Networking.cpp
#  src/Server_Files/Server_Networking.h
#  src/Server_Files/ServerRenderer.cpp
#  src/Server_Files/ServerRenderer.h
#  src/Server_Files/ServerEntityManager.cpp
#  src/Server_Files/ServerEntityManager.h
#  src/Server_Files/ServerJobSystem.cpp
#  src/Server_Files/ServerJobSystem.h
#  src/Server_Files/ServerDestructionQueue.cpp
#  src/Server_Files/ServerDestructionQueue.h
#        src/Server_GameClient_Code/server_entry.h
#        src/Peer2Peer_GameClient_Files/LocalMapManager.cpp
#        src/Peer2Peer_GameClient_Files/LocalMapManager.h
#  src/camera_manager.cpp
#  src/camera_manager.h
#        src/Component.cpp
#        src/Component.h
#        src/engineComponents.cpp
#        src/engineComponents.h
#        src/UUID.cpp
#        src/UUID.h
#        src/Peer2Peer_GameClient_Files/PeerGameServerHandling.cpp
#        src/Peer2Peer_GameClient_Files/PeerGameServerHandling.h
#)

# Link libraries for server (SDL needed for physics/entity code, but no rendering)
target_include_directories(server PRIVATE ${ZMQ_INCLUDE_DIRS} ${CPPZMQ_INCLUDE_DIRS})
target_link_directories(server PRIVATE ${ZMQ_LIBRARY_DIRS})
target_link_libraries(server PRIVATE SDL3::SDL3 SDL3_image::SDL3_image ${ZMQ_LIBRARIES})

# Link libraries for client (SDL + 0MQ)
target_include_directories(client PRIVATE ${ZMQ_INCLUDE_DIRS} ${CPPZMQ_INCLUDE_DIRS})
target_link_directories(client PRIVATE ${ZMQ_LIBRARY_DIRS})
target_link_libraries(client PRIVATE SDL3::SDL3 SDL3_image::SDL3_image ${ZMQ_LIBRARIES})

# Link libraries for peer2peer (DISABLED - PeerGame is deprecated)
#target_include_directories(peer2peer PRIVATE ${ZMQ_INCLUDE_DIRS} ${CPPZMQ_INCLUDE_DIRS})
#target_link_directories(peer2peer PRIVATE ${ZMQ_LIBRARY_DIRS})
#target_link_libraries(peer2peer PRIVATE SDL3::SDL3 SDL3_image::SDL3_image ${ZMQ_LIBRARIES})

# Link libraries for single player (SDL only, no networking)
#target_link_libraries(main PRIVATE SDL3::SDL3 SDL3_image::SDL3_image)

target_compile_options(server PRIVATE
        $<$<CONFIG:Debug>:-O0 -g3 -fno-omit-frame-pointer -fno-inline>
)
target_compile_options(client PRIVATE
        $<$<CONFIG:Debug>:-O0 -g3 -fno-omit-frame-pointer -fno-inline>
)
#target_compile_options(main PRIVATE
#        $<$<CONFIG:Debug>:-O0 -g3 -fno-omit-frame-pointer -fno-inline>
#)
#
target_compile_definitions(server PRIVATE
  $<$<CONFIG:Debug>:DEBUG=1>
  $<$<CONFIG:Release>:NDEBUG=1>
)
target_compile_definitions(client PRIVATE
  $<$<CONFIG:Debug>:DEBUG=1>
  $<$<CONFIG:Release>:NDEBUG=1>
)
#target_compile_definitions(main PRIVATE
#  $<$<CONFIG:Debug>:DEBUG=1>
#  $<$<CONFIG:Release>:NDEBUG=1>
#)

# Compile options for peer2peer (DISABLED - PeerGame is deprecated)
#target_compile_options(peer2peer PRIVATE
#        $<$<CONFIG:Debug>:-O0 -g3 -fno-omit-frame-pointer -fno-inline>
#)
#target_compile_definitions(peer2peer PRIVATE
#        $<$<CONFIG:Debug>:DEBUG=1>
#        $<$<CONFIG:Release>:NDEBUG=1>
#)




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

  # Sanitizer for peer2peer (DISABLED - PeerGame is deprecated)
  #foreach(target peer2peer)
  #  target_compile_options(${target} PRIVATE ${SANITIZER_FLAGS})
  #  target_link_options(${target} PRIVATE ${SANITIZER_FLAGS})
  #endforeach()

endif()
