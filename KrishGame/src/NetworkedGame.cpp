#include "NetworkedGame.h"
#include "Client_Files/network_manager.h"
#include "Client_Files/window_manager.h"
#include "Engine.h"
#include "Server_GameClient_Code/ReplayManager.h"
#include "debug_system.h"
#include "InputSystem.h"
#include "physics.h"
#include <SDL3/SDL.h>
#include <chrono>
#include <iostream>
#include <random>
#if defined(__linux__) || defined(__APPLE__)
#include <unistd.h>
#endif

CameraManager *g_CameraManager = nullptr;

static uint32_t generateClientId() {
    std::random_device rd;
    uint64_t seed = (uint64_t)rd() ^
                    (uint64_t)std::chrono::high_resolution_clock::now()
                        .time_since_epoch()
                        .count()
#if defined(__linux__) || defined(__APPLE__)
                    ^ (uint64_t)getpid()
#endif
        ;
    std::mt19937_64 rng(seed);
    std::uniform_int_distribution<uint32_t> dist(1u, 0x7FFFFFFFu);
    return dist(rng);
}

void NetworkedGame::firstWord(Engine *engine) {
    config.setGravityWeight(500);
    config.setMaxEntities(10000);
    config.setMaxTextures(100);
    config.setBackgroundColor({0, 0, 255, 255});

    if (inReplayMode_)
        return;

    clientId_ = generateClientId();
    if (!networkManager_.initializeClient("localhost", 5555, 5556, clientId_)) {
        if (!networkManager_.initializeClient("localhost", 5557, 5558,
                                              clientId_)) {
            std::cerr << "Failed to initialize network\n";
            networkConnected_ = false;
            return;
        }
    }

    networkManager_.runClient();
    std::cout << "Connected to server as client ID: " << clientId_ << std::endl;
}

