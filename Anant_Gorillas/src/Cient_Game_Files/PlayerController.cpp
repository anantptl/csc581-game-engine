//
// Created by eh396 on 11/16/25.
//
#include <cmath>

#include "PlayerController.h"
#include "Engine.h"
#include "EventSystem/Event.h"
#include "EventSystem/EventTypes.h"

void PlayerController::onEvent(const Event &event) {
    if (event.type() == EventTypes::KEY_PRESSED) {
        float moveSpeed = 200.0f;
        float staticMoveSpeed = 5.0f;
        int key = event.getAs<int>("KeyID").value();
        auto* pData = player->getComponent<PhysicsData>();
        switch (key) {
            case LEFT_SKIP:
                std::cout << "Random shot!" << std::endl;
                game->shootProjectile(true);
                game->playerTurn_ = game->playerTurn_ == 0 ? 1 : 0;
                game->gotPlayerInput_ = false;
                game->angle_ = 90.0f;
                game->power_ = 0.5;
                break;
            // case RIGHT_SKIP:
            //     pData->position.x += moveSpeed;
            //     break;
            case UP:
                game->power_ += 0.1;
                std::cout << "Power level (0-1): " << game->power_ << std::endl;
                break;
            case DOWN:
                game->power_ -= 0.1;
                std::cout << "Power level: " << game->power_ << std::endl;
                break;
            case LEFT:
                game->angle_--;
                std::cout << "Angle (degrees): " << game->angle_ << std::endl;
                break;
            case RIGHT:
                game->angle_++;
                std::cout << "Angle (degrees): " << game->angle_ << std::endl;
                break;
            case SPACE:
                // // if (!game->gotPlayerInput_) break;
                // if (game->angle_ == 0.0) break;
                // float playerX = pData->position.x;
                // float playerY = pData->position.y;
                // Entity* projectile = entityManager.createEntity(
                //     {playerX, playerY - 100},
                //     {1.0f, 1.0f},
                //     game->projectileTextureID_,
                //     game->clientId_
                // );

                // float pi = 2 * acos(0.0);
                // float rad = game->angle_ * (pi / 180);
                // float xComponent =  cos(rad) * game->power_ * game->maxPower_;
                // float yComponent = -sin(rad) * game->power_ * game->maxPower_;
                // if (projectile) {
                //     auto *pProjData = projectile->getComponent<PhysicsData>();
                //     projectile->getComponent<GraphicsData>()->currentFrame = 0;
                //     pProjData->physicsApplied = true;
                //     pProjData->gravityApplied = true;
                //     pProjData->velocity.direction = {xComponent, yComponent};
                // }
                // game->addProjectile(projectile, 0);
                // game->playerTurn_ = game->playerTurn_ == 0 ? 1 : 0;
                // game->gotPlayerInput_ = false;
                // game->angle_ = 90.0f;
                // game->power_ = 0.5;
                game->shootProjectile(false);
                game->playerTurn_ = game->playerTurn_ == 0 ? 1 : 0;
                game->gotPlayerInput_ = false;
                game->angle_ = 90.0f;
                game->power_ = 0.5;
                break;
        }
    }

    if (event.type() == EventTypes::KEY_RELEASED) {
        int key = event.getAs<int>("KeyID").value();
        switch (key) {
            case LEFT:
            case RIGHT:
                player->getComponent<PhysicsData>()->velocity.direction.x = 0.0f;
                break;
            case UP:
            case DOWN:
                player->getComponent<PhysicsData>()->velocity.direction.y = 0.0f;
        }
    }

    if (event.type() == EventTypes::COLLISION) {
        // std::cout << "Collision!" << std::endl;
    }
}