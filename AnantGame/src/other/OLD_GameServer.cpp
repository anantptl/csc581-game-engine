// this file was restructred from a file that had extensive AI assistance

#include "GameServer.h"

GameServer::GameServer() : running_(false) {}

GameServer::~GameServer() {
    DEBUG_LOG("GameServer", "Destructor called");
    stop();
    DEBUG_LOG("GameServer", "Destructor completed");
}

bool GameServer::initialize() {


    int pullPort = 5555;
    int pubPort = 5556;

    if (!serverNetworkManager.initializeServer(pullPort, pubPort)) {
        std::cerr << "Failed to initialize network manager on ports "
                  << pullPort << "/" << pubPort << std::endl;
        std::cerr << "Trying alternative ports..." << std::endl;

        pullPort = 5557;
        pubPort = 5558;

        if (!serverNetworkManager.initializeServer(pullPort, pubPort)) {
            std::cerr << "Failed to initialize network manager on "
                         "alternative ports "
                      << pullPort << "/" << pubPort << std::endl;
            std::cerr << "Please check if another server is running or try "
                         "different ports"
                      << std::endl;
            return false;
        }
    }

    Server_Object_Manager::initialize();

    Server_Object_Manager::createStaticPlatforms(0);

    movingPlatform_ = Server_Object_Manager::createMovingPlatform(2);

    movingPlatformVert_ = Server_Object_Manager::createMovingPlatform(2, 1400.0f, 300.0f);

    staticPlatform_ = Server_Object_Manager::createMovingPlatform(2, 1800.0f, 100.0f);

    running_ = true;
    std::cout << "Game server initialized successfully" << std::endl;
    return true;
}

void GameServer::run() {
    using clock = std::chrono::steady_clock;
    auto last = clock::now();
    running_ = true;

    while (running_) {
        if (serverNetworkManager.terminateServer)
            break;
        auto now = clock::now();
        float dt = std::chrono::duration<float>(now - last).count();
        dt = std::min(dt, 0.25f); // clamp

        serverNetworkManager.serverPollIncoming(/*maxMessages=*/1024);

        updateGame(dt);
        serverEntityManager.processDestructions();
        serverNetworkManager.broadcastStateUpdate();

        last = now;

        // Aim for ~60 Hz
        auto target = std::chrono::milliseconds(16);
        auto elapsed = clock::now() - last; // time spent this frame
        if (elapsed < target) {
            std::this_thread::sleep_for(target - elapsed);
        }
    }
}

void GameServer::stop() {
    running_ = false;
}

void GameServer::updateGame(float dt) {
    serverNetworkManager.updateLiveClientFreshness(dt);
    if (movingPlatform_) {
        auto *pDataMPlat = movingPlatform_->getComponent<PhysicsData>();
        auto *gDataMPlat = movingPlatform_->getComponent<GraphicsData>();
        if (moveRight_ && pDataMPlat->position->x + 100 >= rightLimit_) {
            pDataMPlat->position->x -= 2.0f;
            moveRight_ = false;
        } else if (!moveRight_ && pDataMPlat->position->x <= leftLimit_) {
            pDataMPlat->position->x += 2.0f;
            moveRight_ = true;
        }

        if (moveRight_) {
            pDataMPlat->position->x += 2.0f;
        } else {
            pDataMPlat->position->x -= 2.0f;
        }

        // NetStruct entityData = { -1,
        //     pDataMPlat->position->x, pDataMPlat->position->y,
        //     pDataMPlat->velocity->direction.x, pDataMPlat->velocity->direction.y,
        //     gDataMPlat->scaling->x, gDataMPlat->scaling->y,
        //     gDataMPlat->textureID,
        //     1, //hard coded
        //     pDataMPlat->physicsApplied,
        //     movingPlatform_->getComponent<EntityData>()->isActive,
        //     EntityID(movingPlatformID_.index, movingPlatformID_.generation)};
        // serverNetworkManager.updateEntity(entityData);
    }

    if (movingPlatformVert_) {
        auto *pDataMPlat = movingPlatformVert_->getComponent<PhysicsData>();
        auto *gDataMPlat = movingPlatformVert_->getComponent<GraphicsData>();
        if (!moveUp_ && pDataMPlat->position->y >= bottomLimit_) {
            pDataMPlat->position->y -= 2.0f;
            moveUp_ = true;
        } else if (moveUp_ && pDataMPlat->position->y <= topLimit_) {
            pDataMPlat->position->y += 2.0f;
            moveUp_ = false;
        }

        if (moveUp_) {
            pDataMPlat->position->y -= 2.0f;
        } else {
            pDataMPlat->position->y += 2.0f;
        }

        // NetStruct entityData = { -1,
        //     pDataMPlat->position->x, pDataMPlat->position->y,
        //     pDataMPlat->velocity->direction.x, pDataMPlat->velocity->direction.y,
        //     gDataMPlat->scaling->x, gDataMPlat->scaling->y,
        //     gDataMPlat->textureID,
        //     1, //hard coded
        //     pDataMPlat->physicsApplied,
        //     movingPlatformVert_->getComponent<EntityData>()->isActive,
        //     EntityID(movingPlatformVertID_.index, movingPlatformVertID_.generation)};
        // serverNetworkManager.updateEntity(entityData);
    }

    // std::vector<EntityID> activeEntities = entityManager.getActiveEntities();
    // for (EntityID entityID : activeEntities) {
    //     Entity *entity = entityManager.getEntity(entityID);
    //     if (entity && entity->physicsApplied) {
    //         Physics::applyGravity(*entity, dt);
    //     }
    // }
    //
    // std::vector<Pair> contacts;
    // for (EntityID baseID : activeEntities) {
    //     for (EntityID checkingID : activeEntities) {
    //         if (baseID == checkingID)
    //             continue;
    //
    //         Entity *baseEntity = entityManager.getEntity(baseID);
    //         Entity *checkingEntity = entityManager.getEntity(checkingID);
    //
    //         if (!baseEntity || !checkingEntity)
    //             continue;
    //         if (!baseEntity->physicsApplied)
    //             continue;
    //
    //         CollisionInfo collisionInfo =
    //             Physics::checkCollision(*baseEntity, *checkingEntity);
    //         if (collisionInfo.colliding) {
    //             contacts.push_back({baseEntity, checkingEntity,
    //             collisionInfo});
    //         }
    //     }
    // }
    //
    // for (const Pair &c : contacts) {
    //     if (!c.A->physicsApplied && !c.B->physicsApplied)
    //         continue;
    //     Physics::resolveCollision(*c.A, *c.B, c.M);
    //     Physics::positionalCorrection(*c.A, *c.B, c.M);
    // }
    //
    // entityManager.updateEntities(dt);
}
