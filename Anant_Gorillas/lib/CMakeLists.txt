# Builds the engine into a library

# Set a minimum CMake version
cmake_minimum_required(VERSION 3.10)
project(GameEngine CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find SDL3 dependencies
find_package(SDL3 REQUIRED)
find_package(SDL3_image REQUIRED)

# Find 0MQ dependencies
find_package(PkgConfig REQUIRED)
pkg_check_modules(ZMQ REQUIRED libzmq)
pkg_check_modules(CPPZMQ REQUIRED cppzmq)

# Create a library for the engine
add_library(GameEngine STATIC

    # Local Game Files
    # Local Client-Server
    # ../src/GameServer.cpp
    # ../src/GameServer.h
    ../src/NetworkedGame.cpp
    # ../src/NetworkedGame.h
    ../src/Cient_Game_Files/PlayerController.cpp
    # ../src/Cient_Game_Files/PlayerController.h
    # ../src/EventSystem/InputSystem.cpp
    # ../src/EventSystem/InputSystem.h
    # ../src/EventSystem/EventTypes.h

    # General Files
    ${GAME_ENGINE_SOURCE_DIR}/entity.cpp
    ${GAME_ENGINE_SOURCE_DIR}/entity_pool.cpp
    ${GAME_ENGINE_SOURCE_DIR}/physics.cpp
    ${GAME_ENGINE_SOURCE_DIR}/Engine.cpp
    ${GAME_ENGINE_SOURCE_DIR}/Config.cpp
    ${GAME_ENGINE_SOURCE_DIR}/debug_system.cpp
    ${GAME_ENGINE_SOURCE_DIR}/camera_manager.cpp
    ${GAME_ENGINE_SOURCE_DIR}/Timeline.cpp
    ${GAME_ENGINE_SOURCE_DIR}/JobSystem.cpp
    ${GAME_ENGINE_SOURCE_DIR}/destruction_queue.cpp
    ${GAME_ENGINE_SOURCE_DIR}/UUID.cpp
    ${GAME_ENGINE_SOURCE_DIR}/Render.cpp
    ${GAME_ENGINE_SOURCE_DIR}/InputSystem.cpp

    ${GAME_ENGINE_SOURCE_DIR}/ComponentSystem/Component.h
    ${GAME_ENGINE_SOURCE_DIR}/ComponentSystem/engineComponents.cpp
    ${GAME_ENGINE_SOURCE_DIR}/ComponentSystem/ComponentPool.h
    
    # Client-specfic Files
    ${GAME_ENGINE_SOURCE_DIR}/Client_Files/entity_manager.cpp
    ${GAME_ENGINE_SOURCE_DIR}/Client_Files/window_manager.cpp
    ${GAME_ENGINE_SOURCE_DIR}/Client_Files/network_manager.cpp
    ${GAME_ENGINE_SOURCE_DIR}/network_structs.h

    # Server-GameClient Files
    ${GAME_ENGINE_SOURCE_DIR}/Server_GameClient_Code/server_entry.cpp
    ${GAME_ENGINE_SOURCE_DIR}/Server_GameClient_Code/Server_Object_Manager.cpp
    ${GAME_ENGINE_SOURCE_DIR}/Server_GameClient_Code/GameServer.cpp
    ${GAME_ENGINE_SOURCE_DIR}/Server_GameClient_Code/ReplayManager.cpp
    ${GAME_ENGINE_SOURCE_DIR}/Server_GameClient_Code/serialize.h

    # Server-specific Files
    ${GAME_ENGINE_SOURCE_DIR}/Server_Files/Server_Networking.cpp
    ${GAME_ENGINE_SOURCE_DIR}/Server_Files/ServerRenderer.cpp
    ${GAME_ENGINE_SOURCE_DIR}/Server_Files/ServerEntityManager.cpp
    ${GAME_ENGINE_SOURCE_DIR}/Server_Files/ServerJobSystem.cpp

    # Event delegates
    ${GAME_ENGINE_SOURCE_DIR}/EventEngineDelegates/InputEvents.cpp
    ${GAME_ENGINE_SOURCE_DIR}/EventEngineDelegates/InputEvents.h
    ${GAME_ENGINE_SOURCE_DIR}/EventEngineDelegates/PhysicsEvents.cpp
    ${GAME_ENGINE_SOURCE_DIR}/EventEngineDelegates/PhysicsEvents.h
    ${GAME_ENGINE_SOURCE_DIR}/EventEngineDelegates/RenderEvents.cpp
    ${GAME_ENGINE_SOURCE_DIR}/EventEngineDelegates/RenderEvents.h
    ${GAME_ENGINE_SOURCE_DIR}/EventEngineDelegates/ObjectEvents.cpp
    ${GAME_ENGINE_SOURCE_DIR}/EventEngineDelegates/ObjectEvents.h
    ${GAME_ENGINE_SOURCE_DIR}/EventEngineDelegates/EngineNetworkEvents.cpp
    ${GAME_ENGINE_SOURCE_DIR}/EventEngineDelegates/EngineNetworkEvents.h
    ${GAME_ENGINE_SOURCE_DIR}/EventEngineDelegates/ClientNetworkEvents.cpp
    ${GAME_ENGINE_SOURCE_DIR}/EventEngineDelegates/ClientNetworkEvents.h
    ${GAME_ENGINE_SOURCE_DIR}/EventEngineDelegates/ReplayEvents.cpp
    ${GAME_ENGINE_SOURCE_DIR}/EventEngineDelegates/ReplayEvents.h

    # Event system
    ${GAME_ENGINE_SOURCE_DIR}/EventSystem/EventTypes.h
    ${GAME_ENGINE_SOURCE_DIR}/EventSystem/Event.h
    ${GAME_ENGINE_SOURCE_DIR}/EventSystem/EventHandler.h
    ${GAME_ENGINE_SOURCE_DIR}/EventSystem/event_handler.h
    ${GAME_ENGINE_SOURCE_DIR}/EventSystem/event_manager.h

    # Player Controller
    # ${GAME_ENGINE_SOURCE_DIR}/Cient_Game_Files/PlayerController.cpp
)

# Public include directories
target_include_directories(GameEngine
    PUBLIC
        ${CMAKE_SOURCE_DIR}/src
        ${GAME_ENGINE_SOURCE_DIR}
        ${GAME_ENGINE_SOURCE_DIR}/..
        ${ZMQ_INCLUDE_DIRS}
        ${CPPZMQ_INCLUDE_DIRS}
)

# Link the engine against dependencies
target_link_libraries(GameEngine
    PUBLIC
        SDL3::SDL3
        SDL3_image::SDL3_image
        ${ZMQ_LIBRARIES}
        ${CPPZMQ_LIBRARIES}
)

target_link_directories(GameEngine 
    PUBLIC 
        ${ZMQ_LIBRARY_DIRS}
)
