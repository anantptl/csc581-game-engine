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
    // Load enemy textures
    std::vector<std::string> enemySprites = {
        "red.png", "green.png", "yellow.png"
    };
    for (std::string sprite : enemySprites) {
        const std::string filepath = "../media/enemies/" + sprite;
        int newSpriteTexureID = entityManager.loadTexture(windowManager.getRenderer(), filepath.c_str(), 1);
        if (newSpriteTexureID != -1) {
            enemyTextureIDs_.push_back(newSpriteTexureID);
        }
        else {
            std::cout << "Texture could not be loaded: " << filepath << std::endl;
        }
    }

    // Load player texture
    spriteTextureID_ = entityManager.loadTexture(windowManager.getRenderer(), "../media/player.png", 1);
    if (spriteTextureID_ == -1) {
        std::cerr << "Failed to load sprite texture." << std::endl;
        return 1;
    }

    // Load projectile texture
    projectileTextureID_ = entityManager.loadTexture(windowManager.getRenderer(), "../media/projectile.png", 1);
    if (projectileTextureID_ == -1) {
        std::cerr << "Failed to load projectile texture." << std::endl;
        return 1;
    }

    // Spawn player entity
    float spawnX = (enemyCols_ * spacingX_ + startX_) / 2;
    float spawnY = enemyRows_ * spacingY_ + startY_ + 100;

    player = entityManager.createEntity({spawnX, spawnY}, {2.0f, 2.0f},
                                    spriteTextureID_, clientId_);
    Event event(EventTypes::NETWORKED_SPAWN);
    event.setUInt32("OwnerClientId", clientId_);
    event.setFloatPair("Position",player->getComponent<PhysicsData>()->position);
    event.setInt("TextureId", spriteTextureID_);
    event.setUUID("UUID", player->UUID);
    engine->eventManager.queue(event);
    myLocalId_ = player->entityID;
    if (player) {
        auto *pDataPlayer = player->getComponent<PhysicsData>();
        player->getComponent<GraphicsData>()->currentFrame = 0;
        pDataPlayer->physicsApplied = true;
        pDataPlayer->gravityApplied = false;
        pDataPlayer->velocity.direction = {0.0f, 0.0f};
        spawnedEntities.push_back(player);
    }

    spawnEnemies();

    currentTime = std::chrono::steady_clock::now();
    lastTime = currentTime;

    deltaTime = 0.0f;

    lastScaleTime = 0;
    lastConstantScaleTime = 0;

    g_CameraManager = new CameraManager(windowManager.getWindowWidth(), windowManager.getWindowHeight());
    playerController = new PlayerController();
    playerController->engine = engine;
    playerController->player = player;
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

    if (enemyEntities_.size() == 0) {
        wonGame = true;
        gameOver = true;
    }

    if (gameOver) {
        if (lockGame) return;
        if (wonGame) {
            std::cout << "You Won!" << std::endl;
        }
        else {
            std::cout << "You Lost :(" << std::endl;
        }
        lockGame = true;
    }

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
            continue;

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

    updateEnemies(dtSeconds);
    updateProjectiles(dtSeconds);

    lastTime = currentTime;
    auto *pData = player->getComponent<PhysicsData>();
    g_CameraManager->update(pData->position.x, pData->position.y, engine->gameTimeline().getDeltaTime());
}

void NetworkedGame::fixedUpdate(float dtSeconds) {}

void NetworkedGame::render() {}

void NetworkedGame::end() {
    Event event(EventTypes::NETWORKED_DESTROY);
    event.setUUID("UUID", player->UUID);
    engine->eventManager.raise(event);
}

void NetworkedGame::spawnEnemies() {
    for (int row = 0; row < enemyRows_; ++row) {
        for (int col = 0; col < enemyCols_; ++col) {
            float x = startX_ + (col * spacingX_);
            float y = startY_ + (row * spacingY_);

            // int enemyTextureID = 2; 
            int enemyTextureID = row % 3; 


            Entity* enemy = entityManager.createEntity(
                {x, y}, {2.0f, 2.0f}, enemyTextureID, 1
            );

            if (enemy) {
                auto* pData = enemy->getComponent<PhysicsData>();
                pData->gravityApplied = false; // Important: They fly
                pData->physicsApplied = false;  // Keep true so bullets can hit them
                
                // Add to our tracking list
                enemyEntities_.push_back(enemy);
            }
        }
    }
    std::cout << "Spawned " << enemyEntities_.size() << " enemies." << std::endl;
}

