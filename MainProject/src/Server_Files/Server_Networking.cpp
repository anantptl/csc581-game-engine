// this file was restructred from a file that had extensive AI assistance

#include "Server_Networking.h"
#include "../debug_system.h"
#include "ServerEntityManager.h"
#include <chrono>
#include <cstring>
#include <iostream>
#include <mutex>
#include <sstream>

#include "Server_Object_Manager.h"
#include "../network_protocol.h"

Server_Networking::Server_Networking()
    : pullSocket_(nullptr), pushSocket_(nullptr), pubSocket_(nullptr),
      subSocket_(nullptr), clientId_(-1), isServer_(false), isConnected_(false),
      running_(false) {
    DEBUG_LOG("Server_Networking", "Constructor called");
}

Server_Networking::~Server_Networking() {
    DEBUG_LOG("Server_Networking", "Destructor called");


    // Close any remaining sockets gracefully before deletion to prevent race
    // conditions Note: stopServer/stopClient should have already closed their
    // respective sockets
    if (pullSocket_) {
        try {
            pullSocket_->close();
        } catch (...) {
            // Ignore exceptions during cleanup
        }
    }

    if (pushSocket_) {
        try {
            pushSocket_->close();
        } catch (...) {
            // Ignore exceptions during cleanup
        }
    }

    if (pubSocket_) {
        try {
            pubSocket_->close();
        } catch (...) {
            // Ignore exceptions during cleanup
        }
    }

    if (subSocket_) {
        try {
            subSocket_->close();
        } catch (...) {
            // Ignore exceptions during cleanup
        }
    }

    // Small delay to ensure all ZMQ operations complete
    std::this_thread::sleep_for(std::chrono::milliseconds(10));

    if (pullSocket_) {
        TRACK_DEALLOCATION("zmq::socket_t", pullSocket_);
    }
    if (pushSocket_) {
        TRACK_DEALLOCATION("zmq::socket_t", pushSocket_);
    }
    if (pubSocket_) {
        TRACK_DEALLOCATION("zmq::socket_t", pubSocket_);
    }
    if (subSocket_) {
        TRACK_DEALLOCATION("zmq::socket_t", subSocket_);
    }

    delete pullSocket_;
    delete pushSocket_;
    delete pubSocket_;
    delete subSocket_;

    DEBUG_LOG("Server_Networking", "Destructor completed");
}

bool Server_Networking::initializeServer(int pullPort, int pubPort) {
    DEBUG_LOG("Server_Networking", "Initializing server on ports " +
                                    std::to_string(pullPort) + " (REP) and " +
                                    std::to_string(pubPort) + " (PUB)");

    try {
        pullPort_ = pullPort;
        pubPort_ = pubPort;
        isServer_ = true;

        pullSocket_ = new zmq::socket_t(context_, zmq::socket_type::pull);
        pullSocket_->set(zmq::sockopt::linger, 0);
        TRACK_ALLOCATION("zmq::socket_t", sizeof(zmq::socket_t), pullSocket_);
        pullSocket_->bind("tcp://*:" + std::to_string(pullPort_));

        pubSocket_ = new zmq::socket_t(context_, zmq::socket_type::pub);
        pubSocket_->set(zmq::sockopt::linger, 0);
        TRACK_ALLOCATION("zmq::socket_t", sizeof(zmq::socket_t), pubSocket_);
        pubSocket_->bind("tcp://*:" + std::to_string(pubPort_));

        std::this_thread::sleep_for(std::chrono::milliseconds(100));

        isConnected_ = true;
        INFO_LOG("Server_Networking", "Server initialized successfully on ports " +
                                       std::to_string(pullPort_) +
                                       " (REP) and " +
                                       std::to_string(pubPort_) + " (PUB)");
        return true;
    } catch (const std::exception &e) {
        ERROR_LOG("Server_Networking",
                  "Failed to initialize server: " + std::string(e.what()));
        return false;
    }
}

void Server_Networking::serverPollIncoming(uint32_t maxMessages) {
    for (uint32_t i = 0; i < maxMessages; ++i) {
        zmq::message_t msg;
        auto ok = pullSocket_->recv(msg, zmq::recv_flags::dontwait);
        if (!ok.has_value())
            break;

        if (msg.size() < sizeof(MsgHeader))
            continue;
        auto *hdr = reinterpret_cast<const MsgHeader *>(msg.data());
        auto *payload =
            static_cast<const uint8_t *>(msg.data()) + sizeof(MsgHeader);

        switch (static_cast<MsgType>(hdr->type)) {
        case MsgType::MOVE_BATCH:
            handleMoveBatch(hdr->clientId, payload, hdr->count);
            break;
        case MsgType::CREATE:
            handleCreate(hdr->clientId, payload, hdr->count);
            break;
        case MsgType::DESTROY:
            handleDestroy(hdr->clientId, payload, hdr->count);
            break;
        case MsgType::DELTA_BATCH:
            handleDeltaBatch(hdr->clientId, payload, hdr->count);
            break;
        default:
            break;
        }
    }
}

////////////////////////
// message handlers

