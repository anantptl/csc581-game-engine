#include "Engine.h"
#include "debug_system.h"
#include "entity_id.h"
#include <algorithm>
#include <chrono>
#include <iostream>
#include <thread>

/**
 * @brief Constructor for the game, also makes the engine own everything
 */
Engine::Engine(std::unique_ptr<IGame> game) : game_(std::move(game)) {
    DEBUG_LOG("Engine", "Constructor called");
}

int Engine::run(double targetFps, double maxRunSeconds, int entityCap,
                int textureCap) {
    using clock = std::chrono::high_resolution_clock;
    using secondsd = std::chrono::duration<double>;

    DEBUG_LOG("Engine", "Starting engine run with targetFps=" +
                            std::to_string(targetFps) +
                            ", maxRunSeconds=" + std::to_string(maxRunSeconds) +
                            ", entityCap=" + std::to_string(entityCap) +
                            ", textureCap=" + std::to_string(textureCap));

    /**
     * @brief Code return system needs to be discussed
     */
    int code = 0;

    START_TIMER("Engine::firstWord");
    game_->firstWord();
    END_TIMER("Engine::firstWord");

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        ERROR_LOG("Engine", "SDL Init failed: " + std::string(SDL_GetError()));
        return 1;
    }
    INFO_LOG("Engine", "SDL initialized successfully");

    if (!windowManager.createWindow("Gravity Demo with Sprite")) {
        ERROR_LOG("Engine", "Failed to create window");
        SDL_Quit();
        return 1;
    }
    INFO_LOG("Engine", "Window created successfully");

    std::cout << "=== Gravity Demo Controls ===" << std::endl;
    std::cout << "WASD - Move spawned entities" << std::endl;
    std::cout << "SPACE - Spawn new entity" << std::endl;
    std::cout
        << "Q - Cycle through proportional scaling modes (1x, 0.75x, 0.5x)"
        << std::endl;
    std::cout
        << "E - Cycle through constant scaling modes (different window sizes)"
        << std::endl;
    std::cout << "P - Toggle pause/resume timeline" << std::endl;
    std::cout << "Up/Down Arrow - Multiply speed x2 / x0.5" << std::endl;
    std::cout << "=============================" << std::endl;

    /**
     * @brief Frame cap will be set to the provided targetFps
     */
    const bool capFrames = (targetFps > 0.0);

    /**
     * @brief If capFrames is set, calculate the targetDt between frames to
     * attempt to match framerate cap
     */
    const double targetDt = capFrames ? (1.0 / targetFps) : 0.0;

    START_TIMER("Engine::entityManagerInit");
    entityManager.init(entityCap, textureCap);
    END_TIMER("Engine::entityManagerInit");

    START_TIMER("Engine::jobSystemInit");
    jobSystem.initialize(std::thread::hardware_concurrency());
    END_TIMER("Engine::jobSystemInit");

    START_TIMER("Engine::gameInit");
    if (game_->init() != 0) {
        ERROR_LOG("Engine", "Game initialization failed");
        return 1;
    }
    END_TIMER("Engine::gameInit");
    INFO_LOG("Engine", "Game initialized successfully");

    /**
     * @brief Set start time and vars
     */
    auto start = clock::now();

    /**
     * @brief Time since last frame
     */
    auto prev = start;

    /**
     * @brief Accumulator for delta time
     */
    gameTimeline_.reset();
    double acc = 0.0;

    /**
     * @brief Frame counter
     */
    int frames = 0;

    /**
     * @brief FPS timer attempt
     */
    double fpsTimer = 0.0;

    /**
     * @brief Main loop
     */
    while (running_) {

        /**
         * @brief Get current time
         */
        auto now = clock::now();
        auto frameStart = now;

        // Scaled, pausable dt from timeline
        float dt = gameTimeline_.tick();
        double unclampedDt = dt;
        dt = static_cast<float>(std::min(unclampedDt, 0.25));
        acc += dt;

        /**
         * @brief Run fixed updates as needed
         */
        while (acc >= kFixedTimeStep) {
            game_->fixedUpdate(static_cast<float>(kFixedTimeStep));
            acc -= kFixedTimeStep;
        }

        /**
         * @brief Handle physics
         */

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
            if (inputManager.keyPressed(SPEED_INC)) {
                gameTimeline_.multiplyScale(2.0f);
                lastSpeed = nowMs;
            } else if (inputManager.keyPressed(SPEED_DEC)) {
                gameTimeline_.multiplyScale(0.5f);
                lastSpeed = nowMs;
            }
        }

        std::vector<EntityID> activeEntities =
            entityManager.getActiveEntities();
        for (EntityID entityID : activeEntities) {
            Entity *entity = entityManager.getEntity(entityID);
            if (!entity || !entity->physicsApplied)
                continue;

            Physics::applyGravity(*entity);
        }

        game_->update(dt);

        entityManager.updateEntities(dt);

        game_->render(); // alpha is unused in this version

        /**
         * @brief Process any pending entity destructions at the end of the
         * frame
         */
        entityManager.processDestructions();

        /**
         * @brief FPS counter logic
         */
        frames++;
        fpsTimer += dt;
        if (fpsTimer >= 1.0) {
            std::cout << "FPS: " << frames << "\n";
            /**
             * @brief Output locations of all entities for debug
             */
            std::vector<EntityID> activeEntities =
                entityManager.getActiveEntities();
            for (EntityID entityID : activeEntities) {
                Entity *entity = entityManager.getEntity(entityID);
                if (entity) {
                    //std::cout << "Entity Position: (" << entity->position->x
                              //<< ", " << entity->position->y << ")\n";
                    /**
                     * @brief FRects
                     */
                    //std::cout << "Entity Hitbox: (" << entity->hitbox.x << ", "
                              //<< entity->hitbox.y << ", " << entity->hitbox.w
                              //<< ", " << entity->hitbox.h << ")\n";
                    /**
                     * @brief Frames in texture
                     */
                    //std::cout << "Entity Frames in Texture: "
                              //<< entity->texture->framesInTexture << "\n";
                }
            }
            /**
             * @brief Output first non static entities' velocity for debug
             */
            if (activeEntities.size() > 1) {
                Entity *entity = entityManager.getEntity(activeEntities[1]);
                if (entity) {
                    //std::cout << "Entity Velocity: ("
                              //<< entity->velocity->direction.x << ", "
                              //<< entity->velocity->direction.y << ")\n";
                }
            }
            frames = 0;
            fpsTimer -= 1.0;
        }

        /**
         * @brief Frame cap
         */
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

        entityManager.renderDebug(windowManager.getRenderer());

        SDL_RenderPresent(windowManager.getRenderer());

        /**
         * @brief Quit if times out
         */
        double sinceStart = secondsd(clock::now() - start).count();
        if (sinceStart >= maxRunSeconds)
            running_ = false;
    }

    // Clean up SDL resources
    windowManager.cleanup();
    SDL_Quit();

    return code;
}
