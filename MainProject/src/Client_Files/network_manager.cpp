// this file was restructred from a file that had extensive AI assistance

#include "network_manager.h"
#include "../debug_system.h"
#include "entity_manager.h"
#include <chrono>
#include <cstring>
#include <iostream>
#include <mutex>
#include <sstream>

#include "../network_structs.h"

NetworkManager::NetworkManager()
    : pullSocket_(nullptr), pushSocket_(nullptr), pubSocket_(nullptr),
      subSocket_(nullptr), clientId_(-1), isServer_(false), isConnected_(false),
      running_(false) {
    DEBUG_LOG("NetworkManager", "Constructor called");
}

NetworkManager::~NetworkManager() {
    DEBUG_LOG("NetworkManager", "Destructor called");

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

    DEBUG_LOG("NetworkManager", "Destructor completed");
}


// updates server state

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
        //probe.recv(payload, zmq::recv_flags::dontwait);
        return true;
    } catch (...) {
        return false;
    }
}

bool NetworkManager::initializeClient(const std::string &serverAddress,
                                      int pushPort, int subPort, int clientId) {
    DEBUG_LOG("NetworkManager", "Initializing client connecting to " +
                                    serverAddress + ":" +
                                    std::to_string(pushPort) + " (REQ) and " +
                                    std::to_string(subPort) + " (SUB)");
    // pre-check: is anyone publishing?
    if (!probeServer(context_, serverAddress, subPort, /*timeout_ms=*/400)) {
        ERROR_LOG("NetworkManager", "No server detected at " + serverAddress +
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
        subSocket_->set(zmq::sockopt::subscribe, "OWN");
        subSocket_->set(zmq::sockopt::conflate, 1);
        subSocket_->set(zmq::sockopt::rcvhwm, 1);

        isConnected_ = true;
        INFO_LOG("NetworkManager",
                 "Client initialized successfully, connecting to " +
                     serverAddress_ + ":" + std::to_string(pushPort_) +
                     " (REQ) and " + std::to_string(subPort_) + " (SUB)");
        return true;
    } catch (const std::exception &e) {
        ERROR_LOG("NetworkManager",
                  "Failed to initialize client: " + std::string(e.what()));
        return false;
    }
}

void NetworkManager::runClient() {
    if (isServer_ || !isConnected_) {
        ERROR_LOG("NetworkManager", "Client not properly initialized");
        return;
    }

    DEBUG_LOG("NetworkManager", "Starting client thread");
    running_ = true;
    TRACK_THREAD_START("ClientLoop");
    clientThread_ = std::thread(&NetworkManager::clientLoop, this);
}

void NetworkManager::clientLoop() {
    constexpr float timeoutInSeconds = 5.0f;
    auto lastTick = std::chrono::steady_clock::now();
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
        // compute delta time
        auto now = std::chrono::steady_clock::now();
        float dt = std::chrono::duration<float>(now - lastTick).count();
        lastTick = now;

        timeSinceLastUpdate += dt;

        // ---- existing send / recv logic ----
        bool gotState = false;
        // poll for STATE (SUB)
        zmq::message_t topic;

        // check for state updates - grab message header
        if (subSocket_->recv(topic, zmq::recv_flags::dontwait)) {

            // filter for messages with "STATE"
            if (std::string_view((char *)topic.data(), topic.size()) ==
                "STATE") {
                // grab payload
                zmq::message_t payload;
                // now, grab actual meat of contents
                if (subSocket_->recv(payload, zmq::recv_flags::none)) {
                    gotState = true;
                    // verify that contents arrived OK
                    if (payload.size() >= sizeof(StateHeader)) {
                        const auto *sh = reinterpret_cast<const StateHeader *>(
                            payload.data());
                        const size_t want =
                            sizeof(StateHeader) +
                            sizeof(NetStruct) * sh->entityCount;
                        if (payload.size() >= want) {
                            const auto *arr =
                                reinterpret_cast<const NetStruct *>(
                                    static_cast<const uint8_t *>(
                                        payload.data()) +
                                    sizeof(StateHeader));

                            // 🔒 Cache the raw StateEntity array + timestamp
                            {
                                std::scoped_lock lk(stateMutex_);
                                lastStateTsMs_ = sh->timestampMs;
                                lastStateClientID_ = sh->clientID;
                                lastState_.assign(
                                    arr,
                                    arr + sh->entityCount); // <- actually
                                // writes the cache
                            }
                        }
                    }
                }

            } else if (std::string_view((char *)topic.data(), topic.size()) == "OWN")
            {
                // grab payload
                zmq::message_t payload;
                // now, grab actual meat of contents
                if (subSocket_->recv(payload, zmq::recv_flags::none)) {
                    gotState = true;
                    // verify that contents arrived OK
                    if (payload.size() >= sizeof(StateHeader)) {
                        const auto *sh = reinterpret_cast<const StateHeader *>(
                            payload.data());
                        const size_t want =
                            sizeof(StateHeader) +
                            sizeof(NetStruct) * sh->entityCount;
                        if (payload.size() >= want) {
                            const auto *arr =
                                reinterpret_cast<const NetStruct *>(
                                    static_cast<const uint8_t *>(
                                        payload.data()) +
                                    sizeof(StateHeader));

                            // 🔒 Cache the raw StateEntity array + timestamp
                            {
                                std::scoped_lock lk(stateMutex_);
                                lastStateTsMs_ = sh->timestampMs;
                                lastStateClientID_ = sh->clientID;
                                lastState_.assign(
                                    arr,
                                    arr + sh->entityCount); // <- actually
                                // writes the cache
                            }
                        }
                    }
                }
                serverAlive = false;
            }else {
                // Drain any stray extra frames quickly
                gotState = false;
                zmq::message_t junk;
                while (subSocket_->recv(junk, zmq::recv_flags::dontwait)) {
                }
            }
        }

        if (gotState)
        {
            timeSinceLastUpdate  = 0.0f;
            if (!serverAlive)
            {
                serverAlive = true;
            }
        } else if (timeSinceLastUpdate > timeoutInSeconds)
        {
            serverAlive = false;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}

void NetworkManager::stopClient() {
    if (!isServer_ && running_) {
        DEBUG_LOG("NetworkManager", "Stopping client");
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

        INFO_LOG("NetworkManager", "Client stopped");
    }
}

void NetworkManager::queueMoveBatch(
    const std::vector<NetStruct> &batch) {
    if (batch.empty())
        return;
    OutMsg m{};
    m.header = {1, (uint16_t)MsgType::MOVE_BATCH,
                static_cast<uint32_t>(clientId_), (uint32_t)batch.size(),
                (uint64_t)std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::system_clock::now().time_since_epoch())
                    .count()};
    m.blob.resize(sizeof(NetStruct) * batch.size());
    std::memcpy(m.blob.data(), batch.data(), m.blob.size());
    std::scoped_lock lk(outqMutex_);
    outQueue_.push(std::move(m));
}

void NetworkManager::queueCreate(const NetStruct &c) {
    OutMsg m{};
    m.header = {1, (uint16_t)MsgType::CREATE, static_cast<uint32_t>(clientId_),
                1,
                (uint64_t)std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::system_clock::now().time_since_epoch())
                    .count()};
    m.blob.resize(sizeof(NetStruct));
    std::memcpy(m.blob.data(), &c, sizeof(NetStruct));
    std::scoped_lock lk(outqMutex_);
    outQueue_.push(std::move(m));
}

