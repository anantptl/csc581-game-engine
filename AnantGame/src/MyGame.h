#pragma once
#include "IGame.h"
#include "entity.h"
#include "entity_id.h"
#include "physics.h"
#include <SDL3/SDL.h>
#include <chrono>
#include <cstddef>
#include <vector>

class MyGame : public IGame {
  public:
    void firstWord() override;
    int init() override;
    void update(float dtSeconds) override;
    void fixedUpdate(float dtSeconds) override;
    void render() override;

    // Getter for catID (needed for networking)
    // EntityID getCatID() const { return playerId; }

  private:
    std::vector<EntityID> spawnedEntities;
    std::chrono::steady_clock::time_point lastTime;
    std::chrono::steady_clock::time_point currentTime;
    float deltaTime;
    float totalTIme;

    std::chrono::milliseconds spawnDebounceDelay{200};
    std::chrono::milliseconds constantScaleDebounceDelay{200};

    int brickTextureID;
    int spriteTextureID;
    int playerTextureID;
    int platformTextureID;

    bool running = true;

    std::chrono::steady_clock::time_point lastSpawnTime;
    Uint32 lastScaleTime;
    Uint32 lastConstantScaleTime;

    const int leftLimit = 400;
    const int rightLimit = 1200;
    bool moveRight = true;

    Entity *movingPlatform;
    EntityID movingPlatformID;
    EntityID playerId;
};