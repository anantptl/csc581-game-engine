//
// Created by eh396 on 11/17/25.
//

#include "ClientNetworkEvents.h"
#include "../EventSystem/EventTypes.h"
#include "../EventSystem/Event.h"
#include "../Client_Files/network_manager.h"

void ClientNetworkEvents::onEvent(const Event &event) {
    if (event.type() == EventTypes::NETWORKED_SPAWN) {
        NetStruct c;
        c.ownerClientId = event.getAs<uint32_t>("OwnerClientId").value();
        c.position = event.getAs<FloatPair>("Position").value();
        c.scaling = {1.0f, 1.0f};
        c.textureId = event.getAs<int>("TextureId").value(); // this is an integer, not a pointer
        c.uuid = event.getAs<__uint128_t>("UUID").value();
        networkManager->queueCreate(c);
    }
    else if (event.type() == EventTypes::NETWORKED_DESTROY) {
        NetStruct c;
        c.uuid = event.getAs<__uint128_t>("UUID").value();
        networkManager->queueDestroy(c);
    }
    else if (event.type() == EventTypes::NETWORKED_UPDATE) {
        NetStruct c;
        c.ownerClientId = event.getAs<uint32_t>("OwnerClientId").value();
        c.position = event.getAs<FloatPair>("Position").value();
        c.velocity = event.getAs<FloatPair>("Velocity").value();
        c.uuid = event.getAs<__uint128_t>("UUID").value();
        std::vector<NetStruct> batch;
        batch.push_back(c);
        networkManager->queueMoveBatch(batch);
    }
}