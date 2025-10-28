#pragma once
#include "../MainProject/src/PeerGame.h"
#include "../MainProject/src/entity_id.h"
#include <chrono>

/**
 * @class KrishGame
 * @brief Krish's custom P2P game implementation using the game engine
 *
 * This class implements the PeerGame interface to create Krish's own P2P
 * networked game. The engine will call init(), update(), fixedUpdate(), and
 * render() methods to run the game logic with P2P networking capabilities.
 */
class KrishGame : public PeerGame {
  public:
    /**
     * @brief Early banner/config hook called before engine initialization
     */
    void firstWord() override;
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
    // KrishGame-specific textures (in addition to PeerGame textures)
    int checkpointTextureID = -1;

    // KrishGame-specific entities (in addition to PeerGame entities)
    EntityID checkpointID;
    EntityID lastStaticPlatformID;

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
