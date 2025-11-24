# Milestone 4 – Individual Writeup (Krish)

## Overview

For Project 4, we extended our engine to support a comprehensive event-driven architecture that seamlessly integrates with our existing component system and networking infrastructure. My individual focus areas were: implementing event-driven input handling, developing networked event synchronization, and creating gameplay mechanics that leverage the event system for collision detection, player control, and networked entity management.

This writeup summarizes the design choices, architectural decisions, and implementation strategies that enabled our successful integration of event management throughout the engine, from input detection to network synchronization.

## LLM Disclosure

I used LLMs (Grok) to assist in extracting relevant code snippets from the codebase and to refine wording and sentence structure throughout this writeup. All technical content, design decisions, and implementation details reflect my own work and understanding of the system.

## 3.1: Engine Design and Rationale

### Event Management

#### Event Representation

Our event system uses a **type-safe, parameterized event model** that provides flexibility while maintaining compile-time safety. The core design centers around the `Event` class, which encapsulates event type information and a flexible parameter map.

```cpp
class Event {
    int eventType;  // Enum-based type identifier
    ParameterMap m_params;  // String-keyed parameter storage
    
    // Type-safe parameter access
    template <typename T>
    std::optional<T> getAs(const std::string& name) const;
    
    // Convenience setters
    void setInt(const std::string& name, int v);
    void setFloatPair(const std::string& name, FloatPair f);
    void setEntity(const std::string& name, Entity* e);
    // ... additional type-specific setters
};
```

**Key Design Decisions:**

1. **Enum-Based Type System**: Events use integer enum values (`EventTypes`) rather than strings, providing compile-time type checking and efficient dispatch. This eliminates string comparison overhead while maintaining type safety.

2. **Variant-Based Parameter Storage**: Parameters are stored using `std::variant`, supporting multiple types (int, float, bool, string, Entity*, FloatPair, UUID, etc.) in a type-safe union. This enables flexible event data without void pointers or type erasure.

3. **Optional Parameter Access**: The `getAs<T>()` method returns `std::optional<T>`, forcing handlers to validate parameter presence and type correctness. This prevents runtime crashes from missing or incorrectly-typed parameters.

4. **String-Keyed Parameters**: While event types are enum-based, parameters use string keys for flexibility. This allows events to evolve without breaking existing handlers, as new parameters can be added without changing the event type definition.

#### Event Registration

The `EventManager` provides a **publisher-subscriber pattern** with support for multiple handlers per event type:

```cpp
class EventManager {
    void registerHandler(const int& eventName, EventHandler* handler);
    void registerHandler(const std::vector<int>& eventNames, EventHandler* handler);
    void deregisterHandler(const int& eventName, EventHandler* handler);
    
private:
    std::unordered_map<int, HandlerList> m_handlers;
    std::queue<Event> m_queue;
};
```

**Registration Strategy:**

- **Multiple Handlers Per Event**: The system supports multiple handlers subscribing to the same event type, enabling different systems to respond to the same event independently. For example, both `InputEvents` and `PlayerController` can handle `KEY_PRESSED` events.

- **Bulk Registration**: Handlers can register for multiple event types in a single call, reducing boilerplate and ensuring consistent handler setup.

- **Handler Lifetime Management**: Handlers are stored as raw pointers, requiring that handlers outlive their registration. This design choice prioritizes performance over automatic lifetime management, as events are processed synchronously in the main game loop.

#### Event Raising and Queuing

The event system supports **two dispatch modes**: immediate and queued.

```cpp
// Immediate dispatch
void EventManager::raise(const Event& e) {
    auto it = m_handlers.find(e.type());
    if (it == m_handlers.end()) return;
    
    for (EventHandler* handler : it->second) {
        if (handler) {
            handler->onEvent(e);
        }
    }
}

// Queued dispatch
void EventManager::queue(const Event& e) {
    m_queue.push(e);
}

void EventManager::processQueuedEvents() {
    while (!m_queue.empty()) {
        Event e = m_queue.front();
        m_queue.pop();
        raise(e);
    }
}
```

**Design Rationale:**

