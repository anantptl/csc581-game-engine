#include "../Engine.h"
#include "DemoGame.cpp"
#include "../debug_system.h"
#include "../Client_Files/network_manager.h"
#include <memory>
#include <unordered_map>

int main(int argc, char *argv[]) {
    try {
        auto game = std::make_unique<NetworkedGame>();
        Engine engine(std::move(game));
        int result = engine.run(/*targetFps=*/120.0, /*maxRunSeconds=*/300.0);
        return result;
    } catch (const std::exception &e) {
        CRITICAL_LOG("ClientMain", "Exception in client main: " + std::string(e.what()));
        return 1;
    } catch (...) {
        CRITICAL_LOG("ClientMain", "Unknown exception in client main");
        return 1;
    }
}
