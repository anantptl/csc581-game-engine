#pragma once
#include "IGame.h"
#include "entity_manager.h"
#include "input.h"
#include "physics.h"
#include "window_manager.h"
#include <memory>

class Engine {
  public:
    inline static int Window_Width;
    inline static int Window_Height;

    SDL_Event e;

    /**
     * @brief unique_ptr will keep other parts of the code from owning what
     * Engine owns. if ownership sharing is needed, use shared_ptr
     */
    explicit Engine(std::unique_ptr<IGame> game);
    int run(double targetFps = 0.0, double maxRunSeconds = 5.0,
            int entityCap = 10000, int textureCap = 100);
    inputHandler inputManager;

    static int getWindowWidth() { return Window_Width; }
    static int getWindowHeight() { return Window_Height; }

  private:
    std::unique_ptr<IGame> game_;
    bool running_ = true;

    /**
     * @brief This is a compile-time constant representing 1/60 of a second.
     * if a modifiable time step is needed, change this to a var
     */
    static constexpr double kFixedTimeStep = 1.0 / 60.0;
};

inline EntityManager &entityManager = EntityManager::getInstance();
inline WindowManager &windowManager = WindowManager::getInstance();