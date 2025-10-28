#include "KrishGame.h"
#include "../MainProject/src/Engine.h"
#include <SDL3/SDL.h>
#include <chrono>
#include <iostream>

void KrishGame::firstWord() {
    // Call PeerGame's firstWord to set up P2P networking
    PeerGame::firstWord();

    // KrishGame-specific configuration
    config.setGravityWeight(500); // pixels per second squared
    config.setMaxEntities(10000);
    config.setMaxTextures(100);
    config.setBackgroundColor({0, 0, 255, 255}); // Blue background
}

int KrishGame::init() {
    // Call PeerGame's init to set up networking and basic entities
    int result = PeerGame::init();
    if (result != 0) {
        return result;
    }

    // Load KrishGame-specific textures
    checkpointTextureID =
        entityManager.loadTexture(windowManager.getRenderer(),
                                  "../media/Items/Checkpoints/Checkpoint/"
                                  "Checkpoint (Flag Idle)(64x64).png",
                                  26);

    if (checkpointTextureID == -1) {
        std::cerr << "Failed to load checkpoint texture." << std::endl;
        return 1;
    }

    // Set up KrishGame-specific entities
    setupKrishGameEntities();

    // Set up special zones (spawn points, death zones, boundaries)
    setupSpecialZones();

    // Initialize KrishGame-specific timing
    currentTime = std::chrono::steady_clock::now();
    lastTime = currentTime;
    deltaTime = 0.0f;
    lastScaleTime = currentTime;
    lastConstantScaleTime = currentTime;

    return 0;
}

void KrishGame::setupKrishGameEntities() {
    // Create static platforms (KrishGame-specific)
    // Note: We'll use PeerGame's existing brick texture
    // For now, we'll create platforms using the existing infrastructure

    // Create checkpoint flag at a fixed position
    checkpointID = entityManager.createEntity({1300.0f, 200.0f}, {3.0f, 3.0f},
                                              checkpointTextureID);
    Entity *checkpoint = entityManager.getEntity(checkpointID);
    if (checkpoint) {
        checkpoint->setPhysicsApplied(false);
        checkpoint->setGravityApplied(false);
        Physics::updateWorldVertices(*checkpoint);
    }
}

void KrishGame::update(float dtSeconds) {
    // Call PeerGame's update to handle networking and basic game logic
    PeerGame::update(dtSeconds);

    // Update KrishGame-specific timing
    currentTime = std::chrono::steady_clock::now();
    deltaTime = std::chrono::duration<float>(currentTime - lastTime).count();

    // Update KrishGame-specific moving platform
    updateMovingPlatform();

    // Check KrishGame-specific win condition
    checkWinCondition();

    // Handle KrishGame-specific scaling
    inputHandler inputManager;
    if (inputManager.keyPressed(SCALE)) {
        auto now = std::chrono::steady_clock::now();
        if (now - lastScaleTime > std::chrono::milliseconds(200)) {
            windowManager.cycleScalingMode();
            lastScaleTime = now;
        }
    }

    lastTime = currentTime;
}

void KrishGame::updateMovingPlatform() {
    // Note: Moving platform logic is handled by PeerGame
    // This method can be used for KrishGame-specific platform behavior
    // For now, we'll rely on PeerGame's moving platform implementation
}

void KrishGame::checkWinCondition() {
    // win condition: player touches checkpoint
    // Note: We'll use PeerGame's catID through a public method if available
    // For now, we'll implement a simplified win condition
    if (entityManager.isValidEntity(checkpointID)) {
        Entity *checkpoint = entityManager.getEntity(checkpointID);
        if (checkpoint) {
            // Simple win condition - can be expanded later
            // This is a placeholder for KrishGame-specific win logic
        }
    }
}

void KrishGame::fixedUpdate(float dtSeconds) {
    // Call PeerGame's fixedUpdate for networking updates
    PeerGame::fixedUpdate(dtSeconds);

    // Check for collisions with special zones
    checkSpecialZoneCollisions();
}

void KrishGame::render() {
    // Call PeerGame's render for basic rendering
    PeerGame::render();
}