int NetworkedGame::init() {
    if (inReplayMode_)
        return 0;

    // Load textures
    brickTextureID_ = entityManager.loadTexture(windowManager.getRenderer(),
                                                "../media/brick.png", 1);

    spriteTextureID_ =
        entityManager.loadTexture(windowManager.getRenderer(),
                                  "../media/darkworld_enemy_nyx_awake.png", 8);

    checkpointTextureID_ =
        entityManager.loadTexture(windowManager.getRenderer(),
                                  "../media/Items/Checkpoints/Checkpoint/"
                                  "Checkpoint (Flag Idle)(64x64).png",
                                  26);

    enemyTextureID_ = entityManager.loadTexture(
        windowManager.getRenderer(), "../media/enemy_mask_dude.png", 12);

    checkpointCupTextureID_ = entityManager.loadTexture(
        windowManager.getRenderer(), "../media/checkpoint_cup.png", 1);

    if (brickTextureID_ == -1 || spriteTextureID_ == -1 ||
        checkpointTextureID_ == -1) {
        std::cerr << "Failed to load textures." << std::endl;
        return 1;
    }

    // Create player entity
    playerEntity_ = entityManager.createEntity({300.0f, 100.0f}, {1.0f, 1.0f},
                                               spriteTextureID_, clientId_);
    if (!playerEntity_) {
        std::cerr << "Failed to create player entity." << std::endl;
        return 1;
    }

    playerID = playerEntity_->entityID;
    myLocalId_ = playerID;
    spawnedEntities.push_back(playerEntity_);

    auto *pData = playerEntity_->getComponent<PhysicsData>();
    playerEntity_->getComponent<GraphicsData>()->currentFrame = 0;
    pData->physicsApplied = true;
    pData->gravityApplied = true;
    pData->velocity->direction = {0.0f, 0.0f};

    // Create checkpoint flag
    Entity *checkpointEntity = entityManager.createEntity(
        {1300.0f, 200.0f}, {3.0f, 3.0f}, checkpointTextureID_);
    if (checkpointEntity) {
        checkpointID = checkpointEntity->entityID;
        checkpointEntity->setPhysicsApplied(false);
        checkpointEntity->setGravityApplied(false);
        checkpointEntity->localOnly = true;
        entityManager.setEntityTexture(checkpointEntity, checkpointTextureID_);
        Physics::updateWorldVertices(*checkpointEntity);
    }

    // Create enemy at 300, 100
    enemyEntity_ = entityManager.createEntity({300.0f, 100.0f}, {3.0f, 3.0f},
                                              enemyTextureID_);
    if (enemyEntity_) {
        enemyID = enemyEntity_->entityID;
        enemyEntity_->setPhysicsApplied(false);
        enemyEntity_->setGravityApplied(false);
        enemyEntity_->localOnly = true;
        enemyEntity_->getComponent<GraphicsData>()->currentFrame = 0;
        entityManager.setEntityTexture(enemyEntity_, enemyTextureID_);
        Physics::updateWorldVertices(*enemyEntity_);
    }

    // Create checkpoint cup
    Entity *checkpointCupEntity = entityManager.createEntity(
        {850.0f, 220.0f}, {3.0f, 3.0f}, checkpointCupTextureID_);
    if (checkpointCupEntity) {
        checkpointCupID = checkpointCupEntity->entityID;
        checkpointCupEntity->setPhysicsApplied(false);
        checkpointCupEntity->setGravityApplied(false);
        checkpointCupEntity->localOnly = true;
        entityManager.setEntityTexture(checkpointCupEntity,
                                       checkpointCupTextureID_);
        Physics::updateWorldVertices(*checkpointCupEntity);
    }

    // // Create spawn points
    // Entity *spawn1 =
    //     entityManager.createEntity({100.0f, 300.0f}, {1.0f, 1.0f}, -1);
    // if (spawn1) {
    //     spawn1->setPhysicsApplied(false);
    //     spawn1->setGravityApplied(false);
    //     spawn1->localOnly = true;
    //     Physics::updateWorldVertices(*spawn1);
    //     spawnPoints.push_back(spawn1);
    //     currentSpawnPoint = spawn1;
    // }

    // Entity *spawn2 =
    //     entityManager.createEntity({500.0f, 300.0f}, {1.0f, 1.0f}, -1);
    // if (spawn2) {
    //     spawn2->setPhysicsApplied(false);
    //     spawn2->setGravityApplied(false);
    //     spawn2->localOnly = true;
    //     Physics::updateWorldVertices(*spawn2);
    //     spawnPoints.push_back(spawn2);
    // }

    // Entity *spawn3 =
    //     entityManager.createEntity({1200.0f, 300.0f}, {1.0f, 1.0f}, -1);
    // if (spawn3) {
    //     spawn3->setPhysicsApplied(false);
    //     spawn3->setGravityApplied(false);
    //     spawn3->localOnly = true;
    //     Physics::updateWorldVertices(*spawn3);
    //     spawnPoints.push_back(spawn3);
    // }

    // // Create death zones
    // Entity *deathZone1 =
    //     entityManager.createEntity({-50.0f, 400.0f}, {100.0f, 800.0f}, -1);
    // if (deathZone1) {
    //     deathZone1->setPhysicsApplied(false);
    //     deathZone1->setGravityApplied(false);
    //     deathZone1->localOnly = true;
    //     Physics::updateWorldVertices(*deathZone1);
    //     deathZones.push_back(deathZone1);
    // }

    // Entity *deathZone2 =
    //     entityManager.createEntity({1500.0f, 400.0f}, {100.0f, 800.0f}, -1);
    // if (deathZone2) {
    //     deathZone2->setPhysicsApplied(false);
    //     deathZone2->setGravityApplied(false);
    //     deathZone2->localOnly = true;
    //     Physics::updateWorldVertices(*deathZone2);
    //     deathZones.push_back(deathZone2);
    // }

    // Entity *deathZone3 =
    //     entityManager.createEntity({750.0f, 800.0f}, {1500.0f, 100.0f}, -1);
    // if (deathZone3) {
    //     deathZone3->setPhysicsApplied(false);
    //     deathZone3->setGravityApplied(false);
    //     deathZone3->localOnly = true;
    //     Physics::updateWorldVertices(*deathZone3);
    //     deathZones.push_back(deathZone3);
    // }

    currentTime = std::chrono::steady_clock::now();
    lastTime = currentTime;
    lastScaleTime = std::chrono::steady_clock::now();

    g_CameraManager = new CameraManager(windowManager.getWindowWidth(),
                                        windowManager.getWindowHeight());

    SDL_Window *window = SDL_GetRenderWindow(windowManager.getRenderer());
    if (window) {
        SDL_SetWindowTitle(window, "Krish's Game");
    }

    return 0;
}

