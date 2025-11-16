//
// Created by eh396 on 11/16/25.
//

#include "Render.h"

void Render::UpdateEntity(Entity* entity, float deltaTime) {
    auto *gData = entity->getComponent<GraphicsData>();
    auto *pData = entity->getComponent<PhysicsData>();
    auto *texture = gData->texture;
    SDL_FRect &textureBox = gData->textureBox;
    int &currentFrame = gData->currentFrame;
    int &frameCounter = gData->frameCounter;
    int animation_delay = gData->animation_delay;

    frameCounter++;
    textureBox.x = pData->position->x;
    textureBox.y = pData->position->y;

    if (entity->ownerClientId > -1) {
        if (texture && texture->framesInTexture > 1) {
            if (frameCounter % animation_delay == 0) {
                currentFrame = (currentFrame + 1) % texture->framesInTexture;
            }
        }
    }
}

