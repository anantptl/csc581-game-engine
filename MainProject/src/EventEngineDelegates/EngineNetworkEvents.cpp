//
// Created by eh396 on 11/17/25.
//

#include "EngineNetworkEvents.h"
#include "../EventSystem/EventTypes.h"
#include "../EventSystem/Event.h"
#include "../Server_Files/Server_Networking.h"

void EngineNetworkEvents::onEvent(const Event &event) {
    if (event.type() == EventTypes::NETWORKED_SPAWN) {
        std::cout << "Networked spawn event called" << std::endl;
    }
    else if (event.type() == EventTypes::NETWORKED_DESTROY) {
        std::cout << "Networked destroy event called" << std::endl;
    }
    else if (event.type() == EventTypes::NETWORKED_UPDATE) {
        serverNetworking->broadcastStateUpdate();
        //std::cout << "Networked update event dispatched" << std::endl;
        //it works, no need to bloat output
    }
}