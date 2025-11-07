#pragma once
#include "data_structs.h"
#include <SDL3/SDL.h>

/**
 * @class Config
 * @brief Configuration settings for the project setup by the client game
 *
 * The Config class holds various configuration settings for the game,
 * including window dimensions, scaling factors, and other parameters.
 */
class Config {
  public:
    /**
     * @brief Gets the singleton instance of Config
     * @return Reference to the Config instance
     */
    static Config &getInstance();

    /** @brief Deleted copy constructor to enforce singleton pattern */
    Config(const Config &) = delete;

    /** @brief Deleted assignment operator to enforce singleton pattern */
    Config &operator=(const Config &) = delete;

    /**
     * @brief Set the logical window size in grid units.
     *
     * This size is typically used to configure the SDL render logical size or
     * to drive camera/projection calculations for the game.
     *
     * @param size Pair representing width (x) and height (y) in grid
     * cells/pixels.
     */
    void setWindowSize(IntPair size) { windowSize = size; }

    /**
     * @brief Set the maximum number of entities the engine should allow.
     *
     * Use this to cap entity allocations in managers/pools to avoid excessive
     * memory growth.
     *
     * @param max Upper bound for entity count (must be positive).
     */
    void setMaxEntities(int max) { maxEntities = max; }
    /**
     * @brief Set the maximum number of textures that can be loaded/kept
     * resident.
     *
     * This can be used by the texture manager to preallocate or enforce limits
     * on GPU/CPU memory usage.
     *
     * @param max Maximum texture count (must be positive).
     */
    void setMaxTextures(int max) { maxTextures = max; }
    /**
     * @brief Set the gravity acceleration magnitude.
     *
     * The unit is pixels per second squared (px/s^2). Positive values increase
     * downward acceleration when used with conventional screen-space physics.
     *
     * @param weight Gravity acceleration in px/s^2.
     */
    void setGravityWeight(int weight) { gravityWeight = weight; }
    /**
     * @brief Set the default background clear color.
     *
     * @param color RGBA color used for clearing the screen each frame.
     */
    void setBackgroundColor(Color color) { backgroundColor = color; }

    /**
     * @brief Get the configured logical window size.
     * @return Width/height pair in grid cells/pixels.
     */
    IntPair getWindowSize() const { return windowSize; }
    /**
     * @brief Get the configured maximum number of entities.
     * @return Upper bound for entity count.
     */
    int getMaxEntities() const { return maxEntities; }
    /**
     * @brief Get the configured maximum number of textures.
     * @return Upper bound for texture count.
     */
    int getMaxTextures() const { return maxTextures; }
    /**
     * @brief Get the gravity acceleration magnitude.
     * @return Gravity acceleration in pixels per second squared (px/s^2).
     */
    int getGravityWeight() const { return gravityWeight; }
    /**
     * @brief Get the default background clear color.
     * @return RGBA color used for screen clear.
     */
    Color getBackgroundColor() const { return backgroundColor; }

    void setRandomSeed(int seed) { randomSeed = seed; }

    int getRandomSeed() const { return randomSeed; }

  private:
    /** @brief Private constructor to enforce singleton pattern */
    Config();

    /** @brief Private destructor to enforce singleton pattern */
    ~Config();

    /**
     * @brief Logical window size (width, height).
     *
     * Units are grid cells or pixels depending on renderer setup. Defaults to
     * {0, 0} until initialized by the client/game.
     */
    IntPair windowSize = {0, 0};
    /**
     * @brief Upper bound on total entities managed by the engine.
     *
     * Default: 10000.
     */
    int maxEntities = 10000;
    /**
     * @brief Upper bound on textures that may be loaded/retained.
     *
     * Default: 100.
     */
    int maxTextures = 100;
    /**
     * @brief Gravity acceleration magnitude in px/s^2.
     *
     * Default: 500 px/s^2.
     */
    int gravityWeight = 500; // pixels per second squared
    /**
     * @brief Default background clear color (RGBA).
     *
     * Default: opaque blue {0, 0, 255, 255}.
     */
    Color backgroundColor = {0, 0, 255, 255}; // Default blue background

    int randomSeed = 0;
};