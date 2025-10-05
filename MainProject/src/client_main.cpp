#include "Engine.h"
#include "Game.h"
#include "debug_system.h"
#include "network_manager.h"
#include <iostream>
#include <memory>
#include <chrono>
#include <unordered_map>

#include "NetworkedGame.h"

// static inline uint64_t pack(const EntityID& id) {
//     return (uint64_t)id.index | ((uint64_t)id.generation << 32);
// }
//
// std::unordered_map<uint64_t, EntityID> sid2lid_;
// std::unordered_map<uint64_t, EntityID> lid2sid_;

// track both the local & server IDs for "my" player
// EntityID myLocalId_;   // used with client EntityPool / input & rendering
// EntityID myServerId_;  // used in NetEntitySnapshot to the server

// #if defined(__linux__) || defined(__APPLE__)
//   #include <unistd.h> // getpid
// #endif



// class NetworkedGame : public TheGame {
//   public:
//     NetworkedGame() : clientId_(-1), lastStateUpdate_(0), myEntityId_() {}
//
//     ~NetworkedGame() {
//         DEBUG_LOG("NetworkedGame", "Destructor called");
//         // Ensure network manager cleanup happens first
//         networkManager_.stopClient();
//         DEBUG_LOG("NetworkedGame", "Destructor completed");
//     }
//
//     void firstWord() override {
//         TheGame::firstWord();
//
//         clientId_ = generateClientId();
//         // One and only one init call; do not call runClient() after this:
//
//         // client_main.cpp (inside NetworkedGame::firstWord after you set clientId_)
//         if (!networkManager_.initializeClient("localhost", 5555, 5556, clientId_)) {
//             // (optional) try alt ports with the same clientId_
//             if (!networkManager_.initializeClient("localhost", 5557, 5558, clientId_)) {
//                 std::cerr << "Failed to initialize network\n";
//                 return;
//             }
//         }
//
//         // IMPORTANT: start the client thread once
//         networkManager_.runClient();
//
//
//         std::cout << "Connected to server as client ID: " << clientId_
//                   << std::endl;
//     }
//
//     int init() override {
//         int result = TheGame::init();
//         if (result != 0)
//             return result;
//
//         spriteTextureID_ =
//             entityManager.loadTexture(windowManager.getRenderer(),
//                                       "../media/darkworld_enemy_nyx_awake.png", 8);
//
//         return 0;
//     }
//
//     bool requestedInitialCreate_ = false;
//     OrderedPair initialSpawn_ = { 300.0f, 100.0f }; // pick a sensible start
//
//     void update(float dtSeconds) override {
//         TheGame::update(dtSeconds);
//
//         if (!requestedInitialCreate_) {
//             requestedInitialCreate_ = true;
//             NetCreate c{};
//             c.clientId  = clientId_;
//             c.posX      = initialSpawn_.x;
//             c.posY      = initialSpawn_.y;
//             c.scaleX    = 1.0f;
//             c.scaleY    = 1.0f;
//             c.textureId = spriteTextureID_;
//             networkManager_.queueCreate(c);
//         }
//
//         inputHandler inputManager;
//         if (inputManager.keyPressed(SPAWN) && myEntityId_.isValid()) {
//             Entity *myEntity = entityManager.getEntity(myEntityId_);
//             if (myEntity) {
//                 OrderedPair spawnPos = {myEntity->position->x,
//                                         myEntity->position->y - 100.0f};
//                 NetCreate create{};
//                 create.clientId = clientId_;
//                 create.posX     = spawnPos.x;
//                 create.posY     = spawnPos.y;
//                 create.scaleX   = 1.0f;
//                 create.scaleY   = 1.0f;
//                 create.textureId = spriteTextureID_;
//
//                 networkManager_.queueCreate(create);
//
//             }
//         }
//
//         if (clientId_ != -1 && myLocalId_.isValid() && myServerId_.isValid()) {
//             Entity* me = entityManager.getEntity(myLocalId_);
//             if (me) {
//                 NetEntitySnapshot snap{};
//                 snap.clientId = clientId_;
//                 snap.id   = myServerId_; // IMPORTANT: server ID, not local ID
//                 snap.posX = me->position->x;
//                 snap.posY = me->position->y;
//                 snap.velX = me->velocity->direction.x;
//                 snap.velY = me->velocity->direction.y;
//
//                 std::vector<NetEntitySnapshot> batch{snap};
//                 networkManager_.queueMoveBatch(batch);
//             }
//         }
//
//
//         ServerState serverState;
//         if (networkManager_.receiveStateUpdate(serverState)) {
//             applyServerState(serverState);
//         }
//     }
//
//     void render() override { TheGame::render(); }
//
//   private:
//     NetworkManager networkManager_;
//     int clientId_;
//     uint64_t lastStateUpdate_;
//     EntityID myEntityId_;
//     int spriteTextureID_;
//
//     void applyServerState(const ServerState& state) {
//         if (state.timestamp <= lastStateUpdate_) return;
//         lastStateUpdate_ = state.timestamp;
//
//         for (const EntityData& ed : state.entities) {
//             const uint64_t skey = pack(ed.entityid);
//
//             EntityID localId;
//             Entity*  entity = nullptr;
//
//             auto it = sid2lid_.find(skey);
//             if (it != sid2lid_.end()) {
//                 localId = it->second;
//                 entity = entityManager.getEntity(localId);
//             }
//
//             if (!entity) {
//                 // create a local replica and bind the mapping
//                 localId = entityManager.createEntity(ed.position, {1.0f, 1.0f},
//                                 ed.textureid >= 0 ? ed.textureid : spriteTextureID_,
//                                 /*clientId*/ -1); // replica: server-owned
//                 entity = entityManager.getEntity(localId);
//                 sid2lid_[skey] = localId;
//                 lid2sid_[pack(localId)] = ed.entityid;
//
//                 // if this is "my" server-owned player, capture both IDs
//                 if (ed.clientId == clientId_ && !myLocalId_.isValid()) {
//                     myLocalId_  = localId;
//                     myServerId_ = ed.entityid;
//                     std::cout << "Bound my localId=" << myLocalId_.index
//                               << " to serverId=" << myServerId_.index << "\n";
//                 }
//             }
//
//             if (!entity) continue;
//
//             // For my entity: don't stomp position; do light reconciliation if desired
//             if (ed.clientId == clientId_) {
//                 // optional reconciliation if drift is large:
//                 // float dx = entity->position->x - ed.position.x; etc.
//                 entity->velocity->direction.x = ed.velocity.x;
//                 entity->velocity->direction.y = ed.velocity.y;
//             } else {
//                 // For others: authoritative server transform
//                 entity->position->x = ed.position.x;
//                 entity->position->y = ed.position.y;
//                 entity->velocity->direction.x = ed.velocity.x;
//                 entity->velocity->direction.y = ed.velocity.y;
//             }
//         }
//     }
//
//
//     Entity *createLocalEntity(const EntityData &entityData) {
//         EntityID localId = entityManager.createEntity(
//             entityData.position, {1.0f,1.0f},
//             entityData.textureid >= 0 ? entityData.textureid : spriteTextureID_, -1);
//
//
//         Entity *entity = entityManager.getEntity(localId);
//         if (entity) {
//             entity->setPhysicsApplied(true);
//             entity->setGravityApplied(true);
//             entity->currentFrame = 0;
//
//             entity->position->x = entityData.position.x;
//             entity->position->y = entityData.position.y;
//             entity->velocity->direction.x = entityData.velocity.x;
//             entity->velocity->direction.y = entityData.velocity.y;
//
//             std::cout << "Created local entity for server entity ID: "
//                       << entityData.entityid.index << std::endl;
//         }
//
//         return entity;
//     }
// };

int main(int argc, char *argv[]) {
    // Initialize debug system first
    DebugSystem::initialize();
    INFO_LOG("ClientMain", "Starting networked game client");

#if defined(__linux__)
    setenv("SDL_VIDEODRIVER", "x11", 1);
#endif

    try {
        auto game = std::make_unique<NetworkedGame>();
        Engine engine(std::move(game));

        INFO_LOG(
            "ClientMain",
            "Running client engine with targetFps=120.0, maxRunSeconds=300.0");
        int result = engine.run(/*targetFps=*/120.0, /*maxRunSeconds=*/300.0);

        INFO_LOG("ClientMain", "Client engine finished with result: " +
                                   std::to_string(result));

        // Explicit cleanup before exit
        DEBUG_LOG("ClientMain", "Starting cleanup sequence");
        DebugSystem::printMemoryStats();
        DebugSystem::shutdown();

        return result;
    } catch (const std::exception &e) {
        CRITICAL_LOG("ClientMain",
                     "Exception in client main: " + std::string(e.what()));
        return 1;
    } catch (...) {
        CRITICAL_LOG("ClientMain", "Unknown exception in client main");
        return 1;
    }
}
