#include "Game.h"
#include "Engine.h"
#include "entity_manager.h"
#include "physics.h"
#include <ctime>
#include <iostream>
#include <chrono>

void TheGame::firstWord() {
    config.setGravityWeight(500); // pixels per second squared
    config.setMaxEntities(10000);
    config.setMaxTextures(100);
    config.setBackgroundColor({0, 0, 255, 255}); // Blue background
    // config.setWindowSize({1920, 1080}); use this to set a custom resolution
}

int TheGame::init() {
    brickTextureID = entityManager.loadTexture(windowManager.getRenderer(),
                                               "../media/brick.png");
    spriteTextureID = entityManager.loadTexture(
        windowManager.getRenderer(), "../media/darkworld_enemy_nyx_awake.png");

    if (brickTextureID == -1 || spriteTextureID == -1) {
        std::cerr << "Failed to load textures." << std::endl;
        return 1;
    }

    std::vector<Entity*> platforms = {};

    Texture *texture = entityManager.getTexture(brickTextureID);

    //static platforms
    for(int i = 0; i < 5; i++) {
        OrderedPair platformScaling = {5.0f, 5.0f};
        OrderedPair platformPosition = {
            i * texture->dstRect.w * platformScaling.x  ,
            windowManager.getWindowHeight()/2 - (texture->dstRect.h * platformScaling.y) + 20.0f
        };
        EntityID platformID = entityManager.createEntity(
            {platformPosition.x, platformPosition.y}, platformScaling, brickTextureID);
        Entity *platform = entityManager.getEntity(platformID);

        if (platform) {
            platform->physicsApplied = false;
            platform->framesInTexture = 1;
            platforms.push_back(platform);
            std::cout << "Platform entity created at position ("
                      << platformPosition.x << ", " << platformPosition.y << ")"
                      << std::endl;
        }
    }


    //moving platform
    movingPlatformID = entityManager.createEntity(
        {600.0f, 300.0f}, {3.0f, 3.0f}, brickTextureID);
    movingPlatform = entityManager.getEntity(movingPlatformID);
    if (movingPlatform) {
        movingPlatform-> physicsApplied = false;
        movingPlatform->framesInTexture = 1;
        movingPlatform->velocity->direction.x = 100.0f; // Move right at 100 px/s
        platforms.push_back(movingPlatform);
    }



    //the player cat entity
    catID = entityManager.createEntity({50, 50.0f}, {1.0f, 1.0f}, spriteTextureID, 8);

    Entity *catEntity = entityManager.getEntity(catID);
    if (catEntity) {
        catEntity->currentFrame = 0;
        catEntity->physicsApplied = true;
        catEntity->velocity->direction = {0.0f, 0.0f};
        spawnedEntities.push_back(catID);
    }

    currentTime = std::chrono::steady_clock::now();
    lastTime = currentTime;

    deltaTime = 0.0f;

    lastScaleTime = 0;
    lastConstantScaleTime = 0;

    return 0;
}

void TheGame::update(float dtSeconds) {
    currentTime = std::chrono::steady_clock::now();
    deltaTime = std::chrono::duration<float>(currentTime - lastTime).count();

    inputHandler inputManager;

    std::vector<EntityID> activeEntities = entityManager.getActiveEntities();
    for (EntityID baseID : activeEntities) {
        for (EntityID checkingID : activeEntities) {
            if (baseID == checkingID)
                continue;

            Entity *baseEntity = entityManager.getEntity(baseID);
            Entity *checkingEntity = entityManager.getEntity(checkingID);

            if (!baseEntity || !checkingEntity)
                continue;
            if (!baseEntity->physicsApplied)
                continue;

            CollisionInfo collisionInfo = Physics::checkCollision(*baseEntity, *checkingEntity);
            if (collisionInfo.colliding) {
                std::cout << collisionInfo.colliding << std::endl;
                std::cout << collisionInfo.penetration << std::endl;
                std::cout << collisionInfo.normal.x << " " << collisionInfo.normal.y << std::endl;
            }

            //check for detection here
            if (Physics::isAABBIntersecting(baseEntity->hitbox,
                                            checkingEntity->hitbox)) {
                CollisionManifold manifold = Physics::getAABBManifold(
                    baseEntity->hitbox, checkingEntity->hitbox);


                baseEntity->position->x += manifold.overlapX * manifold.normalX;
                baseEntity->position->y += manifold.overlapY * manifold.normalY;


                // unsticking logic
                if(manifold.normalY == -1) {
                    baseEntity->position->y -= 0.1f;
                } else if (manifold.normalY == 1) {
                    baseEntity->position->y += 0.1f;
                } else if (manifold.normalX == -1) {
                    baseEntity->position->x -= 0.1f;
                } else if (manifold.normalX == 1) {
                    baseEntity->position->x += 0.1f;
                }

                if (!checkingEntity->physicsApplied) {
                    baseEntity->velocity->direction.y = 0.0f;
                }

                baseEntity->hitbox.x = baseEntity->position->x;
                baseEntity->hitbox.y = baseEntity->position->y;
                if(checkingID == movingPlatformID && baseID == catID) {
                    std::cout << "Moving Platform collision detected" << "\n";
                }
            }


        }
    }

    movingPlatform = entityManager.getEntity(movingPlatformID);

    if(moveRight && movingPlatform->position->x + movingPlatform->hitbox.w >= rightLimit) {
        movingPlatform->position->x += -2.0f; // Move left
        moveRight = false;
    } else if(!moveRight && movingPlatform->position->x <= leftLimit) {
        movingPlatform->position->x += 2.0f; // Move right
        moveRight = true;
    }

    if(moveRight) {
        movingPlatform->position->x += 2.0f; // Move right at 2 px/s
    } else {
        movingPlatform->position->x += -2.0f; // Move left at 2 px/s
    }

    for (EntityID entityID : spawnedEntities) {
        Entity *entity = entityManager.getEntity(entityID);
        if (!entity)
            continue;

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
        auto now = std::chrono::steady_clock::now();
        if (now - lastSpawnTime > spawnDebounceDelay) {
            windowManager.cycleScalingMode();
            lastScaleTime = now;
        }
    }

    if (inputManager.keyPressed(SPAWN)) {
        Uint32 now = SDL_GetTicks();
        if (now - lastSpawnTime > spawnDebounceDelay) {
            float spawnX = (rand() % (windowManager.getWindowWidth() - 100)) + 50;

            EntityID newEntityID = entityManager.createEntity(
                {spawnX, 50.0f}, {1.0f, 1.0f}, spriteTextureID, 8);

            Entity *newEntity = entityManager.getEntity(newEntityID);
            if (newEntity) {
                newEntity->currentFrame = 0;
                newEntity->physicsApplied = true;
                newEntity->velocity->direction = {0.0f, 0.0f};

                spawnedEntities.push_back(newEntityID);
            }

            lastSpawnTime = now;
        }
    }
}

void TheGame::fixedUpdate(float dtSeconds) {
    /**
     * @brief Here so all fields are implemented
     */
}

/**
 * @brief This is a fun little move bar thing so I can see that something is
 * actually happening while testing this
 */
void TheGame::render() {}
