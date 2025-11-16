# Event-Based Input System

## Overview

The input system has been refactored to use an event-driven architecture. Input state changes (key presses, mouse clicks, etc.) are automatically converted into events that flow through the `EventManager` to registered handlers. This enables clean separation of concerns, easy extension, and support for advanced features like replay and networking.

## Architecture

```text
SDL Input → inputHandler.update() → Event Emission → EventManager → InputEvents Handler → Game Code
```

### Core Components

1. **`inputHandler`** - Detects input state changes and emits events
2. **`EventManager`** - Central dispatcher that routes events to handlers
3. **`InputEvents`** - Default handler for input events (extensible)

## Event Types

| Event Type | Parameters | Description |
|------------|-----------|-------------|
| `KEY_PRESSED` | `KeyID` (int) | Key transitioned from released to pressed |
| `KEY_RELEASED` | `KeyID` (int) | Key transitioned from pressed to released |
| `MOUSE_MOVE` | `X` (float), `Y` (float) | Mouse position changed |
| `MOUSE_BUTTON_PRESSED` | `Button` (int), `X` (float), `Y` (float) | Mouse button pressed |
| `MOUSE_BUTTON_RELEASED` | `Button` (int), `X` (float), `Y` (float) | Mouse button released |

### KeyID Enumeration

The system uses abstract `KeyID` values that map to physical keys:

```cpp
enum KeyID {
    UP, DOWN, LEFT, RIGHT,
    BOOST, ULTRA_BOOST,
    SPAWN, SCALE, CONSTANT_SCALE,
    PAUSE_TOGGLE, SPEED_INC, SPEED_DEC,
    START_RECORDING, STOP_RECORDING,
    PLAY_REPLAY, QUIT_REPLAY,
    REWIND_REPLAY, FAST_FORWARD_REPLAY
};
```

## How It Works

### 1. Input Detection

The `inputHandler::update()` method is called once per frame:

```cpp
inputManager.update();
```

**What happens:**

- Pumps SDL events to get current keyboard/mouse state
- Compares current state with previous state to detect transitions
- Handles key combinations (BOOST, ULTRA_BOOST) and suppresses component keys
- Creates and queues events for all state changes

### 2. Event Emission

When a state change is detected, events are created and queued:

```cpp
// Example: Key pressed
Event event(EventTypes::KEY_PRESSED);
event.setInt("KeyID", static_cast<int>(keyID));
eventManager_->queue(event);
```

**Important:** Events are queued, not immediately dispatched. This ensures:

- All input is processed in a single batch
- Events are processed at a controlled time in the frame
- Consistent ordering

### 3. Event Processing

Events are processed once per frame after input detection:

```cpp
eventManager.processQueuedEvents();
```

**What happens:**

- All queued events are processed in FIFO order
- Each event is dispatched to all registered handlers
- Handlers receive events via `onEvent(const Event& event)`

### 4. Event Handling

The `InputEvents` handler (or custom handlers) process events:

```cpp
void InputEvents::onEvent(const Event &event) {
    switch (event.type()) {
        case EventTypes::KEY_PRESSED: {
            auto keyOpt = event.getAs<int>("KeyID");
            if (keyOpt.has_value()) {
                KeyID key = static_cast<KeyID>(keyOpt.value());
                // Handle key press
            }
            break;
        }
        // ... other cases
    }
}
```

## Complete Example Flow

**User presses 'W' key:**

1. **Frame starts:** `inputManager.update()` called
2. **Detection:** `inputHandler` detects W changed from released → pressed
3. **Suppression check:** Not part of active combination → not suppressed
4. **Event creation:**
   ```cpp
   Event event(EventTypes::KEY_PRESSED);
   event.setInt("KeyID", UP);  // UP maps to W
   eventManager_->queue(event);
   ```
5. **Console output:** `[Input] Key pressed: UP`
6. **Later in frame:** `eventManager.processQueuedEvents()` called
7. **Dispatch:** Event sent to `InputEvents::onEvent()`
8. **Handling:** Handler processes the event

## Integration

### Setup (Engine.cpp)

```cpp
// Register input event handler
eventManager.registerHandler({
    EventTypes::KEY_PRESSED, 
    EventTypes::KEY_RELEASED,
    EventTypes::MOUSE_MOVE,
    EventTypes::MOUSE_BUTTON_PRESSED,
    EventTypes::MOUSE_BUTTON_RELEASED
}, &inputEvents);

// Connect input handler to event manager
inputManager.setEventManager(&eventManager);
```

