//
// Created by eh396 on 11/17/25.
//

#ifndef FEELINGLOOPY_ENGINENETWORKEVENTS_H
#define FEELINGLOOPY_ENGINENETWORKEVENTS_H
#include "../EventSystem/EventHandler.h"


class Server_Networking;

class EngineNetworkEvents : public EventHandler{
public:
    Server_Networking *serverNetworking;
    void onEvent(const Event &e) override;
};


#endif //FEELINGLOOPY_ENGINENETWORKEVENTS_H