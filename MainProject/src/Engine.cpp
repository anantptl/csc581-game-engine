#include <chrono>
#include <thread>
#include <algorithm>
#include <iostream>
#include "Engine.h"


// Constructor for the game, also makes the engine own everything
Engine::Engine(std::unique_ptr<IGame> game)
    : game_(std::move(game)) {}

int Engine::run(double targetFps, double maxRunSeconds, int entityCap, int textureCap) {
    using clock = std::chrono::high_resolution_clock;
    using secondsd = std::chrono::duration<double>;

    //code return system needs to be discussed
    int code = 0;

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << "SDL Init failed: " << SDL_GetError() << std::endl;
        return 1;
    }
    
    if (!windowManager.createWindow("Gravity Demo with Sprite")) {
        SDL_Quit();
        return 1;
    }

    entityManager.init(10000, 100);

    std::cout << "=== Gravity Demo Controls ===" << std::endl;
    std::cout << "WASD - Move spawned entities" << std::endl;
    std::cout << "SPACE - Spawn new entity" << std::endl;
    std::cout << "Q - Cycle through proportional scaling modes (1x, 0.75x, 0.5x)" << std::endl;
    std::cout << "E - Cycle through constant scaling modes (different window sizes)" << std::endl;
    std::cout << "=============================" << std::endl;

    //frame cap will be set to the provided targetFps
    const bool capFrames = (targetFps > 0.0);

    // if capFrames is set, calculate the targetDt between frames to attempt to match framerate cap
    const double targetDt = capFrames ? (1.0 / targetFps) : 0.0;

    entityManager.getInstance().init(entityCap, textureCap);

    if (game_->init() != 0) {
        std::cerr << "Game initialization failed." << std::endl;
        return 1;
    }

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

        // handle physics

        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT) {
                running_ = false;
            }
        }

        for(Entity* entity : entityManager.getEntities()) {
            if (!entity || !entity->physicsApplied) continue;
            
            Physics::applyGravity(*entity, static_cast<float>(dt));
        }

        for (Entity* baseEntity : entityManager.getEntities()) {
            for (Entity* checkingEntity : entityManager.getEntities()) {
                if (baseEntity == checkingEntity) continue;
                if (!baseEntity || !checkingEntity) continue;
                if (!baseEntity->physicsApplied) continue;

                if (Physics::isAABBIntersecting(baseEntity->hitbox, checkingEntity->hitbox)) {
                    CollisionManifold manifold = Physics::getAABBManifold(baseEntity->hitbox, checkingEntity->hitbox);

                    baseEntity->position->x += manifold.overlapX * manifold.normalX;
                    baseEntity->position->y += manifold.overlapY * manifold.normalY;
                    
                    if (manifold.normalY == 1) {
                        baseEntity->velocity->direction.y = 0.0f;
                    }
                    
                    baseEntity->hitbox.x = baseEntity->position->x;
                    baseEntity->hitbox.y = baseEntity->position->y;
                }
            }
        }

        entityManager.updateEntities(static_cast<float>(dt));

        // Variable-timestep update (one per frame)
        game_->update(static_cast<float>(dt));

        game_->render(); // alpha is unused in this version

        // FPS counter logic
        frames++;
        fpsTimer += dt;
        if (fpsTimer >= 1.0) {
            std::cout << "FPS: " << frames << "\n";
            //output locations of all entities for debug
            for (Entity* entity : entityManager.getEntities()) {
                if (entity) {
                    std::cout << "Entity Position: (" << entity->position->x << ", " << entity->position->y << ")\n";
                    //FRects
                    std::cout << "Entity Hitbox: (" << entity->hitbox.x << ", " << entity->hitbox.y << ", " << entity->hitbox.w << ", " << entity->hitbox.h << ")\n";
                    //Frames in texture
                    std::cout << "Entity Frames in Texture: " << entity->framesInTexture << "\n";
                }
            }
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

        SDL_SetRenderDrawColor(windowManager.getRenderer(), 30, 30, 30, 255);
        SDL_RenderClear(windowManager.getRenderer());
        
        entityManager.renderEntities(windowManager.getRenderer());
        
        SDL_RenderPresent(windowManager.getRenderer());

        // Quit if times out
        double sinceStart = secondsd(clock::now() - start).count();
        if (sinceStart >= maxRunSeconds) running_ = false;
    }

    return code;
}
