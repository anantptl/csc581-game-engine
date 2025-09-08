#pragma once
#include "IGame.h"
#include "Engine.h"

class TheGame : public IGame {
public:
    int init() override;
    void update(float dtSeconds) override;
    void fixedUpdate(float dtSeconds) override;
    void render() override;

private:
    
    std::vector<Entity*> spawnedEntities;
    Uint64 lastTime;
    float deltaTime;

    const Uint32 spawnDebounceDelay = 200;
    const Uint32 scaleDebounceDelay = 200;
    const Uint32 constantScaleDebounceDelay = 200;

    int brickTextureID;
    int spriteTextureID;

    bool running = true;
    SDL_Event e;

    Uint32 lastSpawnTime;
    Uint32 lastScaleTime;
    Uint32 lastConstantScaleTime;
    Uint64 currentTime;


};
