#include "Engine.h"
#include "MyGame.h"
#include "debug_system.h"
#include <SDL3/SDL.h>
#include <cstdlib>
#include <memory>

int main() {
    // Initialize debug system first
    // DebugSystem::initialize();
    // INFO_LOG("Main", "Starting single-player game");

    // try {
    //     auto game = std::make_unique<TheGame>();
    //     Engine engine(std::move(game));

    //     INFO_LOG("Main",
    //              "Running engine with targetFps=120.0, maxRunSeconds=300.0");
    //     int result = engine.run(/*targetFps=*/120.0, /*maxRunSeconds=*/300.0);

    //     INFO_LOG("Main",
    //              "Engine finished with result: " + std::to_string(result));

    //     // Explicit cleanup before exit
    //     DEBUG_LOG("Main", "Starting cleanup sequence");
    //     DebugSystem::printMemoryStats();
    //     DebugSystem::shutdown();

    //     return result;
    // } catch (const std::exception &e) {
    //     CRITICAL_LOG("Main", "Exception in main: " + std::string(e.what()));
    //     return 1;
    // } catch (...) {
    //     CRITICAL_LOG("Main", "Unknown exception in main");
    //     return 1;
    // }

    auto game = std::make_unique<MyGame>();
    Engine engine(std::move(game));
    int result = engine.run(/*targetFps=*/120.0, /*maxRunSeconds=*/300.0);
    return result;
}
