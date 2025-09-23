#include "Engine.h"
#include "Game.h"
#include <SDL3/SDL.h>
#include <cstdlib>
#include <memory>

int main() {

#if defined(__linux__)
    setenv("SDL_VIDEODRIVER", "x11", 1);
#endif

    auto game = std::make_unique<TheGame>();
    Engine engine(std::move(game));

    engine.run(/*targetFps=*/120.0, /*maxRunSeconds=*/300.0);

    return 0;
}
