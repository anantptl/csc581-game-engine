// this file was created with minor AI Assistance

#include "Game.h"
#include "../Client_Files/JobSystem.h"
#include "../ComponentSystems.hpp"
#include "../Engine.h"
#include "../EntityComponentBridge.hpp"
#include "camera_manager.h"
#include <chrono>
#include <ctime>
#include <iostream>

// Create Camera System
// CameraManager camera(1920, 1080);
static CameraManager* g_CameraManager = nullptr;
float startX = 1500.0f;
float startY = 750.0f;

void TheGame::firstWord() {
    config.setGravityWeight(500); // pixels per second squared
    config.setMaxEntities(10000);
    config.setMaxTextures(100);
    config.setBackgroundColor({0, 0, 255, 255}); // Blue background
    // config.setWindowSize({1920, 1080}); use this to set a custom resolution
}

int TheGame::init() {
    // Initialize the component system
    ComponentSystemManager::initialize();
    std::cout << "Component system initialized for single-player game"
              << std::endl;

    brickTextureID = entityManager.loadTexture(windowManager.getRenderer(),
                                               "../media/brick.png", 1);
    spriteTextureID =
        entityManager.loadTexture(windowManager.getRenderer(),
                                  "../media/darkworld_enemy_nyx_awake.png", 8);

    if (brickTextureID == -1 || spriteTextureID == -1) {
        std::cerr << "Failed to load textures." << std::endl;
        return 1;
    }

    std::vector<Entity *> platforms = {};

    Texture *texture = entityManager.getTexture(brickTextureID);

    // static platforms
    for (int i = 0; i < 5; i++) {
        FloatPair platformScaling = {5.0f, 5.0f};
        FloatPair platformPosition = {
            i * texture->dstRect.w * platformScaling.x,
            windowManager.getWindowHeight() / 2 -
                (texture->dstRect.h * platformScaling.y) + 20.0f};
        EntityID platformID =
            entityManager.createEntity({platformPosition.x, platformPosition.y},
                                       platformScaling, brickTextureID);
        Entity *platform = entityManager.getEntity(platformID);

        if (platform) {
            platform->setPhysicsApplied(false);
            platforms.push_back(platform);

            // Convert to component system
            EntityComponentBridge::convertEntityToComponents(platformID,
                                                             *platform);
            EntityComponentBridge::addRenderComponent(platformID,
                                                      brickTextureID, true);
            EntityComponentBridge::addTransformComponent(
                platformID, {platformPosition.x, platformPosition.y},
                platformScaling);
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

        // Convert to component system
        EntityComponentBridge::convertEntityToComponents(movingPlatformID,
                                                         *movingPlatform);
        EntityComponentBridge::addRenderComponent(movingPlatformID,
                                                  brickTextureID, true);
        EntityComponentBridge::addTransformComponent(
            movingPlatformID, {600.0f, 300.0f}, {3.0f, 3.0f});
    }

    // the player cat entity
    catID = entityManager.createEntity({50, 50.0f}, {1.0f, 1.0f},
                                       spriteTextureID, 8);

    Entity *catEntity = entityManager.getEntity(catID);
    if (catEntity) {
        catEntity->currentFrame = 0;
        catEntity->physicsApplied = true;
        catEntity->gravityApplied = true;
        catEntity->velocity->direction = {0.0f, 0.0f};
        spawnedEntities.push_back(catID);

        // Convert to component system
        EntityComponentBridge::convertEntityToComponents(catID, *catEntity);
        EntityComponentBridge::addPhysicsComponent(catID, 1.0f, true);
        EntityComponentBridge::addRenderComponent(catID, spriteTextureID, true);
        EntityComponentBridge::addTransformComponent(catID, {50.0f, 50.0f},
                                                     {1.0f, 1.0f});
    }

    currentTime = std::chrono::steady_clock::now();
    lastTime = currentTime;

    deltaTime = 0.0f;

    lastScaleTime = 0;
    lastConstantScaleTime = 0;

    g_CameraManager = new CameraManager(windowManager.getWindowWidth(), windowManager.getWindowHeight());

    return 0;
}

void TheGame::update(float dtSeconds) {
    currentTime = std::chrono::steady_clock::now();
    deltaTime = std::chrono::duration<float>(currentTime - lastTime).count();

    inputHandler inputManager;

    // Update component systems
    ComponentSystemManager::update(dtSeconds);

    std::vector<EntityID> activeEntities = entityManager.getActiveEntities();

    Entity *baseEntity;
    Entity *checkingEntity;

    // gravity is applied once per frame in Engine; do not reapply here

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

    // collision handling - the resolution here dictates how smooth collisions
    // are handled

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

        if (entityID == catID) {
            g_CameraManager->update(entity->position->x, entity->position->y, deltaTime);
            g_CameraManager->apply(windowManager.getRenderer());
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

void TheGame::fixedUpdate(float dtSeconds) {}

void TheGame::render() {}

void TheGame::end() {
    // Shutdown component system
    ComponentSystemManager::shutdown();
    std::cout << "Component system shutdown for single-player game"
              << std::endl;
}
