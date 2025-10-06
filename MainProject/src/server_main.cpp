#include "Server_Files/GameServer.h"
#include "debug_system.h"
#include "entity.h"
#include "physics.h"
#include <chrono>
#include <iostream>
#include <thread>

// class GameServer {
//   public:
//     GameServer() : running_(false) {}
//
//     ~GameServer() {
//         DEBUG_LOG("GameServer", "Destructor called");
//         stop();
//         DEBUG_LOG("GameServer", "Destructor completed");
//     }
//
//     bool initialize() {
//
//
//         int pullPort = 5555;
//         int pubPort = 5556;
//
//         if (!networkManager.initializeServer(pullPort, pubPort)) {
//             std::cerr << "Failed to initialize network manager on ports "
//                       << pullPort << "/" << pubPort << std::endl;
//             std::cerr << "Trying alternative ports..." << std::endl;
//
//             pullPort = 5557;
//             pubPort = 5558;
//
//             if (!networkManager.initializeServer(pullPort, pubPort)) {
//                 std::cerr << "Failed to initialize network manager on "
//                              "alternative ports "
//                           << pullPort << "/" << pubPort << std::endl;
//                 std::cerr << "Please check if another server is running or
//                 try "
//                              "different ports"
//                           << std::endl;
//                 return false;
//             }
//         }
//
//         brickTextureID_ =
//         entityManager.loadTexture(windowManager.getRenderer(),
//                                            "../media/brick.png", 1);
//
//         Server_Object_Manager::createStaticPlatforms(brickTextureID_);
//
//         Server_Object_Manager::createMovingPlatform(brickTextureID_);
//
//         running_ = true;
//         std::cout << "Game server initialized successfully" << std::endl;
//         return true;
//     }
//
//     void run() {
//         auto lastUpdate = std::chrono::steady_clock::now();
//
//         while (running_) {
//             auto now = std::chrono::steady_clock::now();
//             float dt = std::chrono::duration<float>(now -
//             lastUpdate).count(); dt = std::min(dt, 0.25f);
//
//             networkManager.serverPollIncoming(/*maxMessages=*/256);
//
//             updateGame(dt);
//
//             networkManager.broadcastStateUpdate();
//
//             lastUpdate = now;
//             std::this_thread::sleep_for(std::chrono::milliseconds(16));
//         }
//     }
//
//     void stop() {
//         running_ = false;
//     }
//
//   private:
//     std::atomic<bool> running_;
//     int brickTextureID_;
//
//     EntityID movingPlatformID_;
//     Entity *movingPlatform_ = nullptr;
//     bool moveRight_ = true;
//     const int leftLimit_ = 400;
//     const int rightLimit_ = 1200;
//
//     void updateGame(float dt) {
//         EntityManager &entityManager = EntityManager::getInstance();
//
//         if (movingPlatform_) {
//             if (moveRight_ &&
//                 movingPlatform_->position->x + 100 >= rightLimit_) {
//                 movingPlatform_->position->x -= 2.0f;
//                 moveRight_ = false;
//             } else if (!moveRight_ &&
//                        movingPlatform_->position->x <= leftLimit_) {
//                 movingPlatform_->position->x += 2.0f;
//                 moveRight_ = true;
//             }
//
//             if (moveRight_) {
//                 movingPlatform_->position->x += 2.0f;
//             } else {
//                 movingPlatform_->position->x -= 2.0f;
//             }
//
//             EntityData entityData = {
//                 EntityID(movingPlatformID_.index,
//                 movingPlatformID_.generation), *movingPlatform_->position,
//                 movingPlatform_->velocity->direction, true, -1};
//             networkManager.updateEntity(entityData);
//         }
//
//         std::vector<EntityID> activeEntities =
//             entityManager.getActiveEntities();
//         for (EntityID entityID : activeEntities) {
//             Entity *entity = entityManager.getEntity(entityID);
//             if (entity && entity->physicsApplied) {
//                 Physics::applyGravity(*entity);
//             }
//         }
//
//         std::vector<Pair> contacts;
//         for (EntityID baseID : activeEntities) {
//             for (EntityID checkingID : activeEntities) {
//                 if (baseID == checkingID)
//                     continue;
//
//                 Entity *baseEntity = entityManager.getEntity(baseID);
//                 Entity *checkingEntity = entityManager.getEntity(checkingID);
//
//                 if (!baseEntity || !checkingEntity)
//                     continue;
//                 if (!baseEntity->physicsApplied)
//                     continue;
//
//                 CollisionInfo collisionInfo =
//                     Physics::checkCollision(*baseEntity, *checkingEntity);
//                 if (collisionInfo.colliding) {
//                     contacts.push_back(
//                         {baseEntity, checkingEntity, collisionInfo});
//                 }
//             }
//         }
//
//         for (const Pair &c : contacts) {
//             if (!c.A->physicsApplied && !c.B->physicsApplied)
//                 continue;
//             Physics::resolveCollision(*c.A, *c.B, c.M);
//             Physics::positionalCorrection(*c.A, *c.B, c.M);
//         }
//
//         entityManager.updateEntities(dt);
//     }
//
//     void broadcastGameState() {
//         ServerState state;
//         state.entities = networkManager.getAllEntities();
//         state.timestamp =
//             std::chrono::duration_cast<std::chrono::milliseconds>(
//                 std::chrono::system_clock::now().time_since_epoch())
//                 .count();
//
//         networkManager.broadcastStateUpdate();
//     }
// };

int main() {
    // Initialize debug system first
    DebugSystem::initialize();
    INFO_LOG("ServerMain", "Starting game server");

    // ENTRY POINT
    try {
        // START THE SERVER
        GameServer server;
        if (!server.initialize()) {
            ERROR_LOG("ServerMain", "Failed to initialize server");
            return 1;
        }

        // EXECUTE SERVER
        INFO_LOG("ServerMain", "Server running. Press Ctrl+C to stop.");
        server.run();
        server.stop();
        INFO_LOG("ServerMain", "Server stopped.");

        // Explicit cleanup before exit
        DEBUG_LOG("ServerMain", "Starting cleanup sequence");
        DebugSystem::printMemoryStats();
        DebugSystem::shutdown();

        return 0;
    } catch (const std::exception &e) {
        CRITICAL_LOG("ServerMain", "Server error: " + std::string(e.what()));
        return 1;
    } catch (...) {
        CRITICAL_LOG("ServerMain", "Unknown exception in server main");
        return 1;
    }
}
