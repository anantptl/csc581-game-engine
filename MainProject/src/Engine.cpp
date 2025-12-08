// this file was created with minor AI Assistance

#include "Engine.h"
#include "debug_system.h"
#include "entity_id.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <sstream>

#include "EventSystem/EventTypes.h"

Engine::Engine(std::unique_ptr<IGame> game) : inputManager(&running_), game_(std::move(game)) {
    //jobSystem().initialize(std::thread::hardware_concurrency());
    DEBUG_LOG("Engine", "Constructor called");
}

int Engine::run(double targetFps, double maxRunSeconds, int entityCap,
                int textureCap) {
    using clock = std::chrono::steady_clock;
    using secondsd = std::chrono::duration<double>;

    DEBUG_LOG("Engine", "Starting engine run with targetFps=" +
                            std::to_string(targetFps) +
                            ", maxRunSeconds=" + std::to_string(maxRunSeconds) +
                            ", entityCap=" + std::to_string(entityCap) +
                            ", textureCap=" + std::to_string(textureCap));

    int code = 0;

    START_TIMER("Engine::firstWord");
    game_->firstWord(this);
    END_TIMER("Engine::firstWord");

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        ERROR_LOG("Engine", "SDL Init failed: " + std::string(SDL_GetError()));
        return 1;
    }
    INFO_LOG("Engine", "SDL initialized successfully");
    if (!windowManager.createWindow("SlipNSlide Press X to Quit")) {
        ERROR_LOG("Engine", "Failed to create window");
        SDL_Quit();
        return 1;
    }
    INFO_LOG("Engine", "Window created successfully");

    const bool capFrames = (targetFps > 0.0);
    const double targetDt = capFrames ? (1.0 / targetFps) : 0.0;

    START_TIMER("Engine::entityManagerInit");
    entityManager.init(entityCap, textureCap, &eventManager);
    END_TIMER("Engine::entityManagerInit");

    START_TIMER("Engine::gameInit");
    if (game_->init() != 0) {
        ERROR_LOG("Engine", "Game initialization failed");
        return 1;
    }
    END_TIMER("Engine::gameInit");
    INFO_LOG("Engine", "Game initialized successfully");

    auto start = clock::now();

    gameTimeline_.reset();
    double acc = 0.0;

    int frames = 0;
    Uint64 lastFpsCounter = SDL_GetPerformanceCounter();
    Uint64 performanceFrequency = SDL_GetPerformanceFrequency();

    eventManager.registerHandler({EventTypes::APPLY_GRAVITY, EventTypes::COLLISION}, &physicsEvents);
    eventManager.registerHandler({EventTypes::SPAWN, EventTypes::DEATH}, &objectEvents);
    eventManager.registerHandler({EventTypes::RENDER_ENTITY}, &renderEvents);
    eventManager.registerHandler({EventTypes::KEY_PRESSED, EventTypes::KEY_RELEASED, 
                                   EventTypes::MOUSE_MOVE, EventTypes::MOUSE_BUTTON_PRESSED, 
                                   EventTypes::MOUSE_BUTTON_RELEASED}, &inputEvents);
    
    // Connect input handler to event manager for event emission
    inputManager.setEventManager(&eventManager);

    while (running_) {

        Uint64 frameStartCounter = SDL_GetPerformanceCounter();

        // Scaled, pausable dt from timeline (lock-free read from background thread)
        float dt = gameTimeline_.getDeltaTime();
        dt = std::min(dt, 0.25f);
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
        if (!running_) {
            game_->end();
            break;
        }

        // Update input state and log key presses
        inputManager.update();

        Uint32 nowMs = SDL_GetTicks();

        // TEMP: mouse debug logging — remove after verifying input behavior.
        static SDL_MouseButtonFlags previousButtons = 0;
        static Uint32 lastMouseLogMs = 0;
        MouseState mouse = inputManager.getMouseState();

        if (nowMs - lastMouseLogMs >= 250) {
            std::ostringstream posLog;
            posLog << "Mouse position: (" << mouse.x << ", " << mouse.y << ")";
            // INFO_LOG("Input", posLog.str());
            lastMouseLogMs = nowMs;
        }

        SDL_MouseButtonFlags leftMask = SDL_BUTTON_MASK(SDL_BUTTON_LEFT);
        if ((mouse.buttons & leftMask) && !(previousButtons & leftMask)) {
            std::ostringstream clickLog;
            clickLog << "Left click at (" << mouse.x << ", " << mouse.y << ")";
            // INFO_LOG("Input", clickLog.str());
        }
        previousButtons = mouse.buttons;

        static Uint32 lastToggle = 0, lastSpeed = 0;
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

        //start entity stuffs
        std::vector<Entity*> activeEntities =
            entityManager.getActiveEntities();
        for (Entity* entity : activeEntities) {
            if (!entity || !entity->getComponent<PhysicsData>()->gravityApplied)
                continue;
            Event event(EventTypes::APPLY_GRAVITY);
            event.setEntity("Entity", entity);
            event.setFloat("DeltaTime", dt);
            eventManager.queue(event);
        }

        game_->update(dt); //run client code gameloop

        entityManager.updateEntities(dt); //emits events from components

        game_->render(); //unused

        eventManager.processQueuedEvents();

        entityManager.processDestructions(); //
        //end entity stuffs

        SDL_SetRenderDrawColor(
            windowManager.getRenderer(), config.getBackgroundColor().r,
            config.getBackgroundColor().g, config.getBackgroundColor().b,
            config.getBackgroundColor().a);
        SDL_RenderClear(windowManager.getRenderer());

        entityManager.renderEntities(windowManager.getRenderer());

        entityManager.renderDebug(windowManager.getRenderer());

        SDL_RenderPresent(windowManager.getRenderer());

        Uint64 frameEndCounter = SDL_GetPerformanceCounter();
        double frameElapsedSeconds =
            static_cast<double>(frameEndCounter - frameStartCounter) /
            static_cast<double>(performanceFrequency);

        frames++;
        Uint64 elapsedCounters = frameEndCounter - lastFpsCounter;
        double elapsedSeconds = static_cast<double>(elapsedCounters) /
                                static_cast<double>(performanceFrequency);
        if (elapsedSeconds >= 1.0) {
            double fps = static_cast<double>(frames) / elapsedSeconds;
            std::cout << "FPS: " << std::lround(fps) << "\n";
            frames = 0;
            lastFpsCounter = frameEndCounter;
        }

        if (capFrames && frameElapsedSeconds < targetDt) {
            double remainingSeconds = targetDt - frameElapsedSeconds;
            Uint32 remainingMs =
                static_cast<Uint32>(std::lround(remainingSeconds * 1000.0));
            if (remainingMs > 0) {
                SDL_Delay(remainingMs);
            }
        }

        double sinceStart = secondsd(clock::now() - start).count();
        if (sinceStart >= maxRunSeconds)
            running_ = false;
    }

    // Clean up SDL resources
    windowManager.cleanup();
    SDL_Quit();
    jobSystem_.cleanup();
    return code;
}
