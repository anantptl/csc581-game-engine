//
// Created by eh396 on 10/27/25.
//
#include "PeerGameServerHandling.h"

#include <iostream>

// client_main.cpp (inside PeerGame::firstWord after you set clientId_)
bool PeerGameServerHandling::startEmbeddedServer(std::thread& serverThread)  {
    try {
        std::this_thread::sleep_for(std::chrono::milliseconds());
        serverThread = std::thread([] {
            (void)server_entry::serverStart();
        });
        return true;
    }
    catch (const std::system_error& e) {
        // If thread creation fails
        std::cerr << "Failed to start embedded server thread: " << e.what() << "\n";
        return false;
    }
};

bool PeerGameServerHandling::startPollingLoop(std::thread& pollingThread, const char *host, int pull, int pub, int clientId)
{
    try
    {
        pollingThread = std::thread([host, pull, pub, clientId]
        {
            pollingLoop(host, pull, pub, clientId);
        });
        return true;
    }
    catch (const std::system_error& e)
    {
        // If thread creation fails
        std::cerr << "Failed to start polling thread: " << e.what() << "\n";
        return false;
    }
};

bool PeerGameServerHandling::tryConnect(const char *host, int pull, int pub, int clientId, int attempts) {
    for (int i = 0; i < attempts; ++i) {
        if (networkManager_.initializeClient(host, pull, pub, clientId)) {
            return true;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }
    return false;
};

void PeerGameServerHandling::pollingLoop(const char *host, int pull, int pub, int clientId)
{
    while (true)
    {
        if (tryConnect(host, pull, pub, clientId, 10))
        {
            networkConnected_ = true;
            poll_run_ = false;
            break;
        } else if (!poll_run_) {
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(800));
    }
}