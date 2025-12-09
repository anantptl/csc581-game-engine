// this file was restructred from a file that had extensive AI assistance

#include <chrono>
#include <iostream>
#include <random>
#if defined(__linux__) || defined(__APPLE__)
#include <unistd.h> // getpid
#endif

#include "NetworkedGame.h"
#include "JobSystem.h"
#include "Engine.h"
#include "Client_Files/network_manager.h"
#include "debug_system.h"
#include "Cient_Game_Files/PlayerController.h"
#include "EventEngineDelegates/ClientNetworkEvents.h"
#include "Server_GameClient_Code/ReplayManager.h"
#include "EventSystem/EventTypes.h"
#include "EventSystem/Event.h"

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


void NetworkedGame::firstWord(Engine* engine) {
    this->engine = engine;
    config.setGravityWeight(500); // pixels per second squared
    config.setMaxEntities(10000);
    config.setMaxTextures(100);
    config.setBackgroundColor({0, 0, 0, 255}); // Black background
    clientId_ = generateClientId();
}

int NetworkedGame::init() {
    // Load player textures
    playerOneTextureID_ = entityManager.loadTexture(windowManager.getRenderer(), "../media/player_1.png", 1);
    playerTwoTextureID_ = entityManager.loadTexture(windowManager.getRenderer(), "../media/player_2.png", 1);
    // Load projectile texture
    projectileTextureID_ = entityManager.loadTexture(windowManager.getRenderer(), "../media/projectile.png", 1);
    // Load building textures
    redBuildingTextureID_ = entityManager.loadTexture(windowManager.getRenderer(), "../media/red_building.png", 1);
    blueBuildingTextureID_ = entityManager.loadTexture(windowManager.getRenderer(), "../media/blue_building.png", 1);
    
    if (playerOneTextureID_ == -1 || 
        playerTwoTextureID_ == -1 || 
        projectileTextureID_ == -1 || 
        redBuildingTextureID_ == -1|| 
        blueBuildingTextureID_ == -1) {
        std::cerr << "Failed to load texture(s)." << std::endl;
        return 1;
    }

    // Create buildings
    spawnBuildings();

    // Spawn player entity
    playerOne = entityManager.createEntity({50, 100}, {1.6f, 1.6f}, playerOneTextureID_, clientId_);
    Event event(EventTypes::NETWORKED_SPAWN);
    event.setUInt32("OwnerClientId", clientId_);
    event.setFloatPair("Position",playerOne->getComponent<PhysicsData>()->position);
    event.setInt("TextureId", playerOneTextureID_);
    event.setUUID("UUID", playerOne->UUID);
    engine->eventManager.queue(event);
    myLocalId_ = playerOne->entityID;
    if (playerOne) {
        auto *pDataPlayer = playerOne->getComponent<PhysicsData>();
        playerOne->getComponent<GraphicsData>()->currentFrame = 0;
        pDataPlayer->physicsApplied = true;
        pDataPlayer->gravityApplied = true;
        pDataPlayer->velocity.direction = {0.0f, 0.0f};
        spawnedEntities.push_back(playerOne);
    }

    playerTwo = entityManager.createEntity({700, 100}, {1.6f, 1.6f}, playerTwoTextureID_, clientId_);
    event.setFloatPair("Position",playerTwo->getComponent<PhysicsData>()->position);
    event.setInt("TextureId", playerTwoTextureID_);
    event.setUUID("UUID", playerTwo->UUID);
    engine->eventManager.queue(event);
    myLocalId_ = playerTwo->entityID;
    if (playerTwo) {
        auto *pDataPlayer = playerTwo->getComponent<PhysicsData>();
        playerTwo->getComponent<GraphicsData>()->currentFrame = 0;
        pDataPlayer->physicsApplied = true;
        pDataPlayer->gravityApplied = true;
        pDataPlayer->velocity.direction = {0.0f, 0.0f};
        spawnedEntities.push_back(playerTwo);
    }

    currentTime = std::chrono::steady_clock::now();
    lastTime = currentTime;

    deltaTime = 0.0f;

    lastScaleTime = 0;
    lastConstantScaleTime = 0;

    g_CameraManager = new CameraManager(windowManager.getWindowWidth(), windowManager.getWindowHeight());
    playerController = new PlayerController();
    playerController->engine = engine;
    playerController->player = playerOne;
    playerController->game = this;
    engine->eventManager.registerHandler({EventTypes::KEY_PRESSED, EventTypes::KEY_RELEASED, EventTypes::COLLISION}, playerController);
    return 0;
}

