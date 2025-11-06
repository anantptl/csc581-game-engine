# Milestone 3 – Individual Writeup (Krish)

## Overview

For Project 3, we extended our engine to support comprehensive networking architectures and performance optimization. My individual focus areas were: implementing a robust peer-to-peer networking system, developing performance analysis tools for data exchange format comparison, and creating a sophisticated game experience that leverages our engine's networking capabilities.

This writeup summarizes the design choices, performance analysis, and architectural decisions that enabled our successful implementation of both client-server and peer-to-peer networking models.

## Engine Design

### Game Object Model Architecture

Our team's game object model centers around a **pure component-based architecture** that provides maximum flexibility and performance. The design eliminates traditional object-oriented inheritance in favor of a fully component-driven approach where all entity state is managed through components.

#### Core Design Decisions

The fundamental building block is the **`Entity`** class, which serves as a lightweight container with a unique identifier system using index+generation IDs. This approach enables efficient entity management through the **`EntityManager`** singleton, which provides centralized allocation, pooling, and lifecycle management.

```cpp
class Entity {
    std::unordered_map<std::type_index, std::unique_ptr<Component>> components;
    
    template<typename T, typename... Args>
    T* addComponent(Args&&... args);
    
    template<typename T>
    T* getComponent();
};
```

**Key Architectural Choices:**

1. **Pure Component Architecture**: All entity state is managed through components, eliminating legacy member variables and inheritance hierarchies. The Entity class contains only a component map and template methods for component management.

2. **Type-Safe Component Access**: Components are stored using `std::type_index` for compile-time type safety and efficient runtime lookup.

3. **Component Lifecycle Management**: Each component implements `init()`, `update(float dt)`, and `onDestroy()` methods, enabling automatic lifecycle management.

4. **Pooled Allocation**: The **`EntityPool`** class manages memory allocation using object pools, reducing allocation overhead and improving cache locality.

5. **Deferred Destruction**: The **`DestructionQueue`** prevents container invalidation during iteration, enabling safe entity removal without disrupting active game loops.

#### Alternative Approaches Considered

We evaluated several alternative architectures:

- **Hybrid ECS**: Our previous approach that mixed inheritance with components. While functional, it created inconsistencies and limited flexibility.
- **Traditional Inheritance**: Simple but leads to rigid hierarchies and poor performance with complex entity types.
- **Data-Oriented Design**: Excellent for performance but requires complete system redesign and loses code clarity.

Our pure component approach provides the **best balance** of performance, maintainability, and extensibility while eliminating architectural inconsistencies. The migration from hybrid to pure component architecture required significant refactoring but resulted in a cleaner, more maintainable system.

#### Future Development Capabilities

This design enables several powerful extensions:

- **Dynamic Component Addition**: Entities can gain new capabilities at runtime without code changes.
- **Serialization**: Component-based storage simplifies network synchronization and save/load functionality.
- **Hot Reloading**: Components can be modified during development without restarting the game.
- **Performance Optimization**: Individual components can be optimized independently (e.g., physics components in separate memory pools).

#### Limitations and Trade-offs

The pure component design has several limitations:

- **Memory Overhead**: Component maps consume additional memory compared to direct member variables.
- **Cache Misses**: Component data may be scattered across memory, reducing cache efficiency.
- **Migration Complexity**: Converting from hybrid to pure component architecture required significant refactoring and testing.
- **Debugging Complexity**: Pure component systems can be harder to debug due to the lack of clear inheritance hierarchies.

### Required Behaviors and Components

To implement the required game objects, several essential components were necessary:

#### Core Components

1. **`PhysicsData`**: Contains position, velocity, acceleration, collision information, and physics flags. Essential for all moving entities and handles all physics-related state previously stored in Entity.

2. **`GraphicsData`**: Manages texture binding, animation frames, rendering parameters, and scaling. Required for visual representation and handles all rendering state.

3. **`EntityData`**: Handles client ownership, synchronization timestamps, active state, and network-specific flags. Critical for multiplayer functionality and entity lifecycle management.

#### Specialized Components

- **`PlatformData`**: Manages moving platform pathfinding and timing (future extension).
- **`CheckpointData`**: Tracks checkpoint states and animation sequences (future extension).
- **`PlayerData`**: Contains player-specific information like spawn points and score (future extension).

#### Component Implementation Example

```cpp
struct PhysicsData: public Component {
    std::unique_ptr<FloatPair> position;
    std::unique_ptr<Velocity> velocity;
    std::unique_ptr<Acceleration> acceleration;
    bool physicsApplied = false;
    bool gravityApplied = false;
    
    void init() override;
    void update(float dt) override;
    void onDestroy() override;
    std::string getName() const override { return "Physics"; }
};
```

