// this file was restructred from a file that had extensive AI assistance

//
// Created by eh396 on 10/6/25.
//
#include "PeerGame.h"
#include "Client_Files/JobSystem.h"
#include "Engine.h"
#include <chrono>
#include <iostream>
#include <random>
#if defined(__linux__) || defined(__APPLE__)
#include <unistd.h> // getpid
#endif
#include "Client_Files/network_manager.h"
#include "Server_GameClient_Code/Server_Object_Manager.h"
#include "debug_system.h"
#include "Server_GameClient_Code/server_entry.h"
#include "camera_manager.h"

CameraManager* g_CameraManager = nullptr;
float startX = 1500.0f;
float startY = 750.0f;

static inline uint64_t pack(const EntityID &id) {
    return (uint64_t)id.index | ((uint64_t)id.generation << 32);
}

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

void PeerGame::firstWord() {

    config.setGravityWeight(500); // pixels per second squared
    config.setMaxEntities(10000);
    config.setMaxTextures(100);
    config.setBackgroundColor({0, 0, 255, 255}); // Blue background
    clientId_ = generateClientId();
    // client_main.cpp (inside PeerGame::firstWord after you set clientId_)
    auto startEmbeddedServer = [this]() {
        // Launch the server in a thread. This returns immediately.
        serverThread_ = std::thread([] {
            // Note: no arguments; serverStart is static and blocks in
            // server.run()
            (void)server_entry::serverStart();
        });
    };

    // Try to connect with backoff for ~5 seconds total
    auto tryConnect = [this](const char *host, int pull, int pub) -> bool {
        constexpr int attempts = 5; // ~5s with 200ms sleep
        for (int i = 0; i < attempts; ++i) {
            if (networkManager_.initializeClient(host, pull, pub, clientId_)) {
                return true;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
        }
        return false;
    };

    // Preferred flow:
    if (!networkConnected_) {
        // First, try existing server (maybe another peer already launched it)
        if (!tryConnect("127.0.0.1", 5555, 5556) &&
            !tryConnect("127.0.0.1", 5557, 5558)) {

            // No server found → spin ours up
            startEmbeddedServer();

            // Now repeatedly try while it boots/binds/publishes
            if (!tryConnect("127.0.0.1", 5555, 5556) &&
                !tryConnect("127.0.0.1", 5557, 5558)) {

                std::cerr << "Failed to initialize network\n";
                networkConnected_.store(false, std::memory_order_release);
            } else {
                networkConnected_.store(true, std::memory_order_release);
            }
        } else {
            networkConnected_.store(true, std::memory_order_release);
        }
    }

    // IMPORTANT: start the client thread once
    networkManager_.runClient();

    std::cout << "Connected to server as client ID: " << clientId_ << std::endl;
}

int PeerGame::init() {
    brickTextureID_ = entityManager.loadTexture(
        windowManager.getRenderer(), "../media/platforms/brick.png", 1);
    spriteTextureID_ = entityManager.loadTexture(
        windowManager.getRenderer(), "../media/characters/cainhurst/darkworld_character_cainhurst_idle.png", 1);
    platformTextureID_ = entityManager.loadTexture(
        windowManager.getRenderer(), "../media/platforms/darkworld_platform_mossystones_idle.png", 1);

    if (brickTextureID_ == -1 || spriteTextureID_ == -1 || platformTextureID_ == -1) {
        std::cerr << "Failed to load textures." << std::endl;
        return 1;
    }

    std::vector<Entity *> platforms = {};

    Texture *texture = entityManager.getTexture(brickTextureID_);

    if (!networkConnected_) {
        // static platforms
        for (int i = 0; i < 5; i++) {
            FloatPair platformScaling = {5.0f, 5.0f};
            FloatPair platformPosition = {
                i * texture->dstRect.w * platformScaling.x,
                windowManager.getWindowHeight() / 2 -
                    (texture->dstRect.h * platformScaling.y) + 20.0f};
            EntityID platformID = entityManager.createEntity(
                {platformPosition.x, platformPosition.y}, platformScaling,
                brickTextureID_);
            Entity *platform = entityManager.getEntity(platformID);

            if (platform) {
                platform->setPhysicsApplied(false);
                platforms.push_back(platform);
                platform->getComponent<EntityData>()->localOnly = true;
            }
        }

        // moving platform
        movingPlatformID = entityManager.createEntity(
            {600.0f, 300.0f}, {3.0f, 3.0f}, platformTextureID_);
        movingPlatform = entityManager.getEntity(movingPlatformID);
        if (movingPlatform) {
            movingPlatform->setPhysicsApplied(false);
            movingPlatform->getComponent<PhysicsData>()->velocity->direction.x =
                100.0f; // Move right at 100 px/s
            movingPlatform->getComponent<EntityData>()->localOnly = true;
            platforms.push_back(movingPlatform);
        }

        // vertically moving platform
        movingPlatformVertID = entityManager.createEntity(
            {1400.0f, 300.0f}, {3.0f, 3.0f}, platformTextureID_);
        movingPlatformVert = entityManager.getEntity(movingPlatformID);
        if (movingPlatformVert) {
            movingPlatformVert->setPhysicsApplied(false);
            movingPlatformVert->getComponent<PhysicsData>()->velocity->direction.y =
                100.0f; // Move right at 100 px/s
            movingPlatformVert->getComponent<EntityData>()->localOnly = true;
            platforms.push_back(movingPlatformVert);
        }

        // static platform
        staticPlatformID = entityManager.createEntity(
            {1000.0f, 100.0f}, {3.0f, 3.0f}, platformTextureID_);
        staticPlatform = entityManager.getEntity(movingPlatformID);
        if (staticPlatform) {
            staticPlatform->setPhysicsApplied(false);
            staticPlatform->getComponent<PhysicsData>()->velocity->direction.x =
                0.0f; // Move right at 100 px/s
            staticPlatform->getComponent<EntityData>()->localOnly = true;
            platforms.push_back(staticPlatform);
        }
    }

    // the player cat entity
    playerID = entityManager.createEntity({50, 50.0f}, {2.0f, 2.0f},
                                       spriteTextureID_, 1);
    myLocalId_ = playerID;
    Entity *playerEntity = entityManager.getEntity(playerID);
    if (playerEntity) {
        auto *playerData = playerEntity->getComponent<PhysicsData>();
        playerEntity->getComponent<GraphicsData>()->currentFrame = 0;
        playerData->physicsApplied = true;
        playerData->gravityApplied = true;
        playerData->velocity->direction = {0.0f, 0.0f};
        spawnedEntities.push_back(playerID);
    }

    currentTime = std::chrono::steady_clock::now();
    lastTime = currentTime;

    lastScaleTime = 0;
    lastConstantScaleTime = 0;

    g_CameraManager = new CameraManager(windowManager.getWindowWidth(), windowManager.getWindowHeight());

    return 0;
}

void PeerGame::update(float dtSeconds) {

    inputHandler inputManager;

    std::vector<EntityID> activeEntities = entityManager.getActiveEntities();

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
                if (!A->getComponent<PhysicsData>()->physicsApplied && !B->getComponent<PhysicsData>()->physicsApplied)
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
            if (!c.A->getComponent<PhysicsData>()->physicsApplied && !c.B->getComponent<PhysicsData>()->physicsApplied)
                return;
            Physics::resolveCollision(*c.A, *c.B, c.M);
            Physics::positionalCorrection(*c.A, *c.B, c.M);
        });
    }
    jobSystem.runJobs(collisionJobs);

    // updates local moving platform if not connected to a server

    if (!networkConnected_) {
        movingPlatform = entityManager.getEntity(movingPlatformID);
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

    // for all physics applied objects, apply movement
    // DO NOT BLINDLY USE THIS FOR OBJECT MOVEMENT
    for (EntityID entityID : spawnedEntities) {
        Entity *entity = entityManager.getEntity(entityID);
        auto *pData = entity->getComponent<PhysicsData>();
        if (!entity || !pData->physicsApplied)
            continue;
        float moveSpeed = 200.0f;

        if (inputManager.keyPressed(LEFT)) {
            pData->velocity->direction.x = -moveSpeed;
        } else if (inputManager.keyPressed(RIGHT)) {
            pData->velocity->direction.x = moveSpeed;
        } else {
            pData->velocity->direction.x = 0.0f;
        }

        if (inputManager.keyPressed(UP)) {
            pData->velocity->direction.y = -moveSpeed;
        } else if (inputManager.keyPressed(DOWN)) {
            pData->velocity->direction.y = moveSpeed;
        }

        if (entityID == playerID) {
            // Update the camera position
            g_CameraManager->update(pData->position->x, pData->position->y, dtSeconds);

            // Check the bounds so that the character does not fall off indefinitely
            if (pData->position->y > 1000.0f) {
                // Move the character to intitial spawn location
                pData->position->x = initialSpawn_.x;
                pData->position->y = initialSpawn_.y;
            }
        }
    }

    if (inputManager.keyPressed(SCALE)) {
        auto now = std::chrono::steady_clock::now();
        if (now - lastSpawnTime > spawnDebounceDelay) {
            windowManager.cycleScalingMode();
            lastSpawnTime = now;
        }
    }

    if (!requestedInitialCreate_) {
        requestedInitialCreate_ = true;
        NetStruct c{};
        c.ownerClientId = clientId_;
        c.position = initialSpawn_;
        c.scaling = {1.0f, 1.0f};
        c.textureId = spriteTextureID_;
        networkManager_.queueCreate(c);
    }

    lastTime = currentTime;

    // VERIFY THIS IS CONNECTED TO SERVER
    if (clientId_ != -1 && myLocalId_.isValid() && myServerId_.isValid()) {

        // grab local copy of my object
        Entity *localEntity = entityManager.getEntity(myLocalId_);
        localEntity->getComponent<EntityData>()->ownerClientId = clientId_;
        if (localEntity) {
            NetStruct snap{};
            snap.ownerClientId = clientId_;
            snap.entityid = myServerId_; // IMPORTANT: server ID, not local ID
            snap.position = *(localEntity->getComponent<PhysicsData>()->position);
            snap.velocity = localEntity->getComponent<PhysicsData>()->velocity->direction;

            std::vector<NetStruct> batch{snap};
            networkManager_.queueMoveBatch(batch);
        }
    }

    ServerState serverState;
    if (networkManager_.receiveStateUpdate(serverState)) {
        applyServerState(serverState);
    } else {
        destroyOtherClientState();
    }
    entityManager.processDestructions();
}

