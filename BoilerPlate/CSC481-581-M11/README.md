# Event Managment Systems

Welcome to your Event Management assignment! This application creates an animated screensaver where a DVD logo bounces around the screen, changing colors on wall collisions. Your task is to extend it by implementing event-driven logo spawning using **SDL3**, **SDL3_image**, and **C++**. Control the chaos by subscribing to collision events and spawning new logos.

  

## Objectives

By the end of this project, you'll understand:

- How to create SDL3 windows and renderers

- Image loading and texture rendering with SDL3_image

- Event-driven programming with a custom event manager

- Real-time animation and collision detection

  

## Setup Instructions

Follow these steps to build and run the DVD logo screensaver:

  

### 1. Clone or download the project

Ensure the `dvd_logo.png` image is placed in an `assets` on the same level as the build folder you will create (i.e., `../assets/dvd_logo.png`).


### 2. Install SDL3 and SDL3_image

You need SDL3 for graphics and SDL3_image for loading the PNG image.

  

#### On macOS (with Homebrew):

```bash

brew  install  sdl3  sdl3_image

```

  

#### On Ubuntu/Debian:

```bash

sudo  apt  install  libsdl3-dev  libsdl3-image-dev

```

  

#### On Arch Linux:

```bash

sudo  pacman  -S  sdl3  sdl3_image

```

  

#### On Windows:

Use MSYS2 or VCPKG for easiest installation:

```bash

pacman  -S  mingw-w64-x86_64-gcc  mingw-w64-x86_64-SDL3  mingw-w64-x86_64-SDL3_image

```

  

### 3. Compile the project

From the root of the project, use the following commands:

```bash

mkdir  build && cd  build

```

Build the Makefile:

```bash

cmake  ..

```

Run the Makefile:

```bash

make

```

  

### 4. Run the screensaver

```bash

./main

```

You should see a black window with a single DVD logo bouncing around, changing colors when it hits the window edges. Your task is to implement the `spawnNewLogo` function and subscribe to the `CollisionEvent` to spawn new logos.

  

## Core Concepts

  

### What is SDL3_image?

SDL3_image is an extension library that enables loading image formats like PNG. It works by:

1. Loading an image file into an SDL_Surface

2. Converting the surface to an SDL_Texture for GPU rendering

3. Allowing color modulation for dynamic tinting

  

```cpp

SDL_Surface* surface = IMG_Load("../assets/dvd_logo.png");

SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);

SDL_SetTextureColorMod(texture, r, g, b);

```

  

### Event Management

The `EventManager` class is a custom system for handling events in a decoupled way. It allows components to:

-  **Subscribe**: Register functions to be called when specific events occur (e.g., `CollisionEvent`).

-  **Emit**: Trigger events to call all subscribed handlers.

-  **Why it’s helpful**: Event management decouples game logic, making it easier to add or modify behaviors without changing core code. For example, subscribing to `CollisionEvent` to spawn new logos keeps the collision detection code separate from the spawning logic, improving modularity and maintainability.

  

```cpp

eventManager.subscribe("CollisionEvent", [&]() {

spawnNewLogo(logos, texture);

});

eventManager.emit("CollisionEvent");

```


## Features

- Event-driven architecture for modularity

- Framework for spawning new logos (your task)
  

### Controls:

-  **Close Window**: Exit the application

- (No keyboard controls; you will add event-driven spawning)

  

## Assignment Task

Your goal is to:

1. Implement the `spawnNewLogo` function to create logos centered in the window with random velocity and color and replace the change color event with this.

2. Subscribe to the `CollisionEvent` to call `spawnNewLogo` when a logo hits a wall.
  

## Helpful Resources

- [SDL3 Official Docs](https://wiki.libsdl.org/SDL3/FrontPage)

- [SDL3_image Documentation](https://wiki.libsdl.org/SDL3_image/CategoryAPI)

- [Event-Driven Programming Basics](https://en.wikipedia.org/wiki/Event-driven_programming)

  

## Troubleshooting

**Image not loading?**

- Verify that `../assets/dvd_logo.png` exists relative to the executable.

- Ensure SDL3_image is properly installed.

  

**Compilation errors?**

- Confirm SDL3 and SDL3_image development packages are installed.

- Check that your compiler supports C++11 or later.

  

## Final Notes

This DVD logo screensaver introduces key game development concepts: real-time rendering, collision detection, and event-driven programming. The `EventManager` system is a foundation for scalable game architectures, allowing you to add new behaviors like logo spawning with minimal changes to existing code. Experiment with the event system to create dynamic, interactive experiences!