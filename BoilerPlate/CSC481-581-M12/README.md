
# Event Management: The Queueing Problem  

Welcome to your Advanced Event Management assignment! This application demonstrates a critical, real-world flaw in simple, synchronous event systems: the **stack overflow crash**.  

Unlike a visual screensaver, this project is a console-focused application that uses a minimal SDL3 window to capture keyboard input. You will be given a  event manager that crashes from recursive `emit()` calls. Your task is to analyze and implement a version that uses a `queue` to handle the recursion, making the system robust and crash-proof.  

## Objectives  
By the end of this project, you'll understand:  
    
-   The critical difference between **synchronous** (`emit()`) and **asynchronous** (`queueEvent()`) event handling  
    
-   Why recursive, synchronous `emit()` calls lead to a stack overflow  
    
-   How to implement a `std::queue` to decouple event emission from event handling, thus preventing crashes and ensuring order of execution of events
    

## Setup Instructions  
Follow these steps to build and run the application:  

### 1. Clone or download the project

`git clone `

### 2. Install SDL3  
You only need the core SDL3 library for this assignment.  
On macOS (with Homebrew):  

`brew install sdl3`
  

On Ubuntu/Debian:  

`sudo apt install libsdl3-dev`  
  

On Arch Linux:  

`sudo pacman -S sdl3`  
  

On Windows (with MSYS2):  

`pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-SDL3` 
  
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

  

### 4. Run the executable

```bash

./main

```

## Core Concepts
### The Stack Overflow Danger (Synchronous `emit()`)  
In a simple, synchronous system, `emit()` _immediately_ calls all subscribed handler functions. This is a problem when a handler _itself_ calls `emit()`.  
Consider this scenario:  

-   `onPlayerDamaged` is subscribed to "PlayerDamaged"  
    
-   `onEnemyDamaged` is subscribed to "EnemyDamaged"  
    

`void onPlayerDamaged() {  
    // This handler calls emit() again...  
    eventManager.emit("EnemyDamaged");  
}  `
  
`void onEnemyDamaged() {  
    // ...and this handler calls emit() back!  
    eventManager.emit("PlayerDamaged");  
}  `
  
// Main loop calls:  
`eventManager.emit("PlayerDamaged");  `
  

This creates an infinite recursion:  

-   `emit("PlayerDamaged")`  
    
-   -> calls `onPlayerDamaged()`  
    
-   -> calls `emit("EnemyDamaged")`  
    
-   -> calls `onEnemyDamaged()`  
    
-   -> calls `emit("PlayerDamaged")`  
    
-   -> (back to step 2)  
    

Each `emit()` call adds a new frame to the program's **call stack**. The stack quickly runs out of memory, and the program dies with a **Segmentation Fault (Stack Overflow)**.  

### The Queueing Solution (Asynchronous `queueEvent()`)  
A queued system decouples _emitting_ an event from _handling_ an event.  

-   **`queueEvent(name)`**: This function is fast and safe. It doesn't call any handlers. It simply adds the event's name to a `std::queue`.  
    
-   **`processEvents()`**: A new function is called _once per frame_ from the main loop. It safely processes events from the queue one by one, in the order they were added (First-In, First-Out).  
    

When `onPlayerDamaged` is called, it no longer calls `emit()`. It calls `queueEvent("EnemyDamaged")`. This just adds the event to the back of the queue. The stack stays shallow.  

This "flattens" the recursion. Instead of a stack overflow crash, you get a (manageable) infinite loop, as the handlers will just keep adding events to the queue every frame.  

Features:

-   Demonstrates a catastrophic stack overflow crash from recursive events  
        
-   Clear console output to visualize the program's state  
    
-   Minimal SDL3 window for capturing input events  
    

Controls:  

-   **Spacebar**: Triggers the initial `PlayerDamaged` event.  
    
-   **Q**: Quits the application.  
    
-   **Close Window**: Exits the application.  
    

## Assignment Task  
Your goal is to experience the problem and understand the solution:  

-   **Run the Synchronous Version**: Run `./main`. Press the **Spacebar** and observe the program print a few messages and then crash (Segmentation Fault).  

- **Implement Event Queuing**: Add an event queue to EventManager to store the queued events. Add two new functions: a function to queue a provided event into the queue and another function to process the events present in the queue, which will be called once per frame in the game loop.

## Helpful Resources  

-   [SDL3 Official Docs](https://wiki.libsdl.org/SDL3/FrontPage)  
    
-   [std::queue C++ Reference](https://en.cppreference.com/w/cpp/container/queue)  
    
-   [Event-Driven Programming Basics](https://en.wikipedia.org/wiki/Event-driven_programming)  
    
-   [What is a Stack Overflow?](https://en.wikipedia.org/wiki/Stack_overflow)  
    

## Troubleshooting  

-   **Program crashes immediately on Spacebar?**  
    
-   Yes! This is the _point_ of the first part of the assignment. This is the stack overflow crash you are here to fix.  
    
-   **Compilation errors?**  
    
-   Confirm you have the `libsdl3-dev` (or equivalent) package installed, not just the runtime.  
    

## Final Notes  
This assignment demonstrates a critical design choice in game engines. A simple, synchronous event system is easy to write but dangerously fragile. A queued (asynchronous) system is the standard, robust solution to prevent catastrophic stack overflow crashes from complex event interactions.  