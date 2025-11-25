// this file has minor AI assistance

#pragma once
#include <cstring>
#include <SDL3/SDL.h>
#include "entity_id.h"

struct Entity;
/**
 * @brief  this is used to define what shape an entity is. By default, an entity
 * is a polygon and setup as a rectangle with the dimensions of its texture.
 */
enum ShapeType { SHAPE_POLYGON, SHAPE_CIRCLE, SHAPE_ELLIPSE, NULL_SHAPE };

/**
 * @brief General purpose struct for ordered pairs for readability and
 * simplicity
 */
struct FloatPair {
    float x;
    float y;
};

/**
 * @brief int version of OrderedPair for grid coordinates
 */
struct IntPair {
    int x;
    int y;
};

/**
 * @brief Struct for simplicity
 */
struct Velocity {
    FloatPair direction;
    float magnitude;
};

/**
 * @brief Linear acceleration represented by direction and magnitude.
 */
struct Acceleration {
    FloatPair direction; // unit vector
    float magnitude;       // units per second^2
};

/**
 * @brief For texture management
 */
struct Texture {
    int framesInTexture;
    SDL_Texture *texture = nullptr;
    SDL_FRect srcRect;
    SDL_FRect dstRect;
};


/**
 * @brief RGBA color with 8-bit channels.
 */
struct Color {
    Uint8 r;
    Uint8 g;
    Uint8 b;
    Uint8 a;
};

template<size_t N>
struct FixedString {
    char data[N];

    FixedString() { data[0] = '\0'; }

    FixedString(const char* s) {
        *this = s;
    }

    FixedString(const std::string& s) {
        *this = s;
    }

    FixedString& operator=(const std::string& s) {
        std::strncpy(data, s.c_str(), N - 1);
        data[N - 1] = '\0';
        return *this;
    }

    FixedString& operator=(const char* s) {
        if (!s) { data[0] = '\0'; return *this; }
        std::strncpy(data, s, N - 1);
        data[N - 1] = '\0';
        return *this;
    }

    operator std::string() const {
        return std::string(data);
    }
};
