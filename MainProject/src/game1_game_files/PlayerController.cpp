//
// Created by eh396 on 11/16/25.
//

#include "PlayerController.h"

#include "../Engine.h"
#include "../EventSystem/Event.h"
#include "../EventSystem/EventTypes.h"

void PlayerController::onEvent(const Event &event) {
    if (event.type() == EventTypes::KEY_PRESSED) {
        float moveSpeed = 200.0f;
        int key = event.getAs<int>("KeyID").value();
        auto* pData = player->getComponent<PhysicsData>();
        switch (key) {
            case LEFT:
                pData->velocity.direction.x += -moveSpeed;
                pressedCounter++;
                break;
            case RIGHT:
                pData->velocity.direction.x += moveSpeed;
                pressedCounter++;
                break;
        }
    }

    if (event.type() == EventTypes::KEY_RELEASED) {
        int key = event.getAs<int>("KeyID").value();
        auto* pData = player->getComponent<PhysicsData>();
        float moveSpeed = 200.0f;
        switch (key) {
            case LEFT:
                pData->velocity.direction.x -= -moveSpeed;
                pressedCounter--;
                break;
            case RIGHT:
                pData->velocity.direction.x -= moveSpeed;
                pressedCounter--;
                break;
        }
        if (pressedCounter == 0) {
            pData->velocity.direction.x = 0.0f;
        }
    }

    if (event.type() == EventTypes::COLLISION) {
        auto* pData = player->getComponent<PhysicsData>();
        pData->velocity.direction.y = 0.0f;
    }
}