void NetworkManager::queueDestroy(const NetStruct &d) {
    OutMsg m{};
    m.header = {1, (uint16_t)MsgType::DESTROY,
                static_cast<uint32_t>(clientId_), 1,
                (uint64_t)std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::system_clock::now().time_since_epoch())
                    .count()};
    m.blob.resize(sizeof(NetStruct));
    std::memcpy(m.blob.data(), &d, sizeof(NetStruct));
    std::scoped_lock lk(outqMutex_);
    outQueue_.push(std::move(m));
}

void NetworkManager::queueKillServer()
{
    NetStruct d = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    OutMsg m{};
    m.header = {1, (uint16_t)MsgType::KILL, 0, 0, 0};
    m.blob.resize(sizeof(NetStruct));
    std::memcpy(m.blob.data(), &d, sizeof(NetStruct));
    std::scoped_lock lk(outqMutex_);
    outQueue_.push(std::move(m));
}

bool NetworkManager::receiveStateUpdate(ServerState &out) {
    std::scoped_lock lk(stateMutex_);
    out.timestamp = lastStateTsMs_;
    out.clientID = lastStateClientID_;
    out.entities.clear();
    out.entities.reserve(lastState_.size());
    for (const NetStruct &se : lastState_) {
        NetStruct ed{};
        ed.entityid.index = se.entityid.index;
        ed.entityid.generation = se.entityid.generation;
        ed.position = se.position;
        ed.velocity = se.velocity;
        ed.isActive = (se.isActive != 0);
        ed.physicsApplied = (se.physicsApplied != 0);
        ed.ownerClientId = se.ownerClientId;
        ed.textureId = se.textureId;
        ed.scaling = se.scaling;
        out.entities.push_back(ed);
    }
    if (!serverAlive || out.clientID > -1)
        return false;
    return true;
}
