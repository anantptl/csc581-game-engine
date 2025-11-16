#include "Engine.h"
#include "KrishGame.h"
#include "debug_system.h"
#include <memory>

int main(int argc, char *argv[]) {
    // Initialize debug system first
    DebugSystem::initialize();
    INFO_LOG("KrishGame", "Starting KrishGame (Client-Server)");

    try {
        auto game = std::make_unique<KrishGame>();
        Engine engine(std::move(game));

        INFO_LOG("KrishGame", "Running KrishGame engine with targetFps=120.0, "
                              "maxRunSeconds=300.0");
        int result = engine.run(/*targetFps=*/120.0, /*maxRunSeconds=*/300.0);

        INFO_LOG("KrishGame", "KrishGame engine finished with result: " +
                                  std::to_string(result));

        // Explicit cleanup before exit
        DEBUG_LOG("KrishGame", "Starting cleanup sequence");
        DebugSystem::printMemoryStats();
        DebugSystem::shutdown();

        return result;
    } catch (const std::exception &e) {
        CRITICAL_LOG("KrishGame",
                     "Exception in KrishGame main: " + std::string(e.what()));
        return 1;
    } catch (...) {
        CRITICAL_LOG("KrishGame", "Unknown exception in KrishGame main");
        return 1;
    }
}
