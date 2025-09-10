#pragma once
#include <SDL3/SDL.h>
#include "structs.h"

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
    static Config& getInstance();

    /** @brief Deleted copy constructor to enforce singleton pattern */
    Config(const Config&) = delete;
    
    /** @brief Deleted assignment operator to enforce singleton pattern */
    Config& operator=(const Config&) = delete;

    void setWindowSize(GridPair size) {
        windowWidth = size.x;
        windowHeight = size.y;
    }

    void setScaleFactor(float scale) { scaleFactor = scale; }
    void setMaxEntities(int max) { maxEntities = max; }
    void setMaxTextures(int max) { maxTextures = max; }
    void setGravityWeight(int weight) { gravityWeight = weight; }

    GridPair getWindowSize() const { return {windowWidth, windowHeight}; }
    float getScaleFactor() const { return scaleFactor; }
    int getMaxEntities() const { return maxEntities; }
    int getMaxTextures() const { return maxTextures; }
    int getGravityWeight() const { return gravityWeight; }

private:
    /** @brief Private constructor to enforce singleton pattern */
    Config();

    /** @brief Private destructor to enforce singleton pattern */
    ~Config();

    int windowWidth = 1920;
    int windowHeight = 1080;
    float scaleFactor = 1.0f;
    int maxEntities = 10000;
    int maxTextures = 100;
    int gravityWeight = 500; // pixels per second squared

};