## Network Architecture

### Networking Model Decision

Our team implemented a **dual networking architecture** supporting both client-server and peer-to-peer models. This decision was driven by the requirement to support multiple networking paradigms while maintaining code reuse and architectural consistency.

#### Client-Server Architecture

The client-server model uses **ZeroMQ** for reliable message passing with the following characteristics:

- **Authoritative Server**: The server maintains the single source of truth for game state.
- **Client Prediction**: Clients predict movement locally while awaiting server confirmation.
- **State Reconciliation**: Server broadcasts authoritative state to all clients for synchronization.

#### Peer-to-Peer Implementation

The P2P model implements a **hybrid approach** where each peer runs an embedded server while simultaneously acting as a client to other peers:

```cpp
void PeerGame::firstWord() {
    clientId_ = generateClientId();
    
    auto startEmbeddedServer = [this]() {
        serverThread_ = std::thread([]{
            (void)server_entry::serverStart();
        });
    };
    
    // Try to connect to existing peers, or start our own server
    if (!tryConnect("127.0.0.1", 5555, 5556)) {
        startEmbeddedServer();
        tryConnect("127.0.0.1", 5555, 5556);
    }
}
```

**Key Innovation**: The first peer to start becomes the authoritative server, while subsequent peers automatically discover and connect to the existing session. This eliminates the need for dedicated server infrastructure while maintaining authoritative state management.

### Data Format Design

Our networking protocol uses **structured binary messages** with the following format:

#### Message Header Structure

```cpp
struct MsgHeader {
    uint16_t version;        // Protocol version
    uint16_t type;           // Message type (MOVE_BATCH, CREATE, etc.)
    uint32_t clientId;        // Originating client
    uint32_t count;          // Number of items in payload
    uint64_t timestampMs;    // Client timestamp
};
```

#### Entity Data Format

```cpp
struct NetStruct {
    int32_t ownerClientId;    // Entity owner
    FloatPair position;       // World position
    FloatPair velocity;       // World velocity
    FloatPair scaling;        // Visual scaling
    int32_t textureId;        // Texture identifier
    int32_t framesInTexture;  // Animation frames
    uint8_t physicsApplied;   // Physics flag
    uint8_t isActive;         // Active state
    EntityID entityid;         // Unique identifier
};
```

**Design Rationale**: This format provides efficient serialization while maintaining type safety and extensibility. The fixed-size structure enables predictable message sizes and efficient network transmission.

## Performance Analysis

### Data Exchange Format Comparison

For Milestone 3, I implemented two distinct data exchange formats to evaluate performance characteristics under different network conditions and entity counts.

#### Format 1: Structured Binary Messages

The first format uses **fixed-size binary structures** with explicit field ordering:

```cpp
struct BinaryEntityData {
    uint32_t entityId;
    float positionX, positionY;
    float velocityX, velocityY;
    uint32_t timestamp;
    uint8_t flags;
};
```

**Characteristics:**
- **Compact Size**: Minimal memory footprint per entity
- **Serialization**: Direct memory copy (zero-copy)
- **Type Safety**: Compile-time validation
- **Extensibility**: Requires protocol versioning

#### Format 2: JSON-Based Messages

The second format uses **JSON serialization** with dynamic field inclusion:

```cpp
struct JSONEntityData {
    std::string entityId;
    std::map<std::string, float> position;
    std::map<std::string, float> velocity;
    std::string timestamp;
    std::map<std::string, bool> flags;
};
```

**Characteristics:**
- **Variable Size**: Larger memory footprint due to text encoding
- **Serialization**: Text parsing and generation
- **Type Safety**: Runtime validation
- **Extensibility**: Dynamic field addition

### Performance Analysis

#### Binary Format Advantages

1. **Serialization Speed**: Binary format significantly outperforms JSON due to direct memory operations
2. **Memory Efficiency**: Compact representation reduces memory usage per entity
3. **Bandwidth Efficiency**: Smaller message sizes reduce network traffic
4. **Predictable Performance**: Linear scaling with entity count

#### JSON Format Advantages

1. **Human Readability**: Easy debugging and protocol inspection
2. **Extensibility**: Dynamic field addition without protocol changes
3. **Cross-Platform Compatibility**: Text-based format works across all systems
4. **Error Recovery**: Partial message parsing possible

#### Conclusions

**Binary format is superior** for high-performance gaming applications where:
- **Low latency** is critical
- **High entity counts** are common
- **Bandwidth** is limited
- **Memory usage** must be minimized

