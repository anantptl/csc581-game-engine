# Milestone 5 – Final Engine Design Reflection

## Introduction

Over the course of this semester, my team and I have designed and implemented a comprehensive game engine from scratch, building three distinct games on top of it: **KrishGame** (a platformer with moving platforms and enemies), **ShooterGame** (an apple shooter game similar to bubble shooter), and **PlinkoGame** (a gambling simulator mimicking the classic Plinko game). This writeup reflects on our engine's evolution, design decisions, successes, failures, and the lessons learned throughout this journey.

The engine we built supports a wide range of features: entity-component architecture, physics simulation with collision detection, event-driven input handling, networked multiplayer gameplay, replay system, and more. As we progressed from our first game to our third, we discovered both the strengths and weaknesses of our initial design choices, leading to iterative improvements and sometimes painful refactoring.

## LLM Disclosure

I used LLMs (Grok) to assist in extracting relevant code snippets from the codebase and to refine wording and sentence structure throughout this writeup. All technical content, design decisions, and implementation details reflect my own work and understanding of the system.

## Engine Architecture and Core Design Decisions

### The IGame Interface: Foundation for Flexibility

One of our earliest and most successful design decisions was creating the `IGame` interface, which defines the contract that all games must implement:

```cpp
struct IGame {
    virtual void firstWord(Engine* engine) = 0;
    virtual int init() = 0;
    virtual void update(float dtSeconds) = 0;
    virtual void fixedUpdate(float fixedDeltaTime) = 0;
    virtual void render() {}
    virtual void end() {}
};
```

This simple interface provided the abstraction layer that allowed us to swap games without modifying the engine core. The `Engine` class owns a `std::unique_ptr<IGame>`, creating a clean separation between engine systems and game-specific logic. This design enabled us to build three completely different games while sharing the same engine infrastructure.


### Component System: From Monolithic to Modular

Our entity-component system evolved significantly over the semester. Initially, we had a monolithic `Entity` class with hardcoded properties. As we built more games, we realized we needed flexibility, leading us to implement a component-based architecture.

```cpp
struct Entity {
    template<typename T>
    T* getComponent() {
        const uint8_t cid = AutoComponentID<T>::value();
        if (!(componentMask & (1ull << cid))) return nullptr;
        return static_cast<T*>(components[cid]);
    }
    
    template<typename T>
    void registerComponent(T* comp) {
        const uint8_t cid = AutoComponentID<T>::value();
        components[cid] = comp;
        componentMask |= (1ull << cid);
    }
    
private:
    Component* components[MAX_COMPONENTS] = {};
    uint64_t componentMask = 0;
};
```

The component system uses a bitmask for efficient type checking and stores components in a fixed-size array. This design choice prioritized performance over flexibility—we can only have `MAX_COMPONENTS` (8) components per entity, but the access is O(1) and cache-friendly.

**Key Components:**
- `PhysicsData`: Handles position, velocity, acceleration, mass, friction, and collision shapes
- `GraphicsData`: Manages texture rendering, animation frames, and sprite sheets

The component system proved invaluable when building our second and third games. For example, ShooterGame needed entities that could be shot and destroyed, while PlinkoGame needed entities that bounced realistically. Both games could reuse the same `PhysicsData` component with different configurations.


### Event-Driven Architecture: Decoupling Systems

One of our most impactful architectural decisions was transitioning to an event-driven system. Initially, we had direct function calls between systems, creating tight coupling. The event system changed everything:

```cpp
class EventManager {
    void registerHandler(const std::vector<int>& eventNames, EventHandler* handler);
    void queue(const Event& e);
    void processQueuedEvents();
    
private:
    std::unordered_map<int, HandlerList> m_handlers;
    std::queue<Event> m_queue;
};
```

The event system enabled:
1. **Input System Integration**: Input changes are automatically converted to events, allowing multiple handlers to respond (e.g., both `PlayerController` and debug systems can handle key presses)
2. **Network Synchronization**: Network events can be serialized and sent over the wire
3. **Replay System**: Events can be recorded and replayed, enabling our replay feature
4. **Loose Coupling**: Systems communicate through events rather than direct dependencies

