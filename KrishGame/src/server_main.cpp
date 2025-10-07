#include "Server_Files/GameServer.h"
#include "debug_system.h"
#include <exception>

int main() {
    DebugSystem::initialize();
    INFO_LOG("KrishServer", "Starting KrishGame server");
    try {
        GameServer server;
        if (!server.initialize()) {
            ERROR_LOG("KrishServer", "Failed to initialize server");
            return 1;
        }
        INFO_LOG("KrishServer", "Server running. Press Ctrl+C to stop.");
        server.run();
        server.stop();
        INFO_LOG("KrishServer", "Server stopped.");
        DebugSystem::printMemoryStats();
        DebugSystem::shutdown();
        return 0;
    } catch (const std::exception &e) {
        CRITICAL_LOG("KrishServer", "Server error: " + std::string(e.what()));
        return 1;
    } catch (...) {
        CRITICAL_LOG("KrishServer", "Unknown exception in server main");
        return 1;
    }
}