void KrishGame::setupSpecialZones() {
    // Create spawn points at strategic locations
    // Spawn point 1: Near the start (left side)
    EntityID spawn1 =
        entityManager.createEntity({100.0f, 300.0f}, {1.0f, 1.0f}, -1);
    Entity *spawnEntity1 = entityManager.getEntity(spawn1);
    if (spawnEntity1) {
        spawnEntity1->setPhysicsApplied(false);
        spawnEntity1->setGravityApplied(false);
        // Hidden entity (no texture = not rendered)
        Physics::updateWorldVertices(*spawnEntity1);
        spawnPoints.push_back(spawn1);
    }

    // Spawn point 2: Middle area
    EntityID spawn2 =
        entityManager.createEntity({500.0f, 300.0f}, {1.0f, 1.0f}, -1);
    Entity *spawnEntity2 = entityManager.getEntity(spawn2);
    if (spawnEntity2) {
        spawnEntity2->setPhysicsApplied(false);
        spawnEntity2->setGravityApplied(false);
        // Hidden entity (no texture = not rendered)
        Physics::updateWorldVertices(*spawnEntity2);
        spawnPoints.push_back(spawn2);
    }

    // Spawn point 3: Near checkpoint
    EntityID spawn3 =
        entityManager.createEntity({1200.0f, 300.0f}, {1.0f, 1.0f}, -1);
    Entity *spawnEntity3 = entityManager.getEntity(spawn3);
    if (spawnEntity3) {
        spawnEntity3->setPhysicsApplied(false);
        spawnEntity3->setGravityApplied(false);
        // Hidden entity (no texture = not rendered)
        Physics::updateWorldVertices(*spawnEntity3);
        spawnPoints.push_back(spawn3);
    }

    // Set default spawn point
    currentSpawnPoint = spawn1;

    // Create death zones at platform edges (using static platforms as
    // reference) Death zone 1: Left edge of the world
    EntityID deathZone1 =
        entityManager.createEntity({-50.0f, 400.0f}, {100.0f, 800.0f}, -1);
    Entity *deathEntity1 = entityManager.getEntity(deathZone1);
    if (deathEntity1) {
        deathEntity1->setPhysicsApplied(false);
        deathEntity1->setGravityApplied(false);
        // Hidden entity (no texture = not rendered)
        Physics::updateWorldVertices(*deathEntity1);
        deathZones.push_back(deathZone1);
    }

    // Death zone 2: Right edge of the world
    EntityID deathZone2 =
        entityManager.createEntity({1500.0f, 400.0f}, {100.0f, 800.0f}, -1);
    Entity *deathEntity2 = entityManager.getEntity(deathZone2);
    if (deathEntity2) {
        deathEntity2->setPhysicsApplied(false);
        deathEntity2->setGravityApplied(false);
        // Hidden entity (no texture = not rendered)
        Physics::updateWorldVertices(*deathEntity2);
        deathZones.push_back(deathZone2);
    }

    // Death zone 3: Bottom of the world (pit)
    EntityID deathZone3 =
        entityManager.createEntity({750.0f, 800.0f}, {1500.0f, 100.0f}, -1);
    Entity *deathEntity3 = entityManager.getEntity(deathZone3);
    if (deathEntity3) {
        deathEntity3->setPhysicsApplied(false);
        deathEntity3->setGravityApplied(false);
        // Hidden entity (no texture = not rendered)
        Physics::updateWorldVertices(*deathEntity3);
        deathZones.push_back(deathZone3);
    }

    // Create side-scrolling boundaries
    // Left boundary: triggers rightward scroll
    EntityID scrollLeft =
        entityManager.createEntity({200.0f, 400.0f}, {50.0f, 800.0f}, -1);
    Entity *scrollEntityLeft = entityManager.getEntity(scrollLeft);
    if (scrollEntityLeft) {
        scrollEntityLeft->setPhysicsApplied(false);
        scrollEntityLeft->setGravityApplied(false);
        // Hidden entity (no texture = not rendered)
        Physics::updateWorldVertices(*scrollEntityLeft);
        sideScrollBoundaries.push_back(scrollLeft);
    }

    // Right boundary: triggers leftward scroll
    EntityID scrollRight =
        entityManager.createEntity({1200.0f, 400.0f}, {50.0f, 800.0f}, -1);
    Entity *scrollEntityRight = entityManager.getEntity(scrollRight);
    if (scrollEntityRight) {
        scrollEntityRight->setPhysicsApplied(false);
        scrollEntityRight->setGravityApplied(false);
        // Hidden entity (no texture = not rendered)
        Physics::updateWorldVertices(*scrollEntityRight);
        sideScrollBoundaries.push_back(scrollRight);
    }
}

