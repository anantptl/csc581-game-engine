#include "Engine.h"
#include "entity_id.h"
#include <algorithm>
#include <chrono>
#include <iostream>
#include <thread>

Engine::Engine(std::unique_ptr<IGame> game) : game_(std::move(game)) {}

int Engine::run(double targetFps, double maxRunSeconds, int entityCap,
                int textureCap) {
    using clock = std::chrono::high_resolution_clock;
    using secondsd = std::chrono::duration<double>;

    int code = 0;

    game_->firstWord();

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << "SDL Init failed: " << SDL_GetError() << std::endl;
        return 1;
    }

    if (!windowManager.createWindow("Gravity Demo with Sprite")) {
        SDL_Quit();
        return 1;
    }

    std::cout << "=== Gravity Demo Controls ===" << std::endl;
    std::cout << "WASD - Move spawned entities" << std::endl;
    std::cout << "SPACE - Spawn new entity" << std::endl;
    std::cout
        << "Q - Cycle through proportional scaling modes (1x, 0.75x, 0.5x)"
        << std::endl;
    std::cout
        << "E - Cycle through constant scaling modes (different window sizes)"
        << std::endl;
    std::cout << "=============================" << std::endl;

    const bool capFrames = (targetFps > 0.0);

    const double targetDt = capFrames ? (1.0 / targetFps) : 0.0;

    entityManager.init(entityCap, textureCap);

    if (game_->init() != 0) {
        std::cerr << "Game initialization failed." << std::endl;
        return 1;
    }

    auto start = clock::now();
    gameTimeline_.reset();
    double acc = 0.0;

    int frames = 0;

    double fpsTimer = 0.0;

    while (running_) {

        auto frameStart = clock::now();

        // Scaled, pausable dt from timeline
        float dt = gameTimeline_.tick();
        double unclampedDt = dt;
        dt = static_cast<float>(std::min(unclampedDt, 0.25));
        acc += dt;

        while (acc >= kFixedTimeStep) {
            game_->fixedUpdate(static_cast<float>(kFixedTimeStep));
            acc -= kFixedTimeStep;
        }

        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT) {
                running_ = false;
            }
        }

        // Handle timeline controls (with simple debounce via SDL_GetTicks)
        static Uint32 lastToggle = 0, lastSpeed = 0;
        Uint32 nowMs = SDL_GetTicks();
        const Uint32 debounceMs = 150;
        if (inputManager.keyPressed(PAUSE_TOGGLE) &&
            nowMs - lastToggle > debounceMs) {
            gameTimeline_.togglePause();
            lastToggle = nowMs;
        }
        if (nowMs - lastSpeed > debounceMs) {
            if (inputManager.keyPressed(SPEED_HALF)) {
                gameTimeline_.setScale(0.5f);
                lastSpeed = nowMs;
            } else if (inputManager.keyPressed(SPEED_NORMAL)) {
                gameTimeline_.setScale(1.0f);
                lastSpeed = nowMs;
            } else if (inputManager.keyPressed(SPEED_DOUBLE)) {
                gameTimeline_.setScale(2.0f);
                lastSpeed = nowMs;
            }
        }

        std::vector<EntityID> activeEntities =
            entityManager.getActiveEntities();
        for (EntityID entityID : activeEntities) {
            Entity *entity = entityManager.getEntity(entityID);
            if (!entity || !entity->physicsApplied)
                continue;

            Physics::applyGravity(*entity, dt);
        }

        game_->update(dt);

        entityManager.updateEntities(dt);

        game_->render(); // alpha is unused in this version

        entityManager.processDestructions();

        frames++;
        fpsTimer += dt;
        if (fpsTimer >= 1.0) {
            std::cout << "FPS: " << frames << "\n";
            std::vector<EntityID> activeEntities =
                entityManager.getActiveEntities();
            for (EntityID entityID : activeEntities) {
                Entity *entity = entityManager.getEntity(entityID);
                if (entity) {
                    std::cout << "Entity Position: (" << entity->position->x
                              << ", " << entity->position->y << ")\n";
                    std::cout << "Entity Hitbox: (" << entity->hitbox.x << ", "
                              << entity->hitbox.y << ", " << entity->hitbox.w
                              << ", " << entity->hitbox.h << ")\n";
                    std::cout << "Entity Frames in Texture: "
                              << entity->framesInTexture << "\n";
                }
            }
            if (activeEntities.size() > 1) {
                Entity *entity = entityManager.getEntity(activeEntities[1]);
                if (entity) {
                    std::cout << "Entity Velocity: ("
                              << entity->velocity->direction.x << ", "
                              << entity->velocity->direction.y << ")\n";
                }
            }
            frames = 0;
            fpsTimer -= 1.0;
        }

        if (capFrames) {
            auto frameEnd = clock::now();
            double frameElapsed = secondsd(frameEnd - frameStart).count();
            double toSleep = targetDt - frameElapsed;
            if (toSleep > 0.0) {
                std::this_thread::sleep_for(
                    std::chrono::duration<double>(toSleep));
            }
        }

        SDL_SetRenderDrawColor(
            windowManager.getRenderer(), config.getBackgroundColor().r,
            config.getBackgroundColor().g, config.getBackgroundColor().b,
            config.getBackgroundColor().a);
        SDL_RenderClear(windowManager.getRenderer());

        entityManager.renderEntities(windowManager.getRenderer());

        SDL_RenderPresent(windowManager.getRenderer());

        double sinceStart = secondsd(clock::now() - start).count();
        if (sinceStart >= maxRunSeconds)
            running_ = false;
    }

    // Clean up SDL resources
    windowManager.cleanup();
    SDL_Quit();

    return code;
}