This architecture proved especially valuable when we added networking. The same input events that drive local gameplay can be serialized and sent to the server, maintaining consistency between local and networked play.


### Physics System: Robust but Complex

Our physics system implements a full 2D physics simulation with:
- Gravity application
- Collision detection (SAT algorithm for polygons, circle-circle, circle-polygon)
- Collision resolution with impulse-based response
- Friction and restitution
- Support for multiple shape types (circles, ellipses, polygons)

```cpp
class Physics {
    static void applyGravity(Entity &entity, float dt);
    static CollisionInfo checkCollision(Entity &a, Entity &b);
    static void resolveCollision(Entity &entityA, Entity &entityB, 
                                 const CollisionInfo &collision);
    static void stepPhysics(std::vector<Entity *> &ents, float dt);
};
```

The physics system worked well across all three games, but we discovered some limitations:
- **Performance**: O(n²) collision detection becomes expensive with many entities
- **Determinism**: Floating-point precision issues made networked physics challenging
- **Complexity**: The physics code is dense and difficult to debug

Despite these challenges, the physics system was one of our most reused components. All three games relied on it heavily, with only configuration changes (gravity strength, friction coefficients) needed between games.


### Networking: The Double-Edged Sword

Our networking implementation uses ZeroMQ for client-server communication. The architecture supports:
- Client-server entity synchronization
- Authoritative server simulation
- State snapshots and delta updates
- Entity ownership management

```cpp
class NetworkManager {
    bool initializeClient(const std::string &serverAddress, 
                         int pushPort, int subPort, int clientId);
    void queueMoveBatch(const std::vector<NetStruct> &batch);
    void queueCreate(const NetStruct &create);
    void queueDestroy(const NetStruct &destroy);
};
```

Networking was both a blessing and a curse. It enabled multiplayer functionality and our replay system (which records server state snapshots), but it also introduced significant complexity. Each game needed to handle:
- Network connection state
- Server state synchronization
- Entity creation/destruction over the network
- Client prediction and server reconciliation

The networking code became one of the most game-specific parts of our implementation, requiring custom logic in each game's `NetworkedGame` class.

## Evolution of the Engine: From First to Third Game

### KrishGame: The Foundation

KrishGame was our first game—a platformer with moving platforms, enemies, and checkpoints. This game established the patterns we would follow (and sometimes break) in subsequent games.

**What We Learned:**
- The component system worked well for separating concerns
- Physics integration was straightforward once we understood the component model
- Networking added significant complexity but enabled interesting features

**Challenges:**
- We had to build many systems from scratch
- Debugging was difficult without proper tooling
- Performance wasn't a concern initially, but became one later


### ShooterGame: Pushing Boundaries

ShooterGame was our second game—an apple shooter where players aim and shoot fruit balls to match colors. This game forced us to extend the engine in new ways.

**New Requirements:**
- Bullet/projectile system with trajectory calculation
- Color matching logic
- Score tracking
- Game over conditions
- Different input handling (aiming vs. movement)

**What Changed:**
- We added bullet entities with custom physics behavior
- Input system needed to support trajectory adjustment (A/D keys)
- We implemented game state management (score, game over)
- Collision detection needed to distinguish between collectible fruits and bullets

**Code Reuse:**
- ~60% of `NetworkedGame.cpp` was reused from KrishGame
- Physics system required no changes
- Component system handled new entity types seamlessly
- Event system enabled new input patterns

The main differences were in game-specific logic: bullet spawning, trajectory calculation, and collision handling for collectibles. The engine infrastructure held up well.


### PlinkoGame: Simplifying Complexity

PlinkoGame was our third game—a gambling simulator where a ball drops through pegs, bouncing randomly. This game was simpler in some ways but required different physics behavior.

