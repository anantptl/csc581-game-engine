#include "Engine.h"
#include "Game.h"
#include "debug_system.h"
#include "network_manager.h"
#include <SDL3/SDL.h>
#include <cstdlib>
#include <iostream>
#include <memory>

class NetworkedGame : public TheGame {
  public:
    NetworkedGame() : clientId_(-1), lastStateUpdate_(0), myEntityId_() {}

    ~NetworkedGame() {
        DEBUG_LOG("NetworkedGame", "Destructor called");
        // Ensure network manager cleanup happens first
        networkManager_.stopClient();
        DEBUG_LOG("NetworkedGame", "Destructor completed");
    }

    void firstWord() override {
        TheGame::firstWord();

        if (!networkManager_.initializeClient("localhost", 5555, 5556)) {
            std::cerr << "Failed to connect to server on ports 5555/5556"
                      << std::endl;
            std::cerr << "Trying alternative ports..." << std::endl;

            if (!networkManager_.initializeClient("localhost", 5557, 5558)) {
                std::cerr << "Failed to initialize network manager on "
                             "alternative ports"
                          << std::endl;
                return;
            }
        }

        clientId_ = rand(); // or passed from command line / config
        networkManager_.initializeClient("localhost", 5555, 5556, clientId_);
        if (clientId_ == -1) {
            std::cerr << "Failed to register with server" << std::endl;
            return;
        }

        networkManager_.runClient();

        std::cout << "Connected to server as client ID: " << clientId_
                  << std::endl;
    }

    int init() override {
        int result = TheGame::init();
        if (result != 0)
            return result;

        spriteTextureID_ =
            entityManager.loadTexture(windowManager.getRenderer(),
                                      "../media/darkworld_enemy_nyx_awake.png", 8);

        return 0;
    }

    bool requestedInitialCreate_ = false;
    OrderedPair initialSpawn_ = { 300.0f, 100.0f }; // pick a sensible start

    void update(float dtSeconds) override {
        TheGame::update(dtSeconds);

        if (!requestedInitialCreate_) {
            requestedInitialCreate_ = true;
            NetCreate c{};
            c.clientId  = clientId_;
            c.posX      = initialSpawn_.x;
            c.posY      = initialSpawn_.y;
            c.scaleX    = 1.0f;
            c.scaleY    = 1.0f;
            c.textureId = spriteTextureID_;
            networkManager_.queueCreate(c);
        }

        inputHandler inputManager;
        if (inputManager.keyPressed(SPAWN) && myEntityId_.isValid()) {
            Entity *myEntity = entityManager.getEntity(myEntityId_);
            if (myEntity) {
                OrderedPair spawnPos = {myEntity->position->x,
                                        myEntity->position->y - 100.0f};
                NetCreate create{};
                create.clientId = clientId_;
                create.posX     = spawnPos.x;
                create.posY     = spawnPos.y;
                create.scaleX   = 1.0f;
                create.scaleY   = 1.0f;
                create.textureId = spriteTextureID_;

                networkManager_.queueCreate(create);

            }
        }

        if (clientId_ != -1 && myEntityId_.isValid()) {
            Entity *catEntity = entityManager.getEntity(myEntityId_);
            if (catEntity) {
                NetEntitySnapshot snap{};
                snap.clientId = clientId_;
                snap.id = myEntityId_;
                snap.posX     = catEntity->position->x;
                snap.posY     = catEntity->position->y;
                snap.velX     = catEntity->velocity->direction.x;
                snap.velY     = catEntity->velocity->direction.y;

                std::vector<NetEntitySnapshot> batch{snap};
                networkManager_.queueMoveBatch(batch);

            }
        }

        ServerState serverState;
        if (networkManager_.receiveStateUpdate(serverState)) {
            applyServerState(serverState);
        }
    }

    void render() override { TheGame::render(); }

  private:
    NetworkManager networkManager_;
    int clientId_;
    uint64_t lastStateUpdate_;
    EntityID myEntityId_;
    int spriteTextureID_;

    void applyServerState(const ServerState &state) {
        if (state.timestamp <= lastStateUpdate_) {
            return;
        }
        lastStateUpdate_ = state.timestamp;

        for (const EntityData &entityData : state.entities) {
            Entity *localEntity = entityManager.getEntity(entityData.entityid);

            if (!localEntity) {
                localEntity = createLocalEntity(entityData);
                if (!localEntity) {
                    std::cerr << "Failed to create local entity for ID: "
                              << entityData.entityid.index << std::endl;
                    continue;
                }
            }

            if (entityData.clientId == clientId_) {
                if (!myEntityId_.isValid()) {
                    myEntityId_ = entityData.entityid;
                    std::cout
                        << "Assigned my entity ID: " << entityData.entityid.index
                        << std::endl;
                }
                localEntity->velocity->direction.x = entityData.velocity.x;
                localEntity->velocity->direction.y = entityData.velocity.y;
            } else {
                localEntity->position->x = entityData.position.x;
                localEntity->position->y = entityData.position.y;
                localEntity->velocity->direction.x = entityData.velocity.x;
                localEntity->velocity->direction.y = entityData.velocity.y;
            }
        }
    }

    Entity *createLocalEntity(const EntityData &entityData) {
        EntityID localId = entityManager.createEntity(
            entityData.position, {1.0f,1.0f},
            entityData.textureid >= 0 ? entityData.textureid : spriteTextureID_, 8);


        Entity *entity = entityManager.getEntity(localId);
        if (entity) {
            entity->setPhysicsApplied(true);
            entity->setGravityApplied(true);
            entity->currentFrame = 0;

            entity->position->x = entityData.position.x;
            entity->position->y = entityData.position.y;
            entity->velocity->direction.x = entityData.velocity.x;
            entity->velocity->direction.y = entityData.velocity.y;

            std::cout << "Created local entity for server entity ID: "
                      << entityData.entityid.index << std::endl;
        }

        return entity;
    }
};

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
