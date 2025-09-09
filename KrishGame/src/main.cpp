#include <memory>
#include <cstdlib>
#include <SDL3/SDL.h>
#include "Engine.h"
#include "KrishGame.h"

/**
 * @brief Main entry point for KrishGame
 * 
 * Creates an instance of KrishGame and runs it using the game engine.
 * The engine handles all SDL initialization, window management, and game loop.
 */
int main() {
    /**
     * @brief Ubuntu/Linux specific SDL video driver setting
     * @details This doesn't harm other operating systems
     */
    #if defined(__linux__)
        setenv("SDL_VIDEODRIVER", "x11", 1);
    #endif

    /**
     * @brief Create Krish's game instance
     */
    auto game = std::make_unique<KrishGame>();
    
    /**
     * @brief Create the engine with your game
     */
    Engine engine(std::move(game));

    /**
     * @brief Run the game with specified parameters:
     * @details 
     * - targetFps: 60 FPS (0 = unlimited)
     * - maxRunSeconds: 300 seconds (5 minutes)
     * - entityCap: 10000 maximum entities
     * - textureCap: 100 maximum textures
     */
    int result = engine.run(/*targetFps=*/60.0, /*maxRunSeconds=*/300.0);

    /**
     * @brief Return the result code from the engine
     */
    return result;
}
