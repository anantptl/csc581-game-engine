//
// Created by eh396 on 10/27/25.
//

#pragma once
#include <thread>
#include "../Server_GameClient_Code/server_entry.h"
#include "../Client_Files/network_manager.h"

class PeerGameServerHandling
{
public:


    static bool startEmbeddedServer (std::thread& serverThread);

    static bool startPollingLoop(std::thread& pollingThread, const char* host, int pull, int pub, int clientId);

    static bool tryConnect(const char* host, int pull, int pub, int clientId, int attempts);

    static void pollingLoop(const char* host, int pull, int pub, int clientId);
};

extern NetworkManager networkManager_;

extern bool poll_run_;

extern bool isServer;

extern std::atomic<bool> networkConnected_;