void NetworkedGame::update(float dtSeconds) {
    InputSystem inputManager;

    static Uint32 lastRecToggle = 0;
    const Uint32 debounceMs = 250;
    if (inputManager.keyPressed(START_RECORDING) && !inReplayMode_ &&
        (SDL_GetTicks() - lastRecToggle > debounceMs)) {
        if (replayManager_.isRecording()) {
            replayManager_.stopRecording();
            INFO_LOG("NetworkedGame", "Stopped recording replay.");
        } else {
            replayManager_.startRecording("my_match.replay");
            INFO_LOG("NetworkedGame", "Started recording replay.");
        }
        lastRecToggle = SDL_GetTicks();
    }

    if (inReplayMode_) {
        static Uint32 lastSeek = 0;
        const Uint32 seekDebounceMs = 100;
        Uint32 nowMs = SDL_GetTicks();
        if (nowMs - lastSeek > seekDebounceMs) {
            if (inputManager.keyPressed(REWIND_REPLAY)) {
                seekReplay(-300);
                lastSeek = nowMs;
            } else if (inputManager.keyPressed(FAST_FORWARD_REPLAY)) {
                seekReplay(300);
                lastSeek = nowMs;
            }
        }

        replayTimeAccumulator_ += dtSeconds;
        const float SERVER_TICK_RATE = 1.0f / 120.0f;

        while (replayTimeAccumulator_ >= SERVER_TICK_RATE) {
            ServerState nextState;
            if (replayManager_.getNextFrame(nextState)) {
                applyServerState(nextState);
            } else {
                replayTimeAccumulator_ = 0;
                break;
            }
            replayTimeAccumulator_ -= SERVER_TICK_RATE;
        }
    } else {
        std::vector<Entity *> activeEntities =
            entityManager.getActiveEntities();

        // Collision detection
        std::vector<Pair> contacts;
        for (Entity *A : activeEntities) {
            for (Entity *B : activeEntities) {
                if (A->UUID == B->UUID)
                    continue;
                if (!A || !B)
                    continue;
                if (!A->getComponent<PhysicsData>()->physicsApplied &&
                    !B->getComponent<PhysicsData>()->physicsApplied)
                    continue;

                CollisionInfo info = Physics::checkCollision(*A, *B);
                if (info.colliding) {
                    contacts.push_back({A, B, info});
                }
            }
        }

        // Collision resolution
        for (auto &c : contacts) {
            if (!c.A->getComponent<PhysicsData>()->physicsApplied &&
                !c.B->getComponent<PhysicsData>()->physicsApplied)
                continue;
            Physics::resolveCollision(*c.A, *c.B, c.M);
            Physics::positionalCorrection(*c.A, *c.B, c.M);
        }

        // Update enemy movement
        if (enemyEntity_) {
            auto *pData = enemyEntity_->getComponent<PhysicsData>();
            auto *gData = enemyEntity_->getComponent<GraphicsData>();
            if (pData && gData) {
                float enemyWidth =
                    gData->textureBox.w > 0 ? gData->textureBox.w : 50.0f;

                if (enemyMoveRight_ &&
                    pData->position->x + enemyWidth >= enemyRightLimit_) {
                    enemyMoveRight_ = false;
                } else if (!enemyMoveRight_ &&
                           pData->position->x <= enemyLeftLimit_) {
                    enemyMoveRight_ = true;
                }

                pData->position->x +=
                    enemyMoveRight_ ? enemySpeed_ : -enemySpeed_;
                pData->position->y = 250.0f;

                static float frameTimer = 0.0f;
                frameTimer += dtSeconds;
                if (frameTimer >= 0.1f) {
                    gData->currentFrame = (gData->currentFrame + 1) % 12;
                    frameTimer = 0.0f;
                }

                Physics::updateWorldVertices(*enemyEntity_);
            }
        }

        // Handle player input
        for (Entity *entity : spawnedEntities) {
            if (!entity)
                continue;
            auto *pData = entity->getComponent<PhysicsData>();
            if (!pData->physicsApplied)
                continue;

            float moveSpeed = 200.0f;

            if (inputManager.keyPressed(LEFT)) {
                pData->velocity->direction.x = -moveSpeed;
            } else if (inputManager.keyPressed(RIGHT)) {
                pData->velocity->direction.x = moveSpeed;
            } else {
                pData->velocity->direction.x = 0.0f;
            }

            if (inputManager.keyPressed(ULTRA_BOOST)) {
                pData->velocity->direction.y = -moveSpeed * 4.0f;
            } else if (inputManager.keyPressed(BOOST)) {
                pData->velocity->direction.y = -moveSpeed * 2.0f;
            } else if (inputManager.keyPressed(UP)) {
                pData->velocity->direction.y = -moveSpeed;
            } else if (inputManager.keyPressed(DOWN)) {
                pData->velocity->direction.y = moveSpeed;
            }

            if (entity->UUID == playerEntity_->UUID) {
                if (g_CameraManager) {
                    g_CameraManager->update(pData->position->x,
                                            pData->position->y, dtSeconds);
                }

                // // Check death zones
                // for (Entity *deathZone : deathZones) {
                //     if (deathZone &&
                //         Physics::checkCollision(*playerEntity_, *deathZone)
                //             .colliding) {
                //         if (currentSpawnPoint) {
                //             pData->position->x =
                //                 currentSpawnPoint->getComponent<PhysicsData>()
                //                     ->position->x;
                //             pData->position->y =
                //                 currentSpawnPoint->getComponent<PhysicsData>()
                //                     ->position->y;
                //             pData->velocity->direction = {0.0f, 0.0f};
                //             Physics::updateWorldVertices(*playerEntity_);
                //         }
                //         break;
                //     }
                // }

                // // Check enemy collision
                // if (enemyEntity_) {
                //     if (Physics::checkCollision(*playerEntity_,
                //     *enemyEntity_)
                //             .colliding) {
                //         if (currentSpawnPoint) {
                //             pData->position->x =
                //                 currentSpawnPoint->getComponent<PhysicsData>()
                //                     ->position->x;
                //             pData->position->y =
                //                 currentSpawnPoint->getComponent<PhysicsData>()
                //                     ->position->y;
                //             pData->velocity->direction = {0.0f, 0.0f};
                //             Physics::updateWorldVertices(*playerEntity_);
                //             std::cout << "YOU DIE! Touched the enemy!"
                //                       << std::endl;
                //         }
                //     }
                // }

                // // Check win condition
                // Entity *checkpointCup =
                //     entityManager.getEntity(checkpointCupID);
                // if (checkpointCup &&
                //     Physics::checkCollision(*playerEntity_, *checkpointCup)
                //         .colliding) {
                //     std::cout << "YOU WIN! Checkpoint cup reached!"
                //               << std::endl;
                // }

                // if (pData->position->y > 1000.0f) {
                //     if (currentSpawnPoint) {
                //         pData->position->x =
                //             currentSpawnPoint->getComponent<PhysicsData>()
                //                 ->position->x;
                //         pData->position->y =
                //             currentSpawnPoint->getComponent<PhysicsData>()
                //                 ->position->y;
                //         pData->velocity->direction = {0.0f, 0.0f};
                //         Physics::updateWorldVertices(*playerEntity_);
                //     }
                // }
            }
        }

        if (inputManager.keyPressed(SCALE)) {
            auto now = std::chrono::steady_clock::now();
            if (now - lastScaleTime > spawnDebounceDelay) {
                windowManager.cycleScalingMode();
                lastScaleTime = now;
            }
        }

        if (!requestedInitialCreate_ && networkConnected_) {
            requestedInitialCreate_ = true;
            NetStruct c{};
            c.ownerClientId = clientId_;
            c.position =
                *(playerEntity_->getComponent<PhysicsData>()->position);
            c.scaling = {1.0f, 1.0f};
            c.textureId = spriteTextureID_;
            c.uuid = playerEntity_->UUID;
            networkManager_.queueCreate(c);

            // Destroy all old server entities
            std::vector<Entity *> entities = entityManager.getActiveEntities();
            for (auto *entity : entities) {
                if (entity && entity->UUID != playerEntity_->UUID) {
                    entityManager.destroyEntity(entity);
                }
            }
        }

        lastTime = currentTime;
        currentTime = std::chrono::steady_clock::now();

        // Send movement updates
        if (clientId_ != -1 && networkConnected_ && playerEntity_) {
            NetStruct snap;
            snap.ownerClientId = clientId_;
            snap.uuid = playerEntity_->UUID;
            snap.position =
                *(playerEntity_->getComponent<PhysicsData>()->position);
            snap.velocity =
                playerEntity_->getComponent<PhysicsData>()->velocity->direction;

            std::vector<NetStruct> batch;
            batch.push_back(snap);
            networkManager_.queueMoveBatch(batch);
        }

        // Receive and apply server state
        ServerState serverState;
        if (networkManager_.receiveStateUpdate(serverState) &&
            requestedInitialCreate_) {
            if (replayManager_.isRecording()) {
                replayManager_.writeFrame(serverState);
            }
            applyServerState(serverState);
        }
    }

    entityManager.processDestructions();
}

