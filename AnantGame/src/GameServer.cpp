// this file was restructred from a file that had extensive AI assistance

#include "GameServer.h"
#include "EventSystem/EventTypes.h"

GameServer::GameServer() : running_(false) {}

GameServer::~GameServer() {
    DEBUG_LOG("GameServer", "Destructor called");
    stop();
    DEBUG_LOG("GameServer", "Destructor completed");
}

bool GameServer::initialize() {

    eventManager.registerHandler({EventTypes::SPAWN, EventTypes::DEATH}, &object_events);
    eventManager.registerHandler({EventTypes::NETWORKED_DESTROY, EventTypes::NETWORKED_SPAWN, EventTypes::NETWORKED_UPDATE}, &engineNetworkEvents);
    engineNetworkEvents.serverNetworking = &serverNetworkManager;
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
        serverEntityManager.eventManager->processQueuedEvents();
        Event event(EventTypes::NETWORKED_UPDATE);
        eventManager.queue(event);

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
    //serverNetworkManager.broadcastNewOwnership();
}

void GameServer::updateGame(float deltaTime) {
    serverNetworkManager.updateLiveClientFreshness(deltaTime);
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
    }

}
