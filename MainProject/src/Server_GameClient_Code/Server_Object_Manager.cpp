// this file was restructred from a file that had extensive AI assistance

#include "Server_Object_Manager.h"


void Server_Object_Manager::initialize(EventManager *eventManager) {
    serverEntityManager.init(10000, 100, eventManager);
}

void Server_Object_Manager::createStaticPlatforms(int textureID) {

    for (int i = 0; i < 5; i++) {
        FloatPair platformScaling = {5.0f, 5.0f};
        FloatPair platformPosition = {i * 96 * platformScaling.x,
                                      1080.0f / 2 - (32 * platformScaling.y) +
                                          300.0f};

        Entity* platform = serverEntityManager.createEntity(
            platformPosition, platformScaling, textureID);

        auto *pData = platform->getComponent<PhysicsData>();
        auto *gData = platform->getComponent<GraphicsData>();

        if (platform) {
            platform->setPhysicsApplied(false);
            gData->textureID = textureID;
            *(gData->scaling) = platformScaling; // *() <- this thing goes to the memory
                                 // location of platform->scaling
                                 // and yeets a deep copy into there
        }
    }
}

Entity *Server_Object_Manager::createMovingPlatform(int textureID, float startingX, float startingY) {

    Entity* movingPlatform_ = serverEntityManager.createEntity(
        {startingX, startingY}, {3.0f, 3.0f}, textureID);

    if (movingPlatform_) {
        auto *pData = movingPlatform_->getComponent<PhysicsData>();
        auto *gData = movingPlatform_->getComponent<GraphicsData>();
        movingPlatform_->setPhysicsApplied(false);
        gData->textureID = textureID;
        movingPlatform_->getComponent<PhysicsData>()->velocity->direction.x = 100.0f;
        *(gData->scaling) = {3.0f, 3.0f};
    }

    return movingPlatform_;
}
