#include <SDL3.h>

#include <memory>

#include "Engine.h"
#include "Game.h"

int main() {
    auto game = std::make_unique<TheGame>();
    Engine engine(std::move(game));

    engine.run(/*targetFps=*/120.0, /*maxRunSeconds=*/30.0);

    return 0;
}