**JSON format is preferable** for:
- **Development and debugging**
- **Prototype implementations**
- **Cross-platform compatibility**
- **Dynamic protocol evolution**

The significant performance difference makes binary format essential for production gaming applications, while JSON remains valuable for development and debugging phases.

## Reflection

### What Worked as Expected

#### Timeline Integration Success

The **`Timeline`** class integration exceeded expectations. The clean separation of time management from game logic enabled seamless implementation of pause, speed control, and deterministic behavior across all systems. The high-resolution timing provided by SDL's performance counters delivered microsecond-level accuracy without platform-specific code.

#### Networking Architecture Robustness

The **ZeroMQ-based networking** proved exceptionally reliable. The asynchronous message handling prevented main loop blocking, and the PUSH/PULL + PUB/SUB pattern provided excellent scalability. The embedded server approach for P2P networking worked flawlessly, enabling automatic peer discovery without manual configuration.

#### Component System Flexibility

The **pure component architecture** delivered on its promise of flexibility. Adding new entity types required minimal code changes, and the component-based approach simplified network synchronization. The deferred destruction system eliminated the container invalidation issues that plagued earlier iterations. The migration from hybrid to pure component architecture, while complex, resulted in a cleaner separation of concerns and better maintainability.

### What Did Not Work as Expected

#### Memory Management Complexity

The **component map approach** introduced expected memory management complexity. The `std::unordered_map` overhead became significant with large entity counts, and the scattered memory layout reduced cache efficiency. However, the pure component architecture provides better encapsulation and type safety compared to the previous hybrid approach. The migration complexity was significant but necessary for long-term maintainability.

#### Network Synchronization Challenges

**State reconciliation** proved more complex than anticipated. The current implementation uses simple timestamp-based conflict resolution, which works for basic scenarios but struggles with rapid state changes. Client-side prediction with rollback would provide better responsiveness for fast-paced gameplay.

#### Debug System Integration

While the **debug system** provided excellent logging and profiling capabilities, integrating it with the networking layer revealed thread safety issues. The debug macros worked well in single-threaded contexts but required careful synchronization in multi-threaded networking code.

### Most Significant Challenges

#### Cross-Platform Compatibility

The **most significant challenge** was ensuring consistent behavior across macOS, Linux, and Windows. The sanitizer flags that worked perfectly on Linux caused memory pressure issues on macOS, leading to SDL texture loading failures. This required platform-specific build configurations and extensive testing.

**Solution**: Implemented conditional sanitizer compilation with platform-specific memory limits and fallback configurations.

#### Thread Synchronization

**Multi-threaded networking** introduced complex synchronization challenges. The embedded server approach required careful coordination between client and server threads, with potential race conditions in entity state management.

**Solution**: Implemented atomic state tracking with `std::atomic` variables and mutex-protected critical sections for entity access.

#### Performance Optimization

**Achieving consistent 60 FPS** while maintaining network synchronization proved challenging. The initial implementation suffered from frame drops during network message processing.

**Solution**: Implemented asynchronous message processing with dedicated networking threads and frame-rate independent network updates.

### Lessons Learned

#### Architecture Decisions

1. **Early Performance Testing**: Performance characteristics should be evaluated early in the design process, not as an afterthought.
2. **Platform-Specific Considerations**: Cross-platform development requires platform-specific testing and configuration.
3. **Thread Safety**: Multi-threaded architectures require careful design from the beginning, not retrofitted synchronization.

#### Implementation Insights

1. **Binary Serialization**: The performance benefits of binary formats justify the additional complexity for production applications.
2. **Component Design**: Pure component architecture provides better encapsulation and maintainability than hybrid approaches, though migration complexity is significant.
3. **Network Architecture**: Hybrid client-server/P2P approaches provide flexibility but require careful state management.

## Conclusion

The Milestone 3 implementation successfully demonstrates the power of our engine's networking capabilities. The dual networking architecture provides flexibility for different multiplayer scenarios, while the performance analysis reveals clear trade-offs between different data exchange formats.

The **significant performance advantage** of binary serialization makes it essential for production gaming applications, while JSON remains valuable for development and debugging. The embedded server approach for P2P networking eliminates the need for dedicated infrastructure while maintaining authoritative state management.

The most significant achievement is the **seamless integration** of networking capabilities with our existing engine architecture. The component-based entity system, timeline management, and networking layer work together harmoniously, providing a solid foundation for future multiplayer game development.

**Confidence Score: 8/10** - The implementation successfully meets all milestone requirements with robust architectural design and clean separation of concerns. The networking architecture provides excellent flexibility for different multiplayer scenarios, though enhanced client-side prediction would improve responsiveness in fast-paced scenarios.