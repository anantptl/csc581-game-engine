#pragma once
#include <functional>
#include <unordered_map>
#include <vector>
#include <string>
#include <queue> 

class EventManagerQueued {
public:
    using Handler = std::function<void()>;

    void subscribe(const std::string& eventName, Handler handler) {
        listeners[eventName].push_back(handler);
    }

    void queueEvent(const std::string& eventName) {
        m_eventQueue.push(eventName);
    }

    void processEvents() {
        
        // 1. Get the number of events *currently* in the queue.
        int eventsToProcess = m_eventQueue.size();

        // 2. Only process that many events.
        // This prevents an infinite loop *within this frame*.
        // New events queued by handlers will be processed on the *next* frame.
        for (int i = 0; i < eventsToProcess; ++i) {
            
            // Get the event from the front of the queue
            std::string eventName = m_eventQueue.front();
            m_eventQueue.pop(); // Remove it

            // Find and call its listeners
            auto it = listeners.find(eventName);
            if (it != listeners.end()) {
                for (auto& handler : it->second) {
                    handler();
                }
            }
        }
    }

private:
    std::unordered_map<std::string, std::vector<Handler>> listeners;
    std::queue<std::string> m_eventQueue; 
};