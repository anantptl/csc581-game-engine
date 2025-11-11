#pragma once
#include <functional>
#include <unordered_map>
#include <vector>
#include <string>
#include <queue>

class EventManager {
public:
    using Handler = std::function<void()>;

    void subscribe(const std::string& eventName, Handler handler) {
        listeners[eventName].push_back(handler);
    }

    void raiseEvent(const std::string& eventName) {
        auto it = listeners.find(eventName);
        if (it != listeners.end()) {  
            for (auto& handler : it->second) {
                handler();  
            }
        }
    }

    void queueEvent(const std::string& eventName) {
        // Push the event into the queue
        m_eventQueue.push(eventName);
    }

    void processEvents() {
        int eventsToProcess = m_eventQueue.size();
        for (int i = 0; i < eventsToProcess; i++) {
            std::string eventName = m_eventQueue.front();
            m_eventQueue.pop();
            auto it = listeners.find(eventName);
            if (it != listeners.end()) {  
                for (auto& handler : it->second) {
                    handler();  
                }
            }
        }
    }

private:
    // Stores the listeners of the events
    std::unordered_map<std::string, std::vector<Handler>> listeners;
    // Queue to store events
    std::queue<std::string> m_eventQueue;
};