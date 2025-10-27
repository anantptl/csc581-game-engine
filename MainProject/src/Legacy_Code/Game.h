// this file was created with minor AI Assistance

#pragma once
#include "../IGame.h"
#include "../entity.h"
#include "../entity_id.h"
#include <SDL3/SDL.h>
#include <chrono>
#include <cstddef>
#include <vector>

/**
 * The primary game implementation that drives initialization, updates,
 * fixed-timestep simulation, and rendering. Implements the IGame interface
 * to integrate with the engine loop.
 */
class TheGame : public IGame {
  public:
    /**
     * Print or otherwise surface the first word/banner for the game.
     * Intended for early boot diagnostics or user feedback.
     */
    void firstWord() override;

    /**
     * Initialize the game state, resources, and entities.
     * @return int 0 on success, non-zero on failure.
     */
    int init() override;

    /**
     * Per-frame update using a variable timestep.
     * @param dtSeconds Time since last frame in seconds.
     */
    void update(float dtSeconds) override;

    /**
     * Fixed-step update for deterministic simulation (e.g., physics).
     * @param dtSeconds Fixed timestep duration in seconds.
     */
    void fixedUpdate(float dtSeconds) override;

    /**
     * Render the current game state to the active render target.
     */
    void render() override;

    /**
     * Clean up resources and end the game.
     */
    void end() override;

    /**
     * Get the entity ID for the player character ("cat").
     * Useful for networking/replication logic.
     * @return EntityID Stable identifier of the cat entity.
     */
    EntityID getCatID() const { return catID; }

  private:
    /**
     * IDs of entities spawned by gameplay systems during runtime.
     */
    std::vector<EntityID> spawnedEntities;

    /**
     * Wall-clock time at the end of the previous frame.
     */
    std::chrono::steady_clock::time_point lastTime;

    /**
     * Wall-clock time at the start of the current frame.
     */
    std::chrono::steady_clock::time_point currentTime;

    /**
     * Variable timestep value computed each frame (in seconds).
     */
    float deltaTime;

    /**
     * Minimum delay between successive spawn actions to prevent spamming.
     */
    std::chrono::milliseconds spawnDebounceDelay{200};

    /**
     * Minimum delay between successive constant-scale actions.
     */
    std::chrono::milliseconds constantScaleDebounceDelay{200};

    /**
     * Texture handle/index for the brick sprite.
     */
    int brickTextureID;

    /**
     * Texture handle/index for the main sprite sheet.
     */
    int spriteTextureID;

    /**
     * Master run flag toggled to stop the main loop.
     */
    bool running = true;

    /**
     * Timestamp of the last successful spawn action.
     */
    std::chrono::steady_clock::time_point lastSpawnTime;

    /**
     * Timestamp (SDL ticks) of the last scale event.
     */
    Uint32 lastScaleTime;

    /**
     * Timestamp (SDL ticks) of the last constant scale event.
     */
    Uint32 lastConstantScaleTime;

    /**
     * Horizontal movement clamp: left boundary in world/screen units.
     */
    const int leftLimit = 400;

    /**
     * Horizontal movement clamp: right boundary in world/screen units.
     */
    const int rightLimit = 1200;

    /**
     * Direction flag for oscillating movement along X.
     */
    bool moveRight = true;

    /**
     * Pointer to the moving platform entity instance.
     */
    Entity *movingPlatform;

    /**
     * ID of the moving platform entity.
     */
    EntityID movingPlatformID;

    /**
     * ID of the player character ("cat").
     */
    EntityID catID;
};