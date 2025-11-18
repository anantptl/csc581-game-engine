//
// Created by eh396 on 11/16/25.
//

#include "PlayerController.h"

#include "../Engine.h"
#include "../EventSystem/Event.h"
#include "../EventSystem/EventTypes.h"

void PlayerController::onEvent(const Event &event) {
    // for all physics applied objects, apply movement
    // DO NOT BLINDLY USE THIS FOR OBJECT MOVEMENT
    if (event.type() == EventTypes::KEY_PRESSED) {
        float moveSpeed = 200.0f;
        int key = event.getAs<int>("KeyID").value();
        auto* pData = player->getComponent<PhysicsData>();
        switch (key) {
            case ULTRA_BOOST:
                pData->velocity->direction.y = -moveSpeed * 4.0f;
                break;
            case BOOST:
                pData->velocity->direction.y = -moveSpeed * 2.0f;
                break;
            case UP:
                pData->velocity->direction.y = -moveSpeed;
                break;
            case DOWN:
                pData->velocity->direction.y = moveSpeed;
                break;
            case LEFT:
                pData->velocity->direction.x = -moveSpeed;
                break;
            case RIGHT:
                pData->velocity->direction.x = moveSpeed;
                break;
            case START_RECORDING:
                if (game) game->toggleRecording();
                break;
            case REWIND_REPLAY:
                if (game) game->seekReplay(-300);
                break;

            case FAST_FORWARD_REPLAY:
                if (game) game->seekReplay(300);
                break;
        }
    }

    if (event.type() == EventTypes::KEY_RELEASED) {
        int key = event.getAs<int>("KeyID").value();
        switch (key) {
            case LEFT:
            case RIGHT:
                player->getComponent<PhysicsData>()->velocity->direction.x = 0.0f;
                break;
        }
    }
}