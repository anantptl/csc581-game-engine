//
// Created by eh396 on 11/16/25.
//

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
                pData->position.x -= moveSpeed;
                break;
            case RIGHT_SKIP:
                pData->position.x += moveSpeed;
                break;
            case UP:
                pData->velocity.direction.y = -moveSpeed;
                break;
            case DOWN:
                pData->velocity.direction.y = moveSpeed;
                break;
            case LEFT:
                pData->velocity.direction.x = -moveSpeed;
                break;
            case RIGHT:
                pData->velocity.direction.x = moveSpeed;
                break;
            case SPACE:
                std::cout << "FIRE IN THE HOLE!" << std::endl;

                float playerX = pData->position.x;
                float playerY = pData->position.y;
                game->projectileTextureID_;
                Entity* projectile = entityManager.createEntity(
                    {playerX, playerY - 40},
                    {4.0f, 4.0f},
                    game->projectileTextureID_,
                    game->clientId_
                );
                if (projectile) {
                    auto *pProjData = projectile->getComponent<PhysicsData>();
                    projectile->getComponent<GraphicsData>()->currentFrame = 0;
                    pProjData->physicsApplied = true;
                    pProjData->gravityApplied = false;
                    pProjData->velocity.direction = {0.0f, -moveSpeed};
                }
                game->addProjectile(projectile, 0);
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
        std::cout << "Collision!" << std::endl;
    }
}