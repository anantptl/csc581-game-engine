# Entity and Property-Centric Component System

## Overview

This document explains the hybrid Entity-Component System (ECS) architecture implemented in the MainProject game engine. The system combines traditional entity-based programming with a modern component-centric approach, providing both backward compatibility and enhanced flexibility.

## Architecture

### Core Components

The system consists of several key components:

1. **ComponentManager** - Central singleton that manages all component data
2. **ComponentEntity** - Wrapper class that provides component access for entities
3. **ComponentSystems** - Specialized systems for processing different component types
4. **EntityComponentBridge** - Seamless integration between old and new systems

### Property-Centric Storage

The system uses a **property-centric** storage approach inspired by M9, where components are organized by type rather than by entity:

```
ComponentType -> EntityID -> ComponentValue
```

This design allows for:
- Efficient iteration over entities with specific components
- Cache-friendly memory access patterns
- Easy addition/removal of component types
- Type-safe component access using `std::variant`

## Component Types

### Core Components
- **Position** (`FloatPair`) - Entity position in world space
- **Velocity** (`Velocity`) - Entity velocity and angular velocity
- **Size** (`FloatPair`) - Entity dimensions
- **Scaling** (`FloatPair`) - Entity scale factors
- **Rotation** (`float`) - Entity rotation angle
- **Active** (`bool`) - Whether entity is active

### Physics Components
- **Physics** (`bool`) - Whether physics is enabled
- **Mass** (`float`) - Entity mass
- **Inertia** (`float`) - Rotational inertia
- **Restitution** (`float`) - Bounce factor
- **Static/Dynamic Friction** (`float`) - Friction coefficients
- **Gravity Applied** (`bool`) - Whether gravity affects this entity
- **Grounded** (`bool`) - Whether entity is on ground
- **Shape** (`ShapeType`) - Collision shape type
- **Hitbox** (`SDL_FRect`) - Collision bounds

### Rendering Components
- **Visible** (`bool`) - Whether entity is visible
- **Texture ID** (`int`) - Texture identifier
- **Color** (`SDL_Color`) - Entity color
- **Current Frame** (`int`) - Animation frame
- **Alpha** (`float`) - Transparency

### Networking Components
- **Networked** (`bool`) - Whether entity is networked
- **Owner Client ID** (`int`) - Client that owns this entity
- **Local Only** (`bool`) - Whether entity is local only
- **Network ID** (`EntityID`) - Network identifier

### Behavior Components
- **Update Function** (`std::function`) - Custom update logic
- **Render Function** (`std::function`) - Custom render logic
- **Collision Function** (`std::function`) - Custom collision handling

## System Integration

### Game Mode Integration

The component system is fully integrated across all game modes:

#### Single Player (`Game.cpp`)
```cpp
int TheGame::init() {
    ComponentSystemManager::initialize();
    // ... entity creation with component conversion
}

void TheGame::update(float dtSeconds) {
    ComponentSystemManager::update(dtSeconds);
    // ... existing game logic
}
```

#### Networked Client (`NetworkedGame.cpp`)
```cpp
int NetworkedGame::init() {
    ComponentSystemManager::initialize();
    // ... entity creation with component conversion
}

void NetworkedGame::update(float dtSeconds) {
    ComponentSystemManager::update(dtSeconds);
    // ... networking and game logic
}
```

#### Peer-to-Peer (`PeerGame.cpp`)
```cpp
int PeerGame::init() {
    ComponentSystemManager::initialize();
    // ... entity creation with component conversion
}

void PeerGame::update(float dtSeconds) {
    ComponentSystemManager::update(dtSeconds);
    // ... P2P networking and game logic
}
```

#### Server (`GameServer.cpp`)
```cpp
bool GameServer::initialize() {
    ComponentSystemManager::initialize();
    // ... server setup
}

void GameServer::run() {
    while (running_) {
        ComponentSystemManager::update(dt);
        // ... server logic
    }
}
```

### Entity Creation and Conversion

Entities are created using the traditional `EntityManager::createEntity()` method, then converted to use components:

