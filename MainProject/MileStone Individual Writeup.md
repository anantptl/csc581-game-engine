#Milestone Individual Writeup

## Entity Component System Usage Guide

### Overview

This section outlines the design and implementation of the component system for usage and integration into both
engine and client code. 

This system is heaviliy inspired by the entity component system used in the Unity game engine. It's a system I am very 
familiar with, and I have used it in my own projects. I attempted to make it as simple as possible to use, while still
allowing for the flexibility to use it in a way that is most appropriate for the engine. But, it just ended up being a
worse Unity Component System - identical use, but worse functionality. unity components allow for arbitrary data to be
attached to an entity, but this system is designed to inherit from a base class. a property centric system with a
component wrapper would match unity's component system.

NOTE: this system has not been tested with the current job system. I expect race conditions to exist, but for now,
no deadlocks have been observed.

### Core Components

Entities now have a map of components. they are crafted using template<> from the c++ standard library.
This allows structs and classes to be used as components - but they must inherit from `Component` to be used.
If this paradigm is not desired, the system would need to be refactored into a property-centric storage system.

All components hold these virtual functions:
- `init()` - Called when the component is created
- `update(float)` - Called every frame
- `onDestroy()` - Called when the component is destroyed
- `getName()` - Returns the name of the component

along with a concrete function:
- `void setOwner(Entity*)` - Sets the owner of the component


Usage of components is as such. in a file, define a struct/class. here, a struct is shown. then in the implementation
file, fill out the virtual functions from component as you will. 
```
component.h

struct GraphicsData: public Component {
    Texture *texture = nullptr;
    int textureID = -1;
    int currentFrame = 0;
    SDL_FRect textureBox = {0, 0, 0, 0};
    std::unique_ptr<FloatPair>    scaling;
    int frameCounter = 0;
    int animation_delay = 50;

    void init() override;
    void update(float dt) override;
    void onDestroy() override;
    [[nodiscard]] std::string getName() const override{return "Graphics";};
};

////////////////////////////////////////////////////////////////////////////////////////////////////////
//
////////////////////////////////////////////////////////////////////////////////////////////////////////

component.cpp

void GraphicsData::init() {
    texture = nullptr;
    textureBox = {0.0f, 0.0f, 0.0f, 0.0f};
    textureID = -1;
    currentFrame = 0;
    scaling = std::make_unique<FloatPair>(FloatPair{1.0f, 1.0f});
    frameCounter = 0;
    animation_delay = 50;
}

void GraphicsData::update(float dt) {
    frameCounter++;
    textureBox.x = owner_->getComponent<PhysicsData>()->position->x;
    textureBox.y = owner_->getComponent<PhysicsData>()->position->y;

    if (owner_->getComponent<EntityData>()->ownerClientId > -1) {
        if (texture && texture->framesInTexture > 1) {
            if (frameCounter % animation_delay == 0) {
                currentFrame = (currentFrame + 1) % texture->framesInTexture;
            }
        }
    }
}

void GraphicsData::onDestroy() {

}
```
Exmaple usage of said component. 
```
EntityID entityID = entityManager.createEntity(position, scaling, textureID);
Entity *entity = entityManager.getEntity(entityID);
entity->addComponent<GraphicsData>();
auto *graphics = entity->getComponent<GraphicsData>();
graphics->init();
graphics->update();
```

Note, in the engine, lots of this logic is automated engine side. the client is free to
manage their own components as they see fit. There is currently no way to remove components, as for now, users will just
add components when their objects need them.

Overall, this system accomplishes the following goals:
- all entity state is in components now
- components can be added freely and is used both engine and client side
- it is trivial to manage and use components
- components are tied only to the entity model, not any other system
- server and clients share the component system implementation
- the current design allows for a potential extension for copying and moving of components between entities

Current Limitations:
- component removal is not currently supported
- component ordering is not currently supported
- it is unknown how our components play with our job system

### In Game Usage

For the in game usage, the three standard engine components were sufficient for the implementation.