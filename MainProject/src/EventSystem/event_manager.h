#pragma once

#include "Event.h"
#include "EventHandler.h"
#include <unordered_map>
#include <vector>
#include <queue>
#include <algorithm>

/**
 * @brief Central dispatcher for string-typed events.
 *
 *  - Handlers subscribe to event names (int).
 *  - Events can be raised immediately or queued.
 *  - Parameters live inside the Event object.
 *
 * This assumes single-threaded use for now (typical game main loop).
 * If you later emit events from worker threads, you'll add locking
 * around queue()/processQueuedEvents().
 */
class EventManager {
public:
    EventManager() = default;


    /**
     * @brief Register handler for a single event type.
     *
     * @param eventName event type name (e.g. "GUNSHOT_EVENT").
     * @param handler   pointer to an EventHandler that will outlive registration.
     */
    void registerHandler(const int& eventName, EventHandler* handler) {
        auto& list = m_handlers[eventName];
        if (std::find(list.begin(), list.end(), handler) == list.end()) {
            list.push_back(handler);
        }
    }

    /**
     * @brief Register handler for multiple event types at once.
     *
     * @param eventNames list of event type names.
     * @param handler    handler to register for each of those types.
     */
    void registerHandler(const std::vector<int>& eventNames,
                         EventHandler* handler) {
        for (const auto& name : eventNames) {
            registerHandler(name, handler);
        }
    }

    /**
     * @brief Deregister handler from a single event type.
     */
    void deregisterHandler(const int& eventName, EventHandler* handler) {
        auto it = m_handlers.find(eventName);
        if (it == m_handlers.end()) return;

        auto& list = it->second;
        list.erase(std::remove(list.begin(), list.end(), handler), list.end());

        if (list.empty()) {
            m_handlers.erase(it);
        }
    }

    /**
     * @brief Deregister handler from multiple event types at once.
     */
    void deregisterHandler(const std::vector<int>& eventNames,
                           EventHandler* handler) {
        for (const auto& name : eventNames) {
            deregisterHandler(name, handler);
        }
    }

    // Immediate dispatch

    /**
     * @brief Immediately dispatch an event to all subscribed handlers.
     *
     * @param e event instance to deliver.
     */
    void raise(const Event& e) {
        auto it = m_handlers.find(e.type());
        if (it == m_handlers.end()) return;

        auto& list = it->second;
        for (EventHandler* handler : list) {
            if (handler) {
                handler->onEvent(e);
            }
        }
    }

    // ----------- Queued dispatch -----------

    /**
     * @brief Add an event to the queue to be processed later.
     *
     * @param e event instance copied into the internal queue.
     */
    void queue(const Event& e) {
        m_queue.push(e);
    }

    /**
     * @brief Process all queued events, in FIFO order.
     *
     * Typically called once per frame.
     */
    void processQueuedEvents() {
        while (!m_queue.empty()) {
            Event e = m_queue.front();
            m_queue.pop();
            raise(e);
        }
    }

private:
    using HandlerList = std::vector<EventHandler*>;

    // key: event type string; value: handlers interested in that event
    std::unordered_map<int, HandlerList> m_handlers;

    // FIFO event queue for deferred processing
    std::queue<Event> m_queue;
};
