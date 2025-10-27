// this file was restructred from a file that had extensive AI assistance

#pragma once
#include "../entity_id.h"
#include "../data_structs.h"
#include <atomic>
#include <map>
#include <mutex>
#include <queue>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>
#include <zmq.hpp>

#include "../network_structs.h"



/**
 * @class NetworkManager
 * @brief Manages network communication between client and server using ZeroMQ
 *
 * Handles client-server communication, entity synchronization, and network
 * state management for multiplayer game functionality.
 */
class Server_Networking {
  public:
    Server_Networking();
    ~Server_Networking();

    static Server_Networking &getInstance() {
        static Server_Networking instance;
        return instance;
    }

    Server_Networking(const Server_Networking &) = delete;

    Server_Networking &operator=(const Server_Networking &) = delete;

    bool terminateServer = false;

    /**
     * @name Server Methods
     * @{
     */
    /**
     * @brief Initializes the server with specified ports
     * @param reqPort Request port for client-server communication (default:
     * 5555)
     * @param pubPort Publish port for server broadcasts (default: 5556)
     * @return True if initialization successful, false otherwise
     */
    bool initializeServer(int reqPort = 5555, int pubPort = 5556);

    /**
     * @brief Poll and process pending incoming messages on the server
     * @param maxMessages Maximum number of messages to process this call
     */
    void serverPollIncoming(uint32_t maxMessages);


    /**
     * @brief Receives state update from server
     * @param state Reference to ServerState to populate with received data
     * @return True if state update received successfully, false otherwise
     */
    bool receiveStateUpdate(ServerState &state);


    /**
     * @name Server Communication
     * @{
     */
    /**
     * @brief Broadcasts state update to all connected clients
     */
    void broadcastStateUpdate();
    void broadcastNewOwnership();


    /**
     * @name Getters
     * @{
     */
    /**
     * @brief Gets the client ID
     * @return Client ID assigned by server
     */
    int getClientId() const { return clientId_; }

    /**
     * @brief Checks if this instance is running as server
     * @return True if running as server, false if client
     */
    bool isServer() const { return isServer_; }

    /**
     * @brief Checks if network connection is active
     * @return True if connected, false otherwise
     */
    bool isConnected() const { return isConnected_; }
    /** @} */

    /**
     * @name Entity Management for Server
     * @{
     */
    /**
     * @brief Adds a new entity to the server's entity list
     * @param entity EntityData containing entity information
     */
    void addEntity(const NetStruct &entity);

    /**
     * @brief Updates an existing entity in the server's entity list
     * @param entity EntityData containing updated entity information
     */
    void updateEntity(const NetStruct &entity);

    /**
     * @brief Removes an entity from the server's entity list
     * @param id EntityID of the entity to remove
     */
    void removeEntity(EntityID id);

    /**
     * @brief Gets all entities managed by the server
     * @return Vector of EntityData containing all server entities
     */
    std::vector<NetStruct> getAllEntities() const;
    /** @} */

    /**
     * @name Entity Lifecycle Synchronization
     * @{
     */
    /**
     * @brief Creates a new entity on the server
     * @param position Initial position of the entity
     * @param scaling Scaling factors for the entity
     * @param textureID Texture ID for the entity
     * @param framesInTexture Number of frames in the texture
     */
    void createEntityOnServer(FloatPair position, FloatPair scaling,
                              int textureID, int framesInTexture);

    /**
     * @brief Destroys an entity on the server
     * @param id EntityID of the entity to destroy
     */
    void destroyEntityOnServer(EntityID id);
    /** @} */

    std::unordered_map<int, float>& getLiveClients();
    void updateLiveClientFreshness(float deltaTime);

  private:
    /** @brief ZeroMQ context for network communication */
    zmq::context_t context_;

    /** @brief PULL socket for receiving client messages (server side) */
    zmq::socket_t *pullSocket_;

    /** @brief PUSH socket for sending client messages (client side) */
    zmq::socket_t *pushSocket_;
    /** @brief Publish socket for server broadcasts */
    zmq::socket_t *pubSocket_;
    /** @brief Subscribe socket for receiving broadcasts */
    zmq::socket_t *subSocket_;

    /** @brief Server address for client connections */
    std::string serverAddress_;

    /** @brief PULL port number (server inbound) */
    int pullPort_;
    /** @brief Request port number */
    int pushPort_;
    /** @brief Publish port number */
    int pubPort_;
    /** @brief Subscribe port number */
    int subPort_;

    /** @brief Client ID assigned by server */
    int clientId_;
    /** @brief Flag indicating if running as server */
    bool isServer_;
    /** @brief Flag indicating if network connection is active */
    bool isConnected_;
    /** @brief Atomic flag for controlling thread execution */
    std::atomic<bool> running_;

    /** @brief Map of entity ID to entity data for server state management */
    std::map<EntityID, NetStruct> serverEntities_;
    /** @brief Map of client ID to their entity ID */
    std::map<int, EntityID> clientToEntityMap_;
    /** @brief list of clients that are alive - used for server transfers on shutdown */
    std::unordered_map<int, float>* liveClients_;

    // ----- Client thread & outbound queue -----
    struct OutMsg {
        MsgHeader header;          // wire header
        std::vector<uint8_t> blob; // payload bytes (array of POD items)
    };

    std::thread clientThread_;
    std::mutex outqMutex_;
    std::queue<OutMsg> outQueue_;

    // ----- STATE cache (latest snapshot) -----
    mutable std::mutex serverDataMutex_;
    std::mutex stateMutex_;
    /** @brief Timestamp of the latest received server state in milliseconds */
    uint64_t lastStateTsMs_ = 0;
    /** @brief Latest full state snapshot from server (raw broadcast payload) */
    std::vector<NetStruct>
        lastState_; // raw broadcast payload (server->clients)

    // Scratch buffer used by server when building broadcast
    /** @brief Scratch buffer used to assemble broadcast payloads (server) */
    std::vector<NetStruct> scratchState_;


    /**
     * @brief Dispatch a received message to the appropriate handler
     * @param hdr Wire header containing type and counts
     * @param payload Pointer to payload bytes
     * @param payloadLen Length of payload in bytes
     */
    void handleMessage(const MsgHeader &hdr, const uint8_t *payload,
                       size_t payloadLen);

    /**
     * @brief Handle a batch of movement snapshots from a client
     * @param clientId Origin client identifier
     * @param payload Pointer to snapshots array
     * @param count Number of snapshot items in the payload
     */
    void handleMoveBatch(int clientId, const uint8_t *payload, int count);

    /**
     * @brief Handle one or more create requests from a client
     * @param clientId Origin client identifier
     * @param payload Pointer to create records
     * @param count Number of records
     */
    void handleCreate(int clientId, const uint8_t *payload, int count);

    /**
     * @brief Handle one or more destroy requests from a client
     * @param clientId Origin client identifier
     * @param payload Pointer to destroy records
     * @param count Number of records
     */
    void handleDestroy(int clientId, const uint8_t *payload, int count);

    /**
     * @brief Handle a delta state batch destined for clients
     * @param clientId Destination or origin identifier (context-specific)
     * @param payload Pointer to delta records
     * @param count Number of records
     */
    void handleDeltaBatch(int clientId, const uint8_t *payload, int count);

};
