#include "Engine.h"
#include "NetworkedGame.h"
#include "debug_system.h"
#include <memory>
#include <string>

int main(int argc, char *argv[]) {
    try {
        auto game = std::make_unique<NetworkedGame>();
        bool isReplayMode = false;
        std::string replayFile;

        if (argc > 1 && std::string(argv[1]) == "--replay") {
            if (argc > 2) {
                replayFile = argv[2];
                isReplayMode = true;
                INFO_LOG("PlinkoGameClient", "Starting in REPLAY mode for: " + replayFile);
            } else {
                CRITICAL_LOG("PlinkoGameClient", "Replay mode requires a filename: --replay <file.replay>");
                return 1;
            }
        }
        
        if (isReplayMode) {
            if (!game->initForReplay(replayFile)) {
                CRITICAL_LOG("PlinkoGameClient", "Failed to load replay file: " + replayFile);
                return 1;
            }
        }

        Engine engine(std::move(game));

        INFO_LOG("PlinkoGameClient", "Running client engine with targetFps=120.0, maxRunSeconds=300.0");
        int result = engine.run(120.0, 300.0);

        INFO_LOG("PlinkoGameClient", "Client engine finished with result: " + std::to_string(result));

        DEBUG_LOG("KrishGameClient", "Starting cleanup sequence");
        DebugSystem::printMemoryStats();
        DebugSystem::shutdown();

        return result;
    } catch (const std::exception &e) {
        CRITICAL_LOG("PlinkoGameClient", "Exception in client main: " + std::string(e.what()));
        return 1;
    } catch (...) {
        CRITICAL_LOG("PlinkoGameClient", "Unknown exception in client main");
        return 1;
    }
}
