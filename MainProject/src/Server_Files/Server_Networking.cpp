// this file was restructred from a file that had extensive AI assistance

#include "Server_Networking.h"
#include "../debug_system.h"
#include "ServerEntityManager.h"
#include <chrono>
#include <cstring>
#include <iostream>
#include <mutex>
#include <random>
#include <sstream>

#include "../Server_GameClient_Code/Server_Object_Manager.h"
#include "../network_structs.h"

Server_Networking::Server_Networking()
    : pullSocket_(nullptr), pushSocket_(nullptr), pubSocket_(nullptr),
      subSocket_(nullptr), clientId_(-1), isServer_(false), isConnected_(false),
      running_(false), liveClients_(new std::unordered_map<int, float>)
{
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
                                    std::to_string(pullPort) + " (PULL) and " +
                                    std::to_string(pubPort) + " (PUB)");

    auto tryBind = [&](int pPull, int pPub) -> bool {
        try {
            // create sockets fresh each attempt
            pullSocket_ = new zmq::socket_t(context_, zmq::socket_type::pull);
            pubSocket_  = new zmq::socket_t(context_, zmq::socket_type::pub);

            pullSocket_->set(zmq::sockopt::linger, 0);
            pubSocket_->set(zmq::sockopt::linger, 0);

            // track allocations
            TRACK_ALLOCATION("zmq::socket_t", sizeof(zmq::socket_t), pullSocket_);
            TRACK_ALLOCATION("zmq::socket_t", sizeof(zmq::socket_t), pubSocket_);

            // try binding to given pair
            pullSocket_->bind("tcp://*:" + std::to_string(pPull));
            pubSocket_->bind("tcp://*:" + std::to_string(pPub));

            pullPort_ = pPull;
            pubPort_  = pPub;
            isServer_ = true;
            isConnected_ = true;

            INFO_LOG("Server_Networking",
                     "Server bound successfully on ports " +
                     std::to_string(pullPort_) + " (PULL) and " +
                     std::to_string(pubPort_) + " (PUB)");
            return true;
        }
        catch (const zmq::error_t& e) {
            ERROR_LOG("Server_Networking",
                      "Port bind failed on " +
                      std::to_string(pPull) + "/" + std::to_string(pPub) +
                      " -> " + e.what());

            // cleanup sockets before retry
            if (pullSocket_) { try { pullSocket_->close(); } catch (...) {} delete pullSocket_; pullSocket_ = nullptr; }
            if (pubSocket_)  { try { pubSocket_->close();  } catch (...) {} delete pubSocket_;  pubSocket_  = nullptr; }
            return false;
        }
    };

    // === Try primary ports (5555, 5556) first ===
    if (tryBind(pullPort, pubPort))
        return true;

    // === Fallback to secondary ports (5557, 5558) ===
    int altPull = 5557;
    int altPub  = 5558;
    if (tryBind(altPull, altPub))
        return true;

    // === If both attempts failed ===
    ERROR_LOG("Server_Networking",
              "Failed to initialize server on both primary (5555/5556) "
              "and fallback (5557/5558) port pairs.");
    return false;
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
        case MsgType::KILL:
            terminateServer = true;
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
        const NetStruct *snap =
            reinterpret_cast<const NetStruct *>(payload) + i;

        Entity *entity = serverEntityManager.getEntity(snap->entityid);
        if (!entity)
        {
            std::cout << "Entity: " << snap->entityid.generation << ", " << snap->entityid.index << " not found on server."
            << std::endl;
            continue;
        }

        auto eData = entity->getComponent<EntityData>();
        if (eData->ownerClientId != static_cast<int>(clientId)) {
            continue; // ignore tampered updates
        } else
        {
            if (liveClients_->find(clientId) == liveClients_->end())
            {
                liveClients_->insert(std::pair<int, float>(clientId, 0.0f));
            }
        }

        auto pData = entity->getComponent<PhysicsData>();

        *(pData->position) = snap->position;
        pData->velocity->direction = snap->velocity;

    }
}

void Server_Networking::handleCreate(int clientId, const uint8_t *payload,
                                  int count) {
    for (uint32_t i = 0; i < count; ++i) {
        const NetStruct *c = reinterpret_cast<const NetStruct *>(payload) + i;

        if (serverEntityManager.getTexture(c->textureId) == nullptr) {
            serverEntityManager.addTexture(c->textureId, c->framesInTexture);
        }

        EntityID entityId = serverEntityManager.createEntity(
            c->position, c->scaling, c->textureId,
            clientId
        );

        Entity *entity = serverEntityManager.getEntity(entityId);
        if (entity) {
            entity->setPhysicsApplied(true);
            entity->setGravityApplied(true);
        }

    }
}

void Server_Networking::handleMapReset(const uint8_t *payload,
                                  int count) {
    for (uint32_t i = 0; i < count; ++i) {
        const NetStruct *c = reinterpret_cast<const NetStruct *>(payload) + i;

        if (c->ownerClientId > 0)
            return;

        if (serverEntityManager.getTexture(c->textureId) == nullptr) {
            serverEntityManager.addTexture(c->textureId, c->framesInTexture);
        }

        EntityID entityId = serverEntityManager.createEntity(
            c->position, c->scaling, c->textureId,
            -1
        );

        Entity *entity = serverEntityManager.getEntity(entityId);
        if (entity) {
            entity->setPhysicsApplied(true);
            entity->setGravityApplied(true);
        }
    }
}