void NetworkedGame::updateEnemies(float dt) {
    if (enemyEntities_.empty()) return;

    moveTimer_ += dt;

    if (moveTimer_ >= moveInterval_) {
        moveTimer_ = 0.0f;
        
        bool hitEdge = false;

        for (Entity* e : enemyEntities_) {
            if (!e) continue;
            auto* pData = e->getComponent<PhysicsData>();
            
            if (enemyMoveDirection_ == 1 && pData->position.x >= rightLimit_ - 50) {
                hitEdge = true;
                break;
            }
            if (enemyMoveDirection_ == -1 && pData->position.x <= leftLimit_ + 50) {
                hitEdge = true;
                break;
            }
        }

        float moveX = 0;
        if (hitEdge) {
            enemyMoveDirection_ *= -1;
            moveX = -1 * enemyMoveSpeed_ * enemyMoveDirection_;
        }

        for (Entity* e : enemyEntities_) {
            if (!e) continue;
            auto* pData = e->getComponent<PhysicsData>();
            pData->position.x += moveX;
        }
    }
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

void NetworkedGame::updateProjectiles(float dt) {
    int numProjectiles = projectileList_.size();
    for (int i = 0; i < numProjectiles; i++) {
        Projectile projectile = projectileList_[i];
        if (projectile.lifetime <= 0) {
            std::cout << "Projectile expired" << std::endl;
            // Handle expiration, remove from pool and list.
            continue;
        }
        projectile.lifetime--;
    }
}

// Returns the Projectile struct if the entity is a projectile, otherwise nullptr
Projectile* NetworkedGame::getProjectileData(Entity* e) {
    for (auto& proj : projectileList_) {
        if (proj.projectileEntity == e) {
            return &proj;
        }
    }
    return nullptr;
}

bool NetworkedGame::isEnemy(Entity* e) {
    for (auto* enemy : enemyEntities_) {
        if (enemy == e) return true;
    }
    return false;
}

bool NetworkedGame::isPlayer(Entity* e) {
    return e == player;
}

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

    // int numEnemies = enemyEntities_.size();
    // for (int i = 0; i < numEnemies; i++) {
    //     Entity* enemyEntity = enemyEntities_[i];
    //     if (e == enemyEntity) {
    //         // enemyEntities_.erase(find(enemyEntities_.begin(), enemyEntities_.end(), i));
    //         return;
    //     }
    // }
}

void NetworkedGame::handleGameCollision(Entity* A, Entity* B) {  
    // Case 1: A is Projectile, B is Target
    Projectile* projA = getProjectileData(A);
    if (projA) {
        if (projA->originator == 0 && isEnemy(B)) {
            // Player Bullet hit Enemy
            std::cout << "Alien Destroyed!" << std::endl;
            score_ += 100;
            destroyEntity(A); // Destroy bullet
            destroyEntity(B); // Destroy alien
        }
        else if (projA->originator == 1 && isPlayer(B)) {
            // Enemy Bullet hit Player
            std::cout << "Player Hit!" << std::endl;
            destroyEntity(A); // Destroy bullet
            if (playerLives <= 0) gameOver = true;
        }
        return;
    }

    // Case 2: B is Projectile, A is Target
    Projectile* projB = getProjectileData(B);
    if (projB) {
        if (projB->originator == 0 && isEnemy(A)) {
            // Player Bullet hit Enemy
            std::cout << "Alien Destroyed!" << std::endl;
            score_ += 100;
            destroyEntity(B); // Destroy bullet
            destroyEntity(A); // Destroy alien
        }
        else if (projB->originator == 1 && isPlayer(A)) {
            // Enemy Bullet hit Player
            std::cout << "Player Hit!" << std::endl;
            destroyEntity(B); // Destroy bullet
            if (playerLives <= 0) gameOver = true;
        }
    }
}