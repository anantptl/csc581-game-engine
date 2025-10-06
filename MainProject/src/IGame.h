/**
 * @file IGame.h
 * @brief Declares the `IGame` interface used by the `Engine`.
 */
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
     * @brief called upon destruction
     */
    virtual void end() {}
};

inline IGame::~IGame() = default; // anchors the vtable