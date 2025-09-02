#pragma once
#include "IGame.h"

class TheGame : public IGame {
public:
    void init() override;
    void update(float dtSeconds) override;
    void fixedUpdate(float dtSeconds) override;
    void render() override;

//demo vars
private:
    float x_ = 0.0f;   // position
    float vx_ = 3.0f;  // units/second
};
