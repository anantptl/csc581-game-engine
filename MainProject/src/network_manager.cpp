#include "network_manager.h"
#include "debug_system.h"
#include "entity_manager.h"
#include <chrono>
#include <cstring>
#include <iostream>
#include <mutex>
#include <sstream>

NetworkManager::NetworkManager()
    : reqSocket_(nullptr), repSocket_(nullptr), pubSocket_(nullptr),
      subSocket_(nullptr), clientId_(-1), isServer_(false), isConnected_(false),
      running_(false) {
    DEBUG_LOG("NetworkManager", "Constructor called");
}

NetworkManager::~NetworkManager() {
    DEBUG_LOG("NetworkManager", "Destructor called");

    // Stop threads first - only stop the appropriate one
    if (isServer_) {
        stopServer();
    } else {
        stopClient();
    }

    // Close any remaining sockets gracefully before deletion to prevent race
    // conditions Note: stopServer/stopClient should have already closed their
    // respective sockets
    if (reqSocket_) {
        try {
            reqSocket_->close();
        } catch (...) {
            // Ignore exceptions during cleanup
        }
    }

    if (repSocket_) {
        try {
            repSocket_->close();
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

    if (reqSocket_) {
        TRACK_DEALLOCATION("zmq::socket_t", reqSocket_);
    }
    if (repSocket_) {
        TRACK_DEALLOCATION("zmq::socket_t", repSocket_);
    }
    if (pubSocket_) {
        TRACK_DEALLOCATION("zmq::socket_t", pubSocket_);
    }
    if (subSocket_) {
        TRACK_DEALLOCATION("zmq::socket_t", subSocket_);
    }

    delete reqSocket_;
    delete repSocket_;
    delete pubSocket_;
    delete subSocket_;

    DEBUG_LOG("NetworkManager", "Destructor completed");
}

bool NetworkManager::initializeServer(int reqPort, int pubPort) {
    DEBUG_LOG("NetworkManager", "Initializing server on ports " +
                                    std::to_string(reqPort) + " (REP) and " +
                                    std::to_string(pubPort) + " (PUB)");

    try {
        reqPort_ = reqPort;
        pubPort_ = pubPort;
        isServer_ = true;

        repSocket_ = new zmq::socket_t(context_, zmq::socket_type::rep);
        TRACK_ALLOCATION("zmq::socket_t", sizeof(zmq::socket_t), repSocket_);
        repSocket_->bind("tcp://*:" + std::to_string(reqPort_));

        pubSocket_ = new zmq::socket_t(context_, zmq::socket_type::pub);
        TRACK_ALLOCATION("zmq::socket_t", sizeof(zmq::socket_t), pubSocket_);
        pubSocket_->bind("tcp://*:" + std::to_string(pubPort_));

        std::this_thread::sleep_for(std::chrono::milliseconds(100));

        isConnected_ = true;
        INFO_LOG("NetworkManager", "Server initialized successfully on ports " +
                                       std::to_string(reqPort_) +
                                       " (REP) and " +
                                       std::to_string(pubPort_) + " (PUB)");
        return true;
    } catch (const std::exception &e) {
        ERROR_LOG("NetworkManager",
                  "Failed to initialize server: " + std::string(e.what()));
        return false;
    }
}

bool NetworkManager::initializeClient(const std::string &serverAddress,
                                      int reqPort, int subPort) {
    DEBUG_LOG("NetworkManager", "Initializing client connecting to " +
                                    serverAddress + ":" +
                                    std::to_string(reqPort) + " (REQ) and " +
                                    std::to_string(subPort) + " (SUB)");

    try {
        serverAddress_ = serverAddress;
        reqPort_ = reqPort;
        subPort_ = subPort;
        isServer_ = false;

        reqSocket_ = new zmq::socket_t(context_, zmq::socket_type::req);
        TRACK_ALLOCATION("zmq::socket_t", sizeof(zmq::socket_t), reqSocket_);
        reqSocket_->connect("tcp://" + serverAddress_ + ":" +
                            std::to_string(reqPort_));

        subSocket_ = new zmq::socket_t(context_, zmq::socket_type::sub);
        TRACK_ALLOCATION("zmq::socket_t", sizeof(zmq::socket_t), subSocket_);
        subSocket_->connect("tcp://" + serverAddress_ + ":" +
                            std::to_string(subPort_));
        subSocket_->set(zmq::sockopt::subscribe, "STATE");

        isConnected_ = true;
        INFO_LOG("NetworkManager",
                 "Client initialized successfully, connecting to " +
                     serverAddress_ + ":" + std::to_string(reqPort_) +
                     " (REQ) and " + std::to_string(subPort_) + " (SUB)");
        return true;
    } catch (const std::exception &e) {
        ERROR_LOG("NetworkManager",
                  "Failed to initialize client: " + std::string(e.what()));
        return false;
    }
}

void NetworkManager::runServer() {
    if (!isServer_ || !isConnected_) {
        ERROR_LOG("NetworkManager", "Server not properly initialized");
        return;
    }

    DEBUG_LOG("NetworkManager", "Starting server thread");
    running_ = true;
    TRACK_THREAD_START("ServerLoop");
    serverThread_ = std::thread(&NetworkManager::serverLoop, this);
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

void NetworkManager::stopServer() {
    if (isServer_ && running_) {
        DEBUG_LOG("NetworkManager", "Stopping server");
        running_ = false;
        if (serverThread_.joinable()) {
            serverThread_.join();
            TRACK_THREAD_END("ServerLoop");
        }
        isConnected_ = false;

        // Close server sockets
        if (repSocket_) {
            try {
                repSocket_->close();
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

        INFO_LOG("NetworkManager", "Server stopped");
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

        // Close client sockets
        if (reqSocket_) {
            try {
                reqSocket_->close();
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

        INFO_LOG("NetworkManager", "Client stopped");
    }
}

int NetworkManager::registerClient() {
    if (isServer_ || !reqSocket_) {
        return -1;
    }

    try {
        reqSocket_->set(zmq::sockopt::rcvtimeo, 1000);
        reqSocket_->set(zmq::sockopt::sndtimeo, 1000);

        std::string regMsg = "REGISTER";
        zmq::message_t request(regMsg.size());
        memcpy(request.data(), regMsg.data(), regMsg.size());
        auto result = reqSocket_->send(request, zmq::send_flags::none);
        if (!result.has_value()) {
            std::cerr << "Failed to send registration request" << std::endl;
            return -1;
        }

        zmq::message_t reply;
        auto recvResult = reqSocket_->recv(reply, zmq::recv_flags::none);
        if (!recvResult.has_value()) {
            std::cerr << "Failed to receive registration reply" << std::endl;
            return -1;
        }
        std::string replyStr(static_cast<char *>(reply.data()), reply.size());

        clientId_ = std::stoi(replyStr);
        std::cout << "Registered as client ID: " << clientId_ << std::endl;
        return clientId_;
    } catch (const std::exception &e) {
        std::cerr << "Failed to register client: " << e.what() << std::endl;
        return -1;
    }
}

void NetworkManager::sendMovement(float x, float y, float velX, float velY) {
    if (isServer_ || !reqSocket_ || clientId_ == -1) {
        return;
    }

    // Queue the movement data instead of sending immediately
    ClientMovement movement;
    movement.clientId = clientId_;
    movement.x = x;
    movement.y = y;
    movement.velocityX = velX;
    movement.velocityY = velY;
    movement.timestamp =
        std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch())
            .count();

    {
        std::lock_guard<std::mutex> lock(clientDataMutex_);
        movementQueue_.push(movement);
    }
}

void NetworkManager::disconnectClient() {
    if (isServer_ || !reqSocket_ || clientId_ == -1) {
        return;
    }

    try {
        reqSocket_->set(zmq::sockopt::rcvtimeo, 500);
        reqSocket_->set(zmq::sockopt::sndtimeo, 500);

        std::string disconnectMsg = "DISCONNECT " + std::to_string(clientId_);
        zmq::message_t request(disconnectMsg.size());
        memcpy(request.data(), disconnectMsg.data(), disconnectMsg.size());
        auto result = reqSocket_->send(request, zmq::send_flags::none);
        if (!result.has_value()) {
            std::cerr << "Failed to send disconnect request" << std::endl;
            return;
        }

        zmq::message_t reply;
        auto recvResult = reqSocket_->recv(reply, zmq::recv_flags::none);
        if (!recvResult.has_value()) {
            std::cout << "Disconnected from server (timeout)" << std::endl;
            return;
        }

        std::cout << "Disconnected from server" << std::endl;
    } catch (const std::exception &e) {
        std::cerr << "Failed to disconnect client: " << e.what() << std::endl;
    }
}

bool NetworkManager::receiveStateUpdate(ServerState &state) {
    if (isServer_ || !subSocket_ || !running_) {
        return false;
    }

    try {
        zmq::message_t update;
        zmq::recv_result_t result =
            subSocket_->recv(update, zmq::recv_flags::dontwait);

        if (result.has_value()) {
            std::string updateStr(static_cast<char *>(update.data()),
                                  update.size());
            return deserializeState(updateStr, state);
        }
        return false;
    } catch (const std::exception &e) {
        // Only log if we're still running to avoid spam during shutdown
        if (running_) {
            std::cerr << "Failed to receive state update: " << e.what()
                      << std::endl;
        }
        return false;
    }
}

void NetworkManager::broadcastStateUpdate(const ServerState &state) {
    if (!isServer_ || !pubSocket_) {
        return;
    }

    try {
        std::string msg = "STATE " + serializeState(state);
        zmq::message_t message(msg.size());
        memcpy(message.data(), msg.data(), msg.size());
        pubSocket_->send(message, zmq::send_flags::none);
    } catch (const std::exception &e) {
        std::cerr << "Failed to broadcast state update: " << e.what()
                  << std::endl;
    }
}

bool NetworkManager::receiveClientMovement(ClientMovement &movement) {
    if (!isServer_ || !repSocket_) {
        return false;
    }

    try {
        zmq::message_t request;
        zmq::recv_result_t result =
            repSocket_->recv(request, zmq::recv_flags::dontwait);

        if (result.has_value()) {
            std::string requestStr(static_cast<char *>(request.data()),
                                   request.size());

            if (requestStr == "REGISTER") {
                std::lock_guard<std::mutex> lock(serverDataMutex_);
                int newClientId = static_cast<int>(clientToEntityMap_.size());

                EntityManager &entityManager = EntityManager::getInstance();
                OrderedPair startPosition = {50.0f + (newClientId * 100.0f),
                                             50.0f};
                OrderedPair scaling = {1.0f, 1.0f};

                EntityID entityId =
                    entityManager.createEntity(startPosition, scaling, -1, 8);
                Entity *entity = entityManager.getEntity(entityId);

                if (entity) {
                    entity->setPhysicsApplied(true);
                    entity->setGravityApplied(true);
                    entity->velocity->direction = {0.0f, 0.0f};

                    clientToEntityMap_[newClientId] = entityId;

                    EntityData entityData = {entityId, *entity->position,
                                             entity->velocity->direction, true,
                                             newClientId};
                    serverEntities_[entityData.id] = entityData;

                    std::cout << "Created entity for client " << newClientId
                              << " with EntityID (index: " << entityId.index
                              << ", generation: " << entityId.generation << ")"
                              << std::endl;
                } else {
                    std::cerr << "Failed to create entity for client "
                              << newClientId << std::endl;
                    newClientId = -1;
                }

                std::string reply = std::to_string(newClientId);
                zmq::message_t replyMsg(reply.size());
                memcpy(replyMsg.data(), reply.data(), reply.size());
                repSocket_->send(replyMsg, zmq::send_flags::none);

                std::cout << "Registered new client with ID: " << newClientId
                          << std::endl;
                return false;
            } else if (requestStr == "DISCONNECT") {
                std::string clientIdStr = requestStr.substr(10);
                int clientId = std::stoi(clientIdStr);

                {
                    std::lock_guard<std::mutex> lock(serverDataMutex_);
                    auto it = clientToEntityMap_.find(clientId);
                    if (it != clientToEntityMap_.end()) {
                        EntityID entityId = it->second;

                        serverEntities_.erase(entityId);

                        EntityManager &entityManager =
                            EntityManager::getInstance();
                        entityManager.destroyEntity(entityId);

                        clientToEntityMap_.erase(it);

                        std::cout << "Client " << clientId
                                  << " disconnected, removed entity"
                                  << std::endl;
                    }
                }

                std::string ack = "OK";
                zmq::message_t ackMsg(ack.size());
                memcpy(ackMsg.data(), ack.data(), ack.size());
                repSocket_->send(ackMsg, zmq::send_flags::none);

                return false;
            } else if (requestStr.substr(0, 13) == "CREATE_ENTITY") {
                std::istringstream iss(requestStr);
                std::string cmd;
                float x, y, scaleX, scaleY;
                int textureID, framesInTexture;

                iss >> cmd >> x >> y >> scaleX >> scaleY >> textureID >>
                    framesInTexture;

                OrderedPair position = {x, y};
                OrderedPair scaling = {scaleX, scaleY};

                EntityManager &entityManager = EntityManager::getInstance();
                EntityID entityId = entityManager.createEntity(
                    position, scaling, textureID, framesInTexture);
                Entity *entity = entityManager.getEntity(entityId);

                if (entity) {
                    EntityData entityData = {entityId, *entity->position,
                                             entity->velocity->direction, true,
                                             -1};
                    addEntity(entityData);

                    std::cout << "Created entity from client request: "
                              << entityId.index << std::endl;
                }

                std::string ack = "OK";
                zmq::message_t ackMsg(ack.size());
                memcpy(ackMsg.data(), ack.data(), ack.size());
                repSocket_->send(ackMsg, zmq::send_flags::none);

                return false;
            } else if (requestStr.substr(0, 14) == "DESTROY_ENTITY") {
                std::istringstream iss(requestStr);
                std::string cmd;
                uint32_t index, generation;

                iss >> cmd >> index >> generation;

                EntityID entityId(index, generation);
                removeEntity(entityId);

                EntityManager &entityManager = EntityManager::getInstance();
                entityManager.destroyEntity(entityId);

                std::cout << "Destroyed entity from client request: " << index
                          << std::endl;

                std::string ack = "OK";
                zmq::message_t ackMsg(ack.size());
                memcpy(ackMsg.data(), ack.data(), ack.size());
                repSocket_->send(ackMsg, zmq::send_flags::none);

                return false;
            } else {
                if (deserializeMovement(requestStr, movement)) {
                    std::string ack = "OK";
                    zmq::message_t ackMsg(ack.size());
                    memcpy(ackMsg.data(), ack.data(), ack.size());
                    repSocket_->send(ackMsg, zmq::send_flags::none);
                    return true;
                }
            }
        }
        return false;
    } catch (const std::exception &e) {
        std::cerr << "Failed to receive client movement: " << e.what()
                  << std::endl;
        return false;
    }
}

void NetworkManager::addEntity(const EntityData &entity) {
    if (!isServer_)
        return;

    std::lock_guard<std::mutex> lock(serverDataMutex_);
    serverEntities_[entity.id] = entity;
}

void NetworkManager::updateEntity(const EntityData &entity) {
    if (!isServer_)
        return;

    std::lock_guard<std::mutex> lock(serverDataMutex_);
    serverEntities_[entity.id] = entity;
}

void NetworkManager::removeEntity(EntityID id) {
    if (!isServer_)
        return;

    std::lock_guard<std::mutex> lock(serverDataMutex_);
    serverEntities_.erase(id);
}

std::vector<EntityData> NetworkManager::getAllEntities() const {
    std::lock_guard<std::mutex> lock(serverDataMutex_);
    std::vector<EntityData> entities;
    for (const auto &pair : serverEntities_) {
        entities.push_back(pair.second);
    }
    return entities;
}

void NetworkManager::createEntityOnServer(OrderedPair position,
                                          OrderedPair scaling, int textureID,
                                          int framesInTexture) {
    if (isServer_) {
        EntityManager &entityManager = EntityManager::getInstance();
        EntityID entityId = entityManager.createEntity(
            position, scaling, textureID, framesInTexture);
        Entity *entity = entityManager.getEntity(entityId);

        if (entity) {
            EntityData entityData = {entityId, *entity->position,
                                     entity->velocity->direction, true, -1};
            addEntity(entityData);
        }
    } else {
        if (!reqSocket_ || clientId_ == -1) {
            return;
        }

        try {
            std::string createMsg =
                "CREATE_ENTITY " + std::to_string(position.x) + " " +
                std::to_string(position.y) + " " + std::to_string(scaling.x) +
                " " + std::to_string(scaling.y) + " " +
                std::to_string(textureID) + " " +
                std::to_string(framesInTexture);

            zmq::message_t request(createMsg.size());
            memcpy(request.data(), createMsg.data(), createMsg.size());
            auto result = reqSocket_->send(request, zmq::send_flags::none);
            if (!result.has_value()) {
                std::cerr << "Failed to send entity creation request"
                          << std::endl;
                return;
            }

            zmq::message_t reply;
            auto recvResult = reqSocket_->recv(reply, zmq::recv_flags::none);
            if (!recvResult.has_value()) {
                std::cerr << "Failed to receive entity creation acknowledgment"
                          << std::endl;
                return;
            }
        } catch (const std::exception &e) {
            std::cerr << "Failed to create entity on server: " << e.what()
                      << std::endl;
        }
    }
}

void NetworkManager::destroyEntityOnServer(EntityID id) {
    if (isServer_) {
        removeEntity(id);
        EntityManager &entityManager = EntityManager::getInstance();
        entityManager.destroyEntity(id);
    } else {
        if (!reqSocket_ || clientId_ == -1) {
            return;
        }

        try {
            std::string destroyMsg = "DESTROY_ENTITY " +
                                     std::to_string(id.index) + " " +
                                     std::to_string(id.generation);

            zmq::message_t request(destroyMsg.size());
            memcpy(request.data(), destroyMsg.data(), destroyMsg.size());
            auto result = reqSocket_->send(request, zmq::send_flags::none);
            if (!result.has_value()) {
                std::cerr << "Failed to send entity destruction request"
                          << std::endl;
                return;
            }

            zmq::message_t reply;
            auto recvResult = reqSocket_->recv(reply, zmq::recv_flags::none);
            if (!recvResult.has_value()) {
                std::cerr
                    << "Failed to receive entity destruction acknowledgment"
                    << std::endl;
                return;
            }
        } catch (const std::exception &e) {
            std::cerr << "Failed to destroy entity on server: " << e.what()
                      << std::endl;
        }
    }
}

void NetworkManager::serverLoop() {
    INFO_LOG("NetworkManager", "Server loop started");

    while (running_) {
        ClientMovement movement;
        if (receiveClientMovement(movement)) {
            std::lock_guard<std::mutex> lock(serverDataMutex_);
            auto it = clientToEntityMap_.find(movement.clientId);
            if (it != clientToEntityMap_.end()) {
                EntityID entityId = it->second;
                EntityData &entity = serverEntities_[entityId];

                entity.position.x = movement.x;
                entity.position.y = movement.y;
                entity.velocity.x = movement.velocityX;
                entity.velocity.y = movement.velocityY;

                EntityManager &entityManager = EntityManager::getInstance();
                Entity *serverEntity = entityManager.getEntity(entityId);
                if (serverEntity) {
                    serverEntity->position->x = movement.x;
                    serverEntity->position->y = movement.y;
                    serverEntity->velocity->direction.x = movement.velocityX;
                    serverEntity->velocity->direction.y = movement.velocityY;
                }
            }
        }

        // Check running_ after network operations
        if (!running_) {
            break;
        }

        static auto lastBroadcast = std::chrono::steady_clock::now();
        auto now = std::chrono::steady_clock::now();
        if (std::chrono::duration_cast<std::chrono::milliseconds>(now -
                                                                  lastBroadcast)
                .count() > 16) {
            EntityManager &entityManager = EntityManager::getInstance();
            std::vector<EntityID> activeEntities =
                entityManager.getActiveEntities();

            {
                std::lock_guard<std::mutex> lock(serverDataMutex_);
                for (EntityID entityId : activeEntities) {
                    Entity *entity = entityManager.getEntity(entityId);
                    if (entity) {
                        auto it = serverEntities_.find(entityId);
                        if (it != serverEntities_.end()) {
                            it->second.position.x = entity->position->x;
                            it->second.position.y = entity->position->y;
                            it->second.velocity.x =
                                entity->velocity->direction.x;
                            it->second.velocity.y =
                                entity->velocity->direction.y;
                        }
                    }
                }

                ServerState state;
                state.entities.clear();
                for (const auto &pair : serverEntities_) {
                    state.entities.push_back(pair.second);
                }
                state.timestamp =
                    std::chrono::duration_cast<std::chrono::milliseconds>(
                        std::chrono::system_clock::now().time_since_epoch())
                        .count();
                broadcastStateUpdate(state);
            }
            lastBroadcast = now;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }

    INFO_LOG("NetworkManager", "Server loop ended");
}

void NetworkManager::clientLoop() {
    INFO_LOG("NetworkManager", "Client loop started");

    while (running_) {
        // Process movement queue
        processMovementQueue();

        // Receive state updates
        ServerState state;
        if (receiveStateUpdate(state)) {
        }

        // Check running_ again after operations to ensure clean exit
        if (!running_) {
            break;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }

    INFO_LOG("NetworkManager", "Client loop ended");
}

std::string NetworkManager::serializeMovement(const ClientMovement &movement) {
    std::ostringstream oss;
    oss << "MOVE " << movement.clientId << " " << movement.x << " "
        << movement.y << " " << movement.velocityX << " " << movement.velocityY
        << " " << movement.timestamp;
    return oss.str();
}

std::string NetworkManager::serializeState(const ServerState &state) {
    std::ostringstream oss;
    oss << state.timestamp << " " << state.entities.size() << " ";

    for (const auto &entity : state.entities) {
        oss << entity.id.index << " " << entity.id.generation << " "
            << entity.position.x << " " << entity.position.y << " "
            << entity.velocity.x << " " << entity.velocity.y << " "
            << (entity.isActive ? 1 : 0) << " " << entity.clientId << " ";
    }

    return oss.str();
}

bool NetworkManager::deserializeMovement(const std::string &data,
                                         ClientMovement &movement) {
    std::istringstream iss(data);
    std::string type;
    iss >> type;

    if (type != "MOVE")
        return false;

    iss >> movement.clientId >> movement.x >> movement.y >>
        movement.velocityX >> movement.velocityY >> movement.timestamp;

    return !iss.fail();
}

void NetworkManager::processMovementQueue() {
    if (isServer_ || !reqSocket_ || !running_) {
        return;
    }

    std::lock_guard<std::mutex> lock(clientDataMutex_);

    // Process only the most recent movement to avoid overwhelming the server
    ClientMovement latestMovement;
    bool hasMovement = false;

    while (!movementQueue_.empty()) {
        latestMovement = movementQueue_.front();
        movementQueue_.pop();
        hasMovement = true;
    }

    if (!hasMovement) {
        return;
    }

    try {
        std::string msg = serializeMovement(latestMovement);
        zmq::message_t request(msg.size());
        memcpy(request.data(), msg.data(), msg.size());

        // Use non-blocking send
        auto result = reqSocket_->send(request, zmq::send_flags::dontwait);
        if (!result.has_value()) {
            // Send failed - socket might be in wrong state, skip this update
            return;
        }

        // Try to receive reply non-blocking
        zmq::message_t reply;
        auto recvResult = reqSocket_->recv(reply, zmq::recv_flags::dontwait);
        if (!recvResult.has_value()) {
            // No reply available yet - this is fine, we'll get it next time
            return;
        }
    } catch (const std::exception &e) {
        // Only log if we're still running to avoid spam during shutdown
        if (running_) {
            std::cerr << "Failed to send movement: " << e.what() << std::endl;
        }
    }
}

bool NetworkManager::deserializeState(const std::string &data,
                                      ServerState &state) {
    std::istringstream iss(data);
    iss >> state.timestamp;

    size_t entityCount;
    iss >> entityCount;

    state.entities.clear();
    state.entities.reserve(entityCount);

    for (size_t i = 0; i < entityCount; ++i) {
        EntityData entity;
        int active, clientId;
        uint32_t index, generation;

        iss >> index >> generation >> entity.position.x >> entity.position.y >>
            entity.velocity.x >> entity.velocity.y >> active >> clientId;

        entity.id = EntityID(index, generation);
        entity.isActive = (active != 0);
        entity.clientId = clientId;

        if (iss.fail())
            return false;

        state.entities.push_back(entity);
    }

    return !iss.fail();
}
