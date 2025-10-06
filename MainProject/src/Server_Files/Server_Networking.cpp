#include "Server_Networking.h"
#include "../debug_system.h"
#include "../entity_manager.h"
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

    // Stop threads first - only stop the appropriate one
    if (!isServer_) {
        stopClient();
    }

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

        EntityManager &em = EntityManager::getInstance();
        Entity *e = em.getEntity(snap->id);
        if (!e)
            continue;

        // NEW: verify this entity actually belongs to the sender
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

        EntityID entityId = entityManager.createEntity(
            {c->posX, c->posY}, {c->scaleX, c->scaleY}, c->textureId,
            clientId // NEW: mark ownership
        );

        Entity *entity = entityManager.getEntity(entityId);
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
        Entity *e = entityManager.getEntity(d->id);
        if (!e)
            continue;

        // NEW: enforce ownership
        if (e->ownerClientId != static_cast<int>(clientId)) {
            continue; // reject destroy request
        }

        entityManager.destroyEntity(d->id);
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

    auto &em = EntityManager::getInstance();
    auto ids = em.getActiveEntities();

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
        if (Entity *e = em.getEntity(id)) {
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

static bool probeServer(zmq::context_t &ctx, const std::string &host,
                        int pubPort, int timeout_ms) {
    try {
        zmq::socket_t probe(ctx, zmq::socket_type::sub);
        probe.set(zmq::sockopt::linger, 0);
        probe.set(zmq::sockopt::rcvtimeo, timeout_ms);
        probe.set(zmq::sockopt::subscribe, "HELLO");
        probe.set(zmq::sockopt::subscribe, "STATE");
        probe.connect("tcp://" + host + ":" + std::to_string(pubPort));

        zmq::message_t topic;
        if (!probe.recv(topic, zmq::recv_flags::none)) {
            return false; // no publication within timeout
        }

        // Drain the payload frame (we don't care what's inside)
        zmq::message_t payload;
        probe.recv(payload, zmq::recv_flags::dontwait);
        return true;
    } catch (...) {
        return false;
    }
}

bool Server_Networking::initializeClient(const std::string &serverAddress,
                                      int pushPort, int subPort, int clientId) {
    DEBUG_LOG("Server_Networking", "Initializing client connecting to " +
                                    serverAddress + ":" +
                                    std::to_string(pushPort) + " (REQ) and " +
                                    std::to_string(subPort) + " (SUB)");
    // pre-check: is anyone publishing?
    if (!probeServer(context_, serverAddress, subPort, /*timeout_ms=*/400)) {
        ERROR_LOG("Server_Networking", "No server detected at " + serverAddress +
                                        ":" + std::to_string(subPort) +
                                        " within 400ms");
        return false;
    }
    try {
        serverAddress_ = serverAddress;
        pushPort_ = pushPort;
        subPort_ = subPort;
        isServer_ = false;
        clientId_ = clientId;

        pushSocket_ = new zmq::socket_t(context_, zmq::socket_type::push);
        pushSocket_->set(zmq::sockopt::linger, 0);
        TRACK_ALLOCATION("zmq::socket_t", sizeof(zmq::socket_t), pushSocket_);
        pushSocket_->connect("tcp://" + serverAddress_ + ":" +
                             std::to_string(pushPort));

        subSocket_ = new zmq::socket_t(context_, zmq::socket_type::sub);
        subSocket_->set(zmq::sockopt::linger, 0);
        TRACK_ALLOCATION("zmq::socket_t", sizeof(zmq::socket_t), subSocket_);
        subSocket_->connect("tcp://" + serverAddress_ + ":" +
                            std::to_string(subPort_));
        subSocket_->set(zmq::sockopt::subscribe, "STATE");
        subSocket_->set(zmq::sockopt::conflate, 1);
        subSocket_->set(zmq::sockopt::rcvhwm, 1);

        isConnected_ = true;
        INFO_LOG("Server_Networking",
                 "Client initialized successfully, connecting to " +
                     serverAddress_ + ":" + std::to_string(pushPort_) +
                     " (REQ) and " + std::to_string(subPort_) + " (SUB)");
        return true;
    } catch (const std::exception &e) {
        ERROR_LOG("Server_Networking",
                  "Failed to initialize client: " + std::string(e.what()));
        return false;
    }
}

void Server_Networking::runClient() {
    if (isServer_ || !isConnected_) {
        ERROR_LOG("Server_Networking", "Client not properly initialized");
        return;
    }

    DEBUG_LOG("Server_Networking", "Starting client thread");
    running_ = true;
    TRACK_THREAD_START("ClientLoop");
    clientThread_ = std::thread(&Server_Networking::clientLoop, this);
}

void Server_Networking::clientLoop() {
    while (running_) {
        // flush outbound (PUSH)
        {
            std::scoped_lock lk(outqMutex_);
            while (!outQueue_.empty()) {
                auto &m = outQueue_.front();
                zmq::message_t frame(sizeof(MsgHeader) + m.blob.size());
                std::memcpy(frame.data(), &m.header, sizeof(MsgHeader));
                std::memcpy(static_cast<uint8_t *>(frame.data()) +
                                sizeof(MsgHeader),
                            m.blob.data(), m.blob.size());
                auto ok = pushSocket_->send(frame, zmq::send_flags::dontwait);
                if (!ok.has_value())
                    break; // backpressure
                outQueue_.pop();
            }
        }

        // poll for STATE (SUB)
        zmq::message_t topic;

        // check for state updates - grab message header
        if (subSocket_->recv(topic, zmq::recv_flags::dontwait)) {

            // look for messages with "STATE"
            if (std::string_view((char *)topic.data(), topic.size()) ==
                "STATE") {

                // grab payload
                zmq::message_t payload;
                // now, grab actual meat of contents
                if (subSocket_->recv(payload, zmq::recv_flags::none)) {

                    // verify that contents arrived OK
                    if (payload.size() >= sizeof(StateHeader)) {
                        const auto *sh = reinterpret_cast<const StateHeader *>(
                            payload.data());
                        const size_t want =
                            sizeof(StateHeader) +
                            sizeof(StateEntity) * sh->entityCount;
                        if (payload.size() >= want) {
                            const auto *arr =
                                reinterpret_cast<const StateEntity *>(
                                    static_cast<const uint8_t *>(
                                        payload.data()) +
                                    sizeof(StateHeader));

                            // 🔒 Cache the raw StateEntity array + timestamp
                            {
                                std::scoped_lock lk(stateMutex_);
                                lastStateTsMs_ = sh->timestampMs;
                                lastState_.assign(
                                    arr,
                                    arr + sh->entityCount); // <- actually
                                                            // writes the cache
                            }
                        }
                    }
                }
            } else {
                // Drain any stray extra frames quickly
                zmq::message_t junk;
                while (subSocket_->recv(junk, zmq::recv_flags::dontwait)) {
                }
            }
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}

void Server_Networking::stopClient() {
    if (!isServer_ && running_) {
        DEBUG_LOG("Server_Networking", "Stopping client");
        running_ = false;
        if (clientThread_.joinable()) {
            clientThread_.join();
            TRACK_THREAD_END("ClientLoop");
        }
        isConnected_ = false;

        if (subSocket_) {
            try {
                subSocket_->close();
            } catch (...) {
                // Ignore exceptions during cleanup
            }
        }

        INFO_LOG("Server_Networking", "Client stopped");
    }
}

void Server_Networking::queueMoveBatch(
    const std::vector<NetEntitySnapshot> &batch) {
    if (batch.empty())
        return;
    OutMsg m{};
    m.header = {1, (uint16_t)MsgType::MOVE_BATCH,
                static_cast<uint32_t>(clientId_), (uint32_t)batch.size(),
                (uint64_t)std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::system_clock::now().time_since_epoch())
                    .count()};
    m.blob.resize(sizeof(NetEntitySnapshot) * batch.size());
    std::memcpy(m.blob.data(), batch.data(), m.blob.size());
    std::scoped_lock lk(outqMutex_);
    outQueue_.push(std::move(m));
}

void Server_Networking::queueCreate(const NetCreate &c) {
    OutMsg m{};
    m.header = {1, (uint16_t)MsgType::CREATE, static_cast<u_int32_t>(clientId_),
                1,
                (uint64_t)std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::system_clock::now().time_since_epoch())
                    .count()};
    m.blob.resize(sizeof(NetCreate));
    std::memcpy(m.blob.data(), &c, sizeof(NetCreate));
    std::scoped_lock lk(outqMutex_);
    outQueue_.push(std::move(m));
}

void Server_Networking::queueDestroy(const NetDestroy &d) {
    OutMsg m{};
    m.header = {1, (uint16_t)MsgType::DESTROY,
                static_cast<u_int32_t>(clientId_), 1,
                (uint64_t)std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::system_clock::now().time_since_epoch())
                    .count()};
    m.blob.resize(sizeof(NetDestroy));
    std::memcpy(m.blob.data(), &d, sizeof(NetDestroy));
    std::scoped_lock lk(outqMutex_);
    outQueue_.push(std::move(m));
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