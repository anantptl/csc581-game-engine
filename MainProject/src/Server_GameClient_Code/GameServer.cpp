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

    Server_Object_Manager::createArbitraryStaticPlatform(2, 900, 0, 4, 4);

    Server_Object_Manager::createArbitraryStaticPlatform(3, 0, 200, 2, 2);

    Server_Object_Manager::createDeathBox(900, -140, 1, 1, 4);

    Server_Object_Manager::createStaticPlatforms(0);

    movingPlatform_ = Server_Object_Manager::createMovingPlatform(0);

    movingPlatform2_ = Server_Object_Manager::createMovingPlatform(0, -400, 400);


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
    serverNetworkManager.broadcastNewOwnership();
}

void GameServer::updateGame(float deltaTime) {
    serverNetworkManager.updateLiveClientFreshness(deltaTime);
    if (movingPlatform_) {
        auto *pDataMPlat = movingPlatform_->getComponent<PhysicsData>();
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
    }

    if (movingPlatform2_) {
       auto *pDataMPlat2 = movingPlatform2_->getComponent<PhysicsData>();
       if (moveUp_ && pDataMPlat2->position->y + 100 <= upLimit_) {
           pDataMPlat2->position->y += 2.0f;
           moveUp_ = false;
       } else if (!moveUp_ && pDataMPlat2->position->y >= downLimit_) {
           pDataMPlat2->position->y -= 2.0f;
           moveUp_ = true;
       }

        if (moveUp_) {
           pDataMPlat2->position->y -= 2.0f;
        }
        else {
           pDataMPlat2->position->y += 2.0f;
        }
    }

}
