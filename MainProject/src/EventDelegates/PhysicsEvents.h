//
// Created by eh396 on 11/16/25.
//

#pragma once
#include "../EventSystem/EventHandler.h"


class PhysicsEvents : public EventHandler {
public:
    void onEvent(const Event &event) override;

    PhysicsEvents() = default;
};


