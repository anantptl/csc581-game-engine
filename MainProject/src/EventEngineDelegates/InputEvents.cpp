//
// Created by eh396 on 11/16/25.
//

#include "InputEvents.h"

#include "../Engine.h"
#include "../EventSystem/Event.h"
#include "../EventSystem/EventTypes.h"

// currently inactive
void InputEvents::onEvent(const Event &event) {
    switch (event.type()) {
        case EventTypes::KEY_PRESSED: {
            int key = event.getAs<int>("KeyID").value();
            if (key == SCALE) {
                windowManager.cycleScalingMode();
            }
        }
        case EventTypes::KEY_RELEASED: {
            auto keyOpt = event.getAs<int>("KeyID");
            if (keyOpt.has_value()) {
                // Game code can subscribe to input events here
                // KeyID key = static_cast<KeyID>(keyOpt.value());
            }
            break;
        }
        
        case EventTypes::MOUSE_MOVE: {
            auto xOpt = event.getAs<float>("X");
            auto yOpt = event.getAs<float>("Y");
            if (xOpt.has_value() && yOpt.has_value()) {
                // Game code can subscribe to mouse move events here
                // float x = xOpt.value();
                // float y = yOpt.value();
            }
            break;
        }
        
        case EventTypes::MOUSE_BUTTON_PRESSED:
        case EventTypes::MOUSE_BUTTON_RELEASED: {
            auto buttonOpt = event.getAs<int>("Button");
            auto xOpt = event.getAs<float>("X");
            auto yOpt = event.getAs<float>("Y");
            if (buttonOpt.has_value() && xOpt.has_value() && yOpt.has_value()) {
                // Game code can subscribe to mouse button events here
                // Uint8 button = buttonOpt.value();
                // float x = xOpt.value();
                // float y = yOpt.value();
            }
            break;
        }
        
        default:
            break;
    }
}