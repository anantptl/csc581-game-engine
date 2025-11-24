//
// Created by eh396 on 11/16/25.
//

#include "PlayerController.h"

// #include "Engine.h"
#include "EventSystem/Event.h"
#include "../EventSystem/EventTypes.h"

void PlayerController::onEvent(const Event &event) {
    // for all physics applied objects, apply movement
    // DO NOT BLINDLY USE THIS FOR OBJECT MOVEMENT
    if (event.type() == EventTypes::KEY_PRESSED) {
        float moveSpeed = 200.0f;
        int key = event.getAs<int>("KeyID").value();
        auto* pData = player->getComponent<PhysicsData>();
        auto* gData = player->getComponent<GraphicsData>();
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
            case SHRINK_MODE:
                std::cout << "Shrinking player!" << std::endl;
                if (gData->scaling->x > 0.8f) {
                    gData->scaling->x *= 0.5f;
                    gData->scaling->y *= 0.5f;

                    gData->textureBox.h *= 0.5f;
                    gData->textureBox.w *= 0.5f;

                    float halfW = gData->textureBox.w / 2.0f;
                    float halfH = gData->textureBox.h / 2.0f;
                    float x = pData->position->x;
                    float y = pData->position->y;

                    pData->vertices.clear();
                    pData->vertices.push_back({x - halfW, y - halfH});
                    pData->vertices.push_back({x + halfW, y - halfH});
                    pData->vertices.push_back({x + halfW, y + halfH});
                    pData->vertices.push_back({x - halfW, y + halfH});

                    pData->verticesStable.clear();
                    pData->verticesStable.push_back({-halfW, -halfH}); 
                    pData->verticesStable.push_back({halfW, -halfH});
                    pData->verticesStable.push_back({halfW, halfH});
                    pData->verticesStable.push_back({-halfW, halfH});
                }
                break;
            case GROW_MODE:
                std::cout << "Growing player!" << std::endl;
                if (gData->scaling->x < 8.0f) {
                    gData->scaling->x *= 2.0f;
                    gData->scaling->y *= 2.0f;

                    gData->textureBox.h *= 2.0f;
                    gData->textureBox.w *= 2.0f;

                    float halfW = gData->textureBox.w / 2.0f;
                    float halfH = gData->textureBox.h / 2.0f;
                    float x = pData->position->x;
                    float y = pData->position->y;

                    pData->vertices.clear();
                    pData->vertices.push_back({x - halfW, y - halfH});
                    pData->vertices.push_back({x + halfW, y - halfH});
                    pData->vertices.push_back({x + halfW, y + halfH});
                    pData->vertices.push_back({x - halfW, y + halfH});

                    pData->verticesStable.clear();
                    pData->verticesStable.push_back({-halfW, -halfH}); 
                    pData->verticesStable.push_back({halfW, -halfH});
                    pData->verticesStable.push_back({halfW, halfH});
                    pData->verticesStable.push_back({-halfW, halfH});
                }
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

    if (event.type() == EventTypes::COLLISION) {
        std::cout << "Collision Occured!" << std::endl;
        // return;
        Entity* entityA = event.getAs<Entity*>("EntityA").value_or(nullptr);
        Entity* entityB = event.getAs<Entity*>("EntityB").value_or(nullptr);
        Entity* orb = game->getOrbEntity();

        auto* pDataA = entityA->getComponent<PhysicsData>();
        auto* pDataB = entityB->getComponent<PhysicsData>();
        auto* pDataOrb = orb->getComponent<PhysicsData>();

        std::cout << "Entity A pos: " << pDataA->position->x << " " << pDataA->position->y << std::endl;
        std::cout << "Entity B pos: " << pDataB->position->x << " " << pDataB->position->y << std::endl;
        std::cout << "Orb pos: "      << pDataOrb->position->x << " " << pDataOrb->position->y << std::endl;


        // Check if valid pointers
        if (!player || !orb || !entityA || !entityB) return;

        // Check if the collision involves Player AND Orb
        bool playerHitOrb = (entityA == player && entityB == orb) || 
                            (entityA == orb && entityB == player);
        std::cout << "TEST" << std::endl;
        if (playerHitOrb) {
            auto* gData = player->getComponent<GraphicsData>();
            auto* pData = player->getComponent<PhysicsData>();

            if (gData->scaling->x < 8.0f) {
                std::cout << "Orb Collected! Growing Player..." << std::endl;

                gData->scaling->x *= 2.0f;
                gData->scaling->y *= 2.0f;

                gData->textureBox.h *= 2.0f;
                gData->textureBox.w *= 2.0f;

                float halfW = gData->textureBox.w / 2.0f;
                float halfH = gData->textureBox.h / 2.0f;
                float x = pData->position->x;
                float y = pData->position->y;

                pData->vertices.clear();
                pData->vertices.push_back({x - halfW, y - halfH});
                pData->vertices.push_back({x + halfW, y - halfH});
                pData->vertices.push_back({x + halfW, y + halfH});
                pData->vertices.push_back({x - halfW, y + halfH});

                pData->verticesStable.clear();
                pData->verticesStable.push_back({-halfW, -halfH}); 
                pData->verticesStable.push_back({halfW, -halfH});
                pData->verticesStable.push_back({halfW, halfH});
                pData->verticesStable.push_back({-halfW, halfH});

                auto* orbPhysics = orb->getComponent<PhysicsData>();
                if (orbPhysics) {
                    orbPhysics->position->x = 10000.0f;
                    orbPhysics->position->y = 10000.0f;
                    orbPhysics->physicsApplied = false; 
                }
            }
        }
    }
}