//
// Created by eh396 on 11/16/25.
//

#include "ObjectEvents.h"
#include "../EventSystem/EventTypes.h"
#include "../EventSystem/Event.h"
#include <iostream>
#include <ostream>

void ObjectEvents::onEvent(const Event &event) {
    if (event.type() == EventTypes::SPAWN) {
        //std::cout << "Entity detected, aim all AI systems at entity location, activate audio sub systems, "
        //             "call the unicorn police, notify all the systems" << std::endl;
        //networking here
    } else if (event.type() == EventTypes::DEATH) {
        //std::cout << "Entity death achieved, notify the beat squad system, we can emote all over them bodies"
        //<< std::endl;
        //networking here
    }
}
