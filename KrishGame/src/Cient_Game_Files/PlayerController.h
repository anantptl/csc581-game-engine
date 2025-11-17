//
// Created by eh396 on 11/16/25.
//

#pragma once
#include "../NetworkedGame.h"
#include "EventSystem/EventHandler.h"

class PlayerController : public EventHandler {
  public:
    Engine *engine;
    Entity *player;

    void onEvent(const Event &event) override;
};