### Main Loop (Engine.cpp)

```cpp
while (running_) {
    // ... fixed timestep updates ...
    
    inputManager.update();              // Detect input, queue events
    
    // ... game logic ...
    
    eventManager.processQueuedEvents();  // Dispatch all queued events
    
    // ... rendering ...
}
```

## Creating Custom Input Handlers

You can create custom handlers for game-specific input logic:

```cpp
class GameInputHandler : public EventHandler {
public:
    void onEvent(const Event& event) override {
        switch (event.type()) {
            case EventTypes::KEY_PRESSED: {
                auto keyOpt = event.getAs<int>("KeyID");
                if (keyOpt.has_value()) {
                    KeyID key = static_cast<KeyID>(keyOpt.value());
                    
                    if (key == SPAWN) {
                        spawnEntity();
                    } else if (key == PAUSE_TOGGLE) {
                        togglePause();
                    }
                }
                break;
            }
            
            case EventTypes::MOUSE_BUTTON_PRESSED: {
                auto buttonOpt = event.getAs<int>("Button");
                auto xOpt = event.getAs<float>("X");
                auto yOpt = event.getAs<float>("Y");
                
                if (buttonOpt.has_value() && xOpt.has_value() && yOpt.has_value()) {
                    if (buttonOpt.value() == SDL_BUTTON_LEFT) {
                        handleLeftClick(xOpt.value(), yOpt.value());
                    }
                }
                break;
            }
        }
    }
};

// Register in your game initialization:
gameInputHandler = std::make_unique<GameInputHandler>();
eventManager.registerHandler({
    EventTypes::KEY_PRESSED,
    EventTypes::MOUSE_BUTTON_PRESSED
}, gameInputHandler.get());
```

## Key Features

### 1. Combination Key Handling

When combination keys are active (e.g., Shift+W for BOOST), component keys are automatically suppressed:

```cpp
// When Shift+W is pressed:
// - BOOST event is emitted
// - UP (W) event is suppressed
// - Prevents duplicate input handling
```

### 2. Backward Compatibility

The polling-based API still works:

```cpp
// Old code continues to work!
if (inputManager.keyPressed(UP)) {
    moveUp();
}
```

### 3. Console Logging

Input events are automatically logged to console:

```
[Input] Key pressed: UP
[Input] Mouse button pressed: LEFT at (123.45, 67.89)
```

## Benefits

1. **Decoupling:** Input detection is separate from input handling
2. **Replay-Ready:** Events can be recorded and replayed
3. **Networking:** Events can be serialized and sent over network
4. **Multiple Handlers:** Multiple systems can subscribe to the same events
5. **Debugging:** Easy to log/inspect all input events
6. **Extensibility:** Easy to add new input event types

## Event Data Extraction

### Extracting Key Events

```cpp
auto keyOpt = event.getAs<int>("KeyID");
if (keyOpt.has_value()) {
    KeyID key = static_cast<KeyID>(keyOpt.value());
    // Use key
}
```

### Extracting Mouse Events

```cpp
// Mouse position
auto xOpt = event.getAs<float>("X");
auto yOpt = event.getAs<float>("Y");

// Mouse button
auto buttonOpt = event.getAs<int>("Button");
if (buttonOpt.has_value()) {
    Uint8 button = buttonOpt.value();
    // button will be SDL_BUTTON_LEFT, SDL_BUTTON_RIGHT, or SDL_BUTTON_MIDDLE
}
```

## Best Practices

1. **Keep handlers lightweight** - Don't do heavy computation in event handlers
2. **Use early returns** - Check event type first, then extract data
3. **Validate data** - Always check if optional values have values before using
4. **One handler per concern** - Separate movement, UI, debug handlers
5. **Queue heavy work** - If processing is expensive, queue it for later

## Troubleshooting

### Events not firing?

- Ensure `inputManager.setEventManager(&eventManager)` is called
- Verify `inputManager.update()` is called each frame
- Check that `eventManager.processQueuedEvents()` is called after input update
- Confirm handler is registered for the event type

### Duplicate events?

- Check if multiple handlers are registered for the same event type
- Verify combination key suppression is working correctly

### Missing mouse events?

- Ensure mouse state is being tracked (previousMouseButtons_, previousMouseX_, etc.)
- Check that mouse position changes are being detected

## Future Enhancements

Potential improvements:
- Gamepad/joystick support
- Input remapping system
- Input action system (abstract actions like "Jump" instead of specific keys)
- Input event filtering/transformation
- Input replay system (record and replay events)

