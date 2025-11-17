//
// Created by eh396 on 11/17/25.
//

#pragma once
#include "../EventSystem/EventHandler.h"

class NetworkManager;

class ClientNetworkEvents : public EventHandler{
public:
    NetworkManager* networkManager;

    void onEvent(const Event &event) override;

    ClientNetworkEvents() = default;
};


