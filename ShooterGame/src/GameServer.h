#pragma once
#include "entity.h"
#include "physics.h"
#include "EventSystem/event_manager.h"
#include "Server_GameClient_Code/Server_Object_Manager.h"
#include <chrono>
#include <iostream>
#include <thread>
#include <atomic>
#include <vector>

/**
 * @class GameServer
 * @brief Encapsulates server lifecycle and per-frame update logic for PlinkoGame.
 * 
 * Handles server-side game logic including Plinko pegs, fruit balls,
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
     * @brief Texture ID for peg assets managed by the server.
     */
    int pegTextureID_;

    /**
     * @brief List of peg entities in the Plinko board.
     */
    std::vector<Entity*> pegs_;

    /**
     * @brief List of active fruit ball entities.
     */
    std::vector<Entity*> fruitBalls_;

    /**
     * @brief Advance server-side simulation for one frame.
     * @param deltaTime Delta time in seconds since the previous update.
     */
    void updateGame(float deltaTime);
};

