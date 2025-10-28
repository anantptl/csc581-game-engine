cmake_minimum_required(VERSION 3.10)
project(AnantGame CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Set the engine paths to constants
set(GAME_ENGINE_SOURCE_DIR ../../MainProject/src)
set(GAME_ENGINE_LIBRARY_DIR lib/)

# Create the path for the engine and add the sub directory
add_subdirectory(${GAME_ENGINE_LIBRARY_DIR} GameEngine)

# # Standalone game (no networking)
# add_executable(mygame
#     src/main.cpp
#     src/MyGame.cpp
#     src/MyGame.h
# )
# target_link_libraries(mygame PRIVATE GameEngine)

# Server-client game (Pub/Sub)
# Headless Server
add_executable(server
    src/server_main.cpp
)
target_link_libraries(server PRIVATE GameEngine)

# Client for client-server
add_executable(client
    src/client_main.cpp
)
target_link_libraries(client PRIVATE GameEngine)


# # Peer-to-Peer executable
# add_executable(p2p
#     src/peer2peer_main.cpp
#     src/PeerGame.cpp
#     src/PeerGame.h
# )
# target_link_libraries(p2p PRIVATE GameEngine)