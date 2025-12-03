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

    // Use texture ID 1 for pegs (matches client-side loading)
    pegTextureID_ = 1;
    serverEntityManager.addTexture(pegTextureID_, 1);

    // Create Plinko board with pegs arranged in a triangular pattern
    pegs_.clear();
    const int windowWidth = 1280; // Default window width
    const int windowHeight = 720; // Default window height
    
        float pegSpacingX = 120.0f; // Increased spacing for gaps
        float pegSpacingY = 120.0f; // Increased vertical spacing
        float startX = windowWidth / 2.0f;
        float startY = 150.0f;
        int numRows = 8;
        
        for (int row = 0; row < numRows; row++) {
            int pegsInRow = row + 3; // Start with 3 pegs, increase by 1 each row
            float rowStartX = startX - (pegsInRow - 1) * pegSpacingX / 2.0f;
            
            for (int col = 0; col < pegsInRow; col++) {
                float pegX = rowStartX + col * pegSpacingX;
                float pegY = startY + row * pegSpacingY;
                
                Entity* peg = serverEntityManager.createEntity(
                    {pegX, pegY}, {0.6f, 0.6f}, pegTextureID_); // Smaller pegs for better gaps
                
                if (peg) {
                    auto *pData = peg->getComponent<PhysicsData>();
                    auto *gData = peg->getComponent<GraphicsData>();
                    peg->setPhysicsApplied(false);
                    peg->setGravityApplied(false);
                    gData->textureID = pegTextureID_;
                    gData->scaling = {0.6f, 0.6f};
                    pegs_.push_back(peg);
                }
            }
        }

    // Initialize fruit texture IDs (server uses IDs 10+ for fruits)
    // Client will map these appropriately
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

    // Server doesn't spawn balls automatically - client handles spawning

    // Clean up balls that have fallen off screen
    fruitBalls_.erase(
        std::remove_if(fruitBalls_.begin(), fruitBalls_.end(),
            [](Entity* ball) {
                if (!ball) return true;
                auto *pData = ball->getComponent<PhysicsData>();
                if (pData && pData->position.y > 820) { // Below screen
                    serverEntityManager.destroyEntity(ball);
                    return true;
                }
                return false;
            }),
        fruitBalls_.end());

    // Update world vertices for all pegs (for collision detection)
    for (auto* peg : pegs_) {
        if (peg) {
            Physics::updateWorldVertices(*peg);
        }
    }

    // Handle ball-peg collisions
    std::vector<Entity*> activeEntities = serverEntityManager.getActiveEntities();
    for (Entity* ball : fruitBalls_) {
        if (!ball) continue;
        
        for (Entity* peg : pegs_) {
            if (!peg) continue;
            
            CollisionInfo info = Physics::checkCollision(*ball, *peg);
            if (info.colliding) {
                auto *ballPData = ball->getComponent<PhysicsData>();
                if (ballPData) {
                    // Reflect velocity along the collision normal
                    SDL_FPoint normal = info.normal;
                    float dot = ballPData->velocity.direction.x * normal.x +
                               ballPData->velocity.direction.y * normal.y;
                    
                    // Apply bounce with some energy loss (damping)
                    float bounceDamping = 0.7f;
                    ballPData->velocity.direction.x -= 2.0f * dot * normal.x * bounceDamping;
                    ballPData->velocity.direction.y -= 2.0f * dot * normal.y * bounceDamping;
                    
                    // Add some randomness to make it more interesting
                    ballPData->velocity.direction.x += (rand() % 40 - 20) * 0.1f;
                }
            }
        }
    }
}