void NetworkedGame::update(float dtSeconds) {
    static Uint32 lastRecToggle = 0;
    const Uint32 debounceMs = 250;

    std::vector<Entity*> activeEntities = entityManager.getActiveEntities();
    std::vector<Pair> contacts;
    contacts.clear();

    // Temporary fix of sliding entities
    auto pDataUpdate = playerOne->getComponent<PhysicsData>();
    pDataUpdate->velocity.direction.x = 0.0f;
    pDataUpdate = playerTwo->getComponent<PhysicsData>();
    pDataUpdate->velocity.direction.x = 0.0f;

    // int testInput;
    // std::cin >> testInput;
    // std::cout << "Got user input: " << testInput << std::endl;

    for (Entity* A : activeEntities) {
        for (Entity* B : activeEntities) {
            if (A->UUID == B->UUID)
                continue;
            if (!A || !B)
                continue;
            if (!A->getComponent<PhysicsData>()->physicsApplied && !B->getComponent<PhysicsData>()->physicsApplied)
                continue;

            CollisionInfo info = Physics::checkCollision(*A, *B);
            if (info.colliding) {
                contacts.push_back({A, B, info});
            }
        }
    }

    for (auto &c : contacts) {
        if (!c.A->getComponent<PhysicsData>()->physicsApplied && !c.B->getComponent<PhysicsData>()->physicsApplied)
            continue; //change to return for job system

        handleGameCollision(c.A, c.B);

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
    }

    if (playerTurn_ == 0) {
        playerController->player = playerOne;
        selectedPlayer = playerOne;
    }
    else {
        playerController->player = playerTwo;
        selectedPlayer = playerTwo;
    }

    // if (!gotPlayerInput) {
    //     std::cin >> angle;
    //     std::cin >> power;
    //     gotPlayerInput = true;
    // }

    lastTime = currentTime;
    auto *pData = selectedPlayer->getComponent<PhysicsData>();
    float cameraX = (startX_ + spacingX_ * buildingScaling_ * numBuildings_) / 2.0f;
    float cameraY = startY_ / 2.0f;
    // g_CameraManager->update(pData->position.x, pData->position.y, engine->gameTimeline().getDeltaTime());
    g_CameraManager->update(cameraX, cameraY, engine->gameTimeline().getDeltaTime());
}

void NetworkedGame::fixedUpdate(float dtSeconds) {}

void NetworkedGame::render() {}

void NetworkedGame::end() {
    Event event(EventTypes::NETWORKED_DESTROY);
    event.setUUID("UUID", selectedPlayer->UUID);
    engine->eventManager.raise(event);
}

void NetworkedGame::spawnBuildings() {
    for (int i = 0; i < numBuildings_; i++) {
        float buildingScalingX = buildingScaling_;
        float buildingScalingY = buildingScaling_ + rand() % 5;
        float buildingX = startX_ + buildingScalingX * spacingX_ * i;
        float buildingY = startY_;
        int buildingTextureID = i % 2 == 0 ? redBuildingTextureID_ : blueBuildingTextureID_;
        Entity* newBuildingEntity = entityManager.createEntity(
            {buildingX, buildingY}, {buildingScalingX, buildingScalingY}, buildingTextureID, clientId_
        );

        if (newBuildingEntity) {
            auto *pDataBuilding = newBuildingEntity->getComponent<PhysicsData>();
            newBuildingEntity->getComponent<GraphicsData>()->currentFrame = 0;
            pDataBuilding->physicsApplied = false;
            pDataBuilding->gravityApplied = false;
            pDataBuilding->velocity.direction = {0.0f, 0.0f};
            spawnedEntities.push_back(newBuildingEntity);
        }
    }
}