1. **Queued Events for Determinism**: Most events are queued rather than raised immediately. This ensures:
   - **Consistent Processing Order**: All events in a frame are processed in FIFO order
   - **Batch Processing**: Input detection, collision detection, and network updates can all queue events, which are then processed together
   - **Predictable Timing**: Events are processed at a controlled point in the frame (after input detection, before rendering)

2. **Immediate Events for Critical Operations**: Some events (like `NETWORKED_DESTROY`) use immediate dispatch to ensure they are processed before cleanup operations. This prevents race conditions where entities might be destroyed before network cleanup completes.

3. **Single-Threaded Design**: The current implementation assumes single-threaded use, which simplifies the design and eliminates synchronization overhead. Future multi-threaded extensions would require mutex protection around the queue and handler map.

#### Event Handling

Event handlers implement a simple interface:

```cpp
class EventHandler {
public:
    virtual ~EventHandler() = default;
    virtual void onEvent(const Event& e) = 0;
};
```

**Handler Implementation Pattern:**

Handlers use a switch statement on event type, then extract and validate parameters:

```cpp
void PlayerController::onEvent(const Event &event) {
    if (event.type() == EventTypes::KEY_PRESSED) {
        auto keyOpt = event.getAs<int>("KeyID");
        if (keyOpt.has_value()) {
            KeyID key = static_cast<KeyID>(keyOpt.value());
            // Handle key press
        }
    }
}
```

**Benefits of This Design:**

- **Separation of Concerns**: Input detection (`inputHandler`) is separate from input handling (`PlayerController`). This enables multiple handlers to respond to the same input events.
- **Extensibility**: New event types can be added without modifying existing handlers. Handlers simply ignore event types they don't care about.
- **Testability**: Events can be created and dispatched in unit tests without requiring actual input or network connections.

#### Design Changes to Existing Engine

The event system required several architectural changes:

1. **Input System Event Emission**: The `InputSystem` was extended to emit events while maintaining backward-compatible polling. The `update()` method detects state changes and queues events:

```cpp
void InputSystem::update() {
    // Detect key state changes
    for (int key = UP; key <= FAST_FORWARD_REPLAY; ++key) {
        bool newlyPressed = currentlyPressed && !previouslyPressed;
        bool newlyReleased = !currentlyPressed && previouslyPressed;
        
        if (newlyPressed[key] && !suppressed[key]) {
            Event event(EventTypes::KEY_PRESSED);
            event.setInt("KeyID", static_cast<int>(keyID));
            eventManager_->queue(event);
        } else if (newlyReleased[key]) {
            Event event(EventTypes::KEY_RELEASED);
            event.setInt("KeyID", static_cast<int>(keyID));
            eventManager_->queue(event);
        }
    }
    // Similar for mouse events...
}
```

The polling API (`keyPressed()`, `keyReleased()`) remains available for backward compatibility, but new code subscribes to events.

2. **Engine Integration**: The `Engine` class owns an `EventManager` and registers default handlers during initialization:

```cpp
// In Engine::run(), before main loop
eventManager.registerHandler({EventTypes::APPLY_GRAVITY, EventTypes::COLLISION}, &physicsEvents);
eventManager.registerHandler({EventTypes::SPAWN, EventTypes::DEATH}, &objectEvents);
eventManager.registerHandler({EventTypes::RENDER_ENTITY}, &renderEvents);
eventManager.registerHandler({EventTypes::KEY_PRESSED, EventTypes::KEY_RELEASED, 
                               EventTypes::MOUSE_MOVE, EventTypes::MOUSE_BUTTON_PRESSED, 
                               EventTypes::MOUSE_BUTTON_RELEASED}, &inputEvents);

// Connect input system to event manager
inputManager.setEventManager(&eventManager);
```

The frame processing order ensures events are processed after game logic:

```cpp
// In Engine::run() main loop
inputManager.update();              // Detects input, queues events
game_->update(dt);                  // Game logic (may queue more events)
entityManager.updateEntities(dt);   // Component updates
eventManager.processQueuedEvents(); // Dispatch all queued events
```

3. **Component System Compatibility**: Events work seamlessly with the component system. Events can carry `Entity*` pointers, enabling handlers to access component data. The `Engine` also emits `APPLY_GRAVITY` events for physics-applied entities:

```cpp
// In Engine::run()
for (Entity* entity : activeEntities) {
    if (entity->getComponent<PhysicsData>()->physicsApplied) {
        Event event(EventTypes::APPLY_GRAVITY);
        event.setEntity("Entity", entity);
        event.setFloat("DeltaTime", dt);
        eventManager.queue(event);
    }
}
```

#### Promoting Reuse and Extensibility

The event system promotes reuse and extensibility through several mechanisms:

1. **Decoupled Systems**: Systems communicate through events rather than direct function calls. This eliminates tight coupling and enables systems to be developed independently.

2. **Multiple Subscribers**: Multiple handlers can subscribe to the same event type, enabling cross-cutting concerns (logging, debugging, gameplay) to all respond to the same events.

3. **Event Recording**: Events can be recorded and replayed, enabling replay functionality and debugging. The event queue provides a natural recording point.

4. **Network Serialization**: Events can be serialized and transmitted over the network, enabling networked event handling (discussed in the next section).

### Network Architecture

#### Server-Centric Model

Our networking architecture uses a **server-centric (authoritative server) model** where the server maintains the single source of truth for game state. This design choice provides several advantages:

- **Security**: Clients cannot manipulate game state directly; all changes must be validated by the server
- **Consistency**: All clients receive the same authoritative state, preventing desynchronization
- **Simplicity**: Single source of truth eliminates complex conflict resolution

#### Networked Event Handling

The event system integrates with networking through **dedicated event handlers** that bridge the gap between game logic events and network protocol messages.

**Client-Side Network Events:**

```cpp
class ClientNetworkEvents : public EventHandler {
public:
    NetworkManager* networkManager;
    
    void onEvent(const Event &event) override {
        if (event.type() == EventTypes::NETWORKED_SPAWN) {
            NetStruct c;
            c.ownerClientId = event.getAs<uint32_t>("OwnerClientId").value();
            c.position = event.getAs<FloatPair>("Position").value();
            c.textureId = event.getAs<int>("TextureId").value();
            c.uuid = event.getAs<__uint128_t>("UUID").value();
            networkManager->queueCreate(c);
        }
        // ... handle NETWORKED_DESTROY and NETWORKED_UPDATE
    }
};
```

**Event-to-Network Flow:**

1. **Game Logic Emits Events**: When the player spawns, the game creates a `NETWORKED_SPAWN` event:

```cpp
Event event(EventTypes::NETWORKED_SPAWN);
event.setUInt32("OwnerClientId", clientId_);
event.setFloatPair("Position", *cat->getComponent<PhysicsData>()->position);
event.setInt("TextureId", spriteTextureID_);
event.setUUID("UUID", cat->UUID);
engine->eventManager.queue(event);
```

2. **Event Handler Converts to Network Protocol**: `ClientNetworkEvents` receives the event and converts it to a `NetStruct`, which is then queued for network transmission:

```cpp
networkManager->queueCreate(c);
```

3. **Network Manager Transmits**: The `NetworkManager` batches and transmits network messages using ZeroMQ.

**Server-Side Network Events:**

The server processes network messages directly (not through events), but uses events to trigger state broadcasting. The server receives messages via `serverPollIncoming()`, processes them, and then queues a `NETWORKED_UPDATE` event each frame:

```cpp
// In GameServer::run()
serverNetworkManager.serverPollIncoming(/*maxMessages=*/1024);  // Receive messages
updateGame(dt);                                                 // Update game state
serverEntityManager.eventManager->processQueuedEvents();       // Process events
Event event(EventTypes::NETWORKED_UPDATE);
eventManager.queue(event);                                      // Queue broadcast trigger
```

The `EngineNetworkEvents` handler, registered in `GameServer::initialize()`, responds to the `NETWORKED_UPDATE` event by broadcasting state:

```cpp
void EngineNetworkEvents::onEvent(const Event &event) {
    if (event.type() == EventTypes::NETWORKED_UPDATE) {
        serverNetworking->broadcastStateUpdate();
    }
}
```

When network messages arrive (CREATE, MOVE_BATCH, DESTROY), the server processes them directly and may emit events:

```cpp
void Server_Networking::handleCreate(int clientId, const uint8_t *payload, int count) {
    // Create entity...
    Event event(EventTypes::NETWORKED_SPAWN);
    serverEntityManager.eventManager->queue(event);
}
```

