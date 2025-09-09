# Milestone 1 Individual Writeup - KrishGame

## Task 1: Game Loop and Window Management

**Full Credit Achieved** - The KrishGame project successfully implements a complete game loop with window management through the team's game engine architecture. The game opens a window and renders objects with a fully playable game experience.

The game loop is implemented through the Engine class in the MainProject library, which provides a sophisticated dual-timestep system. The main loop in `Engine::run()` handles both variable timestep updates (called every frame) and fixed timestep updates (called at exactly 60 FPS). This design ensures consistent physics simulation while allowing for variable frame rates. The engine manages SDL initialization, window creation through the WindowManager singleton, and provides a clean interface through the IGame interface that KrishGame implements.

KrishGame leverages this engine architecture by implementing the required `init()`, `update()`, `fixedUpdate()`, and `render()` methods. The game successfully opens a window titled "Gravity Demo with Sprite" and renders multiple game objects including platforms, boxes, and animated checkpoints. The game is fully playable with WASD movement controls, space bar spawning, and scaling controls, demonstrating a complete game loop implementation.

## Task 2: Entity System

**Full Credit Achieved** - KrishGame implements a comprehensive entity system with all required entities present and functional.

The entity system is built on the team's EntityManager singleton class, which provides centralized management of all game objects. The Entity class serves as the fundamental building block, containing position, velocity, acceleration, texture, hitbox, and physics flags. The EntityManager handles entity creation through `instantiateEntity()`, texture loading and assignment, animation updates, and rendering.

KrishGame creates multiple entity types that demonstrate the system's capabilities: static platforms (ground, floating, and high platforms), a moving platform with complex pathfinding, animated checkpoint flags with 26-frame sprite animations, and dynamic box entities that respond to physics. Each entity type is properly configured with appropriate physics settings - platforms have `physicsApplied = false` to remain static, while boxes have `physicsApplied = true` to fall under gravity. The game successfully spawns and manages these entities throughout gameplay, with proper cleanup and memory management handled by the engine.

## Task 3: Physics System

**Full Credit Achieved** - KrishGame showcases a modifiable gravity system that can be applied to entities, with the game demonstrating realistic physics behavior.

The physics system is implemented through the Physics static class, which provides a configurable gravity system with `setGravity()` and `getGravity()` methods. The default gravity weight is set to 500, but can be modified at runtime. The `applyGravity()` method applies gravitational acceleration to entities over time, with velocity capping to prevent unrealistic speeds. The engine automatically applies gravity to all entities with `physicsApplied = true` during each frame.

KrishGame demonstrates this physics system through its box entities, which fall naturally under gravity when spawned. The game implements realistic platformer physics where boxes can land on platforms, jump with appropriate force, and interact with each other through collision resolution. The physics system creates a believable game world where dynamic objects behave according to physical laws while static objects remain fixed. The game also includes a moving platform that follows a complex path, showcasing both physics-based and manually controlled movement systems working together.

## Task 4: Input System

**Full Credit Achieved** - KrishGame uses a sophisticated input system that abstracts physical keys into game actions without relying on SDL events beyond window close.

The input system is implemented through the inputHandler class, which provides an abstraction layer between physical keyboard keys and game actions. The system uses an enum-based KeyID system (UP, DOWN, LEFT, RIGHT, SPAWN, SCALE, CONSTANT_SCALE, RESET) that maps to SDL scan codes internally. This design allows for easy remapping and platform-independent input handling.

KrishGame utilizes this input system extensively for player movement (WASD keys), box spawning (SPACE), window scaling (Q and E keys), and game reset (R key). The input system provides both `keyPressed()` and `keyReleased()` methods for different input scenarios. The game implements input debouncing for spawning to prevent rapid-fire entity creation, and uses the abstract key system to control the most recently spawned box entity. This demonstrates a clean separation between input handling and game logic, with the engine managing SDL event polling while the game focuses on interpreting abstract input actions.

## Task 5: Collision Detection System

**Full Credit Achieved** - KrishGame implements a working collision detection system in the engine with comprehensive collision resolution without errors.

The collision detection system is built on the Physics class, which provides AABB (Axis-Aligned Bounding Box) collision detection through `isAABBIntersecting()` and detailed collision information through `getAABBManifold()`. The system calculates penetration depths and separation directions for accurate collision resolution.

KrishGame implements a comprehensive collision system that handles multiple collision types: box-to-platform collisions for landing mechanics, box-to-box collisions for physics interactions, and box-to-checkpoint collisions for goal achievement. The game uses a sophisticated collision resolution strategy where each collision type has specific handling - landing collisions stop vertical velocity and position entities correctly, box collisions implement physics-based pushing with normalized direction vectors, and checkpoint collisions trigger score updates. The collision system runs every frame and properly updates entity positions and hitboxes after resolution, ensuring no entities pass through each other or get stuck in invalid states.

## Task 6: Scaling System

**Full Credit Achieved** - KrishGame implements scaling functionality in the engine with the game scaling correctly across different modes.

The scaling system is implemented through the WindowManager singleton, which provides two types of scaling: proportional scaling and constant scaling. Proportional scaling changes both window size and render scale (1x, 0.75x, 0.5x), while constant scaling applies additional scale factors (1.0x, 1.5x, 2.0x) on top of the base window scaling. The system uses SDL's `SDL_SetRenderScale()` for hardware-accelerated scaling.

KrishGame demonstrates this scaling system through Q and E key controls that cycle through different scaling modes. The game maintains proper aspect ratios and logical coordinate systems regardless of scaling mode, ensuring that gameplay remains consistent across different window sizes. The scaling system provides visual feedback through console output, showing current window dimensions and scale factors. The game successfully renders all entities, animations, and UI elements correctly at all scaling levels, demonstrating that the scaling system works seamlessly with the entity rendering pipeline.