void Server_Networking::handleDestroy(int clientId, const uint8_t *payload,
                                   int count) {
    for (uint32_t i = 0; i < count; ++i) {
        const NetStruct *d = reinterpret_cast<const NetStruct *>(payload) + i;
        Entity *entity = serverEntityManager.getEntity(d->entityid);
        if (!entity)
            continue;

        if (entity->getComponent<EntityData>()->ownerClientId != static_cast<int>(clientId)) {
            continue; // reject destroy request
        }

        serverEntityManager.destroyEntity(d->entityid);
    }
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

    sh.clientID = -1;

    zmq::message_t topic("STATE", 5);
    pubSocket_->send(topic, zmq::send_flags::sndmore);

    zmq::message_t payload(sizeof(StateHeader) +
                           sizeof(NetStruct) * ids.size());
    std::memcpy(payload.data(), &sh, sizeof(StateHeader));

    auto *out = reinterpret_cast<NetStruct *>(
        static_cast<uint8_t *>(payload.data()) + sizeof(StateHeader));

    size_t k = 0;
    for (auto id : ids) {
        if (Entity *entity = serverEntityManager.getEntity(id)) {
            NetStruct netStruct{};
            auto *pData = entity->getComponent<PhysicsData>();
            auto *gData = entity->getComponent<GraphicsData>();
            auto *eData = entity->getComponent<EntityData>();
            netStruct.entityid = {id.index, id.generation};
            netStruct.position = *(pData->position);
            netStruct.velocity = pData->velocity->direction;
            netStruct.ownerClientId = eData->ownerClientId;
            netStruct.physicsApplied = pData->physicsApplied;
            netStruct.isActive = eData->isActive;
            netStruct.textureId = gData->textureID;
            netStruct.scaling = {gData->scaling->x, gData->scaling->y};
            out[k++] = netStruct;
        }
    }
    pubSocket_->send(payload, zmq::send_flags::none);
}

void Server_Networking::broadcastNewOwnership()
{
    auto ids = serverEntityManager.getActiveEntities();

    // pack StateHeader + N * StateEntity into one frame, plus a topic frame
    StateHeader sh{};

    //used to store id of new owner
    //get a random key.
    static std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<size_t> dist(0, liveClients_->size() - 1);

    // Pick a random offset
    size_t randomIndex = dist(rng);

    // Advance an iterator to that offset
    auto it = liveClients_->begin();
    std::advance(it, randomIndex);

    sh.clientID = it->first;

    sh.timestampMs =
        (uint64_t)std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch())
            .count();
    sh.entityCount = (uint32_t)ids.size();


    zmq::message_t topic("OWN", 3);
    pubSocket_->send(topic, zmq::send_flags::sndmore);

    zmq::message_t payload(sizeof(StateHeader) +
                           sizeof(NetStruct) * ids.size());
    std::memcpy(payload.data(), &sh, sizeof(StateHeader));

    auto *out = reinterpret_cast<NetStruct *>(
        static_cast<uint8_t *>(payload.data()) + sizeof(StateHeader));

    size_t k = 0;
    for (auto id : ids) {
        if (Entity *entity = serverEntityManager.getEntity(id)) {
            NetStruct netStruct{};
            auto *pData = entity->getComponent<PhysicsData>();
            auto *gData = entity->getComponent<GraphicsData>();
            auto *eData = entity->getComponent<EntityData>();
            netStruct.entityid = {id.index, id.generation};
            netStruct.position = *(pData->position);
            netStruct.velocity = pData->velocity->direction;
            netStruct.ownerClientId = eData->ownerClientId;
            netStruct.isActive = eData->isActive;
            netStruct.textureId = gData->textureID;
            netStruct.scaling = {gData->scaling->x, gData->scaling->y};
            out[k++] = netStruct;
        }
    }
    pubSocket_->send(payload, zmq::send_flags::none);

    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    INFO_LOG("Server_Networking", "Stopping server and closing ports...");

    // ensure no other thread is touching sockets
    running_ = false;
    std::this_thread::sleep_for(std::chrono::milliseconds(20));

    auto closeSocket = [&](zmq::socket_t*& sock, const char* name) {
        if (!sock) return;
        try {
            // linger 0 ensures immediate close, no blocking
            sock->set(zmq::sockopt::linger, 0);
            sock->close();
            INFO_LOG("Server_Networking", std::string("Closed ") + name);
        } catch (const zmq::error_t& e) {
            WARNING_LOG("Server_Networking",
                        std::string("Failed to close ") + name + ": " + e.what());
        } catch (...) {
            WARNING_LOG("Server_Networking",
                        std::string("Unknown exception closing ") + name);
        }
        delete sock;
        sock = nullptr;
    };

    // close in order: PULL -> PUB -> PUSH -> SUB
    closeSocket(pullSocket_, "PULL");
    closeSocket(pubSocket_,  "PUB");
    closeSocket(pushSocket_, "PUSH");
    closeSocket(subSocket_,  "SUB");

    // optional context teardown (only if you own the context exclusively)
    try {
        if (context_.handle() != nullptr) {
            INFO_LOG("Server_Networking", "Terminating ZeroMQ context...");
            context_.shutdown();
            context_.close();
        }
    } catch (const zmq::error_t& e) {
        WARNING_LOG("Server_Networking",
                    std::string("Context shutdown error: ") + e.what());
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    INFO_LOG("Server_Networking", "All ports closed and context terminated.");

}


void Server_Networking::updateLiveClientFreshness(float deltaTime)
{
    for (auto &pair : *liveClients_)
    {
        pair.second += deltaTime;
    }
}

std::unordered_map<int, float>& Server_Networking::getLiveClients()
{
    return *liveClients_;
}
