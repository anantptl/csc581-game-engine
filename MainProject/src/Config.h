#pragma once
#include "structs.h"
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

    void setWindowSize(GridPair size) { windowSize = size; }

    void setMaxEntities(int max) { maxEntities = max; }
    void setMaxTextures(int max) { maxTextures = max; }
    void setGravityWeight(int weight) { gravityWeight = weight; }
    void setBackgroundColor(Color color) { backgroundColor = color; }

    GridPair getWindowSize() const { return windowSize; }
    int getMaxEntities() const { return maxEntities; }
    int getMaxTextures() const { return maxTextures; }
    int getGravityWeight() const { return gravityWeight; }
    Color getBackgroundColor() const { return backgroundColor; }

  private:
    /** @brief Private constructor to enforce singleton pattern */
    Config();

    /** @brief Private destructor to enforce singleton pattern */
    ~Config();

    GridPair windowSize = {0, 0};
    int maxEntities = 10000;
    int maxTextures = 100;
    int gravityWeight = 500;                  // pixels per second squared
    Color backgroundColor = {0, 0, 255, 255}; // Default blue background
};