// this file was restructred from a file that had extensive AI assistance

#pragma once
#include "../entity.h"
#include "../physics.h"
#include "../EventSystem/event_manager.h"
#include "Server_Object_Manager.h"
#include <chrono>
#include <iostream>
#include <thread>
#include "../EventEngineDelegates/ObjectEvents.h"
#include "../EventEngineDelegates/EngineNetworkEvents.h"

class ObjectEvents;
/**
 * @class GameServer
 * @brief Encapsulates server lifecycle and per-frame update logic for the game.
 */
class GameServer {
  public:
    /**
     * @brief Construct a new GameServer instance.
     */
    GameServer();

    /**
     * @brief Destroy the GameServer instance and release resources.
     */
    ~GameServer();

    /**
     * @brief Initialize server systems and resources.
     * @return true if initialization succeeded, false otherwise.
     */
    bool initialize();

    /**
     * @brief Run the main server loop until stopped.
     *
     * Repeatedly advances simulation and processes server-side updates.
     */
    void run();

    /**
     * @brief Signal the server loop to stop.
     */
    void stop();

    EventManager eventManager;

    ObjectEvents object_events;
    EngineNetworkEvents engineNetworkEvents;
  private:
    /**
     * @brief Indicates whether the server main loop is currently running.
     */
    std::atomic<bool> running_{};

    /**
     * @brief Texture ID for brick assets managed by the server.
     */
    int brickTextureID_;

    /**
     * @brief Texture ID for sprite assets managed by the server.
     */
    int spriteTextureID_;

    /**
     * @brief Entity ID for the moving platform object.
     */
    EntityID movingPlatformID_{};

    /**
     * @brief Pointer to the moving platform entity instance.
     */
    Entity *movingPlatform_ = nullptr;

    /**
     * @brief Direction flag for platform movement; true when moving right.
     */
    bool moveRight_ = true;

    /**
     * @brief Left boundary (inclusive) for platform horizontal movement in
     * pixels.
     */
    const int leftLimit_ = 400;

    /**
     * @brief Right boundary (inclusive) for platform horizontal movement in
     * pixels.
     */
    const int rightLimit_ = 1200;

    /**
     * @brief Advance server-side simulation for one frame.
     * @param deltaTime Delta time in seconds since the previous update.
     */
    void updateGame(float deltaTime);
};
