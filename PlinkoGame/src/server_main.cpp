#include "GameServer.h"
#include "debug_system.h"
#include <iostream>

int main() {
    DebugSystem::initialize();
    INFO_LOG("PlinkoGameServer", "Starting PlinkoGame server");

    GameServer server;
    if (!server.initialize()) {
        std::cerr << "Failed to initialize server" << std::endl;
        return 1;
    }

    INFO_LOG("PlinkoGameServer", "Server initialized, starting main loop");
    server.run();

    INFO_LOG("PlinkoGameServer", "Server shutting down");
    DebugSystem::shutdown();
    return 0;
}
