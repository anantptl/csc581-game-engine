#include "Game.h"
#include "entity_manager.h"
#include <iostream>
#include <iomanip>
#include <cmath>
#include <string>
#include <ctime>

int TheGame::init() {
    brickTextureID = entityManager.loadTexture(
        windowManager.getRenderer(), "../media/brick.png");
    spriteTextureID = entityManager.loadTexture(
        windowManager.getRenderer(), "../media/darkworld_enemy_nyx_awake.png");

    if (brickTextureID == -1 || spriteTextureID == -1) {
        std::cerr << "Failed to load textures." << std::endl;
        return 1;
    }

    OrderedPair platformPosition = {0, 870};
    OrderedPair platformScaling = {20.0f, 6.67f};
    Entity* platform = entityManager.instantiateEntity(
        platformPosition,
        platformScaling,
        brickTextureID
    );
    platform->physicsApplied = false;
    platform->framesInTexture = 1;

    lastTime = 0;
    deltaTime = 0.0f;

    lastSpawnTime = 0;
    lastScaleTime = 0;
    lastConstantScaleTime = 0;

    return 0;
}

//demo vars
void TheGame::update(float dtSeconds) {
    currentTime = SDL_GetTicks();
    deltaTime = (currentTime - lastTime) / 1000.0f;

    inputHandler inputManager;

    

    for (Entity* baseEntity : entityManager.getEntities()) {
        for (Entity* checkingEntity : entityManager.getEntities()) {
            if (baseEntity == checkingEntity) continue;
            if (!baseEntity || !checkingEntity) continue;
            if (!baseEntity->physicsApplied) continue;

            
            if (Physics::isAABBIntersecting(baseEntity->hitbox, checkingEntity->hitbox)) {
                CollisionManifold manifold = Physics::getAABBManifold(baseEntity->hitbox, checkingEntity->hitbox);



                baseEntity->position->x += manifold.overlapX * manifold.normalX;
                baseEntity->position->y += manifold.overlapY * manifold.normalY;


                if(!checkingEntity->physicsApplied)
                {
                    baseEntity->velocity->direction.y = 0.0f;
                }
                
                baseEntity->hitbox.x = baseEntity->position->x;
                baseEntity->hitbox.y = baseEntity->position->y;
            }
        }
    }

    for (Entity* entity : spawnedEntities) {
        if (!entity) continue;
        
        // Use fixed movement speed in logical coordinates
        float moveSpeed = 200.0f;
        
        if (inputManager.keyPressed(LEFT)) {
            entity->velocity->direction.x = -moveSpeed;
        } else if (inputManager.keyPressed(RIGHT)) {
            entity->velocity->direction.x = moveSpeed;
        } else {
            entity->velocity->direction.x = 0.0f;
        }
        
        if (inputManager.keyPressed(UP)) {
            entity->velocity->direction.y = -moveSpeed;
        } else if (inputManager.keyPressed(DOWN)) {
            entity->velocity->direction.y = moveSpeed;
        }
    }
    
    if (inputManager.keyPressed(SCALE)) {
        Uint32 now = SDL_GetTicks();
        if (now - lastScaleTime > scaleDebounceDelay) {
            windowManager.cycleScalingMode();
            lastScaleTime = now;
        }
    }

    if (inputManager.keyPressed(CONSTANT_SCALE)) {
        Uint32 now = SDL_GetTicks();
        if (now - lastConstantScaleTime > constantScaleDebounceDelay) {
            windowManager.cycleConstantScalingMode();
            lastConstantScaleTime = now;
        }
    }

    if (inputManager.keyPressed(SPAWN)) {
        Uint32 now = SDL_GetTicks();
        if (now - lastSpawnTime > spawnDebounceDelay) {
            float spawnX = (rand() % (Engine::getWindowWidth() - 100)) + 50;

            Entity* newEntity = entityManager.instantiateEntity(
                {spawnX, 50.0f},
                {1.0f, 1.0f},
                spriteTextureID,
                8
            );
            
            newEntity->currentFrame = 0;
            newEntity->physicsApplied = true;
            
            newEntity->velocity->direction = {0.0f, 0.0f};
            
            spawnedEntities.push_back(newEntity);
            
            lastSpawnTime = now;
        }
    }    

}

void TheGame::fixedUpdate(float dtSeconds) {
    //here so all fields are implemented
}

// this is a fun little move bar thing so I can see that something is actually happening while 
// testing this
void TheGame::render() {

}