**New Requirements:**
- Random ball movement with boundary constraints
- Peg collision that changes trajectory
- No player control (ball moves autonomously)
- Different visual layout (pegs instead of platforms)

**What Changed:**
- Physics system needed random velocity adjustments
- No player controller needed (unlike the other games)
- Simpler networking (fewer entities, less state)
- Different collision patterns (ball-peg interactions)

**Code Reuse:**
- ~55% of `NetworkedGame.cpp` was reused
- Physics system worked with minimal changes
- Event system was underutilized (no input handling needed)
- Networking was simpler but still required custom logic

Interestingly, PlinkoGame required less code than ShooterGame but still needed significant game-specific logic for the random ball movement and peg layout.


## Code Reuse Analysis

To quantify our code reuse, I compared the three games' implementations using diff tools. Here are the findings:

### NetworkedGame Implementation Comparison

| Game | Lines of Code | Shared with Game 1 | Shared with Game 2 | Unique Code |
|------|---------------|-------------------|-------------------|-------------|
| KrishGame | 546 | 100% | ~60% | ~40% |
| ShooterGame | 831 | ~60% | 100% | ~40% |
| PlinkoGame | 564 | ~55% | ~50% | ~45% |

**Key Observations:**

1. **Header Files**: The `NetworkedGame.h` files share significant structure but have notable differences. Similarity analysis shows:
   - KrishGame ↔ ShooterGame: ~66% similarity
   - KrishGame ↔ PlinkoGame: ~71% similarity  
   - ShooterGame ↔ PlinkoGame: ~89% similarity (most similar pair)
   
   The main differences are in private member variables:
   - KrishGame: `brickTextureID_`, `spriteTextureID_`, `enemyTextureID_`, `checkpointCupTextureID_`, `movingPlatform`, `cat`
   - ShooterGame: `fruitTextureIDs_`, `playerTextureID_`, `fruitBalls_`, `appleBall_`, `bullets_`, `bulletTrajectoryAngle_`
   - PlinkoGame: `fruitTextureIDs_`, `fruitBalls_`, `appleBall_`, `collectibleFruits_`

2. **Implementation Files**: The `.cpp` files share significant infrastructure:
   - Network initialization: ~90% shared
   - Replay system: ~95% shared
   - Server state application: ~85% shared
   - Collision detection loop: ~70% shared
   - Game-specific logic: ~30-40% unique per game

3. **Main Files**: The `main.cpp` files are **100% identical** across all three games, demonstrating perfect reuse of the engine initialization pattern.


### Overall Code Reuse Statistics

**Engine Core (MainProject):**
- ~95% of engine code was reused across all games
- Only game-specific extensions were added (no modifications to core systems)

**Game Implementations:**
- **Infrastructure Code**: ~75% shared (networking, replay, entity management)
- **Game Logic**: ~30% shared (each game has unique mechanics)
- **Rendering**: ~80% shared (same rendering pipeline, different assets)

**Total Reuse Across Games:**
- **KrishGame → ShooterGame**: ~65% of game-specific code reused
- **KrishGame → PlinkoGame**: ~60% of game-specific code reused
- **ShooterGame → PlinkoGame**: ~55% of game-specific code reused

### Why These Numbers?

**High Reuse (75%+):**
- Engine infrastructure (physics, rendering, networking)
- Entity management and component system
- Event system and input handling
- Replay system (built on networking)

**Medium Reuse (50-75%):**
- NetworkedGame base class structure
- Collision detection patterns
- Entity creation/destruction logic

**Low Reuse (30-50%):**
- Game-specific mechanics (bullet system, peg layout, platform movement)
- Game state management (score, win/loss conditions)
- Input handling patterns (each game has different controls)

**Analysis:**
Our code reuse percentages reflect a successful engine design. The high reuse in infrastructure code (75%+) shows that our engine abstractions worked well. The lower reuse in game logic (30-50%) is expected and healthy—each game should have unique mechanics. If game logic reuse was too high, it would indicate we weren't building diverse enough games.

