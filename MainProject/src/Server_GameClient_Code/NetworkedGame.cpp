// this file was restructred from a file that had extensive AI assistance

#include "NetworkedGame.h"
#include "../Client_Files/JobSystem.h"
#include "../Engine.h"
#include <chrono>
#include <iostream>
#include <random>
#if defined(__linux__) || defined(__APPLE__)
#include <unistd.h> // getpid
#endif
#include "../Client_Files/network_manager.h"
// #include "../Legacy_Code/ComponentSystems.hpp"
// #include "../Legacy_Code/EntityComponentBridge.hpp"
#include "../debug_system.h"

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



void NetworkedGame::firstWord() {

    config.setGravityWeight(500); // pixels per second squared
    config.setMaxEntities(10000);
    config.setMaxTextures(100);
    config.setBackgroundColor({0, 0, 255, 255}); // Blue background
    clientId_ = generateClientId();
    // client_main.cpp (inside NetworkedGame::firstWord after you set clientId_)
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

    if (brickTextureID_ == -1 || spriteTextureID_ == -1) {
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

    // the player cat entity
    cat = entityManager.createEntity({50, 50.0f}, {1.0f, 1.0f},
                                       spriteTextureID_, 8);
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

    g_CameraManager = new CameraManager(windowManager.getWindowWidth(), windowManager.getWindowHeight());

    return 0;
}

void NetworkedGame::update(float dtSeconds) {
    // currentTime = std::chrono::steady_clock::now();
    // deltaTime = std::chrono::duration<float>(currentTime - lastTime).count();

    inputHandler inputManager;

    // Update component systems
    // ComponentSystemManager::update(dtSeconds);

    std::vector<Entity*> activeEntities = entityManager.getActiveEntities();

    // gravity is applied once per frame in Engine; do not reapply here

    std::vector<Pair> contacts;
    std::mutex contactMutex;

    contacts.clear();

    std::vector<Job> detectJobs;
    for (Entity* A : activeEntities) {
        for (Entity* B : activeEntities) {
            if (A->UUID == B->UUID)
                continue;

            detectJobs.push_back([&, A, B]() {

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
    for (Entity* entity : spawnedEntities) {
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

        if (entity->UUID == cat->UUID) {
            g_CameraManager->update(pData->position->x, pData->position->y, dtSeconds);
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
        c.position = *(cat->getComponent<PhysicsData>()->position);;
        c.scaling = {1.0f, 1.0f};
        c.textureId = spriteTextureID_;
        networkManager_.queueCreate(c);

        //destroy all old server entities
        std::vector<Entity*> entities = entityManager.getActiveEntities();
        for (auto entity : entities)
        {
            if (entity->UUID != cat->UUID)
            {
                entityManager.destroyEntity(entity);
            }
        }
    }

    lastTime = currentTime;

    // COMMENTED OUT SPAWN MECHANICS DUE TO THIS NOT PARTICULARLY BEING
    // HELPFUL/BUGGED WHEN WORKING

    // if (inputManager.keyPressed(SPAWN) && myEntityId_.isValid()) {
    //     Entity *myEntity = entityManager.getEntity(myEntityId_);
    //     if (myEntity) {
    //         OrderedPair spawnPos = {myEntity->position->x,
    //                                 myEntity->position->y - 100.0f};
    //         NetCreate create{};
    //         create.clientId = clientId_;
    //         create.posX     = spawnPos.x;
    //         create.posY     = spawnPos.y;
    //         create.scaleX   = 1.0f;
    //         create.scaleY   = 1.0f;
    //         create.textureId = spriteTextureID_;
    //
    //         networkManager_.queueCreate(create);
    //
    //     }
    // }

    // VERIFY THIS IS CONNECTED TO SERVER
    if (clientId_ != -1 && myLocalId_.isValid() && myServerId_.isValid()) {

        // grab local copy of my object
        Entity *localEntity = entityManager.getEntity(myLocalId_);
        if (localEntity) {
            NetStruct snap;
            snap.ownerClientId = clientId_;
            snap.uuid = myServerId_; // IMPORTANT: server ID, not local ID
            snap.position = *(localEntity->getComponent<PhysicsData>()->position);
            snap.velocity = localEntity->getComponent<PhysicsData>()->velocity->direction;

            std::vector<NetStruct> batch;
            batch.push_back(snap);        // ✅

            networkManager_.queueMoveBatch(batch);
        }
    }

    ServerState serverState;
    if (networkManager_.receiveStateUpdate(serverState)) {
        applyServerState(serverState);
    }
    entityManager.processDestructions();
}

void NetworkedGame::fixedUpdate(float dtSeconds) {}

void NetworkedGame::render() {}

void NetworkedGame::end() {
    NetStruct netDestroy;
    netDestroy.uuid = cat->UUID;
    networkManager_.queueDestroy(netDestroy);

    // // Shutdown component system
    // ComponentSystemManager::shutdown();
    // std::cout << "Component system shutdown for networked game" << std::endl;
}

void NetworkedGame::applyServerState(const ServerState &state) {
    // discard older data that may have arrived late
    if (state.timestamp <= lastStateUpdate_)
        return;

    //grab local list
    std::vector<Entity*> localEntities = entityManager.getActiveEntities();

    // iterate through all entities from server
    for (const NetStruct &ed : state.entities) {
        liveServerKeys.insert(ed.uuid);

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
            if (ed.ownerClientId == clientId_ && myServerId_ != ed.uuid) {
                myServerId_.index = ed.uuid.index;
                myServerId_.generation = ed.uuid.generation;
                std::cout << "Bound my localId=" << myLocalId_.index
                          << " to serverId=" << myServerId_.index << "\n";
            } else if (myServerId_.index == ed.uuid.index &&
                       myServerId_.generation == ed.uuid.generation) {

            } else {
                // create a local replica and bind the mapping
                localId = entityManager.createEntity(
                    ed.position, ed.scaling,
                    ed.textureId >= 0 ? ed.textureId : spriteTextureID_,
                    /*clientId*/ -1); // replica: server-owned
                entity = entityManager.getEntity(localId);
                sid2lid_[skey] = localId;
                lid2sid_[pack(localId)] = ed.uuid;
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
                entityManager.destroyEntity(entity);
            }
            lid2sid_.erase(pack(localId)); // remove reverse mapping
            it = sid2lid_.erase(it);       // erase returns next iterator
        } else {
            ++it;
        }
    }
}