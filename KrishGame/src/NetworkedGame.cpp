// this file was restructred from a file that had extensive AI assistance

#include "NetworkedGame.h"
#include "Engine.h"
#include "JobSystem.h"
#include <chrono>
#include <iostream>
#include <random>
#if defined(__linux__) || defined(__APPLE__)
#include <unistd.h> // getpid
#endif
#include "Client_Files/network_manager.h"
// #include "../Legacy_Code/ComponentSystems.hpp"
// #include "../Legacy_Code/EntityComponentBridge.hpp"
#include "Cient_Game_Files/PlayerController.h"
#include "EventEngineDelegates/ClientNetworkEvents.h"
#include "EventSystem/Event.h"
#include "EventSystem/EventTypes.h"
#include "Server_GameClient_Code/ReplayManager.h"
#include "Server_GameClient_Code/serialize.h"
#include "debug_system.h"
#include "physics.h"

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
    this->engine = engine;
    config.setGravityWeight(500); // pixels per second squared
    config.setMaxEntities(10000);
    config.setMaxTextures(100);
    config.setBackgroundColor({0, 0, 255, 255}); // Blue background
    clientId_ = generateClientId();
    // client_main.cpp (inside NetworkedGame::firstWord after you set clientId_)

    // Check if we are in the replay mode
    // If so, then we don't need to worry about networking
    if (inReplayMode_)
        return;

    if (!networkManager_.initializeClient("localhost", 5555, 5556, clientId_)) {
        // (optional) try alt ports with the same clientId_
        if (!networkManager_.initializeClient("localhost", 5557, 5558,
                                              clientId_)) {
            std::cerr << "Failed to initialize network\n";
            networkConnected_ = false;
            return;
        }
    }

    // IMPORTANT: start the client thread once
    networkManager_.runClient();

    clientNetworkedEvents = new ClientNetworkEvents();
    clientNetworkedEvents->networkManager = &networkManager_;

    std::cout << "Connected to server as client ID: " << clientId_ << std::endl;
}