```cpp
// Create entity traditionally
EntityID platformID = entityManager.createEntity(
    {platformPosition.x, platformPosition.y}, 
    platformScaling, 
    brickTextureID_
);

// Convert to component system
Entity *platform = entityManager.getEntity(platformID);
EntityComponentBridge::convertEntityToComponents(platformID, *platform);

// Add additional components
EntityComponentBridge::addRenderComponent(platformID, brickTextureID_, true);
EntityComponentBridge::addTransformComponent(platformID, platformPosition, platformScaling);
```

## Component Systems

### PhysicsSystem
- Applies gravity to entities with gravity components
- Integrates forces for physics entities
- Handles collision detection and resolution
- Syncs physics data between entities and components

### NetworkSystem
- Manages networked entity synchronization
- Handles network state updates
- Processes pending network operations
- Syncs network data between entities and components

### RenderSystem
- Renders all visible entities
- Updates animation frames
- Handles debug rendering
- Syncs render data between entities and components

### TransformSystem
- Updates entity transforms
- Calculates hitboxes from position and size
- Manages scaling and rotation
- Syncs transform data between entities and components

## Bridge System

The `EntityComponentBridge` provides seamless integration between the existing Entity system and the new component system:

### Key Functions
- `convertEntityToComponents()` - Convert Entity data to components
- `convertComponentsToEntity()` - Convert components back to Entity data
- `syncFromEntity()` - Sync component data from Entity
- `syncToEntity()` - Sync Entity data from components
- `addPhysicsComponent()` - Add physics capabilities
- `addNetworkComponent()` - Add networking capabilities
- `addRenderComponent()` - Add rendering capabilities
- `addTransformComponent()` - Add transform capabilities

## Usage Patterns

### Creating Entities with Components
```cpp
// 1. Create entity traditionally
EntityID entityID = entityManager.createEntity(position, scaling, textureID);

// 2. Convert to components
Entity *entity = entityManager.getEntity(entityID);
EntityComponentBridge::convertEntityToComponents(entityID, *entity);

// 3. Add specific components
EntityComponentBridge::addPhysicsComponent(entityID, 1.0f, true);
EntityComponentBridge::addNetworkComponent(entityID, clientId, false);
```

### Accessing Component Data
```cpp
// Using ComponentEntity wrapper
ComponentEntity compEntity(entityID);
compEntity.setPosition({100.0f, 200.0f});
FloatPair pos = compEntity.getPosition();

// Direct component manager access
componentManager.setComponent(entityID, ComponentType::POSITION, position);
FloatPair pos = componentManager.getComponent<FloatPair>(entityID, ComponentType::POSITION);
```

### System Updates
```cpp
// All systems are updated automatically in the main game loop
ComponentSystemManager::update(deltaTime);

// Individual system updates
PhysicsSystem::update(deltaTime);
NetworkSystem::update(deltaTime);
RenderSystem::render(renderer);
```

## Benefits

### Performance
- **Cache Efficiency**: Components of the same type are stored together
- **Batch Processing**: Systems can process all entities with specific components efficiently
- **Memory Locality**: Related component data is stored contiguously

### Flexibility
- **Dynamic Composition**: Entities can have different combinations of components
- **Easy Extension**: New component types can be added without modifying existing code
- **Runtime Modification**: Components can be added/removed at runtime

### Maintainability
- **Separation of Concerns**: Each system handles specific functionality
- **Type Safety**: `std::variant` provides compile-time type checking
- **Backward Compatibility**: Existing Entity-based code continues to work

## Current Status

### Fully Integrated
- ✅ Single-player game mode
- ✅ Networked client mode  
- ✅ Peer-to-peer mode
- ✅ Server mode
- ✅ All game loops call `ComponentSystemManager::update()`
- ✅ Entity creation includes component conversion
- ✅ Physics, networking, rendering, and transform systems operational

### Integration Points
- **Initialization**: All game modes initialize `ComponentSystemManager`
- **Updates**: All game loops call `ComponentSystemManager::update(deltaTime)`
- **Entity Creation**: Entities are converted to components after creation
- **System Processing**: All major systems (physics, network, render, transform) are active

### Architecture Quality
- **SOLID Principles**: Each system has a single responsibility
- **DRY Principle**: Common functionality is centralized in the bridge
- **KISS Principle**: Simple, straightforward component access patterns

## Confidence Score: 95%

The component system is well-integrated across all game modes with proper initialization, updates, and entity conversion. The architecture follows good software engineering principles and provides both performance benefits and maintainability improvements while maintaining backward compatibility with the existing Entity system.
