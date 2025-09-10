#pragma once

struct IGame {

    /**
     * @brief Constructor
     */
    virtual ~IGame();

    /**
     * @brief Called before everything else intializes
     */
    virtual void firstWord() = 0;

    /**
     * @brief Called once before first loop
     */
    virtual int init() = 0;

    /**
     * @brief Called once per frame, dtSeconds is the time since last call to
     * help with interpolation done on the game side
     */
    virtual void update(float dtSeconds) = 0;

    /**
     * @brief Called at a fixed interval (60 fps)
     */
    virtual void fixedUpdate(float fixedDeltaTime) = 0;

    /**
     * @brief All render/drawing calls be placed here.
     */
    virtual void render() {}

    /**
     * @brief Perhaps have an AI loop
     */
};

inline IGame::~IGame() = default; // anchors the vtable