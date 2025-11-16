//
// Created by eh396 on 11/16/25.
//

#include "RenderEvents.h"
#include "../Render.h"
#include "../EventSystem/EventTypes.h"
#include "../EventSystem/Event.h"

void RenderEvents::onEvent(const Event &event) {
    if (event.type() == EventTypes::RENDER_ENTITY) {
        Render::UpdateEntity(
            event.getAs<Entity*>("Entity").value(),
            event.getAs<float>("DeltaTime").value()
        );
    }
}
