// this file was created with minor AI Assistance

#pragma once
#include "Config.h"
#include "IGame.h"
#include "Client_Files/Timeline.h"
#include "Client_Files/entity_manager.h"
#include "InputSystem.h"
#include "physics.h"
#include "Client_Files/window_manager.h"
#include <memory>

#include "JobSystem.h"
#include "Client_Files/network_manager.h"
#include "EventEngineDelegates/ObjectEvents.h"
#include "EventEngineDelegates/PhysicsEvents.h"
#include "EventEngineDelegates/RenderEvents.h"
#include "EventEngineDelegates/InputEvents.h"
#include "EventSystem/event_manager.h"

/**
 * @class Engine
 * @brief Core game engine orchestrating the main loop, timing, and subsystem
 * managers.
 *
 * Owns the `IGame` implementation and coordinates input processing, fixed-step
 * updates, rendering, and interaction with global managers. Use `run` to start
 * the main loop with optional caps for FPS, runtime, and resource counts.
 */
class Engine {
  public:
    /**
     * @brief SDL event used to poll and dispatch input/window events each
     * frame.
     */
    SDL_Event e;

    /**
     * @brief unique_ptr will keep other parts of the code from owning what
     * Engine owns. if ownership sharing is needed, use shared_ptr
     */
    /**
     * @brief Construct the engine with ownership of the game implementation.
     * @param game Unique ownership of an `IGame` that defines game-specific
     * logic.
     */
    explicit Engine(std::unique_ptr<IGame> game);

    /**
     * @brief Run the main loop.
     * @param targetFps Target frames per second; 0.0 means uncapped rendering
     * FPS.
     * @param maxRunSeconds Maximum wall-clock seconds to run before exiting.
     * @param entityCap Soft cap for number of entities to manage.
     * @param textureCap Soft cap for number of textures to load/manage.
     * @return Exit code; 0 indicates success, non-zero indicates an error/early
     * exit.
     */
    int run(double targetFps = 0.0, double maxRunSeconds = 5.0,
            int entityCap = 10000, int textureCap = 100);

    /**
     * @brief Public input manager used for handling keyboard/mouse/gamepad
     * input.
     */
    InputSystem inputManager;

    EventManager eventManager;

    JobSystem& jobSystem() {return jobSystem_;}

    Timeline& gameTimeline() {return gameTimeline_;}

  private:
    PhysicsEvents physicsEvents;
    ObjectEvents objectEvents;
    RenderEvents renderEvents;
    InputEvents inputEvents;

    JobSystem jobSystem_;

    /** @brief Owned game implementation defining update/render hooks. */
    std::unique_ptr<IGame> game_;
    /** @brief Flag controlling the main loop execution. */
    bool running_ = true;
    /** @brief Timeline tracking fixed and variable time steps for the game. */
    Timeline gameTimeline_;

    /**
     * @brief This is a compile-time constant representing 1/60 of a second.
     * if a modifiable time step is needed, change this to a var
     */
    static constexpr double kFixedTimeStep = 1.0 / 60.0;
};

/** @brief Global reference to the singleton entity manager. */
inline EntityManager &entityManager = EntityManager::getInstance();
/** @brief Global reference to the singleton window manager. */
inline WindowManager &windowManager = WindowManager::getInstance();
/** @brief Global reference to the configuration singleton. */
inline Config &config = Config::getInstance();