This design maintains authoritative server state while using events for coordination (triggering broadcasts, notifying systems of spawns/destroys).

#### Interaction Between Network Architecture and Event Manager

The event manager and network architecture interact through a **bidirectional flow**:

**Client → Server Flow:**
1. Game logic creates events (e.g., `NETWORKED_SPAWN`, `NETWORKED_UPDATE`)
2. Events are queued in `EventManager`
3. `EventManager.processQueuedEvents()` dispatches to `ClientNetworkEvents`
4. `ClientNetworkEvents` converts events to network protocol messages
5. `NetworkManager` transmits messages to server

**Server → Client Flow:**
1. Server receives network messages via `serverPollIncoming()` and processes them directly
2. Server updates authoritative state and may emit events (NETWORKED_SPAWN, NETWORKED_DESTROY)
3. Server queues `NETWORKED_UPDATE` event each frame
4. `EngineNetworkEvents` handler processes `NETWORKED_UPDATE` and calls `broadcastStateUpdate()`
5. Server broadcasts state updates to all clients via ZeroMQ PUB socket
6. Client `NetworkManager` receives state updates
7. Client applies server state to local entities via `applyServerState()` (outside event system, for performance)

**Design Rationale:**

- **Separation of Concerns**: Network protocol details are isolated in `NetworkManager`; game logic only deals with events
- **Flexibility**: The event system can be extended with new event types without changing network protocol
- **Testability**: Network event handlers can be tested independently by creating mock events

### Design Philosophy

#### Guiding Principles

Our team's design decisions were guided by several core principles:

1. **Separation of Concerns**: Each system has a single, well-defined responsibility. The event system handles dispatch, input system handles detection, network system handles transmission.

2. **Type Safety**: We prioritize compile-time type checking over runtime flexibility. Enum-based event types and template-based parameter access prevent common errors.

3. **Performance**: The event system is designed for high-frequency use. Enum-based dispatch, variant-based storage, and single-threaded processing minimize overhead.

4. **Extensibility**: New event types and handlers can be added without modifying existing code. The system is open for extension, closed for modification.

5. **Backward Compatibility**: New systems (events) are added alongside old systems (polling), ensuring existing code continues to work.

#### Future Capabilities

The event-driven architecture enables several powerful future capabilities:

1. **Event Replay System**: Events can be recorded during gameplay and replayed later for debugging or demonstration purposes. The queued event system provides a natural recording point.

2. **Distributed Event Handling**: Events could be serialized and transmitted to remote systems, enabling distributed game logic or spectator modes.

3. **Event Filtering and Transformation**: Middleware handlers could filter, transform, or log events without modifying game logic.

4. **Hot Reloading**: Game logic handlers could be reloaded at runtime by re-registering handlers, enabling rapid iteration during development.

5. **Analytics Integration**: Analytics handlers could subscribe to gameplay events (collisions, spawns, deaths) without modifying game code.

6. **Modding Support**: External mods could register handlers for game events, enabling community-created gameplay modifications.

## 3.2: Individual Game Implementation

### Showcasing Features

KrishGame demonstrates the event system through three primary gameplay mechanics: event-driven input handling, collision event processing, and networked entity synchronization.

#### Event-Driven Input Handling

The player movement system uses events to translate input into game actions. The `InputSystem.update()` method detects key state changes and emits events, which are then handled by `PlayerController`:

**Input Event Emission (InputSystem):**

```cpp
void InputSystem::update() {
    // Detect state changes
    for (int key = UP; key <= FAST_FORWARD_REPLAY; ++key) {
        bool newlyPressed = currentlyPressed && !previouslyPressed;
        bool newlyReleased = !currentlyPressed && previouslyPressed;
        
        // Suppress component keys when combinations are active
        if (!suppressed[key] && newlyPressed[key]) {
            Event event(EventTypes::KEY_PRESSED);
            event.setInt("KeyID", static_cast<int>(keyID));
            eventManager_->queue(event);
        } else if (newlyReleased[key]) {
            Event event(EventTypes::KEY_RELEASED);
            event.setInt("KeyID", static_cast<int>(keyID));
            eventManager_->queue(event);
        }
    }
}
```

**Input Event Handling (PlayerController):**