The fact that we achieved ~60-65% overall reuse between games is a strong indicator that our engine design was successful. We met our goal of creating a reusable engine while still allowing each game to have distinct gameplay.


## What Worked: Design Decisions That Paid Off

### 1. The IGame Interface

The `IGame` interface was our best design decision. It provided a clean abstraction that allowed us to:
- Swap games without engine modifications
- Test engine features independently of game logic
- Build games in parallel (different team members could work on different games)

**Evidence**: All three games implement `IGame` identically, and the engine never needs to know which game is running.


### 2. Component System

The component system enabled flexible entity composition. We could create entities with different behaviors by mixing and matching components:
- Physics entities: `PhysicsData` + `GraphicsData`
- Static platforms: `GraphicsData` only (no physics)
- Animated sprites: `GraphicsData` with frame animation

**Evidence**: All three games use the same component types, just with different configurations.


### 3. Event-Driven Input

The event-driven input system decoupled input detection from input handling. This enabled:
- Multiple handlers for the same input (debug + gameplay)
- Easy replay system (record events, replay them)
- Network synchronization (serialize events, send over network)

**Evidence**: The replay system works by recording and replaying input events, proving the architecture's flexibility.


### 4. Networking Abstraction

While networking was complex, our abstraction (NetworkManager) allowed games to use networking without understanding ZeroMQ details. Games just call `queueCreate()`, `queueDestroy()`, etc.

**Evidence**: All three games use the same networking API, despite having different networking needs.


## What Didn't Work: Lessons Learned

### 1. Premature Optimization

We spent significant time optimizing the physics system early, but our games never had enough entities to justify the complexity. The O(n²) collision detection was fine for our use cases.

**Lesson**: Profile first, optimize second. We should have built simpler systems and optimized only when needed.


### 2. Over-Engineering the Component System

Our component system uses a bitmask and fixed-size array, which is efficient but limits flexibility. We can only have 8 components per entity, and adding new component types requires modifying the engine.

