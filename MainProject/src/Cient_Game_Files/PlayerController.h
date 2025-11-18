//
// Created by eh396 on 11/16/25.
//

#pragma once
#include "../EventSystem/EventHandler.h"
#include "../Client_Files/NetworkedGame.h"

class PlayerController : public EventHandler {
public:
    Engine* engine;
    Entity* player;
    NetworkedGame* game;

    void onEvent(const Event &event) override;
};
