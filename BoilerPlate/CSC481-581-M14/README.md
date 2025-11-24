# It's About Pressing the Right Buttons
In this class assignment, you’ll build an input management system that handles **keyboard actions**, **input chords (multi-key combinations)**, and event-driven gameplay actions.

You will be working on a minimal C++ input system using **SDL3** for keyboard access and an **event-queue–based Event Manager** to demonstrate how game engines decouple input from game logic.

---

##  Objectives
Construct a simple application that reacts to both *simple* and *compound* input using a queued event model.

You will:

- Clone the repository  
- Ensure the project compiles  
- Implement new addition:  
  - Detect a new 3-key chord (e.g., **A + W + D = Super Dash**)  
- Use the **Event Manager with a queued system** to dispatch actions  
- Subscribe to the new event and print Super Dash to the console 

---

##  Setup Instructions

### 1. Clone the repository


### 2. Install SDL3  
Your environment must have **SDL3** installed.

**macOS (Homebrew):**
```bash
brew install sdl3 
```

**Ubuntu/Debian:**
```bash
sudo apt update
sudo apt install libsdl3-dev 
```

**Arch Linux:**
```bash
sudo pacman -S sdl3 
```

**Windows (vcpkg):**
```bash
vcpkg install sdl3
```

---

##  Build & Run

### Build the project
```bash
mkdir build && cd build
cmake ..
make
```

### Run the demo
```bash
./InputSystem
```

If you see a blank window and pressing W,A,S,D is triggering console outputs, then SDL and your Event Manager are set up correctly.

---

##  Core Concepts

### 1. **Input State Tracking**
It's a good practice for game engine to *not* react to inputs directly inside the event loop (e.g., inside `SDL_PollEvent`).  
Instead, it records key states and interprets them once per frame.

Check the implementation of:

- `processChords(key)`
- `processKeys(key)`
- A per-frame `Update()` pass

---

### 2. **Chords (Multi-Key Actions)**  
Modern game engines support complex button combinations:

Examples you will implement:

| Keys Pressed | Action Event | description |
|--------------|--------------|-------------|
| `W`          | MoveUp       | Simple action |
| `A`          | MoveLeft     | Simple action |
| `W + Space`      | Turbo Fire | Input chord |
| `A + W + D`      | Super Dash     | Another chord |

This Input Manager evaluates chord rules *after* updating the key state table.

---

### 3. **Event Queue (Decoupled Input → Gameplay)**  

> Game engines should not execute gameplay code at the moment input occurs.

Instead, input is converted to **events**, and the Event Manager processes them the next frame:

```
Frame N:
   InputManager detects W key → queueEvent("MoveUp")

Frame N+1:
   EventManager processes MoveUp → player moves
```

### Why this matters  
- If two actions depend on ordering (e.g., dash before color change),  
- And you fire them synchronously,  
- The wrong action may happen first  

**The queued Event Manager fixes this.**

---

##  What This code Does

The demo code will:

- Allow simple movement logs using W A S D
- Allow a Fire using SPACE
- Detect multi-key chords:
  - W + SPACE → Turbo Fire
- Display action text in the console for debugging

---

##  Final Notes

This assignment teaches you how your game engines could interpret input:

- Keyboards → Input Map (state table)  
- Input Map → Actions (simple + compound)  
- Actions → Events (queued)  
- Events → Game Logic  

This mirrors real systems used in engines like **Unity**, **Unreal**, **Godot**, and internal AAA studios.

This will prepare you for:

- Input abstraction layers  
- Gameplay abilities  
- Complex UI bindings  
- Multiplayer input prediction  

Thanks!
