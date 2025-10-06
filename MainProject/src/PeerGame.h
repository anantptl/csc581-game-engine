/**
 * @file PeerGame.h
 * @brief Declares the `PeerGame` implementation of `IGame` for P2P mode.
 */
#pragma once
#include "IGame.h"
#include "entity_id.h"
#include <SDL3/SDL.h>
#include <chrono>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "network_manager.h"

class PeerGame : public IGame {
  public:
    void firstWord() override;
    int init() override;
    void update(float dtSeconds) override;
    void fixedUpdate(float dtSeconds) override;
    void render() override;
    void end() override;

    void applyServerState(const ServerState &state);

    Entity *createLocalEntity(const EntityData &entityData) const;

    // Getter for catID (needed for networking)
    EntityID getCatID() const { return catID; }

  private:
    int clientId_ = -1;
    u_int64_t lastStateUpdate_ = 0;
    std::unordered_map<uint64_t, EntityID> sid2lid_;
    std::unordered_map<uint64_t, EntityID> lid2sid_;
    std::unordered_set<uint64_t> liveServerKeys;

    EntityID myLocalId_, myServerId_;

    std::vector<EntityID> spawnedEntities;
    std::chrono::steady_clock::time_point lastTime;
    std::chrono::steady_clock::time_point currentTime;
    float deltaTime;

    std::chrono::milliseconds spawnDebounceDelay{200};
    std::chrono::milliseconds constantScaleDebounceDelay{200};
    EntityID myEntityId_;

    int brickTextureID_;
    int spriteTextureID_;

    bool requestedInitialCreate_ = false;
    OrderedPair initialSpawn_ = {300.0f, 100.0f}; // pick a sensible start

    bool networkConnected_ = true;
    bool running = true;

    std::chrono::steady_clock::time_point lastSpawnTime;
    Uint32 lastScaleTime;
    Uint32 lastConstantScaleTime;

    const int leftLimit = 400;
    const int rightLimit = 1200;
    bool moveRight = true;

    Entity *movingPlatform;
    EntityID movingPlatformID;
    EntityID catID;
    NetworkManager networkManager_;
};
