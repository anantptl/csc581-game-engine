#include "MyGame.h"
#include "Engine.h"
#include <ctime>
#include <cmath>
#include <iostream>
#include <chrono>
#include "Client_Files/JobSystem.h"
#include "camera_manager.h"

CameraManager* g_CameraManager = nullptr;

void MyGame::firstWord() {
    config.setGravityWeight(500); // pixels per second squared
    config.setMaxEntities(10000);
    config.setMaxTextures(100);
    config.setBackgroundColor({0, 0, 255, 255}); // Blue background
    //config.setWindowSize({1920, 1080}); use this to set a custom resolution
}

int MyGame::init() {
    brickTextureID = entityManager.loadTexture(
        windowManager.getRenderer(), "../media/platforms/brick.png", 1);
    spriteTextureID = entityManager.loadTexture(
        windowManager.getRenderer(), "../media/enemies/darkworld_enemy_nyx_awake.png", 8);
    playerTextureID = entityManager.loadTexture(
        windowManager.getRenderer(), "../media/characters/darkworld_character_cainhurst_idle.png", 1);
    platformTextureID = entityManager.loadTexture(
        windowManager.getRenderer(), "../media/platforms/darkworld_platform_mossystones_idle.png", 1);

    if (brickTextureID == -1 || spriteTextureID == -1 || playerTextureID == -1 || platformTextureID == -1) {
        std::cerr << "Failed to load textures." << std::endl;
        return 1;
    }

    std::vector<Entity*> platforms = {};

    Texture *texture = entityManager.getTexture(platformTextureID);

    //static platforms
    for(int i = 0; i < 5; i++) {
        FloatPair platformScaling = {5.0f, 5.0f};
        FloatPair platformPosition = {
            i * texture->dstRect.w * platformScaling.x  ,
            windowManager.getWindowHeight()/2 - (texture->dstRect.h * platformScaling.y) + 20.0f
        };
        EntityID platformID = entityManager.createEntity(
            {platformPosition.x, platformPosition.y}, platformScaling, platformTextureID);
        Entity *platform = entityManager.getEntity(platformID);

        if (platform) {
            platform->setPhysicsApplied(false);
            platforms.push_back(platform);
        }
    }

    //moving platform
    movingPlatformID = entityManager.createEntity(
        {700.0f, 300.0f}, {3.0f, 3.0f}, platformTextureID);
    movingPlatform = entityManager.getEntity(movingPlatformID);
    if (movingPlatform) {
        movingPlatform->setPhysicsApplied(false);
        movingPlatform->velocity->direction.x = 100.0f; // Move right at 100 px/s
        platforms.push_back(movingPlatform);
    }



    //the player entity
    playerId = entityManager.createEntity({50, 50.0f}, {1.0f, 1.0f}, playerTextureID, 1);

    Entity *playerEntity = entityManager.getEntity(playerId);
    if (playerEntity) {
        playerEntity->currentFrame = 0;
        playerEntity->physicsApplied = true;
        playerEntity->gravityApplied = true;
        playerEntity->velocity->direction = {0.0f, 0.0f};
        spawnedEntities.push_back(playerId);
    }

    currentTime = std::chrono::steady_clock::now();
    lastTime = currentTime;

    deltaTime = 0.0f;

    lastScaleTime = 0;
    lastConstantScaleTime = 0;

    g_CameraManager = new CameraManager(windowManager.getWindowWidth(), windowManager.getWindowHeight());

    return 0;
}

/**
 * @brief Demo vars
 */
void MyGame::update(float dtSeconds) {
    currentTime = std::chrono::steady_clock::now();
    deltaTime = std::chrono::duration<float>(currentTime - lastTime).count();

    totalTIme += deltaTime;

    inputHandler inputManager;

    std::vector<EntityID> activeEntities = entityManager.getActiveEntities();

    Entity *baseEntity;
    Entity *checkingEntity;

    std::vector<Job> gravityJobs;
    for (EntityID baseID : activeEntities) {
        gravityJobs.push_back([&, baseID]() {
            Entity* baseEntity = entityManager.getEntity(baseID);
            if (baseEntity && baseEntity->physicsApplied) {
                PhysicsData::applyGravity(*baseEntity, deltaTime);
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
            if (baseID == checkingID) continue;

            detectJobs.push_back([&, baseID, checkingID]() {
                Entity* A = entityManager.getEntity(baseID);
                Entity* B = entityManager.getEntity(checkingID);

                if (!A || !B) return;
                if (!A->physicsApplied && !B->physicsApplied) return;

                CollisionInfo info = PhysicsData::checkCollision(*A, *B);
                if (info.colliding) {
                    std::lock_guard<std::mutex> lock(contactMutex);
                    contacts.push_back({A, B, info});
                }
            });
        }
    }
    jobSystem.runJobs(detectJobs);


    //collision handling - the resolution here dictates how smooth collisions are handled

    std::vector<Job> collisionJobs;
    for (auto& c : contacts)
    {
        collisionJobs.push_back([&c]()
        {
            if (!c.A->physicsApplied && !c.B->physicsApplied)
                return;
            PhysicsData::resolveCollision(*c.A, *c.B, c.M);
            PhysicsData::positionalCorrection(*c.A, *c.B, c.M);
        });
    }
    jobSystem.runJobs(collisionJobs);

    movingPlatform = entityManager.getEntity(movingPlatformID);

    // if(moveRight && movingPlatform->position->x + movingPlatform->hitbox.w >= rightLimit) {
    //     movingPlatform->position->x += -2.0f; // Move left
    //     moveRight = false;
    // } else if(!moveRight && movingPlatform->position->x <= leftLimit) {
    //     movingPlatform->position->x += 2.0f; // Move right
    //     moveRight = true;
    // }

    // if(moveRight) {
    //     movingPlatform->position->x += 2.0f; // Move right at 2 px/s
    // } else {
    //     movingPlatform->position->x += -2.0f; // Move left at 2 px/s
    // }

    // Update platform position using a sine wave for smooth back-and-forth motion
    if (movingPlatform) {
        float platformSpeed = 0.5f; // pixels per second the platform moves
        float platformRange = 200.0f; // movement range in pixels of the platform
        float platformCenterX = 700.0f; // center position of the platform

        movingPlatform->position->x = platformCenterX + platformRange * std::sin(totalTIme * platformSpeed);

        PhysicsData::updateWorldVertices(*movingPlatform);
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

        if (entityID == playerId) {
            g_CameraManager->update(entity->position->x, entity->position->y, dtSeconds);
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

void MyGame::fixedUpdate(float dtSeconds) {
    /**
     * @brief Here so all fields are implemented
     */
}

void MyGame::render() {}
