// this file was copied from a file that used boilerplate code
#include <memory>
#include <string>
#include <unordered_map>

#include "Engine.h"
#include "NetworkedGame.h"
#include "debug_system.h"
#include "Client_Files/network_manager.h"

int main(int argc, char *argv[]) {
    // Initialize debug system first
    // DebugSystem::initialize();
    // INFO_LOG("ClientMain", "Starting networked game client");

    try {
        auto game = std::make_unique<NetworkedGame>();
        // bool isReplayMode = false;
        // std::string replayFile;

        // // Check if "--replay" is the first argument
        // if (argc > 1 && std::string(argv[1]) == "--replay") {
        //     if (argc > 2) {
        //         replayFile = argv[2]; // Get the filename
        //         isReplayMode = true;
        //         INFO_LOG("ClientMain", "Starting in REPLAY mode for: " + replayFile);
        //     } else {
        //         CRITICAL_LOG("ClientMain", "Replay mode requires a filename: --replay <file.replay>");
        //         return 1; // Exit if no filename is given
        //     }
        // }
        
        // // --- NEW FUNCTION CALL ---
        // if (isReplayMode) {
        //     // This is a new function you must add to NetworkedGame
        //     if (!game->initForReplay(replayFile)) {
        //         CRITICAL_LOG("ClientMain", "Failed to load replay file: " + replayFile);
        //         return 1;
        //     }
        // }

        Engine engine(std::move(game));

        INFO_LOG(
            "ClientMain",
            "Running client engine with targetFps=240.0, maxRunSeconds=300.0");
        int result = engine.run(/*targetFps=*/240.0, /*maxRunSeconds=*/300.0);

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
