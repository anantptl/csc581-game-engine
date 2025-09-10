#pragma once
#include "IGame.h"
#include "entity_id.h"
#include <SDL3/SDL.h>
#include <cstddef>
#include <vector>

class TheGame : public IGame {
  public:
    void firstWord() override;
    int init() override;
    void update(float dtSeconds) override;
    void fixedUpdate(float dtSeconds) override;
    void render() override;

  private:
    std::vector<EntityID> spawnedEntities;
    Uint64 lastTime;
    float deltaTime;

    const Uint32 spawnDebounceDelay = 200;
    const Uint32 scaleDebounceDelay = 200;
    const Uint32 constantScaleDebounceDelay = 200;

    int brickTextureID;
    int spriteTextureID;

    bool running = true;

    Uint32 lastSpawnTime;
    Uint32 lastScaleTime;
    Uint32 lastConstantScaleTime;
    Uint64 currentTime;
};
