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

The `EntityComponentBridge` is the cornerstone of the hybrid architecture, providing seamless integration between the existing Entity system and the new component system. This bridge approach allows for **gradual migration** and **backward compatibility** while enabling the benefits of component-based architecture.

### Bridge Architecture Philosophy

The bridge system implements a **dual-representation** approach where entities can exist in both traditional Entity format and component format simultaneously. This design choice provides several key advantages:

1. **Zero Breaking Changes**: Existing code continues to work unchanged
2. **Gradual Migration**: Components can be added incrementally
3. **Performance Flexibility**: Choose the best representation for each use case
4. **Data Consistency**: Automatic synchronization between representations

### Bridge Data Flow

```
Traditional Entity ←→ EntityComponentBridge ←→ Component System
     (Legacy)              (Translation)         (Modern)
```

The bridge maintains **bidirectional synchronization**:
- **Entity → Components**: Convert existing entity data to component format
- **Components → Entity**: Update entity data from component changes
- **Real-time Sync**: Keep both representations in sync during runtime

### Key Bridge Functions

#### Data Conversion Functions
- `convertEntityToComponents(EntityID, Entity&)` - One-time conversion from Entity to components
- `convertComponentsToEntity(EntityID, Entity&)` - One-time conversion from components to Entity
- `syncFromEntity(EntityID, Entity&)` - Sync component data from current Entity state
- `syncToEntity(EntityID, Entity&)` - Sync Entity data from current component state

#### Component Management Functions
- `addPhysicsComponent(EntityID, mass, enableGravity)` - Add physics capabilities with parameters
- `addNetworkComponent(EntityID, ownerClientId, localOnly)` - Add networking with ownership info
- `addRenderComponent(EntityID, textureId, visible)` - Add rendering with texture and visibility
- `addTransformComponent(EntityID, position, size, scaling)` - Add transform with spatial data

#### Utility Functions
- `hasComponents(EntityID)` - Check if entity uses component system
- `getComponentCount(EntityID)` - Get number of components attached
- `removeAllComponents(EntityID)` - Clean up all components
- `setPhysicsEnabled(EntityID, enabled)` - Toggle physics on/off
- `setNetworkEnabled(EntityID, enabled)` - Toggle networking on/off
- `setVisible(EntityID, visible)` - Toggle visibility

### Bridge Implementation Details

#### Component Type Mapping
The bridge maps traditional Entity fields to component types:

```cpp
// Transform mapping
entity.position → ComponentType::POSITION
entity.size → ComponentType::SIZE
entity.scaling → ComponentType::SCALING
entity.rotation → ComponentType::ROTATION
entity.hitbox → ComponentType::HITBOX

// Physics mapping
entity.physicsApplied → ComponentType::PHYSICS
entity.mass → ComponentType::MASS
entity.inertia → ComponentType::INERTIA
entity.restitution → ComponentType::RESTITUTION
entity.gravityApplied → ComponentType::GRAVITY_APPLIED

// Network mapping
entity.localOnly → ComponentType::LOCAL_ONLY
entity.ownerClientId → ComponentType::OWNER_CLIENT_ID
!entity.localOnly → ComponentType::NETWORKED

// Render mapping
entity.isActive → ComponentType::VISIBLE
entity.textureID → ComponentType::TEXTURE_ID
entity.currentFrame → ComponentType::CURRENT_FRAME
```

#### Smart Pointer Handling
The bridge intelligently handles Entity's smart pointer fields:

```cpp
// Safe conversion with null checks
if (entity.position) {
    componentManager.setComponent(entityId, ComponentType::POSITION, *entity.position);
}

// Smart pointer creation when converting back
if (componentManager.hasComponent(entityId, ComponentType::POSITION)) {
    if (!entity.position) {
        entity.position = std::make_unique<FloatPair>();
    }
    *entity.position = componentManager.getComponent<FloatPair>(entityId, ComponentType::POSITION);
}
```

### Bridge Usage Patterns

#### Pattern 1: Legacy Entity Enhancement
```cpp
// Start with traditional entity
EntityID entityID = entityManager.createEntity(position, scaling, textureID);
Entity *entity = entityManager.getEntity(entityID);

// Enhance with components
EntityComponentBridge::convertEntityToComponents(entityID, *entity);
EntityComponentBridge::addPhysicsComponent(entityID, 1.0f, true);
EntityComponentBridge::addNetworkComponent(entityID, clientId, false);
```

#### Pattern 2: Component-First Creation
```cpp
// Create entity with components from the start
EntityID entityID = entityManager.createEntity(position, scaling, textureID);
EntityComponentBridge::createEntityWithComponents(
    entityID, position, scaling, textureID, 
    true,  // enablePhysics
    true   // enableNetwork
);
```

#### Pattern 3: Runtime Component Addition
```cpp
// Add components to existing entity at runtime
if (!EntityComponentBridge::hasComponents(entityID)) {
    Entity *entity = entityManager.getEntity(entityID);
    EntityComponentBridge::convertEntityToComponents(entityID, *entity);
}

// Add specific capabilities
EntityComponentBridge::addPhysicsComponent(entityID, 2.0f, true);
EntityComponentBridge::setVisible(entityID, true);
```

#### Pattern 4: Bidirectional Synchronization
```cpp
// Sync from entity to components (when entity data changes)
Entity *entity = entityManager.getEntity(entityID);
entity->position->x += 10.0f;  // Modify entity
EntityComponentBridge::syncFromEntity(entityID, *entity);  // Update components

// Sync from components to entity (when component data changes)
componentManager.setComponent(entityID, ComponentType::POSITION, newPosition);
Entity *entity = entityManager.getEntity(entityID);
EntityComponentBridge::syncToEntity(entityID, *entity);  // Update entity
```

### Bridge Benefits

#### For Legacy Code
- **Zero Refactoring**: Existing entity manipulation code works unchanged
- **Gradual Adoption**: Components can be added incrementally
- **Risk Mitigation**: Fallback to traditional approach if needed

#### For New Code
- **Modern Architecture**: Access to component-based benefits
- **Performance**: Efficient component processing
- **Flexibility**: Dynamic component composition

#### For System Integration
- **Unified Interface**: Single API for both approaches
- **Data Consistency**: Automatic synchronization prevents drift
- **Debugging**: Can inspect both representations for troubleshooting

### Bridge Performance Considerations

#### Memory Overhead
- **Dual Storage**: Entities exist in both formats (temporary during migration)
- **Smart Pointers**: Bridge handles Entity's unique_ptr fields efficiently
- **Lazy Conversion**: Components only created when needed

#### Synchronization Cost
- **On-Demand Sync**: Only sync when data changes
- **Batch Operations**: Multiple changes can be batched
- **Selective Sync**: Only sync changed components

#### Migration Strategy
1. **Phase 1**: Convert entities to components after creation
2. **Phase 2**: Use components for new functionality
3. **Phase 3**: Gradually migrate existing logic to use components
4. **Phase 4**: Remove traditional entity fields (future optimization)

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