void PeerGame::fixedUpdate(float dtSeconds) {}

void PeerGame::render() {}

void PeerGame::end() {
    NetStruct netDestroy;
    netDestroy.entityid.generation = myServerId_.generation;
    netDestroy.entityid.index = myServerId_.index;
    networkManager_.queueDestroy(netDestroy);
    if (serverThread_.joinable()) {
        networkManager_.queueKillServer();
        serverThread_.join();
    }
}

void PeerGame::destroyOtherClientState() {
    std::vector<EntityID> entities = entityManager.getActiveEntities();
    for (EntityID entityID : entities) {
        Entity *entity = entityManager.getEntity(entityID);
        auto *eData = entity->getComponent<EntityData>();
        if (entity && eData->ownerClientId != clientId_ && eData->ownerClientId > 0) {
            entityManager.destroyEntity(entityID);
        }
    }
}

void PeerGame::applyServerState(const ServerState &state) {
    // discard older data that may have arrived late
    if (state.timestamp <= lastStateUpdate_)
        return;
    lastStateUpdate_ = state.timestamp;
    liveServerKeys.clear();
    liveServerKeys.reserve(state.entities.size());
    // iterate through all entities from server
    for (const NetStruct &ed : state.entities) {
        const uint64_t skey = pack(ed.entityid);
        liveServerKeys.insert(pack(ed.entityid));

        EntityID localId;
        Entity *entity = nullptr;

        // check if it exists on our local map
        auto it = sid2lid_.find(skey);
        if (it != sid2lid_.end()) {
            localId = it->second;
            entity = entityManager.getEntity(localId);
        }

        // if it does not, create a local copy
        if (!entity) {

            // if this is "my" server-owned player, capture both IDs
            if (ed.ownerClientId == clientId_ && myServerId_ != ed.entityid) {
                myServerId_.index = ed.entityid.index;
                myServerId_.generation = ed.entityid.generation;
                std::cout << "Bound my localId=" << myLocalId_.index
                          << " to serverId=" << myServerId_.index << "\n";
            } else if (myServerId_.index == ed.entityid.index &&
                       myServerId_.generation == ed.entityid.generation) {

            } else {
                // create a local replica and bind the mapping
                localId = entityManager.createEntity(
                    ed.position, ed.scaling,
                    ed.textureId >= 0 ? ed.textureId : spriteTextureID_,
                    /*clientId*/ -1); // replica: server-owned
                entity = entityManager.getEntity(localId);
                sid2lid_[skey] = localId;
                lid2sid_[pack(localId)] = ed.entityid;
            }
        }

        if (!entity)
            continue;
        auto *pData = entity->getComponent<PhysicsData>();
        // For my entity: don't stomp position; do light reconciliation if
        // desired
        if (ed.ownerClientId == clientId_) {
            // optional reconciliation if drift is large:
            // float dx = entity->position->x - ed.position.x; etc.
            pData->velocity->direction.x = ed.velocity.x;
            pData->velocity->direction.y = ed.velocity.y;
        } else {
            // For others: authoritative server transform
            pData->position->x = ed.position.x;
            pData->position->y = ed.position.y;
            pData->velocity->direction.x = ed.velocity.x;
            pData->velocity->direction.y = ed.velocity.y;
        }
    }
    for (auto it = sid2lid_.begin(); it != sid2lid_.end();) {
        uint64_t skey = it->first;
        if (liveServerKeys.find(skey) == liveServerKeys.end()) {
            EntityID localId = it->second;
            if (Entity *entity = entityManager.getEntity(localId)) {
                entityManager.destroyEntity(localId);
            }
            lid2sid_.erase(pack(localId)); // remove reverse mapping
            it = sid2lid_.erase(it);       // erase returns next iterator
        } else {
            ++it;
        }
    }
}
