#include "Game.h"
#include "Engine.h"
#include "entity_manager.h"
#include "physics.h"
#include <ctime>
#include <iostream>

void TheGame::firstWord() {
    config.setGravityWeight(500); // pixels per second squared
    config.setMaxEntities(10000);
    config.setMaxTextures(100);
    config.setBackgroundColor({0, 0, 255, 255}); // Blue background
    //config.setWindowSize({1920, 1080}); use this to set a custom resolution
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

    OrderedPair platformPosition = {0, 870};
    OrderedPair platformScaling = {20.0f, 6.67f};
    EntityID platformID = entityManager.createEntity(
        platformPosition, platformScaling, brickTextureID);
    Entity *platform = entityManager.getEntity(platformID);
    if (platform) {
        platform->physicsApplied = false;
        platform->framesInTexture = 1;
    }
    std::cout << "Platform entity created at position ("
              << platformPosition.x << ", " << platformPosition.y << ")"
              << std::endl;

    lastTime = 0;
    deltaTime = 0.0f;

    lastSpawnTime = 0;
    lastScaleTime = 0;
    lastConstantScaleTime = 0;

    return 0;
}

/**
 * @brief Demo vars
 */
void TheGame::update(float dtSeconds) {
    currentTime = SDL_GetTicks();
    deltaTime = (currentTime - lastTime) / 1000.0f;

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

            if (Physics::isAABBIntersecting(baseEntity->hitbox,
                                            checkingEntity->hitbox)) {
                CollisionManifold manifold = Physics::getAABBManifold(
                    baseEntity->hitbox, checkingEntity->hitbox);

                baseEntity->position->x += manifold.overlapX * manifold.normalX;
                baseEntity->position->y += manifold.overlapY * manifold.normalY;

                if (!checkingEntity->physicsApplied) {
                    baseEntity->velocity->direction.y = 0.0f;
                }

                baseEntity->hitbox.x = baseEntity->position->x;
                baseEntity->hitbox.y = baseEntity->position->y;
            }
        }
    }

    for (EntityID entityID : spawnedEntities) {
        Entity *entity = entityManager.getEntity(entityID);
        if (!entity)
            continue;

        /**
         * @brief Use fixed movement speed in logical coordinates
         */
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
