# KrishGame 🎮

A custom game built using the CSC581 Game Engine. This project demonstrates how to create your own game using the engine architecture.

## Overview

KrishGame is a simple action game where you control a player character and can spawn enemies. The game uses the engine's entity system, physics, and input handling.

## Features

- **Player Movement**: Use WASD keys to move your character
- **Enemy Spawning**: Press SPACE to spawn enemies at random locations
- **Collision Detection**: Basic collision detection between player and enemies
- **Physics**: Gravity and velocity-based movement
- **Scaling**: Window scaling modes (Q and E keys)
- **Sprite Animation**: Player character with 4-frame animation

## Project Structure

```text
CSC581_GameEngine/
├── EngineLib/             # Game engine static library
│   └── CMakeLists.txt     # Engine library build config
├── KrishGame/             # Your custom game
│   ├── CMakeLists.txt     # Build configuration
│   ├── README.md          # This file
│   └── src/
│       ├── main.cpp       # Entry point
│       ├── KrishGame.h    # Game class header
│       ├── KrishGame.cpp  # Game implementation
│       └── media/         # Game assets
└── MainProject/           # Engine source code
    └── src/               # Engine implementation files
```

**Important**: KrishGame requires the EngineLib directory to build and run properly.

## Building and Running

### Prerequisites

- CMake 3.10 or higher
- SDL3 and SDL3_image libraries
- C++17 compatible compiler
- **EngineLib directory** (must be present in the project root)

### Build Instructions

**Important**: Make sure you're in the project root directory (`CSC581_GameEngine/`) and that the `EngineLib/` directory exists before building.

1. Navigate to the project root directory:

   ```bash
   cd CSC581_GameEngine
   ```

2. Verify EngineLib exists:

   ```bash
   ls -la EngineLib/
   # Should show CMakeLists.txt and other engine files
   ```

3. Navigate to KrishGame directory:

   ```bash
   cd KrishGame
   ```

4. Create build directory:

   ```bash
   mkdir build && cd build
   ```

5. Configure with CMake:

   ```bash
   cmake ..
   ```

6. Build the project:

   ```bash
   make
   ```

7. Run the game:

   ```bash
   ./krish_game
   ```

### Build Process Explanation

The build process works as follows:

1. **EngineLib**: CMake builds the engine as a static library from `MainProject/src/` files
2. **KrishGame**: Your game links against the `GameEngine` library
3. **Dependencies**: The engine provides all core systems (entity management, physics, input, rendering)

If you get build errors about missing EngineLib, ensure you're building from the correct directory structure.

## Controls

| Key | Action |
|-----|--------|
| W | Move up |
| A | Move left |
| S | Move down |
| D | Move right |
| SPACE | Spawn enemy |
| Q | Cycle proportional scaling modes |
| E | Cycle constant scaling modes |

## Game Architecture

KrishGame follows the engine's architecture pattern:

- **KrishGame class**: Implements the `IGame` interface
- **Engine**: Handles SDL, window management, and game loop
- **EntityManager**: Manages all game entities and textures
- **Physics**: Handles collision detection and gravity
- **Input**: Abstracted input handling system

## Customization

### Adding New Features

1. **New Entities**: Create entities in `init()` method
2. **Game Logic**: Add logic in `update()` method
3. **Collision Handling**: Implement in `checkCollisions()` method
4. **Input**: Add new keys in `handleInput()` method

### Adding Assets

1. Place texture files in `src/media/` folder
2. Update texture loading in `init()` method
3. Rebuild the project

### Example: Adding a Power-up

```cpp
// In init() method
int powerupTextureID = entityManager.loadTexture(
    windowManager.getRenderer(), "media/powerup.png");

// In update() method
if (shouldSpawnPowerup) {
    Entity* powerup = entityManager.instantiateEntity(
        {x, y}, {1.0f, 1.0f}, powerupTextureID, 1);
    gameEntities.push_back(powerup);
}
```

## Engine Features Used

- ✅ Entity System
- ✅ Physics (gravity, collision detection)
- ✅ Input Handling
- ✅ Texture Management
- ✅ Sprite Animation
- ✅ Window Management
- ✅ Game Loop (fixed and variable timestep)

## Troubleshooting

### Common Issues

1. **Textures not loading**: Check file paths in `media/` folder
2. **Build errors**: 
   - Ensure SDL3 is properly installed
   - Verify EngineLib directory exists in project root
   - Make sure you're building from the correct directory structure
3. **Runtime crashes**: Check console output for error messages
4. **Missing EngineLib errors**: 
   - Ensure you're in `CSC581_GameEngine/` directory
   - Verify `EngineLib/CMakeLists.txt` exists
   - Check that `MainProject/src/` contains engine source files

### Debug Information

The game outputs debug information to the console:

- Entity count
- Collision detection
- Spawn events
- FPS counter

## Next Steps

Consider implementing:

- Score system
- Lives/health system
- Multiple levels
- Sound effects
- Particle effects
- AI for enemies
- Power-ups and collectibles

## Dependencies

This project depends on:

- **EngineLib**: The game engine static library (packages MainProject/src/ code)
- **MainProject**: Source code for the engine (used by EngineLib)
- **SDL3**: Graphics and input handling
- **SDL3_image**: Texture loading

### Engine Architecture

The engine is organized as follows:

- **EngineLib/**: Static library that packages engine components
- **MainProject/src/**: Source files for the engine (Engine.cpp, entity_manager.cpp, etc.)
- **KrishGame/**: Your custom game implementation

The EngineLib provides all the low-level functionality (entity management, physics, input, rendering), allowing you to focus on game logic and design in your KrishGame implementation.
