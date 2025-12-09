// this file was restructred from a file that had extensive AI assistance

#pragma once
#include <chrono>
#include <iostream>
#include <thread>

#include "entity.h"
#include "physics.h"
#include "EventSystem/event_manager.h"
#include "Server_GameClient_Code/Server_Object_Manager.h"
#include "EventEngineDelegates/ObjectEvents.h"
#include "EventEngineDelegates/EngineNetworkEvents.h"
#include "ObjectPool.h"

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
     * @brief Pointer to the alien enemies instance.
     */
    std::vector<Entity*> enemyEntities_;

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

    // --- Space Invaders Logic ---

    // Memory Management
    std::unique_ptr<ObjectPool<Entity>> bulletPool_;
    std::vector<Entity*> activeBullets_;
    void spawnEnemies();
    void updateEnemies(float dt);
    void handlePlayerShoot(int clientID);

    // Grid Configuration
    const int enemyRows_ = 4;
    const int enemyCols_ = 8;
    const float startX_ = 100.0f;
    const float startY_ = 50.0f;
    const float spacingX_ = 150.0f;
    const float spacingY_ = 150.0f;

    // Movement Logic
    float moveTimer_ = 0.0f;
    float moveInterval_ = 1.0f; // Enemies move once every second (classic feel)
    float enemyMoveSpeed_ = 20.0f; // Horizontal jump distance
    float enemyDropSpeed_ = 20.0f; // Vertical drop distance
    int enemyMoveDirection_ = 1;   // 1 for right, -1 for left
    bool shouldDrop_ = false;      // Flag to trigger dropping down
};
