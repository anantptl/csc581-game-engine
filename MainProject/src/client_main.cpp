// this file was copied from a file that used boilerplate code

#include "Engine.h"
#include "Server_GameClient_Code/NetworkedGame.h"
#include "debug_system.h"
#include "Client_Files/network_manager.h"
#include <memory>
#include <unordered_map>

int main(int argc, char *argv[]) {
    // Initialize debug system first
    // DebugSystem::initialize();
    // INFO_LOG("ClientMain", "Starting networked game client");

    try {
        auto game = std::make_unique<NetworkedGame>();
        Engine engine(std::move(game));

        INFO_LOG(
            "ClientMain",
            "Running client engine with targetFps=120.0, maxRunSeconds=300.0");
        int result = engine.run(/*targetFps=*/120.0, /*maxRunSeconds=*/300.0);

        INFO_LOG("ClientMain", "Client engine finished with result: " +
                                   std::to_string(result));

        // Explicit cleanup before exit
        DEBUG_LOG("ClientMain", "Starting cleanup sequence");
        DebugSystem::printMemoryStats();
        DebugSystem::shutdown();

        return result;
    } catch (const std::exception &e) {
        CRITICAL_LOG("ClientMain",
                     "Exception in client main: " + std::string(e.what()));
        return 1;
    } catch (...) {
        CRITICAL_LOG("ClientMain", "Unknown exception in client main");
        return 1;
    }
}
