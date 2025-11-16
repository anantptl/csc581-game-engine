//
// Created by eh396 on 11/13/25.
//

#pragma once


namespace EventTypes {
    inline const int COLLISION = 0;
    inline const int SPAWN = 1;
    inline const int INPUT = 2;
    inline const int DEATH = 3;
    inline const int SERVER_SPAWN = 4;
    inline const int SERVER_DEATH = 5;
    inline const int RENDER_ENTITY = 6;
    inline const int APPLY_GRAVITY = 7;
    
    // Input event types
    inline const int KEY_PRESSED = 8;
    inline const int KEY_RELEASED = 9;
    inline const int MOUSE_MOVE = 10;
    inline const int MOUSE_BUTTON_PRESSED = 11;
    inline const int MOUSE_BUTTON_RELEASED = 12;
}
