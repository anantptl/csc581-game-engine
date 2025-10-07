#include "Server_Object_Manager.h"

void Server_Object_Manager::initialize() { entityManager.init(10000, 100); }

void Server_Object_Manager::createStaticPlatforms(int textureID) {

    Texture *texture = entityManager.getTexture(textureID);

    for (int i = 0; i < 5; i++) {
        OrderedPair platformScaling = {5.0f, 5.0f};
        OrderedPair platformPosition = {
            i * texture->dstRect.w * platformScaling.x,
            ServerRenderer::getWindowHeight() / 2 -
                (texture->dstRect.h * platformScaling.y) + 300.0f};

        EntityID platformID = entityManager.createEntity(
            platformPosition, platformScaling, textureID);

        Entity *platform = entityManager.getEntity(platformID);
        if (platform) {
            platform->setPhysicsApplied(false);
            platform->textureID = textureID;
            *(platform->scaling) =
                platformScaling; // *() <- this thing goes to the memory
                                 // location of platform->scaling
                                 // and yeets a deep copy into there

            EntityData entityData = {
                EntityID(platformID.index, platformID.generation),
                *platform->position,
                platform->velocity->direction,
                *platform->scaling,
                true,
                -1,
                platform->textureID // ADD THIS
            };
            serverNetworkManager.addEntity(entityData);
        }
    }
}

Entity *Server_Object_Manager::createMovingPlatform(int textureID) {

    Texture *texture = entityManager.getTexture(textureID);

    EntityID movingPlatformID_ =
        entityManager.createEntity({600.0f, 300.0f}, {3.0f, 3.0f}, textureID);

    Entity *movingPlatform_ = entityManager.getEntity(movingPlatformID_);
    if (movingPlatform_) {
        movingPlatform_->setPhysicsApplied(false);
        movingPlatform_->textureID = textureID;
        movingPlatform_->velocity->direction.x = 100.0f;
        *(movingPlatform_->scaling) = {3.0f, 3.0f};

        EntityData entityData = {
            EntityID(movingPlatformID_.index, movingPlatformID_.generation),
            *movingPlatform_->position,
            movingPlatform_->velocity->direction,
            *movingPlatform_->scaling,
            true,
            -1,
            movingPlatform_->textureID};
        serverNetworkManager.addEntity(entityData);
    }

    return movingPlatform_;
}
