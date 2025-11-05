#pragma once
#include <functional>
#include <unordered_map>
#include <vector>
#include <string>

// TODO: Include the C++ standard library header for 'std::queue'
#include <queue>

class EventManager {
public:
    using Handler = std::function<void()>;

    // This function is complete. No changes needed.
    void subscribe(const std::string& eventName, Handler handler) {
        listeners[eventName].push_back(handler);
    }

    // TODO: Rename this function from 'emit' to 'queueEvent'.
    // Its job is to add an event to the queue, NOT to call the handlers.
    void queueEvent(const std::string& eventName) {
        // TODO: Remove all the old code from the original 'emit' function.
        // Instead, just add the 'eventName' to the back of 'm_eventQueue'.
        // (Hint: eventQueue.push(...))
        
        // (Original code below for reference, remove it)
        m_eventQueue.push(eventName);
    }

    // TODO: This is the new function you will call from main.cpp once per frame.
    // It needs to safely process all events that are *currently* in the queue.
    void processEvents() {
        // TODO: Get the number of events *currently* in the queue.
        // (Hint: int eventsToProcess = eventQueue.size();)
        int eventsToProcess = m_eventQueue.size();

        // TODO: Create a 'for' loop that runs for 'eventsToProcess' times.
        // (Do NOT use a 'while(!m_eventQueue.empty())' loop, as it will freeze the window!)

        // TODO: Inside your 'for' loop:
        //  a. Get the event name from the front of the queue (Hint: .front())
        //  b. Remove that event from the queue (Hint: .pop())
        //  c. Find all handlers for that event name (copy logic from old 'emit')
        //  d. Call those handlers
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
    std::unordered_map<std::string, std::vector<Handler>> listeners;
    
    // TODO: Add the std::queue member variable to hold the event names
    std::queue<std::string> m_eventQueue;
};