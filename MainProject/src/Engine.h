#pragma once
#include <memory>
#include "IGame.h"

class Engine {
public:
    // unique_ptr will keep other parts of the code from owning what Engine owns. if ownership
    // sharing is needed, use shared_ptr
    explicit Engine(std::unique_ptr<IGame> game);
    void run(double targetFps = 0.0, double maxRunSeconds = 5.0, int entityCap = 10000, int textureCap = 100);

private:
    std::unique_ptr<IGame> game_;
    bool running_ = true;

    // this is a compile-time constant representing 1/60 of a second. 
    // if a modifiable time step is needed, change this to a var
    static constexpr double kFixedTimeStep = 1.0 / 60.0; 
};