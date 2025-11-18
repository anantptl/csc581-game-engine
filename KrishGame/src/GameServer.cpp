#include "GameServer.h"
#include "Server_GameClient_Code/Server_Object_Manager.h"
#include "debug_system.h"

GameServer::GameServer() : running_(false), brickTextureID_(0) {}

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

    Server_Object_Manager::initialize(&eventManager);

    // Use texture ID 1 for brick.png (matches client-side loading)
    // The client loads brick.png with texture ID 1, so server uses the same ID
    brickTextureID_ = 1;

    // Create static platforms using brick texture
    Server_Object_Manager::createStaticPlatforms(brickTextureID_);

    // Create moving platform at position (600, 300) using brick texture
    movingPlatform_ = Server_Object_Manager::createMovingPlatform(
        brickTextureID_, 600.0f, 300.0f);

    if (movingPlatform_) {
        movingPlatformID_ = movingPlatform_->entityID;
    }

    // Create enemy mask dude at starting position (960, 530)
    // Use texture ID 2 for enemy (12 frames for animation)
    serverEntityManager.addTexture(2, 12);
    enemy_ =
        serverEntityManager.createEntity({960.0f, 530.0f}, {3.0f, 3.0f}, 2);

    if (enemy_) {
        auto *pData = enemy_->getComponent<PhysicsData>();
        auto *gData = enemy_->getComponent<GraphicsData>();
        enemy_->setPhysicsApplied(false);
        enemy_->setGravityApplied(false);
        gData->textureID = 2;
        gData->currentFrame = 0;
        *(gData->scaling) = {3.0f, 3.0f};
    }

    // Create checkpoint cup 20 units higher than enemy (50, 30)
    // Use texture ID 3 for checkpoint cup (1 frame)
    serverEntityManager.addTexture(3, 1);
    Entity *checkpointCup_ =
        serverEntityManager.createEntity({1440.0f, 500.0f}, {3.0f, 3.0f}, 3);

    if (checkpointCup_) {
        auto *pData = checkpointCup_->getComponent<PhysicsData>();
        auto *gData = checkpointCup_->getComponent<GraphicsData>();
        checkpointCup_->setPhysicsApplied(false);
        checkpointCup_->setGravityApplied(false);
        gData->textureID = 3;
        gData->currentFrame = 0;
        *(gData->scaling) = {3.0f, 3.0f};
    }

    running_ = true;
    std::cout << "KrishGame server initialized successfully" << std::endl;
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
        dt = std::min(dt, 0.25f); // clamp delta time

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

void GameServer::stop() { running_ = false; }

void GameServer::updateGame(float deltaTime) {
    serverNetworkManager.updateLiveClientFreshness(deltaTime);

    // Update moving platform position (server-side authority)
    if (movingPlatform_) {
        auto *pDataMPlat = movingPlatform_->getComponent<PhysicsData>();
        if (!pDataMPlat) {
            return;
        }

        // Check boundaries and reverse direction if needed
        if (moveRight_ && pDataMPlat->position->x + 100 >= rightLimit_) {
            pDataMPlat->position->x -= platformSpeed_;
            moveRight_ = false;
        } else if (!moveRight_ && pDataMPlat->position->x <= leftLimit_) {
            pDataMPlat->position->x += platformSpeed_;
            moveRight_ = true;
        }

        // Move platform based on current direction
        if (moveRight_) {
            pDataMPlat->position->x += platformSpeed_;
        } else {
            pDataMPlat->position->x -= platformSpeed_;
        }

        // Update world vertices for collision detection
        Physics::updateWorldVertices(*movingPlatform_);
    }

    // Update enemy position (server-side authority)
    if (enemy_) {
        auto *pDataEnemy = enemy_->getComponent<PhysicsData>();
        if (!pDataEnemy) {
            return;
        }

        // Check boundaries and reverse direction if needed
        if (enemyMoveRight_ && pDataEnemy->position->x >= enemyRightLimit_) {
            pDataEnemy->position->x -= enemySpeed_;
            enemyMoveRight_ = false;
        } else if (!enemyMoveRight_ &&
                   pDataEnemy->position->x <= enemyLeftLimit_) {
            pDataEnemy->position->x += enemySpeed_;
            enemyMoveRight_ = true;
        }

        // Move enemy based on current direction
        if (enemyMoveRight_) {
            pDataEnemy->position->x += enemySpeed_;
        } else {
            pDataEnemy->position->x -= enemySpeed_;
        }

        // Update world vertices for collision detection
        Physics::updateWorldVertices(*enemy_);
    }
}
