#include "GameServer.h"
#include "../debug_system.h"
#include "../entity.h"
#include "../physics.h"
#include <chrono>
#include <iostream>
#include <thread>
#include "server_entry.h"

int server_entry::serverStart() {
    // Initialize debug system first
    // prevent reinit inside same process
    if (!DebugSystem::getInstance().initialized_) {
        DebugSystem::initialize();
    } else {
        DebugSystem::info("Server", "Reusing existing DebugSystem instance");
    }
    INFO_LOG("ServerMain", "Starting game server");

    // ENTRY POINT
    try {
        // START THE SERVER
        GameServer server;
        if (!server.initialize()) {
            ERROR_LOG("ServerMain", "Failed to initialize server");
            return 1;
        }

        // EXECUTE SERVER
        INFO_LOG("ServerMain", "Server running. Press Ctrl+C to stop.");
        server.run();
        INFO_LOG("ServerMain", "Server stopped.");

        // Explicit cleanup before exit
        DEBUG_LOG("ServerMain", "Starting cleanup sequence");
        DebugSystem::printMemoryStats();
        DebugSystem::shutdown();

        return 0;
    } catch (const std::exception &e) {
        CRITICAL_LOG("ServerMain", "Server error: " + std::string(e.what()));
        return 1;
    } catch (...) {
        CRITICAL_LOG("ServerMain", "Unknown exception in server main");
        return 1;
    }
}
