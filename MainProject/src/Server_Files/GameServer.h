#pragma once
#include "../debug_system.h"
#include "../entity.h"
#include "../physics.h"
#include "Server_Object_Manager.h"
#include <chrono>
#include <iostream>
#include <thread>

class GameServer {
  public:
    GameServer();

    ~GameServer();

    bool initialize();

    void run();

    void stop();

  private:
    std::atomic<bool> running_{};
    int brickTextureID_;
    int spriteTextureID_;

    EntityID movingPlatformID_{};
    Entity *movingPlatform_ = nullptr;
    bool moveRight_ = true;
    const int leftLimit_ = 400;
    const int rightLimit_ = 1200;

    void updateGame(float dt);
};
