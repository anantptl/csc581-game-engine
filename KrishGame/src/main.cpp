#include "Engine.h"
#include "KrishGame.h"
#include <SDL3/SDL.h>
#include <cstdlib>
#include <memory>

int main() {
    auto game = std::make_unique<KrishGame>();
    Engine engine(std::move(game));
    int result = engine.run(/*targetFps=*/120.0, /*maxRunSeconds=*/300.0);
    return result;
}