```cpp
void PlayerController::onEvent(const Event &event) {
    if (event.type() == EventTypes::KEY_PRESSED) {
        float moveSpeed = 200.0f;
        int key = event.getAs<int>("KeyID").value();
        auto *pData = player->getComponent<PhysicsData>();
        
        switch (key) {
        case ULTRA_BOOST:
            pData->velocity->direction.y = -moveSpeed * 4.0f;
            break;
        case BOOST:
            pData->velocity->direction.y = -moveSpeed * 2.0f;
            break;
        case UP:
            pData->velocity->direction.y = -moveSpeed;
            break;
        case DOWN:
            pData->velocity->direction.y = moveSpeed;
            break;
        case LEFT:
            pData->velocity->direction.x = -moveSpeed;
            break;
        case RIGHT:
            pData->velocity->direction.x = moveSpeed;
            break;
        case START_RECORDING:
            if (game) game->toggleRecording();
            break;
        }
    }
    
    if (event.type() == EventTypes::KEY_RELEASED) {
        int key = event.getAs<int>("KeyID").value();
        switch (key) {
        case LEFT:
        case RIGHT:
            player->getComponent<PhysicsData>()->velocity->direction.x = 0.0f;
            break;
        }
    }
}
```

**Registration:**

```cpp
// In NetworkedGame::init()
playerController = new PlayerController();
playerController->engine = engine;
playerController->player = cat;
playerController->game = this;
engine->eventManager.registerHandler(
    {EventTypes::KEY_PRESSED, EventTypes::KEY_RELEASED}, 
    playerController
);
```

**Gameplay Impact:** This design enables responsive, event-driven player control. The `InputSystem` handles detection and emission, while `PlayerController` handles game-specific logic. Multiple handlers can subscribe to the same input events, enabling features like replay recording (via `START_RECORDING` event) without modifying movement code.

#### Collision Event Processing

Collision detection emits events that are processed by the `PhysicsEvents` handler for resolution. In `NetworkedGame::update()`, collisions are detected and events are queued:

**Collision Detection and Event Emission:**

```cpp
// In NetworkedGame::update()
std::vector<Pair> contacts;

// Detect collisions
for (Entity* A : activeEntities) {
    for (Entity* B : activeEntities) {
        if (A->UUID == B->UUID) continue;
        
        CollisionInfo info = Physics::checkCollision(*A, *B);
        if (info.colliding) {
            contacts.push_back({A, B, info});
        }
    }
}

// Emit collision events for resolution
for (auto &c : contacts) {
    if (!c.A->getComponent<PhysicsData>()->physicsApplied && 
        !c.B->getComponent<PhysicsData>()->physicsApplied)
        continue;
    
    // Game-specific collision handling (player-enemy, player-cup)
    if (cat && (c.A->UUID == cat->UUID || c.B->UUID == cat->UUID)) {
        Entity* other = (c.A->UUID == cat->UUID) ? c.B : c.A;
        int otherTextureID = other->getComponent<GraphicsData>()->textureID;
        
        if (otherTextureID == 2 || otherTextureID == enemyTextureID_) {
            std::cout << "YOU DIED! The enemy got you!" << std::endl;
            std::exit(0);
        }
        
        if (otherTextureID == 3 || otherTextureID == checkpointCupTextureID_) {
            std::cout << "YOU WIN! You reached the championship cup!" << std::endl;
            std::exit(0);
        }
    }
    
    // Emit collision event for physics resolution
    Event event(EventTypes::COLLISION);
    event.setEntity("EntityA", c.A);
    event.setEntity("EntityB", c.B);
    event.setBool("Colliding", c.M.colliding);
    event.setSDL_FPoint("Normal", c.M.normal);
    event.setFloat("Penetration", c.M.penetration);
    event.setInt("ContactCount", c.M.contactCount);
    event.setSDL_FPoint("ContactA", c.M.contacts[0]);
    event.setSDL_FPoint("ContactB", c.M.contacts[1]);
    engine->eventManager.queue(event);
}
```

**Collision Event Handling (PhysicsEvents):**

The `PhysicsEvents` handler, registered in `Engine::run()`, processes collision events for physics resolution:

```cpp
void PhysicsEvents::onEvent(const Event &event) {
    if (event.type() == EventTypes::COLLISION) {
        Entity* a = event.getAs<Entity*>("EntityA").value();
        Entity* b = event.getAs<Entity*>("EntityB").value();
        // Extract collision data from event...
        Physics::resolveCollision(*a, *b, M);
        Physics::positionalCorrection(*a, *b, M);
    }
}
```

**Gameplay Impact:** Collision events enable separation of concerns: game logic handles win/loss detection, while the `PhysicsEvents` handler handles physics resolution. The event system allows both systems to respond to the same collision data without tight coupling.

#### Networked Entity Synchronization

Networked events bridge game logic and network protocol. When the player spawns, a networked spawn event is created:

```cpp
cat = entityManager.createEntity({50, 50.0f}, {1.0f, 1.0f},
                                 spriteTextureID_, clientId_);
Event event(EventTypes::NETWORKED_SPAWN);
event.setUInt32("OwnerClientId", clientId_);
event.setFloatPair("Position", *cat->getComponent<PhysicsData>()->position);
event.setInt("TextureId", spriteTextureID_);
event.setUUID("UUID", cat->UUID);
engine->eventManager.queue(event);
```

The `ClientNetworkEvents` handler receives this event and queues a network message:

```cpp
void ClientNetworkEvents::onEvent(const Event &event) {
    if (event.type() == EventTypes::NETWORKED_SPAWN) {
        NetStruct c;
        c.ownerClientId = event.getAs<uint32_t>("OwnerClientId").value();
        c.position = event.getAs<FloatPair>("Position").value();
        c.textureId = event.getAs<int>("TextureId").value();
        c.uuid = event.getAs<__uint128_t>("UUID").value();
        networkManager->queueCreate(c);
    }
}
```

Similarly, position updates are sent via `NETWORKED_UPDATE` events:

```cpp
if (clientId_ != -1 && networkConnected_) {
    Event event = Event(EventTypes::NETWORKED_UPDATE);
    event.setUInt32("OwnerClientId", clientId_);
    event.setFloatPair("Position", *cat->getComponent<PhysicsData>()->position);
    event.setFloatPair("Velocity", 
                       cat->getComponent<PhysicsData>()->velocity->direction);
    event.setUUID("UUID", cat->UUID);
    engine->eventManager.queue(event);
}
```

**Gameplay Impact:** Networked events enable multiplayer functionality without requiring game logic to understand network protocol details. The event system provides a clean abstraction layer between gameplay and networking.

#### Replay System Integration

The replay system demonstrates event-driven architecture through **event-controlled recording and server state playback**. The replay system records server state snapshots (not events directly) but is controlled entirely through the event system.

**Replay Control via Input Events:**

Recording is triggered through the event system. When the 'R' key is pressed, `InputSystem` emits a `KEY_PRESSED` event with `START_RECORDING`. The `PlayerController` handler receives this event and calls `toggleRecording()`:

```cpp
// In PlayerController::onEvent()
case START_RECORDING:
    if (game) game->toggleRecording();
    break;
```

The `toggleRecording()` method starts or stops recording:

```cpp
void NetworkedGame::toggleRecording() {
    if (inReplayMode_) return;  // Cannot record during replay
    
    if (replayManager_.isRecording()) {
        replayManager_.stopRecording();
        INFO_LOG("NetworkedGame", "Stopped recording replay.");
    } else {
        replayManager_.startRecording("my_match.replay");
        INFO_LOG("NetworkedGame", "Started recording replay.");
    }
}
```

**Recording Server State:**

During networked gameplay, when server state updates are received, they are automatically written to the replay file if recording is active:

```cpp
// In NetworkedGame::update()
ServerState serverState;
if (networkManager_.receiveStateUpdate(serverState)) {
    // Check to see if we are recording the replay
    // If we are, add it to the replay file.
    if (replayManager_.isRecording()) {
        replayManager_.writeFrame(serverState);
    }
    applyServerState(serverState);
}
```

**Replay Playback:**

Replays are loaded and played back by running the client with the `--replay` flag:

```cpp
// In client_main.cpp
if (argc > 1 && std::string(argv[1]) == "--replay") {
    if (argc > 2) {
        replayFile = argv[2];
        isReplayMode = true;
        if (!game->initForReplay(replayFile)) {
            CRITICAL_LOG("ClientMain", "Failed to load replay file: " + replayFile);
            return 1;
        }
    }
}
```