void NetworkedGame::fixedUpdate(float dtSeconds) {}

void NetworkedGame::render() {}

void NetworkedGame::end() {
    if (playerEntity_ && networkConnected_) {
        NetStruct netDestroy;
        netDestroy.uuid = playerEntity_->UUID;
        networkManager_.queueDestroy(netDestroy);
    }
}

void NetworkedGame::applyServerState(const ServerState &state) {
    // discard older data that may have arrived late
    if (state.timestamp <= lastStateUpdate_)
        return;

    // grab local list
    std::vector<Entity *> localEntities;

    // iterate through all entities from server
    for (const NetStruct &ed : state.entities) {
        liveServerKeys.insert(ed.uuid);

        EntityID localId;
        Entity *entity = nullptr;

        localEntities = entityManager.getActiveEntities();
        // check if it exists on our local map, TODO: perhaps make a better
        // system later
        for (Entity *e : localEntities) {
            if (e->UUID == ed.uuid) {
                entity = e;
                break;
            }
        }

        // if it does not, create a local copy
        if (!entity) {
            // create a local replica and bind the mapping
            // Map server texture IDs to client texture IDs
            // Server uses: 1 = brick, but client loads: 0 = brick, 1 = sprite
            int clientTextureID = spriteTextureID_; // default
            if (ed.textureId == 1) {
                // Server says brick (ID 1), but client has brick at ID 0
                clientTextureID = brickTextureID_;
            } else if (ed.textureId >= 0) {
                // Use server's texture ID directly (for sprite/player)
                clientTextureID = ed.textureId;
            }

            entity = entityManager.createEntity(
                ed.position, ed.scaling, clientTextureID,
                /*clientId*/ ed.ownerClientId,
                ed.uuid); // replica: server-owned
            std::cout << "AppState: Created entity with ID (index: "
                      << entity->entityID.index
                      << ", generation: " << entity->entityID.generation << ")"
                      << std::endl;
            continue;
        }

        auto *pData = entity->getComponent<PhysicsData>();
        // For my entity: don't stomp position; do light reconciliation if
        // desired
        // EXPAND THIS FOR MULITPLE LOCAL CONTROLLED ENTITIES BY CHECKING CLIENT
        // ID.
        if (ed.ownerClientId == clientId_ && ed.uuid == playerEntity_->UUID) {
            // optional reconciliation if drift is large:
            // float dx = entity->position->x - ed.position.x; etc.
            // pData->velocity->direction.x = ed.velocity.x;
            // pData->velocity->direction.y = ed.velocity.y;
        } else {
            // For others: authoritative server transform
            pData->position->x = ed.position.x;
            pData->position->y = ed.position.y;
            pData->velocity->direction.x = ed.velocity.x;
            pData->velocity->direction.y = ed.velocity.y;
        }
    }
    for (auto e : localEntities) {
        __uint128_t skey = e->UUID;
        if (liveServerKeys.find(skey) == liveServerKeys.end() &&
            e->UUID != playerEntity_->UUID)
            entityManager.destroyEntity(e);
    }
    liveServerKeys.clear();
    lastStateUpdate_ = state.timestamp;
}

bool NetworkedGame::initForReplay(const std::string &filename) {
    inReplayMode_ = true;
    networkConnected_ = false;
    return replayManager_.loadReplay(filename);
}

void NetworkedGame::seekReplay(int frameDelta) {
    if (!inReplayMode_)
        return;

    int targetFrame = replayManager_.getCurrentFrame() + frameDelta;
    replayManager_.seek(targetFrame);
    replayTimeAccumulator_ = 0.0f;

    ServerState seekedState;
    if (replayManager_.getNextFrame(seekedState)) {
        applyServerState(seekedState);
    }
}
