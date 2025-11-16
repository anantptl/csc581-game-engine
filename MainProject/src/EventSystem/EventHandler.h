//
// Created by eh396 on 11/13/25.
//

#pragma once

class Event;

/**
 * @brief Interface/base class for anything that wants to receive events.
 */
class EventHandler {
public:
    virtual ~EventHandler() = default;

    /**
     * @brief Called when an event this handler subscribed to is raised.
     *
     * @param e event being dispatched.
     */
    virtual void onEvent(const Event& e) = 0;
};
