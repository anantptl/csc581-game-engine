#pragma once

struct IGame {

    //constructor
    virtual ~IGame();

    // Called once before first loop
    virtual int init() = 0;

    // Called once per frame, dtSeconds is the time since last call to help with interpolation
    // done on the game side
    virtual void update(float dtSeconds) = 0;

    // Called at a fixed interval (60 fps)
    virtual void fixedUpdate(float fixedDeltaTime) = 0;

    // all render/drawing calls be placed here.
    virtual void render() {}

    // perhaps have an AI loop
};

inline IGame::~IGame() = default;   // anchors the vtable