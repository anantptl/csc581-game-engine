#include "KrishGame.h"
#include "Engine.h"
#include "JobSystem.h"
#include <SDL3/SDL.h>
#include <chrono>
#include <iostream>

void KrishGame::firstWord() {
    config.setGravityWeight(500); // pixels per second squared
    config.setMaxEntities(10000);
    config.setMaxTextures(100);
    config.setBackgroundColor({0, 0, 255, 255}); // Blue background
}

int KrishGame::init() {
    brickTextureID = entityManager.loadTexture(windowManager.getRenderer(),
                                               "../media/brick.png", 1);
    spriteTextureID =
        entityManager.loadTexture(windowManager.getRenderer(),
                                  "../media/darkworld_enemy_nyx_awake.png", 8);
    checkpointTextureID =
        entityManager.loadTexture(windowManager.getRenderer(),
                                  "../media/Items/Checkpoints/Checkpoint/"
                                  "Checkpoint (Flag Idle)(64x64).png",
                                  26);

    if (brickTextureID == -1 || spriteTextureID == -1 ||
        checkpointTextureID == -1) {
        std::cerr << "Failed to load textures." << std::endl;
        return 1;
    }

    // flag uses a 26-frame sprite sheet

    std::vector<Entity *> platforms = {};

    Texture *texture = entityManager.getTexture(brickTextureID);

    // static platforms
    for (int i = 0; i < 5; i++) {
        OrderedPair platformScaling = {5.0f, 5.0f};
        OrderedPair platformPosition = {
            i * texture->dstRect.w * platformScaling.x,
            static_cast<float>(windowManager.getWindowHeight()) / 2.0f -
                (texture->dstRect.h * platformScaling.y) + 200.0f};
        EntityID platformID =
            entityManager.createEntity({platformPosition.x, platformPosition.y},
                                       platformScaling, brickTextureID);
        Entity *platform = entityManager.getEntity(platformID);

        if (platform) {
            platform->setPhysicsApplied(false);
            platforms.push_back(platform);
            lastStaticPlatformID = platformID;
        }
    }

    // moving platform
    movingPlatformID = entityManager.createEntity({600.0f, 300.0f},
                                                  {3.0f, 3.0f}, brickTextureID);
    movingPlatform = entityManager.getEntity(movingPlatformID);
    if (movingPlatform) {
        movingPlatform->setPhysicsApplied(false);
        movingPlatform->velocity->direction.x =
            100.0f; // Move right at 100 px/s
        platforms.push_back(movingPlatform);
    }

    // the player cat entity
    playerID = entityManager.createEntity({50, 50.0f}, {1.0f, 1.0f},
                                          spriteTextureID, 8);

    Entity *catEntity = entityManager.getEntity(playerID);
    if (catEntity) {
        catEntity->currentFrame = 0;
        catEntity->physicsApplied = true;
        catEntity->gravityApplied = true;
        catEntity->velocity->direction = {0.0f, 0.0f};
        spawnedEntities.push_back(playerID);
    }

    // create checkpoint flag at the right side of the last static platform
    Entity *lastPlatform = entityManager.getEntity(lastStaticPlatformID);
    if (lastPlatform) {
        checkpointID = entityManager.createEntity({50.0f, 50.0f}, {3.0f, 3.0f},
                                                  checkpointTextureID);
        Entity *checkpoint = entityManager.getEntity(checkpointID);
        if (checkpoint) {
            checkpoint->setPhysicsApplied(false);
            checkpoint->setGravityApplied(false);

            // place at a static X position; keep Y on top of the platform
            float checkpointX = 1300.0f; // static X
            float checkpointY =
                lastPlatform->position->y - checkpoint->hitbox.h;
            checkpoint->position->x = checkpointX;
            checkpoint->position->y = checkpointY;
            Physics::updateWorldVertices(*checkpoint);
        }
    }

    currentTime = std::chrono::steady_clock::now();
    lastTime = currentTime;

    deltaTime = 0.0f;

    lastScaleTime = currentTime;
    lastConstantScaleTime = currentTime;

    return 0;
}

void KrishGame::update(float dtSeconds) {
    currentTime = std::chrono::steady_clock::now();
    deltaTime = std::chrono::duration<float>(currentTime - lastTime).count();

    inputHandler inputManager;

    std::vector<EntityID> activeEntities = entityManager.getActiveEntities();

    std::vector<Job> gravityJobs;
    for (EntityID baseID : activeEntities) {
        gravityJobs.push_back([&, baseID]() {
            Entity *baseEntity = entityManager.getEntity(baseID);
            if (baseEntity && baseEntity->physicsApplied) {
                Physics::applyGravity(*baseEntity, deltaTime);
            }
        });
    }
    jobSystem.runJobs(gravityJobs);

    std::vector<Pair> contacts;
    std::mutex contactMutex;

    contacts.clear();

    std::vector<Job> detectJobs;
    for (EntityID baseID : activeEntities) {
        for (EntityID checkingID : activeEntities) {
            if (baseID == checkingID)
                continue;

            detectJobs.push_back([&, baseID, checkingID]() {
                Entity *A = entityManager.getEntity(baseID);
                Entity *B = entityManager.getEntity(checkingID);

                if (!A || !B)
                    return;
                if (!A->physicsApplied && !B->physicsApplied)
                    return;

                CollisionInfo info = Physics::checkCollision(*A, *B);
                if (info.colliding) {
                    std::lock_guard<std::mutex> lock(contactMutex);
                    contacts.push_back({A, B, info});
                }
            });
        }
    }
    jobSystem.runJobs(detectJobs);

    // collision handling
    std::vector<Job> collisionJobs;
    for (auto &c : contacts) {
        collisionJobs.push_back([&c]() {
            if (!c.A->physicsApplied && !c.B->physicsApplied)
                return;
            Physics::resolveCollision(*c.A, *c.B, c.M);
            Physics::positionalCorrection(*c.A, *c.B, c.M);
        });
    }
    jobSystem.runJobs(collisionJobs);

    movingPlatform = entityManager.getEntity(movingPlatformID);

    if (moveRight &&
        movingPlatform->position->x + movingPlatform->hitbox.w >= rightLimit) {
        movingPlatform->position->x += -2.0f; // Move left
        moveRight = false;
    } else if (!moveRight && movingPlatform->position->x <= leftLimit) {
        movingPlatform->position->x += 2.0f; // Move right
        moveRight = true;
    }

    if (moveRight) {
        movingPlatform->position->x += 2.0f; // Move right at 2 px/s
    } else {
        movingPlatform->position->x += -2.0f; // Move left at 2 px/s
    }
    Physics::updateWorldVertices(*movingPlatform);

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

    // win condition: player touches checkpoint
    if (entityManager.isValidEntity(playerID) &&
        entityManager.isValidEntity(checkpointID)) {
        Entity *player = entityManager.getEntity(playerID);
        Entity *checkpoint = entityManager.getEntity(checkpointID);
        if (player && checkpoint &&
            Physics::checkCollision(*player, *checkpoint).colliding) {
            std::cout << "You Win!" << std::endl;
            SDL_Event ev;
            ev.type = SDL_EVENT_QUIT;
            SDL_PushEvent(&ev);
        }
    }

    if (inputManager.keyPressed(SCALE)) {
        auto now = std::chrono::steady_clock::now();
        if (now - lastSpawnTime > spawnDebounceDelay) {
            windowManager.cycleScalingMode();
            lastSpawnTime = now;
        }
    }

    lastTime = currentTime;
}

void KrishGame::fixedUpdate(float dtSeconds) {}

void KrishGame::render() {}
