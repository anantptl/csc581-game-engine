#pragma once
#include "../MainProject/src/Client_Files/NetworkedGame.h"
#include "../MainProject/src/entity_id.h"
#include <chrono>

class Engine;

/**
 * @class KrishGame
 * @brief Krish's custom client-server game implementation using the game engine
 *
 * This class extends NetworkedGame to create Krish's own client-server
 * networked game. The engine will call init(), update(), fixedUpdate(), and
 * render() methods to run the game logic with client-server networking capabilities.
 */
class KrishGame : public NetworkedGame {
  public:
    /**
     * @brief Early banner/config hook called before engine initialization
     */
    void firstWord(Engine* engine) override;
    /**
     * @brief Initialize your game - called once at startup
     * @return 0 on success, non-zero on failure
     *
     * Load textures, create initial entities, set up game state
     */
    int init() override;

    /**
     * @brief Update game logic - called every frame
     * @param dtSeconds Time elapsed since last frame in seconds
     *
     * Handle input, update game state, manage entities
     */
    void update(float dtSeconds) override;

    /**
     * @brief Fixed timestep update - called at 60 FPS
     * @param fixedDeltaTime Fixed timestep (1/60 second)
     *
     * Physics updates, collision detection, etc.
     */
    void fixedUpdate(float fixedDeltaTime) override;

    /**
     * @brief Render custom graphics - called every frame
     *
     * Any custom rendering beyond the entity system
     */
    void render() override;

  private:
    // KrishGame-specific textures (in addition to NetworkedGame textures)
    int checkpointTextureID = -1;

    // KrishGame-specific entities (in addition to NetworkedGame entities)
    EntityID checkpointID;
    EntityID lastStaticPlatformID;
    
    // Store player entity pointer for easy access (since cat is private in NetworkedGame)
    Entity* playerEntity_ = nullptr;

    // Spawn points, death zones, and boundaries
    std::vector<EntityID> spawnPoints;
    std::vector<EntityID> deathZones;
    std::vector<EntityID> sideScrollBoundaries;
    EntityID currentSpawnPoint;

    // KrishGame-specific timing (in addition to PeerGame timing)
    std::chrono::steady_clock::time_point currentTime;
    std::chrono::steady_clock::time_point lastTime;
    float deltaTime = 0.0f;

    // KrishGame-specific scaling debounce (in addition to PeerGame debounce)
    std::chrono::steady_clock::time_point lastScaleTime;
    std::chrono::steady_clock::time_point lastConstantScaleTime;

    // Moving platform bounds (KrishGame-specific)
    float leftLimit = 100.0f;
    float rightLimit = 900.0f;
    bool moveRight = true;

    // KrishGame-specific methods
    void setupKrishGameEntities();
    void updateMovingPlatform();
    void checkWinCondition();
    void setupSpecialZones();
    void checkSpecialZoneCollisions();
    void teleportToSpawnPoint();
};