int NetworkedGame::init() {
    // Initialize the component system
    // ComponentSystemManager::initialize();
    // std::cout << "Component system initialized for networked game" <<
    // std::endl;

    brickTextureID_ = entityManager.loadTexture(windowManager.getRenderer(),
                                                "../media/brick.png", 1);
    spriteTextureID_ =
        entityManager.loadTexture(windowManager.getRenderer(),
                                  "../media/darkworld_enemy_nyx_awake.png", 8);
    enemyTextureID_ = entityManager.loadTexture(
        windowManager.getRenderer(), "../media/enemy_mask_dude.png", 12);
    checkpointCupTextureID_ = entityManager.loadTexture(
        windowManager.getRenderer(), "../media/checkpoint_cup.png", 8);

    if (brickTextureID_ == -1 || spriteTextureID_ == -1 ||
        enemyTextureID_ == -1 || checkpointCupTextureID_ == -1) {
        std::cerr << "Failed to load textures." << std::endl;
        return 1;
    }

    std::vector<Entity *> platforms = {};

    Texture *texture = entityManager.getTexture(brickTextureID_);

    if (!networkConnected_ && !inReplayMode_) {
        for (int i = 0; i < 5; i++) {
            FloatPair platformScaling = {5.0f, 5.0f};
            FloatPair platformPosition = {
                i * texture->dstRect.w * platformScaling.x,
                windowManager.getWindowHeight() / 2 -
                    (texture->dstRect.h * platformScaling.y) + 20.0f};
            Entity *platform = entityManager.createEntity(
                {platformPosition.x, platformPosition.y}, platformScaling,
                brickTextureID_);

            if (platform) {
                platform->setPhysicsApplied(false);
                platforms.push_back(platform);
                platform->localOnly = true;

                // // Convert to component system
                // EntityComponentBridge::convertEntityToComponents(platformID,
                //                                                  *platform);
                // EntityComponentBridge::addRenderComponent(
                //     platformID, brickTextureID_, true);
                // EntityComponentBridge::addTransformComponent(
                //     platformID, {platformPosition.x, platformPosition.y},
                //     platformScaling);
            }
        }

        // moving platform
        movingPlatform = entityManager.createEntity(
            {600.0f, 300.0f}, {3.0f, 3.0f}, brickTextureID_);
        if (movingPlatform) {
            movingPlatform->setPhysicsApplied(false);
            movingPlatform->getComponent<PhysicsData>()->velocity->direction.x =
                100.0f; // Move right at 100 px/s
            movingPlatform->localOnly = true;
            platforms.push_back(movingPlatform);

            // // Convert to component system
            // EntityComponentBridge::convertEntityToComponents(movingPlatformID,
            //                                                  *movingPlatform);
            // EntityComponentBridge::addRenderComponent(movingPlatformID,
            //                                           brickTextureID_, true);
            // EntityComponentBridge::addTransformComponent(
            //     movingPlatformID, {600.0f, 300.0f}, {3.0f, 3.0f});
        }
    }

    // Initialize camera manager (needed for rendering even in replay mode)
    g_CameraManager = new CameraManager(windowManager.getWindowWidth(),
                                        windowManager.getWindowHeight());

    // Check if we are in replay mode
    // If we are, then skip creating the player
    if (inReplayMode_)
        return 0;

    // the player cat entity
    cat = entityManager.createEntity({50, 50.0f}, {1.0f, 1.0f},
                                     spriteTextureID_, clientId_);
    Event event(EventTypes::NETWORKED_SPAWN);
    event.setUInt32("OwnerClientId", clientId_);
    event.setFloatPair("Position", *cat->getComponent<PhysicsData>()->position);
    event.setInt("TextureId", spriteTextureID_);
    event.setUUID("UUID", cat->UUID);
    engine->eventManager.queue(event);
    myLocalId_ = cat->entityID;
    if (cat) {
        auto *pDataCat = cat->getComponent<PhysicsData>();
        cat->getComponent<GraphicsData>()->currentFrame = 0;
        pDataCat->physicsApplied = true;
        pDataCat->gravityApplied = true;
        pDataCat->velocity->direction = {0.0f, 0.0f};
        spawnedEntities.push_back(cat);

        // Convert to component system
        // EntityComponentBridge::convertEntityToComponents(catID, *catEntity);
        // EntityComponentBridge::addPhysicsComponent(catID, 1.0f, true);
        // EntityComponentBridge::addRenderComponent(catID, spriteTextureID_,
        //                                           true);
        // EntityComponentBridge::addNetworkComponent(catID, clientId_, false);
        // EntityComponentBridge::addTransformComponent(catID, {50.0f, 50.0f},
        //                                              {1.0f, 1.0f});
    }

    currentTime = std::chrono::steady_clock::now();
    lastTime = currentTime;

    deltaTime = 0.0f;

    lastScaleTime = 0;
    lastConstantScaleTime = 0;

    playerController = new PlayerController();
    playerController->engine = engine;
    playerController->player = cat;
    engine->eventManager.registerHandler(
        {EventTypes::KEY_PRESSED, EventTypes::KEY_RELEASED}, playerController);
    engine->eventManager.registerHandler({EventTypes::NETWORKED_SPAWN,
                                          EventTypes::NETWORKED_DESTROY,
                                          EventTypes::NETWORKED_UPDATE},
                                         clientNetworkedEvents);
    return 0;
}

