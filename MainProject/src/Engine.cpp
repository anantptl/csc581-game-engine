#include <chrono>
#include <thread>
#include <algorithm>
#include <iostream>
#include "Engine.h"
#include "entity_manager.h"

// Constructor for the game, also makes the engine own everything
Engine::Engine(std::unique_ptr<IGame> game)
    : game_(std::move(game)) {}

void Engine::run(double targetFps, double maxRunSeconds, int entityCap, int textureCap) {
    using clock = std::chrono::high_resolution_clock;
    using secondsd = std::chrono::duration<double>;

    EntityManager& entityManager = EntityManager::getInstance();    

    //frame cap will be set to the provided targetFps
    const bool capFrames = (targetFps > 0.0);

    // if capFrames is set, calculate the targetDt between frames to attempt to match framerate cap
    const double targetDt = capFrames ? (1.0 / targetFps) : 0.0;

    entityManager.getInstance().init(entityCap, textureCap);

    game_->init();

    //set start time and vars
    auto start = clock::now();

    //time since last frame
    auto prev  = start;

    // Accumulator for delta time
    double acc = 0.0;

    // frame counter
    int frames = 0;

    // FPS timer attempt
    double fpsTimer = 0.0;

    // Main loop
    while (running_) {

        // Get current time
        auto now = clock::now();

        // Calculate delta time
        double dt = secondsd(now - prev).count();
        prev = now;

        // Clamp dt (avoids spiral of death if system hangs)
        dt = std::min(dt, 0.25);
        acc += dt;

        // Run fixed updates as needed
        while (acc >= kFixedTimeStep) {
            game_->fixedUpdate(static_cast<float>(kFixedTimeStep));
            acc -= kFixedTimeStep;
        }

        // Variable-timestep update (one per frame)
        game_->update(static_cast<float>(dt));

        game_->render(); // alpha is unused in this version

        // FPS counter logic
        frames++;
        fpsTimer += dt;
        if (fpsTimer >= 1.0) {
            std::cout << "FPS: " << frames << "\n";
            frames = 0;
            fpsTimer -= 1.0;
        }

        // Frame cap
        if (capFrames) {
            auto frameEnd = clock::now();
            double frameElapsed = secondsd(frameEnd - prev).count();
            double toSleep = targetDt - frameElapsed;
            if (toSleep > 0.0) {
                std::this_thread::sleep_for(std::chrono::duration<double>(toSleep));
            }
        }

        // Quit if times out
        double sinceStart = secondsd(clock::now() - start).count();
        if (sinceStart >= maxRunSeconds) running_ = false;
    }
}
