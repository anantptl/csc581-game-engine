//
// Created by eh396 on 11/16/25.
//

#pragma once
#include "../EventSystem/EventHandler.h"
#include "../game2_engine_files/SlipNSlide.h"

class PlayerController : public EventHandler {
public:
    Engine* engine;
    Entity* player;
    SlipNSlide* game;

    int pressedCounter = 0;

    void onEvent(const Event &event) override;
};
