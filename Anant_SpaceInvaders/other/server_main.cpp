//
// Created by eh396 on 10/6/25.
//

// #include "server_entry.h"
// #include "debug_system.h"
#include "GameServer.h"
#include <iostream>

int main() {
    // return server_entry::serverStart();
    // DebugSystem::initialize();
    // INFO_LOG("SpaceInvadersServer", "Starting SpaceInvaders server");

    GameServer server;
    if (!server.initialize()) {
        std::cerr << "Failed to initialize server" << std::endl;
        return 1;
    }

    // INFO_LOG("SpaceInvadersServer", "Server initialized, starting main loop");
    server.run();

    // INFO_LOG("SpaceInvadersServer", "Server shutting down");
    // DebugSystem::shutdown();
    return 0;
}