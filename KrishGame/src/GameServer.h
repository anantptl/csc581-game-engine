#pragma once
#include "entity.h"
#include "physics.h"
#include "EventSystem/event_manager.h"
#include "Server_GameClient_Code/Server_Object_Manager.h"
#include <chrono>
#include <iostream>
#include <thread>
#include <atomic>

/**
 * @class GameServer
 * @brief Encapsulates server lifecycle and per-frame update logic for KrishGame.
 * 
 * Handles server-side game logic including moving platforms, static platforms,
 * and broadcasting game state to connected clients.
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

  private:
    /**
     * @brief Indicates whether the server main loop is currently running.
     */
    std::atomic<bool> running_{};

    /**
     * @brief Texture ID for brick/platform assets managed by the server.
     */
    int brickTextureID_;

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
     * @brief Left boundary (inclusive) for platform horizontal movement in pixels.
     */
    const float leftLimit_ = 100.0f;

    /**
     * @brief Right boundary (inclusive) for platform horizontal movement in pixels.
     */
    const float rightLimit_ = 900.0f;

    /**
     * @brief Movement speed for the moving platform in pixels per frame.
     */
    const float platformSpeed_ = 2.0f;

    /**
     * @brief Pointer to the enemy entity instance.
     */
    Entity *enemy_ = nullptr;

    /**
     * @brief Direction flag for enemy movement; true when moving right.
     */
    bool enemyMoveRight_ = false; // Start moving left from 960 to 860

    /**
     * @brief Left boundary (inclusive) for enemy horizontal movement in pixels.
     */
    const float enemyLeftLimit_ = 860.0f;

    /**
     * @brief Right boundary (inclusive) for enemy horizontal movement in pixels.
     */
    const float enemyRightLimit_ = 960.0f;

    /**
     * @brief Movement speed for the enemy in pixels per frame.
     */
    const float enemySpeed_ = 2.0f;

    /**
     * @brief Advance server-side simulation for one frame.
     * @param deltaTime Delta time in seconds since the previous update.
     */
    void updateGame(float deltaTime);
};