void KrishGame::checkSpecialZoneCollisions() {
    // Get the player entity (cat)
    EntityID playerID = getCatID();
    if (!entityManager.isValidEntity(playerID)) {
        return;
    }

    Entity *player = entityManager.getEntity(playerID);
    if (!player) {
        return;
    }

    // Check collision with death zones
    for (EntityID deathZoneID : deathZones) {
        if (!entityManager.isValidEntity(deathZoneID))
            continue;

        Entity *deathZone = entityManager.getEntity(deathZoneID);
        if (!deathZone)
            continue;

        CollisionInfo collision = Physics::checkCollision(*player, *deathZone);
        if (collision.colliding) {
            teleportToSpawnPoint();
            break; // Only teleport once per frame
        }
    }

    // Check collision with side-scrolling boundaries
    for (EntityID boundaryID : sideScrollBoundaries) {
        if (!entityManager.isValidEntity(boundaryID))
            continue;

        Entity *boundary = entityManager.getEntity(boundaryID);
        if (!boundary)
            continue;

        CollisionInfo collision = Physics::checkCollision(*player, *boundary);
        if (collision.colliding) {
            // Simple side-scrolling: move all entities horizontally
            float scrollAmount = 100.0f; // pixels to scroll

            // Determine scroll direction based on which boundary
            auto pData = boundary->getComponent<PhysicsData>();
            if (pData && pData->position->x < 500.0f) {
                // Left boundary - scroll right
                scrollAmount = scrollAmount;
            } else {
                // Right boundary - scroll left
                scrollAmount = -scrollAmount;
            }

            // Move all active entities
            std::vector<EntityID> activeEntities =
                entityManager.getActiveEntities();
            for (EntityID entityID : activeEntities) {
                Entity *entity = entityManager.getEntity(entityID);
                if (entity && entity != player) { // Don't move the player
                    auto entityPData = entity->getComponent<PhysicsData>();
                    if (entityPData) {
                        entityPData->position->x += scrollAmount;
                        Physics::updateWorldVertices(*entity);
                    }
                }
            }

            // Move spawn points and other special zones
            for (EntityID spawnID : spawnPoints) {
                Entity *spawn = entityManager.getEntity(spawnID);
                if (spawn) {
                    auto spawnPData = spawn->getComponent<PhysicsData>();
                    if (spawnPData) {
                        spawnPData->position->x += scrollAmount;
                        Physics::updateWorldVertices(*spawn);
                    }
                }
            }

            for (EntityID deathID : deathZones) {
                Entity *death = entityManager.getEntity(deathID);
                if (death) {
                    auto deathPData = death->getComponent<PhysicsData>();
                    if (deathPData) {
                        deathPData->position->x += scrollAmount;
                        Physics::updateWorldVertices(*death);
                    }
                }
            }

            for (EntityID boundaryID : sideScrollBoundaries) {
                Entity *boundary = entityManager.getEntity(boundaryID);
                if (boundary) {
                    auto boundaryPData = boundary->getComponent<PhysicsData>();
                    if (boundaryPData) {
                        boundaryPData->position->x += scrollAmount;
                        Physics::updateWorldVertices(*boundary);
                    }
                }
            }

            break; // Only scroll once per frame
        }
    }
}

void KrishGame::teleportToSpawnPoint() {
    // Get the player entity (cat)
    EntityID playerID = getCatID();
    if (!entityManager.isValidEntity(playerID)) {
        return;
    }

    Entity *player = entityManager.getEntity(playerID);
    if (!player) {
        return;
    }

    // Get the current spawn point
    if (!entityManager.isValidEntity(currentSpawnPoint)) {
        return;
    }

    Entity *spawnPoint = entityManager.getEntity(currentSpawnPoint);
    if (!spawnPoint) {
        return;
    }

    // Teleport player to spawn point
    auto playerPData = player->getComponent<PhysicsData>();
    auto spawnPData = spawnPoint->getComponent<PhysicsData>();

    if (playerPData && spawnPData) {
        playerPData->position->x = spawnPData->position->x;
        playerPData->position->y = spawnPData->position->y;

        // Reset velocity to prevent momentum carryover
        playerPData->velocity->direction.x = 0.0f;
        playerPData->velocity->direction.y = 0.0f;

        Physics::updateWorldVertices(*player);

        std::cout << "Player teleported to spawn point!" << std::endl;
    }
}
