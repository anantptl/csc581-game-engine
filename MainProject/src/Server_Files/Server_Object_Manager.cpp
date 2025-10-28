// this file was restructred from a file that had extensive AI assistance

#include "Server_Object_Manager.h"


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

        auto *pData = platform->getComponent<PhysicsData>();
        auto *gData = platform->getComponent<GraphicsData>();

        if (platform) {
            platform->setPhysicsApplied(false);
            gData->textureID = textureID;
            *(gData->scaling) =
                platformScaling; // *() <- this thing goes to the memory
                                 // location of platform->scaling
                                 // and yeets a deep copy into there
            NetStruct entityData = {
                -1,
                pData->position->x, pData->position->y,
                pData->velocity->direction.x, pData->velocity->direction.y,
                gData->scaling->x, gData->scaling->y,
                gData->textureID,
                1, //hard coded
                pData->physicsApplied,
                platform->getComponent<EntityData>()->isActive,
                EntityID(platformID.index, platformID.generation)
            };
            serverNetworkManager.addEntity(entityData);
        }
    }
}

Entity *Server_Object_Manager::createMovingPlatform(int textureID, float startingX, float startingY) {

    EntityID movingPlatformID_ = serverEntityManager.createEntity(
        {startingX, startingY}, {3.0f, 3.0f}, textureID);

    Entity *movingPlatform_ = serverEntityManager.getEntity(movingPlatformID_);
    if (movingPlatform_) {
        auto *pData = movingPlatform_->getComponent<PhysicsData>();
        auto *gData = movingPlatform_->getComponent<GraphicsData>();
        movingPlatform_->setPhysicsApplied(false);
        gData->textureID = textureID;
        movingPlatform_->getComponent<PhysicsData>()->velocity->direction.x = 100.0f;
        *(gData->scaling) = {3.0f, 3.0f};
        NetStruct entityData = {
            -1,
            pData->position->x, pData->position->y,
            pData->velocity->direction.x, pData->velocity->direction.y,
            gData->scaling->x, gData->scaling->y,
            gData->textureID,
            1, // hard coded
            pData->physicsApplied,
            movingPlatform_->getComponent<EntityData>()->isActive,
            EntityID(movingPlatformID_.index, movingPlatformID_.generation)
        };
        serverNetworkManager.addEntity(entityData);
    }

    return movingPlatform_;
}
