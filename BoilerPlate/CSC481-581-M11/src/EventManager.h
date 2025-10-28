// EventManager.h
#pragma once 
#include <functional>    // For std::function, used for event handlers
#include <unordered_map> // For std::unordered_map, to store event listeners
#include <vector>        
#include <string>       

// EventManager class: Handles event subscription and emission
// This is a simple event system where components can subscribe to events by name
// and emit events to call all subscribed handlers for that event.
class EventManager {
public:
    // Type alias for handler functions (void functions with no arguments)
    using Handler = std::function<void()>;

    // Subscribe a handler to a specific event
    // eventName: The name of the event (e.g., "CollisionEvent")
    // handler: The function to call when the event is emitted
    void subscribe(const std::string& eventName, Handler handler) {
        listeners[eventName].push_back(handler);
    }

    // Emit an event, calling all subscribed handlers
    // eventName: The name of the event to emit
    void emit(const std::string& eventName) {
        // Find the list of handlers for the event
        auto it = listeners.find(eventName);
        if (it != listeners.end()) {  
            for (auto& handler : it->second) {
                handler();  // Call the handler (no arguments passed in this example version)
                // Note: In your game engines, you could pass event data here for custom handling
            }
        }
    }

private:
    // Map from event names to vectors of handlers
    std::unordered_map<std::string, std::vector<Handler>> listeners;
};