void Server_Networking::handleMoveBatch(int clientId, const uint8_t *payload,
                                     int count) {
    for (uint32_t i = 0; i < count; ++i) {
        const NetEntitySnapshot *snap =
            reinterpret_cast<const NetEntitySnapshot *>(payload) + i;

        Entity *e = serverEntityManager.getEntity(snap->id);
        if (!e)
        {
            std::cout << "Entity: " << snap->id.generation << ", " << snap->id.index << " not found on server."
            << std::endl;
            continue;
        }

        if (e->ownerClientId != static_cast<int>(clientId)) {
            continue; // ignore tampered updates
        }

        e->position->x = snap->posX;
        e->position->y = snap->posY;
        e->velocity->direction = {snap->velX, snap->velY};

        // Update serverEntities_ copy too
        auto &slot = serverEntities_[snap->id]; // default-inserts if needed
        slot.entityid = snap->id;
        slot.position = *e->position;
        slot.velocity = e->velocity->direction;
        slot.isActive = e->isActive;
        slot.clientId = e->ownerClientId;
        slot.textureid = e->textureID;
    }
}

void Server_Networking::handleCreate(int clientId, const uint8_t *payload,
                                  int count) {
    for (uint32_t i = 0; i < count; ++i) {
        const NetCreate *c = reinterpret_cast<const NetCreate *>(payload) + i;

        EntityID entityId = serverEntityManager.createEntity(
            {c->posX, c->posY}, {c->scaleX, c->scaleY}, c->textureId,
            clientId // NEW: mark ownership
        );

        Entity *entity = serverEntityManager.getEntity(entityId);
        if (entity) {
            entity->setPhysicsApplied(true);
            entity->setGravityApplied(true);
        }

        // Track in serverEntities_ and include ownership
        EntityData data = {
            entityId,
            *entity->position,
            entity->velocity->direction,
            *entity->scaling,
            true,
            clientId,
            entity->textureID // ADD THIS
        };
        addEntity(data);
    }
}

void Server_Networking::handleDestroy(int clientId, const uint8_t *payload,
                                   int count) {
    for (uint32_t i = 0; i < count; ++i) {
        const NetDestroy *d = reinterpret_cast<const NetDestroy *>(payload) + i;
        Entity *e = serverEntityManager.getEntity(d->id);
        if (!e)
            continue;

        // NEW: enforce ownership
        if (e->ownerClientId != static_cast<int>(clientId)) {
            continue; // reject destroy request
        }

        serverEntityManager.destroyEntity(d->id);
        removeEntity(d->id);
    }
}

void Server_Networking::handleDeltaBatch(int /*clientId*/,
                                      const uint8_t * /*payload*/,
                                      int /*count*/) {
    // anti-cheat/HP apply later
}

////////////////////////

// updates server state
void Server_Networking::broadcastStateUpdate() {

    auto ids = serverEntityManager.getActiveEntities();

    // pack StateHeader + N * StateEntity into one frame, plus a topic frame
    StateHeader sh{};
    sh.timestampMs =
        (uint64_t)std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch())
            .count();
    sh.entityCount = (uint32_t)ids.size();

    zmq::message_t topic("STATE", 5);
    pubSocket_->send(topic, zmq::send_flags::sndmore);

    zmq::message_t payload(sizeof(StateHeader) +
                           sizeof(StateEntity) * ids.size());
    std::memcpy(payload.data(), &sh, sizeof(StateHeader));

    auto *out = reinterpret_cast<StateEntity *>(
        static_cast<uint8_t *>(payload.data()) + sizeof(StateHeader));

    size_t k = 0;
    for (auto id : ids) {
        if (Entity *e = serverEntityManager.getEntity(id)) {
            StateEntity se{};
            se.id = {id.index, id.generation};
            se.posX = e->position->x;
            se.posY = e->position->y;
            se.velX = e->velocity->direction.x;
            se.velY = e->velocity->direction.y;
            se.ownerClientId = e->ownerClientId;
            se.isActive = e->isActive;
            se.textureId = e->textureID;
            se.scaling = {e->scaling->x, e->scaling->y};
            out[k++] = se;
        }
    }
    pubSocket_->send(payload, zmq::send_flags::none);
}

bool Server_Networking::receiveStateUpdate(ServerState &out) {
    std::scoped_lock lk(stateMutex_);
    if (lastState_.empty())
        return false;
    out.timestamp = lastStateTsMs_;
    out.entities.clear();
    out.entities.reserve(lastState_.size());
    for (const StateEntity &se : lastState_) {
        EntityData ed{};
        ed.entityid.index = se.id.index;
        ed.entityid.generation = se.id.generation;
        ed.position = {se.posX, se.posY};
        ed.velocity = {se.velX, se.velY};
        ed.isActive = (se.isActive != 0);
        ed.clientId = se.ownerClientId;
        ed.textureid = se.textureId;
        ed.scaling = se.scaling;
        out.entities.push_back(ed);
    }
    return true;
}

void Server_Networking::addEntity(const EntityData &entity) {
    if (!isServer_)
        return;

    std::lock_guard<std::mutex> lock(serverDataMutex_);
    serverEntities_[entity.entityid] = entity;
}

void Server_Networking::updateEntity(const EntityData &entity) {
    if (!isServer_)
        return;

    std::lock_guard<std::mutex> lock(serverDataMutex_);
    serverEntities_[entity.entityid] = entity;
}

void Server_Networking::removeEntity(EntityID id) {
    if (!isServer_)
        return;

    std::lock_guard<std::mutex> lock(serverDataMutex_);
    serverEntities_.erase(id);
}

std::vector<EntityData> Server_Networking::getAllEntities() const {
    std::lock_guard<std::mutex> lock(serverDataMutex_);
    std::vector<EntityData> entities;
    for (const auto &pair : serverEntities_) {
        entities.push_back(pair.second);
    }
    return entities;
}