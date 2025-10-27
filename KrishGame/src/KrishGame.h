#pragma once
#include "IGame.h"
#include "entity.h"
#include "entity_id.h"
#include "physics.h"
#include <chrono>
#include <vector>

/**
 * @class KrishGame
 * @brief Krish's custom game implementation using the game engine
 *
 * This class implements the IGame interface to create Krish's own game.
 * The engine will call init(), update(), fixedUpdate(), and render()
 * methods to run the game logic.
 */
class KrishGame : public IGame {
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
    // Textures
    int brickTextureID = -1;
    int spriteTextureID = -1;
    int checkpointTextureID = -1;

    // Entities
    EntityID movingPlatformID;
    Entity *movingPlatform = nullptr;
    std::vector<EntityID> spawnedEntities;
    EntityID playerID;
    EntityID checkpointID;
    EntityID lastStaticPlatformID;

    // Timing
    std::chrono::steady_clock::time_point currentTime;
    std::chrono::steady_clock::time_point lastTime;
    float deltaTime = 0.0f;

    // Scaling debounce
    std::chrono::steady_clock::time_point lastSpawnTime;
    std::chrono::milliseconds spawnDebounceDelay{200};
    std::chrono::steady_clock::time_point lastScaleTime;
    std::chrono::steady_clock::time_point lastConstantScaleTime;

    // Moving platform bounds
    float leftLimit = 100.0f;
    float rightLimit = 900.0f;
    bool moveRight = true;

    // Uses global job system (no member needed)
};