void NetworkedGame::update(float dtSeconds) {
    // currentTime = std::chrono::steady_clock::now();
    // deltaTime = std::chrono::duration<float>(currentTime - lastTime).count();

    static Uint32 lastRecToggle = 0;
    const Uint32 debounceMs = 250;

    // Check for 'R' key
    if (engine->inputManager.keyPressed(START_RECORDING) && !inReplayMode_ &&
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

    // Replay Logic - INACTIVE
    if (inReplayMode_) {

        static Uint32 lastSeek = 0;
        const Uint32 seekDebounceMs = 100; // Shorter debounce for seeking
        Uint32 nowMs = SDL_GetTicks();
        if (nowMs - lastSeek > seekDebounceMs) {
            if (engine->inputManager.keyPressed(
                    REWIND_REPLAY)) { // e.g., Left Arrow
                // Seeks back 5 seconds (300 frames @ 60hz)
                seekReplay(-300);
                lastSeek = nowMs;
            } else if (engine->inputManager.keyPressed(
                           FAST_FORWARD_REPLAY)) { // e.g., Right Arrow
                // Seeks forward 5 seconds
                seekReplay(300);
                lastSeek = nowMs;
            }
        }

        // dtSeconds is scaled/paused by Engine.cpp
        replayTimeAccumulator_ += dtSeconds;

        // SERVER_TICK_RATE should match your server's fixed update rate
        // (e.g., 60 FPS = 1.0f / 60.0f)
        const float SERVER_TICK_RATE = 1.0f / 120.0f;

        while (replayTimeAccumulator_ >= SERVER_TICK_RATE) {
            ServerState nextState;
            if (replayManager_.getNextFrame(nextState)) {
                // We have a frame, apply it
                printDeserializedState(nextState);
                applyServerState(nextState);
            } else {
                // Replay is over. You could pause or signal the engine to stop.
                replayTimeAccumulator_ = 0; // Stop processing
                // Example: gameTimeline_.togglePause(); // If you pass timeline
                // in
                break;
            }
            replayTimeAccumulator_ -= SERVER_TICK_RATE;
        }
    }

    else {
        // Update component systems
        // ComponentSystemManager::update(dtSeconds);

        std::vector<Entity *> activeEntities =
            entityManager.getActiveEntities();

        // gravity is applied once per frame in Engine; do not reapply here

        std::vector<Pair> contacts;
        // std::mutex contactMutex;

        contacts.clear();

        // std::vector<Job> detectJobs;
        for (Entity *A : activeEntities) {
            for (Entity *B : activeEntities) {
                if (A->UUID == B->UUID)
                    continue;

                // detectJobs.push_back([&, A, B]() {

                if (!A || !B)
                    continue; // change to return for job system
                if (!A->getComponent<PhysicsData>()->physicsApplied &&
                    !B->getComponent<PhysicsData>()->physicsApplied)
                    continue; // change to return for job system

                CollisionInfo info = Physics::checkCollision(*A, *B);
                if (info.colliding) {
                    // std::lock_guard<std::mutex> lock(contactMutex);
                    contacts.push_back({A, B, info});
                }
                //});
            }
        }
        // engine->jobSystem().runJobs(detectJobs);

        // collision handling - the resolution here dictates how smooth
        // collisions are handled

        // std::vector<Job> collisionJobs;
        for (auto &c : contacts) {
            // collisionJobs.push_back([&c]() {
            if (!c.A->getComponent<PhysicsData>()->physicsApplied &&
                !c.B->getComponent<PhysicsData>()->physicsApplied)
                continue; // change to return for job system
            
            // Check for player-enemy or player-cup collisions
            if (cat) {
                Entity* other = nullptr;
                bool isPlayerCollision = false;
                
                if (c.A->UUID == cat->UUID) {
                    other = c.B;
                    isPlayerCollision = true;
                } else if (c.B->UUID == cat->UUID) {
                    other = c.A;
                    isPlayerCollision = true;
                }
                
                if (isPlayerCollision && other) {
                    int otherTextureID = other->getComponent<GraphicsData>()->textureID;
                    
                    // Player touched enemy - DIE!
                    // Server uses texture ID 2 for enemy, client may use enemyTextureID_
                    if (otherTextureID == 2 || otherTextureID == enemyTextureID_) {
                        std::cout << "YOU DIED! The enemy got you!" << std::endl;
                        std::exit(0);
                    }
                    
                    // Player touched championship cup - WIN!
                    // Server uses texture ID 3 for cup, client may use checkpointCupTextureID_
                    if (otherTextureID == 3 || otherTextureID == checkpointCupTextureID_) {
                        std::cout << "YOU WIN! You reached the championship cup!" << std::endl;
                        std::exit(0);
                    }
                }
            }
            
            Event event(EventTypes::COLLISION);
            event.setEntity("EntityA", c.A);
            event.setEntity("EntityB", c.B);
            event.setBool("Colliding", c.M.colliding);
            event.setSDL_FPoint("Normal", c.M.normal);
            event.setFloat("Penetration", c.M.penetration);
            event.setInt("ContactCount", c.M.contactCount);
            event.setSDL_FPoint("ContactA", c.M.contacts[0]);
            event.setSDL_FPoint("ContactB", c.M.contacts[1]);
            engine->eventManager.queue(event);
            //});
        }
        // engine->jobSystem().runJobs(collisionJobs);

        // updates local moving platform if not connected to a server
        if (!networkConnected_) {
            auto *pDataMovingPlatform =
                movingPlatform->getComponent<PhysicsData>();
            if (moveRight &&
                pDataMovingPlatform->position->x +
                        movingPlatform->getComponent<GraphicsData>()
                            ->textureBox.w >=
                    rightLimit) {
                pDataMovingPlatform->position->x += -2.0f; // Move left
                moveRight = false;
            } else if (!moveRight &&
                       pDataMovingPlatform->position->x <= leftLimit) {
                pDataMovingPlatform->position->x += 2.0f; // Move right
                moveRight = true;
            }

            if (moveRight) {
                pDataMovingPlatform->position->x +=
                    2.0f; // Move right at 2 px/s
            } else {
                pDataMovingPlatform->position->x +=
                    -2.0f; // Move left at 2 px/s
            }
            Physics::updateWorldVertices(*movingPlatform);
        }

        lastTime = currentTime;

        // VERIFY THIS IS CONNECTED TO SERVER
        if (clientId_ != -1 && networkConnected_) {
            Event event = Event(EventTypes::NETWORKED_UPDATE);
            event.setUInt32("OwnerClientId", clientId_);
            event.setFloatPair("Position",
                               *cat->getComponent<PhysicsData>()->position);
            event.setFloatPair(
                "Velocity",
                cat->getComponent<PhysicsData>()->velocity->direction);
            event.setUUID("UUID", cat->UUID);
            engine->eventManager.queue(event);
        }

        ServerState serverState;
        if (networkManager_.receiveStateUpdate(serverState)) {
            // Check to see if we are recording the replay
            // If we are, add it to the replay file.
            if (replayManager_.isRecording())
                replayManager_.writeFrame(serverState);
            applyServerState(serverState);
        }
        auto *pData = cat->getComponent<PhysicsData>();
        g_CameraManager->update(pData->position->x, pData->position->y,
                                engine->gameTimeline().getDeltaTime());
    }
}

void NetworkedGame::fixedUpdate(float dtSeconds) {}

void NetworkedGame::render() {}

void NetworkedGame::end() {
    Event event(EventTypes::NETWORKED_DESTROY);
    event.setUUID("UUID", cat->UUID);
    engine->eventManager.raise(
        event); // intentional raise to ensure destruction.

    // // Shutdown component system
    // ComponentSystemManager::shutdown();
    // std::cout << "Component system shutdown for networked game" << std::endl;
}

void NetworkedGame::applyServerState(const ServerState &state) {
    // discard older data that may have arrived late
    // In replay mode, we want to process all states regardless of timestamp
    if (!inReplayMode_ && state.timestamp <= lastStateUpdate_)
        return;

    // grab local list ONCE before the loop
    std::vector<Entity *> localEntities = entityManager.getActiveEntities();

    // iterate through all entities from server
    for (const NetStruct &ed : state.entities) {
        liveServerKeys.insert(ed.uuid);

        EntityID localId;
        Entity *entity = nullptr;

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
            // Map server texture IDs to client texture IDs
            // Server uses: 1 = brick (server-owned) or 1 = sprite
            // (client-owned) Client loads: 0 = brick, 1 = sprite
            int clientTextureID = spriteTextureID_; // default
            if (ed.textureId == 1) {
                // Server texture ID 1 could be brick (server-owned) or sprite
                // (client-owned)
                if (ed.ownerClientId > 0) {
                    // Client-owned entity with texture 1 = sprite
                    clientTextureID = spriteTextureID_; // which is 1
                } else {
                    // Server-owned entity with texture 1 = brick
                    clientTextureID = brickTextureID_; // which is 0
                }
            } else if (ed.textureId >= 0) {
                // Use server's texture ID directly for other textures
                clientTextureID = ed.textureId;
            }

            // create a local replica and bind the mapping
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
        // In replay mode, cat may be null, so check for it
        if (cat && ed.ownerClientId == clientId_ && ed.uuid == cat->UUID) {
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
    // Fetch fresh list for cleanup to include any newly created entities
    localEntities = entityManager.getActiveEntities();
    for (auto e : localEntities) {
        __uint128_t skey = e->UUID;
        // In replay mode, cat may be null, so check for it
        if (liveServerKeys.find(skey) == liveServerKeys.end() &&
            (!cat || e->UUID != cat->UUID))
            entityManager.destroyEntity(e);
    }
    liveServerKeys.clear();
    lastStateUpdate_ = state.timestamp;
}

bool NetworkedGame::initForReplay(const std::string &filename) {
    inReplayMode_ = true;
    networkConnected_ = false;

    // Load the replay file
    return replayManager_.loadReplay(filename);
}

void NetworkedGame::seekReplay(int frameDelta) {
    if (!inReplayMode_)
        return;

    int targetFrame = replayManager_.getCurrentFrame() + frameDelta;
    replayManager_.seek(targetFrame);

    // Clear accumulator
    replayTimeAccumulator_ = 0.0f;

    // Load and apply the frame we just seeked to
    ServerState seekedState;
    if (replayManager_.getNextFrame(seekedState)) {
        applyServerState(seekedState);
    }
}
