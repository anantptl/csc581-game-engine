#pragma once
#include "structs.h"

class Entity {
    public:
    //Constructor (you may want a constructor which includes some arguments, like x,y position, texture file, etc.
    Entity();
    //Destructor
    ~Entity();

    //Texture related state
    Texture* texture;
    int currentFrame;
    int framesInTexture; //how many frames are in the texture

    //this will be populated by SDL_RenderRect
    SDL_FRect hitbox; 

    //Ordered pairs denoting location and dimensions. Leave null if the entity doesn't need a location or dimension.
    //Alternatively, you may want to eliminate pointers so the structs are stored within the entity itself instead of in separate memory.
    OrderedPair *position;
    OrderedPair *scaling;

    //Velocity containing direction and magnitude
    Velocity *velocity;
    Acceleration *acceleration;

    //denotes if physics is applied to the entity
    bool physicsApplied;

};