**Lesson**: Sometimes a simpler design (e.g., `std::unordered_map<TypeIndex, Component*>)` would have been more flexible, even if slightly less performant.

### 3. Networking Complexity

Networking added significant complexity to every game. Each game needed custom networking logic, defeating the purpose of having a reusable engine.

**Lesson**: Networking should have been more abstracted. Games shouldn't need to know about server state synchronization—that should be handled by the engine.

### 4. Lack of Tooling

We had no visual debugging tools, no entity inspector, no performance profiler. Debugging was done through console logs, which was slow and error-prone.

**Lesson**: Invest in tooling early. A simple entity inspector would have saved hours of debugging.

### 5. Inconsistent Patterns

As we built more games, we developed inconsistent patterns. Some games use events for everything, others use direct function calls. Some games manage state in `NetworkedGame`, others in separate classes.

**Lesson**: Establish patterns early and stick to them. Code reviews would have caught inconsistencies.

## If We Started Over: What Would We Do Differently?

### 1. Design for Testability

We didn't write unit tests, and it showed. Bugs were discovered late, and refactoring was risky. If we started over, we would:
- Write tests for core systems (physics, networking, events)
- Design systems to be testable (dependency injection, interfaces)
- Use test-driven development for critical paths

**Why**: Tests would have caught bugs earlier and given us confidence to refactor.

### 2. Better Abstraction Layers

Our networking code is too game-specific. If we started over, we would:
- Create a `NetworkedEntity` base class that handles synchronization
- Move server state management into the engine
- Provide higher-level networking APIs (e.g., `spawnNetworkedEntity()`)

**Why**: Games shouldn't need to understand network protocols. The engine should handle it.

### 3. Invest in Tooling Earlier

We should have built:
- Entity inspector (view/modify entity properties at runtime)
- Performance profiler (identify bottlenecks)
- Network debugger (visualize network traffic)
- Level editor (place entities visually)

**Why**: Tooling would have accelerated development and reduced bugs.


### 4. Simpler Physics Initially

Our physics system is feature-complete but complex. If we started over, we would:
- Start with simple AABB collision detection
- Add features only when needed (SAT, circles, etc.)
- Profile and optimize incrementally

**Why**: We over-engineered physics. A simpler system would have been sufficient and easier to debug.

### 5. Consistent Architecture Patterns

We would establish patterns early:
- All game logic in `IGame` subclasses
- All entity creation through factory methods
- All state changes through events
- All networking through engine APIs

**Why**: Consistency makes code easier to understand and maintain.

## What We'd Do the Same: Successful Patterns

### 1. The IGame Interface

This was perfect. We'd keep it exactly as is.

### 2. Component System (with modifications)

The component system worked well, but we'd make it more flexible:
- Use `std::unordered_map` instead of fixed array (flexibility over performance)
- Support component removal
- Add component lifecycle hooks

### 3. Event System

The event system was a success. We'd keep it but add:
- Event filtering (subscribe to events matching criteria)
- Event priorities (process high-priority events first)
- Event batching (group related events)

### 4. Separation of Concerns

Our separation between engine and game code was good. We'd maintain this strict boundary.

### 5. Incremental Development

We built the engine incrementally, adding features as needed. This approach worked well and we'd continue it.

## Reflection on Design Goals

### Did We Achieve Reusability?

**Yes, with caveats.** We achieved ~60-65% code reuse between games, which is strong. However, some systems (especially networking) required too much game-specific code. Our goal was to build a reusable engine, and we mostly succeeded, but there's room for improvement.

### Did We Design for the Future?

**Partially.** Some systems (component system, event system) are extensible and future-proof. Others (physics, networking) are harder to extend. If we were building a fourth game, we'd likely need to modify engine code, which suggests our abstractions weren't perfect.

### Did We Follow Best Practices?

**Mixed.** We followed SOLID principles in some areas (IGame interface, component system) but violated them in others (tight coupling in networking). We used modern C++ features (smart pointers, templates) but sometimes over-complicated simple problems.

## Conclusion

Building a game engine from scratch was a challenging but rewarding experience. We learned that good architecture requires balancing many competing concerns: performance vs. flexibility, simplicity vs. features, abstraction vs. control.

Our engine successfully supported three diverse games, demonstrating that our core design decisions were sound. The IGame interface, component system, and event architecture proved to be solid foundations. However, we also learned that some systems (networking, physics) needed better abstractions, and that tooling is just as important as the engine itself.

The ~60-65% code reuse we achieved is a testament to our engine's reusability, but it also shows that game-specific logic will always be necessary. The goal isn't 100% reuse—it's creating an engine that makes building games easier, and we succeeded in that.

If we were to continue this project, we'd focus on:
1. Better networking abstractions
2. Development tooling
3. More comprehensive testing
4. Performance profiling and optimization
5. Documentation and examples

But for a semester project, we're proud of what we built. We created a functional game engine that supported three distinct games, learned valuable lessons about software architecture, and gained experience with complex systems design. That's a success in our book.


---

## Appendix: Video Demonstrations

The following video demonstrations show all three games built on our engine, demonstrating the engine's reusability and the diversity of games it supports.

### Game Demonstrations

**Video 1: KrishGame Gameplay**
[Watch on YouTube](https://youtu.be/ycWjPhYpy-c)

This video demonstrates the platformer mechanics built on our engine, showcasing physics-based movement, collision detection, entity management, moving platforms, enemies, and checkpoints.

**Video 2: ShooterGame Gameplay**
[Watch on YouTube](https://youtu.be/HPCn4Iltu1g)

This video shows the shooter mechanics, highlighting the bullet system, trajectory calculation, aiming mechanics, and color-matching gameplay that required game-specific extensions to the engine.

**Video 3: PlinkoGame Gameplay**
[Watch on YouTube](https://youtu.be/BTkB9pXYij8)

This video illustrates the Plinko mechanics, demonstrating how the same physics system handles different gameplay requirements (random ball movement vs. player-controlled movement) with pegs, ball physics, and autonomous gameplay.

