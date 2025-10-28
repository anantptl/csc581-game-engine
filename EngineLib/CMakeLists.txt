cmake_minimum_required(VERSION 3.10)
project(GameEngine CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SDL3 REQUIRED)
find_package(SDL3_image REQUIRED)

# ZeroMQ (for networking modules)
find_package(PkgConfig REQUIRED)
pkg_check_modules(ZMQ REQUIRED libzmq)
pkg_check_modules(CPPZMQ REQUIRED cppzmq)

# Create a static library from the engine source
add_library(GameEngine STATIC
    # Core engine loop and interfaces
    ../MainProject/src/Engine.cpp
    ../MainProject/src/Engine.h
    ../MainProject/src/IGame.h

    # Config and utilities
    ../MainProject/src/Config.cpp
    ../MainProject/src/Config.h
    ../MainProject/src/Client_Files/Timeline.cpp
    ../MainProject/src/Client_Files/Timeline.h

    # Debug and diagnostics
    ../MainProject/src/debug_system.cpp
    ../MainProject/src/debug_system.h

    # Entity system
    ../MainProject/src/entity.cpp
    ../MainProject/src/entity.h
    ../MainProject/src/entity_id.h
    ../MainProject/src/entity_pool.cpp
    ../MainProject/src/entity_pool.h
    ../MainProject/src/Client_Files/destruction_queue.cpp
    ../MainProject/src/Client_Files/destruction_queue.h
    ../MainProject/src/Client_Files/entity_manager.cpp
    ../MainProject/src/Client_Files/entity_manager.h

    # Input and windowing
    ../MainProject/src/input.cpp
    ../MainProject/src/input.h
    ../MainProject/src/Client_Files/window_manager.cpp
    ../MainProject/src/Client_Files/window_manager.h

    # Physics and math
    ../MainProject/src/physics.cpp
    ../MainProject/src/physics.h
    ../MainProject/src/data_structs.h

    # Job system (thread pool)
    ../MainProject/src/Client_Files/JobSystem.cpp
    ../MainProject/src/Client_Files/JobSystem.h

    # Game implementations (P2P networking only)
    ../MainProject/src/PeerGame.cpp
    ../MainProject/src/PeerGame.h

    # Networking (ZeroMQ based)
    ../MainProject/src/Client_Files/network_manager.cpp
    ../MainProject/src/Client_Files/network_manager.h
    ../MainProject/src/network_structs.h

    # Server-side helpers
    ../MainProject/src/server_entry.cpp
    ../MainProject/src/server_entry.h
    ../MainProject/src/Server_Files/GameServer.cpp
    ../MainProject/src/Server_Files/GameServer.h
    ../MainProject/src/Server_Files/Server_Object_Manager.cpp
    ../MainProject/src/Server_Files/Server_Object_Manager.h
    ../MainProject/src/Server_Files/Server_Networking.cpp
    ../MainProject/src/Server_Files/Server_Networking.h
    ../MainProject/src/Server_Files/ServerEntityManager.cpp
    ../MainProject/src/Server_Files/ServerEntityManager.h
    ../MainProject/src/Server_Files/ServerJobSystem.cpp
    ../MainProject/src/Server_Files/ServerJobSystem.h
    ../MainProject/src/Server_Files/ServerRenderer.cpp
    ../MainProject/src/Server_Files/ServerRenderer.h
    ../MainProject/src/Server_Files/ServerDestructionQueue.cpp
    ../MainProject/src/Server_Files/ServerDestructionQueue.h
)

target_link_libraries(GameEngine PUBLIC SDL3::SDL3 SDL3_image::SDL3_image ${ZMQ_LIBRARIES})

# Include directories for headers
target_include_directories(GameEngine PUBLIC
    ../MainProject/src
    ../MainProject
    ${ZMQ_INCLUDE_DIRS}
    ${CPPZMQ_INCLUDE_DIRS}
)

target_link_directories(GameEngine PUBLIC ${ZMQ_LIBRARY_DIRS})
