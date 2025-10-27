#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <iostream>
#include <vector>
#include <cstdlib>
#include <ctime>

#include "entity.h"
#include "physics.h"
#include "input.h"
#include "structs.h"
#include "entity_manager.h"
#include "window_manager.h"

/** @brief Window width in pixels */
const int WINDOW_WIDTH = 1920;

/** @brief Window height in pixels */
const int WINDOW_HEIGHT = 1080;


/**
 * @brief Main entry point for the gravity demo application
 * @param argc Number of command line arguments
 * @param argv Array of command line arguments
 * @return Exit code (0 for success, 1 for failure)
 * 
 * Initializes SDL, creates window and renderer, sets up the game world
 * with a platform and spawnable entities, then runs the main game loop
 * handling input, physics, collision detection, and rendering.
 */
int main(int argc, char* argv[]) {
    srand(static_cast<unsigned int>(time(nullptr)));
    
    EntityManager& entityManager = EntityManager::getInstance();
    WindowManager& windowManager = WindowManager::getInstance();

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << "SDL Init failed: " << SDL_GetError() << std::endl;
        return 1;
    }

    if (!windowManager.createWindow("Gravity Demo with Sprite")) {
        SDL_Quit();
        return 1;
    }

    entityManager.init(10000, 100);

    // Print controls information
    std::cout << "=== Gravity Demo Controls ===" << std::endl;
    std::cout << "WASD - Move spawned entities" << std::endl;
    std::cout << "SPACE - Spawn new entity" << std::endl;
    std::cout << "Q - Cycle through proportional scaling modes (1x, 0.75x, 0.5x)" << std::endl;
    std::cout << "E - Cycle through constant scaling modes (different window sizes)" << std::endl;
    std::cout << "=============================" << std::endl;

    int brickTextureID = entityManager.loadTexture(windowManager.getRenderer(), "../media/brick.png");
    int spriteTextureID = entityManager.loadTexture(windowManager.getRenderer(), "../media/darkworld_enemy_nyx_awake.png");

    if (brickTextureID == -1 || spriteTextureID == -1) {
        std::cerr << "Failed to load textures!" << std::endl;
        windowManager.cleanup();
        SDL_Quit();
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

    std::vector<Entity*> spawnedEntities;
    
    Uint64 lastTime = SDL_GetTicks();
    float deltaTime = 0.0f;

    bool running = true;
    SDL_Event e;
    
    Uint32 lastSpawnTime = 0;
    const Uint32 spawnDebounceDelay = 200;
    Uint32 lastScaleTime = 0;
    const Uint32 scaleDebounceDelay = 200;
    Uint32 lastConstantScaleTime = 0;
    const Uint32 constantScaleDebounceDelay = 200;

    while (running) {
        Uint64 currentTime = SDL_GetTicks();
        deltaTime = (currentTime - lastTime) / 1000.0f;
        lastTime = currentTime;

        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT) {
                running = false;
            }
        }

        inputHandler inputManager;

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
                float spawnX = (rand() % (WINDOW_WIDTH - 100)) + 50;
                
                Entity* newEntity = entityManager.instantiateEntity(
                    {spawnX, 50.0f},
                    {1.0f, 1.0f},
                    spriteTextureID
                );
                
                newEntity->framesInTexture = 8;
                newEntity->currentFrame = 0;
                newEntity->physicsApplied = true;
                
                newEntity->velocity->direction = {0.0f, 0.0f};
                
                spawnedEntities.push_back(newEntity);
                
                lastSpawnTime = now;
            }
        }

        for (Entity* entity : spawnedEntities) {
            if (!entity || !entity->physicsApplied) continue;
            
            Physics::applyGravity(*entity, deltaTime);
        }

        entityManager.updateEntities(deltaTime);

        for (Entity* entity : spawnedEntities) {
            if (!entity) continue;
            
            BoundingBox entityBox = {entity->hitbox};
            BoundingBox platformBox = {platform->hitbox};
            
            if (Physics::isAABBIntersecting(entityBox, platformBox)) {
                CollisionManifold manifold = Physics::getAABBManifold(entityBox, platformBox);
                
                entity->position->x += manifold.overlapX * manifold.normalX;
                entity->position->y += manifold.overlapY * manifold.normalY;
                
                if (manifold.normalY == 1) {
                    entity->velocity->direction.y = 0.0f;
                }
                
                entity->hitbox.x = entity->position->x;
                entity->hitbox.y = entity->position->y;
            }
        }

        SDL_SetRenderDrawColor(windowManager.getRenderer(), 30, 30, 30, 255);
        SDL_RenderClear(windowManager.getRenderer());
        
        entityManager.renderEntities(windowManager.getRenderer());
        
        SDL_RenderPresent(windowManager.getRenderer());
    }

    windowManager.cleanup();
    SDL_Quit();
    return 0;
}
