//
// Created by eh396 on 11/16/25.
//

#include "PlayerController.h"

#include "Engine.h"
#include "EventSystem/Event.h"
#include "EventSystem/EventTypes.h"

void PlayerController::onEvent(const Event &event) {
    // Movement is handled in NetworkedGame::update() for physics-disabled entities
    // This controller is kept for potential future use or other actions
}
