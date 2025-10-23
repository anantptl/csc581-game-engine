// this file was restructred from a file that had extensive AI assistance

#include "Server_Object_Manager.h"
#include "../ComponentSystems.hpp"
#include "../EntityComponentBridge.hpp"

void Server_Object_Manager::initialize() {
    serverEntityManager.init(10000, 100);
}

void Server_Object_Manager::createStaticPlatforms(int textureID) {

    for (int i = 0; i < 5; i++) {
        FloatPair platformScaling = {5.0f, 5.0f};
        FloatPair platformPosition = {i * 96 * platformScaling.x,
                                      1080.0f / 2 - (32 * platformScaling.y) +
                                          300.0f};

        EntityID platformID = serverEntityManager.createEntity(
            platformPosition, platformScaling, textureID);

        Entity *platform = serverEntityManager.getEntity(platformID);
        if (platform) {
            platform->setPhysicsApplied(false);
            platform->textureID = textureID;
            *(platform->scaling) =
                platformScaling; // *() <- this thing goes to the memory
                                 // location of platform->scaling
                                 // and yeets a deep copy into there

            // Convert to component system
            EntityComponentBridge::convertEntityToComponents(platformID,
                                                             *platform);
            EntityComponentBridge::addRenderComponent(platformID, textureID,
                                                      true);
            EntityComponentBridge::addTransformComponent(
                platformID, platformPosition, platformScaling);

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

    EntityID movingPlatformID_ = serverEntityManager.createEntity(
        {600.0f, 300.0f}, {3.0f, 3.0f}, textureID);

    Entity *movingPlatform_ = serverEntityManager.getEntity(movingPlatformID_);
    if (movingPlatform_) {
        movingPlatform_->setPhysicsApplied(false);
        movingPlatform_->textureID = textureID;
        movingPlatform_->velocity->direction.x = 100.0f;
        *(movingPlatform_->scaling) = {3.0f, 3.0f};

        // Convert to component system
        EntityComponentBridge::convertEntityToComponents(movingPlatformID_,
                                                         *movingPlatform_);
        EntityComponentBridge::addRenderComponent(movingPlatformID_, textureID,
                                                  true);
        EntityComponentBridge::addTransformComponent(
            movingPlatformID_, {600.0f, 300.0f}, {3.0f, 3.0f});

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
