//
// Created by eh396 on 11/16/25.
//

#pragma once
#include "../EventSystem/EventHandler.h"
#include "../game1_files/NetworkedGame.h"

class PlayerController : public EventHandler {
public:
    Engine* engine;
    Entity* player;
    NetworkedGame* game;

    void onEvent(const Event &event) override;
};
