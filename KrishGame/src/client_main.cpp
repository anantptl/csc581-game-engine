#include "Engine.h"
#include "NetworkedGame.h"
#include "debug_system.h"
#include <memory>

int main(int argc, char *argv[]) {
    DebugSystem::initialize();
    INFO_LOG("KrishClient", "Starting networked client for KrishGame");
    try {
        auto game = std::make_unique<NetworkedGame>();
        Engine engine(std::move(game));
        int result = engine.run(/*targetFps=*/120.0, /*maxRunSeconds=*/300.0);
        INFO_LOG("KrishClient",
                 "Client finished with result: " + std::to_string(result));
        DebugSystem::printMemoryStats();
        DebugSystem::shutdown();
        return result;
    } catch (const std::exception &e) {
        CRITICAL_LOG("KrishClient", "Exception: " + std::string(e.what()));
        return 1;
    } catch (...) {
        CRITICAL_LOG("KrishClient", "Unknown exception");
        return 1;
    }
}