void NetworkedGame::shootProjectile(bool special) {
    auto pData = selectedPlayer->getComponent<PhysicsData>();
    float playerX = pData->position.x;
    float playerY = pData->position.y;
    Entity* projectile = entityManager.createEntity(
        {playerX, playerY - 100},
        {1.0f, 1.0f},
        projectileTextureID_,
        clientId_
    );


    if (special) {
        // Create randomness in angle and power
        angle_ +=  (float)(rand() % 181) - 90.0f;
        power_ += ((float)(rand() % 11)) * 0.1f + 0.2f;
    }

    float pi = 2 * acos(0.0);
    float rad = angle_ * (pi / 180);
    float xComponent =  cos(rad) * power_ * maxPower_;
    float yComponent = -sin(rad) * power_ * maxPower_;

    if (projectile) {
        auto *pProjData = projectile->getComponent<PhysicsData>();
        projectile->getComponent<GraphicsData>()->currentFrame = 0;
        pProjData->physicsApplied = true;
        pProjData->gravityApplied = true;
        pProjData->velocity.direction = {xComponent, yComponent};
    }
    addProjectile(projectile, 0);
    // playerTurn_ = playerTurn_ == 0 ? 1 : 0;
    // gotPlayerInput_ = false;
    // angle_ = 90.0f;
    // power_ = 0.5;
}

void NetworkedGame::addProjectile(Entity* projEntity, int originator) {
    std::cout << "Adding projectile" << std::endl;
    projectileList_.push_back(
        {
            projEntity,
            5,
            originator
        }
    );
}

// void NetworkedGame::updateProjectiles(float dt) {
//     int numProjectiles = projectileList_.size();
//     for (int i = 0; i < numProjectiles; i++) {
//         Projectile projectile = projectileList_[i];
//         if (projectile.lifetime <= 0) {
//             std::cout << "Projectile expired" << std::endl;
//             // Handle expiration, remove from pool and list.
//             continue;
//         }
//         projectile.lifetime--;
//     }
// }

// NetworkedGame.cpp

// Returns the Projectile struct if the entity is a projectile, otherwise nullptr
Projectile* NetworkedGame::getProjectileData(Entity* e) {
    for (auto& proj : projectileList_) {
        if (proj.projectileEntity == e) {
            return &proj;
        }
    }
    return nullptr;
}

// Wrapper to clean up lists when an entity dies
void NetworkedGame::destroyEntity(Entity* e) {
    auto pData = e->getComponent<PhysicsData>();
    pData->vertices.clear();
    pData->verticesStable.clear();
    e->setPhysicsApplied(false);
    e->setGravityApplied(false);
    entityManager.destroyEntity(e);

    int numProjectiles = projectileList_.size();
    for (int i = 0; i < numProjectiles; i++) {
        Projectile p = projectileList_[i];
        if (e == p.projectileEntity) {
            p.projectileEntity = nullptr;
            // projectileList_.erase(find(projectileList_.begin(), projectileList_.end(), i));
            return;
        }
    }
}

void NetworkedGame::handleGameCollision(Entity* A, Entity* B) {
    // Case 1: A is Projectile, B is Target
    Projectile* projA = getProjectileData(A);
    int winPlayer = -1;
    if (projA) {
        if (B == playerOne) winPlayer = 2;
        if (B == playerTwo) winPlayer = 1;
        destroyEntity(A);
        return;
    }

    // Case 2: B is Projectile, A is Target
    Projectile* projB = getProjectileData(B);
    if (projB) {
        if (A == playerOne) winPlayer = 2;
        if (A == playerTwo) winPlayer = 1;
        destroyEntity(B);
    }
    if (winPlayer != -1) {
        if (winPlayer == 1) destroyEntity(playerTwo);
        else destroyEntity(playerOne);
        std::cout << "Player: " << winPlayer << " wins!" << std::endl;
    }
}