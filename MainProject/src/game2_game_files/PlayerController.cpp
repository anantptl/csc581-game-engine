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
        if (moving)
            return;
        switch (key) {
            case UP:
                pData->velocity.direction.y = -moveSpeed;
                moving = true;
                break;
            case DOWN:
                pData->velocity.direction.y = moveSpeed;
                moving = true;
                break;
            case LEFT:
                pData->velocity.direction.x = -moveSpeed;
                moving = true;
                break;
            case RIGHT:
                pData->velocity.direction.x = moveSpeed;
                moving = true;
                break;
        }
    }

    if (event.type() == EventTypes::KEY_RELEASED) {
        int key = event.getAs<int>("KeyID").value();
        auto* pData = player->getComponent<PhysicsData>();
        float moveSpeed = 200.0f;
        switch (key) {
            case LEFT:
                break;
            case RIGHT:
                break;
            case UP:
                break;
            case DOWN:
                break;
        }

    }

    if (event.type() == EventTypes::COLLISION) {
        if (event.getAs<__uint128_t>("UUID") == player->UUID) {
            moving = false;
            player->getComponent<PhysicsData>()->velocity.direction = {0, 0};
            float x = player->getComponent<PhysicsData>()->position.x;
            float y = player->getComponent<PhysicsData>()->position.y;
            x -= 10;
            x = std::round(x/20.0f)*20.0f;
            x += 10;
            y -= 10;
            y = std::round(y/20.0f)*20.0f;
            y += 10;
            player->getComponent<PhysicsData>()->position.x = x;
            player->getComponent<PhysicsData>()->position.y = y;

        }
    }
}