During replay playback, server state frames are read from the file and applied to reconstruct the game state:

```cpp
if (inReplayMode_) {
    replayTimeAccumulator_ += dtSeconds;
    const float SERVER_TICK_RATE = 1.0f / 120.0f;
    
    while (replayTimeAccumulator_ >= SERVER_TICK_RATE) {
        ServerState nextState;
        if (replayManager_.getNextFrame(nextState)) {
            applyServerState(nextState);
        } else {
            // Replay is over
            break;
        }
        replayTimeAccumulator_ -= SERVER_TICK_RATE;
    }
}
```

**Gameplay Impact:** The replay system demonstrates the power of event-driven architecture: replay controls (start/stop recording, seek) are handled through the same event system as player movement, enabling consistent input handling. The system records server state (not events) for efficiency, but all user interaction with the replay system flows through events.

### Video Demonstration

A comprehensive video demonstration of all features is available at:

[**Video Demonstration**](https://youtu.be/HEEJu5BmSJY)

The video demonstrates the following features and mechanics:

1. **Event-Driven Input Handling**: Player movement responding to input events using WASD controls, showing how the `InputSystem` detects key presses and emits events that are handled by `PlayerController` to update player velocity.

2. **Collision Event Processing**:
   - Win condition demonstration: Player touching the championship cup triggers a collision event that detects the win state
   - Loss condition demonstration: Player touching an enemy triggers a collision event that detects the loss state
   - Shows how collision events enable game logic to respond to physics interactions

3. **Networked Entity Synchronization**:
   - Networked spawn events creating player entities on both server and client instances
   - Networked update events synchronizing player position and state across multiple clients in real-time
   - Demonstrates the bidirectional flow between game logic events and network protocol messages

4. **Replay System Integration**:
   - Replay recording functionality: Pressing the 'R' key to start/stop recording gameplay sessions
   - Replay playback: Loading and playing back recorded gameplay sessions from saved replay files
   - Shows how the replay system integrates with the event-driven architecture for recording controls

The video provides a complete walkthrough of how the event system integrates with input handling, collision detection, networking, and replay functionality, showcasing the decoupled, extensible architecture in action.

## 3.3: Reflection and Analysis

### Successes and Challenges

#### What Worked as Expected

**Event-Driven Input System**

The event-driven input system exceeded expectations. The separation between input detection (`inputHandler`) and input handling (`PlayerController`) enabled clean, testable code. Multiple handlers could subscribe to input events, enabling features like debug logging and replay recording without modifying game logic.

The queued event system provided consistent, predictable input processing. All input in a frame was detected, then all events were processed together, eliminating timing-dependent bugs.

**Networked Event Integration**

The integration between events and networking worked seamlessly. The `ClientNetworkEvents` handler provided a clean bridge between game logic (events) and network protocol (messages). Game code could emit events without understanding network details, and network code could be modified without changing game logic.

The server-centric model with event-driven updates provided authoritative state management while maintaining responsive gameplay through client-side prediction.

**Collision Event System**

Collision events enabled game logic to respond to physics interactions without tight coupling. The win/loss detection in KrishGame (player touching enemy or cup) was implemented by checking collision event data, demonstrating the flexibility of the event system.

#### What Did Not Work as Expected

**Event Parameter Validation**

The optional parameter access (`getAs<T>()`) requires handlers to check for parameter presence, but some handlers used `.value()` directly without checking, leading to crashes when parameters were missing. This was a developer error rather than a design flaw, but it highlighted the need for better error handling or compile-time guarantees.

**Solution:** Added validation checks and used optional chaining consistently. Future improvements could include compile-time parameter validation or runtime parameter schema checking.

**Event Handler Lifetime Management**

The raw pointer-based handler registration required careful lifetime management. Handlers had to outlive their registration, which led to some memory management complexity. In KrishGame, handlers were allocated with `new` and never explicitly deleted, relying on program termination for cleanup.

**Solution:** For production code, smart pointers or a handler registry with automatic cleanup would be preferable. The current design prioritizes performance and simplicity for the assignment scope.

**Collision Event Performance**

Collision events are emitted for every collision pair every frame, which can be hundreds of events per frame with many entities. While the event system itself is efficient, the volume of collision events could become a bottleneck.

**Solution:** Collision events are currently only used for game-specific logic (win/loss detection). Physics resolution happens directly in the collision loop, not through events, to maintain performance. Future optimization could include event filtering or batching.

#### Most Significant Challenges

**Integrating Events with Existing Systems**

The most significant challenge was integrating the event system with existing engine systems (input, physics, networking) without breaking backward compatibility. The input system needed to support both polling (for existing code) and events (for new code).

**Solution:** Maintained both APIs simultaneously. The `inputHandler` provides polling methods for backward compatibility while also emitting events. This required careful design to ensure both systems worked correctly.

**Network Event Synchronization**

Ensuring networked events were processed in the correct order and at the right time relative to network state updates was challenging. Events needed to be queued before network transmission, but network state needed to be applied before event processing in some cases.

**Solution:** Established a clear frame order: input detection → event queuing → network transmission → server state application → event processing. This order ensures events reflect the correct game state.

**Event Type Management**

Managing event type enums and ensuring consistency across the codebase was challenging. New event types needed to be added to `EventTypes.h`, and all handlers needed to be aware of available types.

**Solution:** Used a centralized `EventTypes.h` file with clear documentation. Future improvements could include code generation or a more sophisticated type system.

### Critical Evaluation

#### If I Could Start Over

**Stronger Type Safety**

If starting over, I would implement stronger compile-time type safety for events. The current system uses runtime type checking (`std::holds_alternative`), which can fail at runtime. A compile-time event type system using templates or code generation could provide better guarantees.

**Example Improvement:**
```cpp
// Hypothetical compile-time safe event
template<EventType T>
class TypedEvent {
    // Type-specific parameter access
    // Compile-time validation
};
```

**Handler Registry with Automatic Cleanup**

I would implement a handler registry that manages handler lifetimes automatically, using smart pointers or a registration system that tracks handler ownership. This would eliminate manual lifetime management and prevent use-after-free errors.

**Event Batching and Filtering**

For high-frequency events like collisions, I would implement event batching (combining multiple events of the same type) and filtering (only emitting events that have registered handlers). This would reduce event processing overhead.

**Event Serialization for Networking**

Currently, events are converted to network protocol messages manually in handlers. A generic event serialization system would enable automatic network transmission of any event type, reducing boilerplate code.

#### Limitations of Current System

**Single-Threaded Design**

The current event system assumes single-threaded use. Multi-threaded event emission would require mutex protection, which could become a bottleneck. For truly multi-threaded systems, a lock-free queue or thread-local event queues would be necessary.

**No Event Priority or Ordering**

Events are processed in FIFO order with no priority system. Some events (like destruction) might need to be processed before others (like updates), but the current system doesn't support this.

**Limited Event Filtering**

Handlers receive all events of a subscribed type. There's no way to filter events based on parameter values (e.g., only handle collisions involving the player entity) without checking parameters in the handler.

**Replay System Records State, Not Events**

The replay system records server state snapshots rather than events directly. This design choice prioritizes efficiency (state snapshots are more compact than event sequences) but means that event-driven gameplay logic cannot be directly replayed. The replay system reconstructs game state from server snapshots, which works well for networked games but doesn't capture the event sequence that led to that state.

**Memory Overhead**

The event system has some memory overhead:
- Each event stores a parameter map (unordered_map overhead)
- Event queue stores copies of events
- Handler map stores vectors of pointers

For high-frequency events, this overhead could become significant, though it's acceptable for the current use cases.

#### Design Trade-offs

**Flexibility vs. Performance**

The current design prioritizes flexibility (string-keyed parameters, variant-based storage) over performance (direct member access, compile-time dispatch). For extremely high-performance scenarios, a more rigid event structure might be preferable.

**Simplicity vs. Features**

The current design is intentionally simple (single-threaded, FIFO queue, raw pointers) to reduce complexity. More sophisticated features (priority, filtering, multi-threading) would increase complexity significantly.

**Type Safety vs. Ease of Use**

The optional parameter access provides type safety but requires verbose error checking. A less safe but more convenient API might be preferable for rapid prototyping, though the current design is better for production code.