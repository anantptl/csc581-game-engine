#include "GameServer.h"
#include "Server_GameClient_Code/Server_Object_Manager.h"
#include "debug_system.h"
#include <algorithm>
#include <cstdlib>
#include <ctime>

GameServer::GameServer() : running_(false), pegTextureID_(1) {
    std::srand(std::time(nullptr));
}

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

    pegTextureID_ = 1;
    serverEntityManager.addTexture(pegTextureID_, 1);

    // Server-side grid removed
    pegs_.clear();

    for (int i = 0; i < 8; i++) {
        serverEntityManager.addTexture(10 + i, 1);
    }

    running_ = true;
    std::cout << "PlinkoGame server initialized successfully" << std::endl;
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
        dt = std::min(dt, 0.25f);

        serverNetworkManager.serverPollIncoming(1024);

        updateGame(dt);
        serverEntityManager.processDestructions();
        serverNetworkManager.broadcastStateUpdate();

        last = now;

        auto target = std::chrono::milliseconds(16);
        auto elapsed = clock::now() - last;
        if (elapsed < target) {
            std::this_thread::sleep_for(target - elapsed);
        }
    }
}

void GameServer::stop() { running_ = false; }

void GameServer::updateGame(float deltaTime) {
    serverNetworkManager.updateLiveClientFreshness(deltaTime);

    fruitBalls_.erase(
        std::remove_if(fruitBalls_.begin(), fruitBalls_.end(),
            [](Entity* ball) {
                if (!ball) return true;
                auto *pData = ball->getComponent<PhysicsData>();
                if (pData && pData->position.y > 820) {
                    serverEntityManager.destroyEntity(ball);
                    return true;
                }
                return false;
            }),
        fruitBalls_.end());

    // Server-side grid collision removed
}
