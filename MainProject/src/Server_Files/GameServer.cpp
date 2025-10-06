//
// Created by eh396 on 10/5/25.
//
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

    if (!networkManager.initializeServer(pullPort, pubPort)) {
        std::cerr << "Failed to initialize network manager on ports "
                  << pullPort << "/" << pubPort << std::endl;
        std::cerr << "Trying alternative ports..." << std::endl;

        pullPort = 5557;
        pubPort = 5558;

        if (!networkManager.initializeServer(pullPort, pubPort)) {
            std::cerr << "Failed to initialize network manager on "
                         "alternative ports "
                      << pullPort << "/" << pubPort << std::endl;
            std::cerr << "Please check if another server is running or try "
                         "different ports"
                      << std::endl;
            return false;
        }
    }

    windowManager.ServerInit();

    brickTextureID_ = entityManager.loadTexture(windowManager.getRenderer(),
                                       "../media/brick.png", 1);

    spriteTextureID_ = entityManager.loadTexture(
        windowManager.getRenderer(), "../media/darkworld_enemy_nyx_awake.png", 8);

    Server_Object_Manager::createStaticPlatforms(brickTextureID_);

    movingPlatform_ = Server_Object_Manager::createMovingPlatform(brickTextureID_);


    running_ = true;
    std::cout << "Game server initialized successfully" << std::endl;
    return true;
}

void GameServer::run() {
    auto lastUpdate = std::chrono::steady_clock::now();

    while (running_) {
        auto now = std::chrono::steady_clock::now();
        float dt = std::chrono::duration<float>(now - lastUpdate).count();
        dt = std::min(dt, 0.25f);

        networkManager.serverPollIncoming(/*maxMessages=*/1024);

        updateGame(dt);

        networkManager.broadcastStateUpdate();

        lastUpdate = now;
        std::this_thread::sleep_for(std::chrono::microseconds(16));
    }
}

void GameServer::stop() {
    running_ = false;
}


void GameServer::updateGame(float dt) {

    if (movingPlatform_) {
        if (moveRight_ &&
            movingPlatform_->position->x + 100 >= rightLimit_) {
            movingPlatform_->position->x -= 2.0f;
            moveRight_ = false;
        } else if (!moveRight_ &&
                   movingPlatform_->position->x <= leftLimit_) {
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
            *movingPlatform_->position,
            movingPlatform_->velocity->direction, true, -1};
        networkManager.updateEntity(entityData);
    }

    std::vector<EntityID> activeEntities =
        entityManager.getActiveEntities();
    for (EntityID entityID : activeEntities) {
        Entity *entity = entityManager.getEntity(entityID);
        if (entity && entity->physicsApplied) {
            Physics::applyGravity(*entity);
        }
    }

    std::vector<Pair> contacts;
    for (EntityID baseID : activeEntities) {
        for (EntityID checkingID : activeEntities) {
            if (baseID == checkingID)
                continue;

            Entity *baseEntity = entityManager.getEntity(baseID);
            Entity *checkingEntity = entityManager.getEntity(checkingID);

            if (!baseEntity || !checkingEntity)
                continue;
            if (!baseEntity->physicsApplied)
                continue;

            CollisionInfo collisionInfo =
                Physics::checkCollision(*baseEntity, *checkingEntity);
            if (collisionInfo.colliding) {
                contacts.push_back(
                    {baseEntity, checkingEntity, collisionInfo});
            }
        }
    }

    for (const Pair &c : contacts) {
        if (!c.A->physicsApplied && !c.B->physicsApplied)
            continue;
        Physics::resolveCollision(*c.A, *c.B, c.M);
        Physics::positionalCorrection(*c.A, *c.B, c.M);
    }

    entityManager.updateEntities(dt);
}

void GameServer::broadcastGameState() {
    ServerState state;
    state.entities = networkManager.getAllEntities();
    state.timestamp =
        std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch())
            .count();

    networkManager.broadcastStateUpdate();
}
