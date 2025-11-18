// this file was restructred from a file that had extensive AI assistance

#include "NetworkedGame.h"
#include "../JobSystem.h"
#include "../Engine.h"
#include <chrono>
#include <iostream>
#include <random>
#if defined(__linux__) || defined(__APPLE__)
#include <unistd.h> // getpid
#endif
#include "network_manager.h"
// #include "../Legacy_Code/ComponentSystems.hpp"
// #include "../Legacy_Code/EntityComponentBridge.hpp"
#include "../debug_system.h"
#include "../Cient_Game_Files/PlayerController.h"
#include "../EventEngineDelegates/ClientNetworkEvents.h"
#include "../Server_GameClient_Code/ReplayManager.h"
// #include "serialize.h"
#include "../EventSystem/EventTypes.h"

CameraManager* g_CameraManager = nullptr;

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
static std::mt19937 rng(std::random_device{}());
static std::uniform_real_distribution<float> rainDistX(-1500.0f, 3500.0f);


void NetworkedGame::firstWord(Engine* engine) {
    this->engine = engine;
    config.setGravityWeight(500); // pixels per second squared
    config.setMaxEntities(10000);
    config.setMaxTextures(100);
    config.setBackgroundColor({0, 0, 255, 255}); // Blue background
    clientId_ = generateClientId();
    // client_main.cpp (inside NetworkedGame::firstWord after you set clientId_)

    // Check if we are in the replay mode
    // If so, then we don't need to worry about networking
    if (inReplayMode_) return;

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
    // std::cout << "Component system initialized for networked game" << std::endl;

    brickTextureID_ = entityManager.loadTexture(windowManager.getRenderer(),
                                                "../media/brick.png", 1);
    spriteTextureID_ =
        entityManager.loadTexture(windowManager.getRenderer(),
                                  "../media/darkworld_enemy_nyx_awake.png", 8);

    rainTextureID_ = entityManager.loadTexture(windowManager.getRenderer(), "../media/rain.png", 1);



    if (brickTextureID_ == -1 || spriteTextureID_ == -1) {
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

    // Check if we are in replay mode
    // If we are, then skip creating the player
    // if (inReplayMode_) return 0;

    // the player cat entity
    if (!inReplayMode_) {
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
    }


    currentTime = std::chrono::steady_clock::now();
    lastTime = currentTime;

    deltaTime = 0.0f;

    lastScaleTime = 0;
    lastConstantScaleTime = 0;

    g_CameraManager = new CameraManager(windowManager.getWindowWidth(), windowManager.getWindowHeight());
    playerController = new PlayerController();
    playerController->engine = engine;
    playerController->player = cat;

    playerController->game = this;
    engine->eventManager.registerHandler({EventTypes::KEY_PRESSED, EventTypes::KEY_RELEASED}, playerController);
    engine->eventManager.registerHandler({EventTypes::NETWORKED_SPAWN, EventTypes::NETWORKED_DESTROY, EventTypes::NETWORKED_UPDATE}, clientNetworkedEvents);

    // engine->eventManager.registerHandler({KeyID::START_RECORDING}, clientNetworkedEvents);
    // engine->eventManager.registerHandler({KeyID::STOP_RECORDING}, clientNetworkedEvents);
    return 0;
}

void NetworkedGame::update(float dtSeconds) {
    // currentTime = std::chrono::steady_clock::now();
    // deltaTime = std::chrono::duration<float>(currentTime - lastTime).count();

    static Uint32 lastRecToggle = 0;
    const Uint32 debounceMs = 250;

    // Replay Logic - INACTIVE
    if (inReplayMode_) {
        // g_CameraManager->update(600.0f, 600.0f, engine->gameTimeline().getDeltaTime());
        // static Uint32 lastSeek = 0;
        // const Uint32 seekDebounceMs = 100; // Shorter debounce for seeking
        // Uint32 nowMs = SDL_GetTicks();
        // if (nowMs - lastSeek > seekDebounceMs) {
        //     if (engine->inputManager.keyPressed(REWIND_REPLAY)) { // e.g., Left Arrow
        //         // Seeks back 5 seconds (300 frames @ 60hz)
        //         seekReplay(-300); 
        //         lastSeek = nowMs;
        //     } else if (engine->inputManager.keyPressed(FAST_FORWARD_REPLAY)) { // e.g., Right Arrow
        //         // Seeks forward 5 seconds
        //         seekReplay(300);
        //         lastSeek = nowMs;
        //     }
        // }

        // dtSeconds is scaled/paused by Engine.cpp
        replayTimeAccumulator_ += dtSeconds;

        // SERVER_TICK_RATE should match your server's fixed update rate
        // (e.g., 60 FPS = 1.0f / 60.0f)
        const float SERVER_TICK_RATE = 1.0f / 120.0f; 

        while (replayTimeAccumulator_ >= SERVER_TICK_RATE) {
            ServerState nextState;
            if (replayManager_.getNextFrame(nextState)) {
                // We have a frame, apply it
                // printDeserializedState(nextState);
                applyServerState(nextState);
            } else {
                // Replay is over. You could pause or signal the engine to stop.
                replayTimeAccumulator_ = 0; // Stop processing
                // Example: gameTimeline_.togglePause(); // If you pass timeline in
                break;
            }
            //camera lock on the first thing that is not a server object
            for (auto e : nextState.entities) {
                if (e.ownerClientId > -1) {
                    g_CameraManager->update(e.position.x, e.position.y, engine->gameTimeline().getDeltaTime());
                }
            }
            replayTimeAccumulator_ -= SERVER_TICK_RATE;
        }
    }


    else {
        // Update component systems
        // ComponentSystemManager::update(dtSeconds);

        std::vector<Entity*> activeEntities = entityManager.getActiveEntities();

        // gravity is applied once per frame in Engine; do not reapply here

        std::vector<Pair> contacts;
        //std::mutex contactMutex;

            contacts.clear();

        //std::vector<Job> detectJobs;
        for (Entity* A : activeEntities) {
            for (Entity* B : activeEntities) {
                if (A->UUID == B->UUID)
                    continue;

                //detectJobs.push_back([&, A, B]() {

                if (!A || !B)
                    continue;//change to return for job system
                if (!A->getComponent<PhysicsData>()->physicsApplied && !B->getComponent<PhysicsData>()->physicsApplied)
                    continue;//change to return for job system

                CollisionInfo info = Physics::checkCollision(*A, *B);
                if (info.colliding) {
                    //std::lock_guard<std::mutex> lock(contactMutex);
                    contacts.push_back({A, B, info});
                }
                //});
            }
        }
        //engine->jobSystem().runJobs(detectJobs);

        // collision handling - the resolution here dictates how smooth collisions
        // are handled

        //std::vector<Job> collisionJobs;
        for (auto &c : contacts) {
            //collisionJobs.push_back([&c]() {
            if (!c.A->getComponent<PhysicsData>()->physicsApplied && !c.B->getComponent<PhysicsData>()->physicsApplied)
                continue; //change to return for job system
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
        //engine->jobSystem().runJobs(collisionJobs);

        // updates local moving platform if not connected to a server
        if (!networkConnected_) {
            auto *pDataMovingPlatform = movingPlatform->getComponent<PhysicsData>();
            if (moveRight &&
                pDataMovingPlatform->position->x + movingPlatform->getComponent<GraphicsData>()->textureBox.w >=
                    rightLimit) {
                pDataMovingPlatform->position->x += -2.0f; // Move left
                moveRight = false;
            } else if (!moveRight && pDataMovingPlatform->position->x <= leftLimit) {
                pDataMovingPlatform->position->x += 2.0f; // Move right
                moveRight = true;
            }

            if (moveRight) {
                pDataMovingPlatform->position->x += 2.0f; // Move right at 2 px/s
            } else {
                pDataMovingPlatform->position->x += -2.0f; // Move left at 2 px/s
            }
            Physics::updateWorldVertices(*movingPlatform);
        }

        lastTime = currentTime;

        // VERIFY THIS IS CONNECTED TO SERVER
        if (clientId_ != -1 && networkConnected_) {
            Event event = Event(EventTypes::NETWORKED_UPDATE);
            event.setUInt32("OwnerClientId", clientId_);
            event.setFloatPair("Position", *cat->getComponent<PhysicsData>()->position);
            event.setFloatPair("Velocity", cat->getComponent<PhysicsData>()->velocity->direction);
            event.setUUID("UUID", cat->UUID);
            engine->eventManager.queue(event);
        }

        ServerState serverState;
        if (networkManager_.receiveStateUpdate(serverState)) {
            // Check to see if we are recording the replay
            // If we are, add it to the replay file.
            if (replayManager_.isRecording()) replayManager_.writeFrame(serverState);
            // printDeserializedState(serverState);
            applyServerState(serverState);
        }
        auto *pData = cat->getComponent<PhysicsData>();
        g_CameraManager->update(pData->position->x, pData->position->y, engine->gameTimeline().getDeltaTime());
    }

    dtCounter += dtSeconds;

    // Spawn new raindrop every 0.05 sec
    if (dtCounter >= 0.02f) {
        dtCounter = 0;

        float randX = rainDistX(rng);

        Entity* rain = entityManager.createEntity({randX, -500}, {1.0f, 1.0f}, rainTextureID_);
        rain->getComponent<GraphicsData>()->currentFrame = 0;
        rain->getComponent<PhysicsData>()->physicsApplied = true;
        rain->getComponent<PhysicsData>()->gravityApplied = false;
        rain->getComponent<PhysicsData>()->velocity->direction = {0.0f, 2000.0f};
        rain->getComponent<PhysicsData>()->vertices.clear();
        rain->getComponent<PhysicsData>()->verticesStable.clear();
        rain->localOnly = true;

        rainDrops.push_back({ rain, 0.0f });
    }

    for (auto& drop : rainDrops) {
        drop.dropTime += dtSeconds;
        if (drop.dropTime >= 2.0f && drop.rainDrop) {
            entityManager.destroyEntity(drop.rainDrop);
            drop.rainDrop = nullptr;   // mark for deletion
        }
    }

    rainDrops.erase(
        std::remove_if(
            rainDrops.begin(),
            rainDrops.end(),
            [](const RainDrop& r){ return r.rainDrop == nullptr; }
        ),
        rainDrops.end()
    );


}

void NetworkedGame::fixedUpdate(float dtSeconds) {}

void NetworkedGame::render() {}

void NetworkedGame::end() {
    Event event(EventTypes::NETWORKED_DESTROY);
    event.setUUID("UUID", cat->UUID);
    engine->eventManager.raise(event); //intentional raise to ensure destruction.

    // // Shutdown component system
    // ComponentSystemManager::shutdown();
    // std::cout << "Component system shutdown for networked game" << std::endl;
}

void NetworkedGame::applyServerState(const ServerState &state) {
    // discard older data that may have arrived late
    // if (state.timestamp <= lastStateUpdate_)
    //     return;
    if (!inReplayMode_ && state.timestamp <= lastStateUpdate_)
        return;

    //grab local list
    std::vector<Entity*> localEntities;

    // iterate through all entities from server
    for (const NetStruct &ed : state.entities) {
        liveServerKeys.insert(ed.uuid);

        EntityID localId;
        Entity *entity = nullptr;

        localEntities = entityManager.getActiveEntities();
        // check if it exists on our local map, TODO: perhaps make a better system later
        for (Entity *e : localEntities)
        {
            if (e->UUID == ed.uuid)
            {
                entity = e;
                break;
            }
        }

        // if it does not, create a local copy
        if (!entity) {
        // create a local replica and bind the mapping
            entity = entityManager.createEntity(
                ed.position, ed.scaling,
                ed.textureId >= 0 ? ed.textureId : spriteTextureID_,
                /*clientId*/ ed.ownerClientId, ed.uuid); // replica: server-owned
            std::cout << "AppState: Created entity with ID (index: " << entity->entityID.index << ", generation: " << entity->entityID.generation << ")" << std::endl;
            continue;
        }

        auto *pData = entity->getComponent<PhysicsData>();
        // For my entity: don't stomp position; do light reconciliation if
        // desired
        // EXPAND THIS FOR MULITPLE LOCAL CONTROLLED ENTITIES BY CHECKING CLIENT ID.
        if (ed.ownerClientId == clientId_ && ed.uuid == cat->UUID) {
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
        if (inReplayMode_) {
            if (liveServerKeys.find(skey) == liveServerKeys.end() && !e->localOnly) {
                entityManager.destroyEntity(e);
            }
        }
        else if (liveServerKeys.find(skey) == liveServerKeys.end() && e->UUID != cat->UUID && !e->localOnly)
            entityManager.destroyEntity(e);
    }
    liveServerKeys.clear();
    lastStateUpdate_ = state.timestamp;
}

bool NetworkedGame::initForReplay(const std::string& filename) {
    inReplayMode_ = true;
    networkConnected_ = false;
    
    // Load the replay file
    return replayManager_.loadReplay(filename);
}

void NetworkedGame::seekReplay(int frameDelta) {
    if (!inReplayMode_) return;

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

void NetworkedGame::toggleRecording() {
    // Cannot record if we are currently watching a replay
    if (inReplayMode_) return;

    if (replayManager_.isRecording()) {
        replayManager_.stopRecording();
        INFO_LOG("NetworkedGame", "Stopped recording replay.");
    } else {
        replayManager_.startRecording("my_match.replay");
        INFO_LOG("NetworkedGame", "Started recording replay.");
    }
}
