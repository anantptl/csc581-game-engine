// this file was restructred from a file that had extensive AI assistance

#include "GameServer.h"
#include "../ComponentSystems.hpp"
#include "../EntityComponentBridge.hpp"

GameServer::GameServer() : running_(false) {}

GameServer::~GameServer() {
    DEBUG_LOG("GameServer", "Destructor called");
    stop();
    DEBUG_LOG("GameServer", "Destructor completed");
}

bool GameServer::initialize() {
    // Initialize the component system
    ComponentSystemManager::initialize();
    std::cout << "Component system initialized for game server" << std::endl;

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

    movingPlatform_ = Server_Object_Manager::createMovingPlatform(0);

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

        // Update component systems
        ComponentSystemManager::update(dt);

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
    // Shutdown component system
    ComponentSystemManager::shutdown();
    std::cout << "Component system shutdown for game server" << std::endl;
}

void GameServer::updateGame(float dt) {

    if (movingPlatform_) {
        if (moveRight_ && movingPlatform_->position->x + 100 >= rightLimit_) {
            movingPlatform_->position->x -= 2.0f;
            moveRight_ = false;
        } else if (!moveRight_ && movingPlatform_->position->x <= leftLimit_) {
            movingPlatform_->position->x += 2.0f;
            moveRight_ = true;
        }

        if (moveRight_) {
            movingPlatform_->position->x += 2.0f;
        } else {
            movingPlatform_->position->x -= 2.0f;
        }

        EntityData entityData = {
            EntityID(movingPlatformID_.index, movingPlatformID_.generation),
            *movingPlatform_->position, movingPlatform_->velocity->direction,
            true, -1};
        serverNetworkManager.updateEntity(entityData);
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
