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
            *(gData->scaling) = platformScaling; // *() <- this thing goes to the memory
                                 // location of platform->scaling
                                 // and yeets a deep copy into there
        }
    }
}

void Server_Object_Manager::createArbitraryStaticPlatform(int textureID, float x, float y, float w, float h) {
    FloatPair platformScaling = {w, h};
    FloatPair platformPosition = {x, y};

    EntityID platformID = serverEntityManager.createEntity(
        platformPosition, platformScaling, textureID);

    Entity *platform = serverEntityManager.getEntity(platformID);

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

void Server_Object_Manager::createDeathBox(float x = 0, float y = 0, float w = 100, float h = 100, int textureID = 4) {
    FloatPair boxScaling = {w, h};
    FloatPair boxPosition = {x, y};

    EntityID boxID = serverEntityManager.createEntity(
        boxPosition, boxScaling, textureID);

    Entity *box = serverEntityManager.getEntity(boxID);

    auto *pData = box->getComponent<PhysicsData>();
    auto *gData = box->getComponent<GraphicsData>();

    if (box) {
        box->setPhysicsApplied(false);
        gData->textureID = textureID;
        *(gData->scaling) = boxScaling; // *() <- this thing goes to the memory
        // location of platform->scaling
        // and yeets a deep copy into there
        pData->physicsApplied = false;
        box->getComponent<EntityData>()->ownerClientId = -2;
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
    }

    return movingPlatform_;
}

