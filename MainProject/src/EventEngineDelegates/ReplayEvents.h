//
// Created by eh396 on 11/17/25.
//

#ifndef FEELINGLOOPY_REPLAYEVENTS_H
#define FEELINGLOOPY_REPLAYEVENTS_H
#include "../EventSystem/EventHandler.h"
#include <vector>

class ReplayEvents : public EventHandler {
public:
    void onEvent(const Event &e) override;

    void clear();
private:
    std::vector<Event> buffer;
};


#endif //FEELINGLOOPY_REPLAYEVENTS_H