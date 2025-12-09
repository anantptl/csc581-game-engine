//
// Created by eh396 on 11/13/25.
//

#pragma once


enum EventTypes {
    COLLISION = 0,
    SPAWN = 1,
    INPUT = 2,
    DEATH = 3,
    NETWORKED_SPAWN = 4,
    NETWORKED_DESTROY = 5,
    RENDER_ENTITY = 6,
    APPLY_GRAVITY = 7,

    // Input
    KEY_PRESSED = 8,
    KEY_RELEASED = 9,
    MOUSE_MOVE = 10,
    MOUSE_BUTTON_PRESSED = 11,
    MOUSE_BUTTON_RELEASED = 12,

    NETWORKED_UPDATE = 13,
};


/**
 * @enum KeyID
 * @brief Enumeration of abstract game input keys
 *
 * Defines abstract key identifiers that map to physical keyboard keys.
 * This allows for remappable controls and game-specific input concepts.
 */
enum KeyID {
    UP,                 /**< Up movement key */
    DOWN,               /**< Down movement key */
    LEFT,               /**< Left movement key */
    RIGHT,              /**< Right movement key */
    BOOST,              /**< Boost action key (Left Shift + W) */
    ULTRA_BOOST,        /**< Ultra boost action key (Left Shift + W + Spacebar) */
    SPACE,              /**< Spawn entity key */
    SCALE,              /**< Proportional scale window key */
    CONSTANT_SCALE,     /**< Constant scale window key */
    PAUSE_TOGGLE,       /**< Toggle pause/resume timeline */
    SPEED_INC,          /**< Increase time scale (e.g., arrow up) */
    SPEED_DEC,          /**< Decrease time scale (e.g., arrow down) */
    SHRINK_MODE,        /**< Shrinks the player model */
    GROW_MODE,          /**< Grows the player model */
    ATTACK,             /**< Player attack */
    LEFT_SKIP,          /**< Player skips to the left */
    RIGHT_SKIP,         /**< Player skips to the right */

    // Replay controls
    START_RECORDING,       /**< Start the recording of the replay */
    STOP_RECORDING,        /**< End the recording of the replay */
    TOGGLE_RECORDING,      /**< Toggle the recording of the replay */
    PLAY_REPLAY,           /**< Play replay */
    QUIT_REPLAY,           /**< Quit replay */
    REWIND_REPLAY,         /**< Rewind replay */
    FAST_FORWARD_REPLAY    /**< Fast-forward replay */
};