#pragma once
#include "entity_id.h"
#include "structs.h"
#include <atomic>
#include <map>
#include <mutex>
#include <queue>
#include <string>
#include <thread>
#include <vector>
#include <zmq.hpp>

/**
 * @enum MessageType
 * @brief Message types for client-server communication
 */
enum class MessageType {
    CLIENT_REGISTER = 1,
    CLIENT_MOVEMENT = 2,
    SERVER_STATE_UPDATE = 3,
    CLIENT_DISCONNECT = 4
};

/**
 * @struct ClientMovement
 * @brief Structure for client movement data
 */
struct ClientMovement {
    int clientId;
    float x, y;
    float velocityX, velocityY;
    uint64_t timestamp;
};

/**
 * @struct EntityData
 * @brief Structure for entity data to be sent over network
 */
struct EntityData {
    EntityID entityid;
    TextureID textureid;
    OrderedPair position;
    OrderedPair velocity;
    bool isActive;
    int clientId; /**< -1 for server-controlled entities */
};

/**
 * @struct ServerState
 * @brief Structure for server state data
 */
struct ServerState {
    std::vector<EntityData> entities;
    uint64_t timestamp;
};

/**
 * @class NetworkManager
 * @brief Manages network communication between client and server using ZeroMQ
 *
 * Handles client-server communication, entity synchronization, and network
 * state management for multiplayer game functionality.
 */
class NetworkManager {
  public:
    NetworkManager();
    ~NetworkManager();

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
     * @brief Starts the server main loop
     */
    void runServer();

    /**
     * @brief Stops the server and cleans up resources
     */
    void stopServer();
    /** @} */

    /**
     * @name Client Methods
     * @{
     */
    /**
     * @brief Initializes the client connection to server
     * @param serverAddress Server address to connect to (default: "localhost")
     * @param reqPort Request port for client-server communication (default:
     * 5555)
     * @param subPort Subscribe port for receiving server broadcasts (default:
     * 5556)
     * @return True if initialization successful, false otherwise
     */
    bool initializeClient(const std::string &serverAddress = "localhost",
                          int reqPort = 5555, int subPort = 5556);

    /**
     * @brief Starts the client main loop
     */
    void runClient();

    /**
     * @brief Stops the client and cleans up resources
     */
    void stopClient();
    /** @} */

    /**
     * @name Client Communication
     * @{
     */
    /**
     * @brief Registers the client with the server
     * @return Client ID assigned by server, or -1 if registration failed
     */
    int registerClient();

    /**
     * @brief Sends movement data to the server
     * @param x X position
     * @param y Y position
     * @param velX X velocity
     * @param velY Y velocity
     */
    void sendMovement(float x, float y, float velX, float velY);

    /**
     * @brief Receives state update from server
     * @param state Reference to ServerState to populate with received data
     * @return True if state update received successfully, false otherwise
     */
    bool receiveStateUpdate(ServerState &state);

    /**
     * @brief Disconnects the client from the server
     */
    void disconnectClient();
    /** @} */

    /**
     * @name Server Communication
     * @{
     */
    /**
     * @brief Broadcasts state update to all connected clients
     * @param state ServerState containing current game state
     */
    void broadcastStateUpdate(const ServerState &state);

    /**
     * @brief Receives movement data from a client
     * @param movement Reference to ClientMovement to populate with received
     * data
     * @return True if movement data received successfully, false otherwise
     */
    bool receiveClientMovement(ClientMovement &movement);
    /** @} */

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
    void addEntity(const EntityData &entity);

    /**
     * @brief Updates an existing entity in the server's entity list
     * @param entity EntityData containing updated entity information
     */
    void updateEntity(const EntityData &entity);

    /**
     * @brief Removes an entity from the server's entity list
     * @param id EntityID of the entity to remove
     */
    void removeEntity(EntityID id);

    /**
     * @brief Gets all entities managed by the server
     * @return Vector of EntityData containing all server entities
     */
    std::vector<EntityData> getAllEntities() const;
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
    void createEntityOnServer(OrderedPair position, OrderedPair scaling,
                              int textureID, int framesInTexture);

    /**
     * @brief Destroys an entity on the server
     * @param id EntityID of the entity to destroy
     */
    void destroyEntityOnServer(EntityID id);
    /** @} */

  private:
    /** @brief ZeroMQ context for network communication */
    zmq::context_t context_;
    /** @brief Request socket for client-server communication */
    zmq::socket_t *reqSocket_;
    /** @brief Reply socket for server responses */
    zmq::socket_t *repSocket_;
    /** @brief Publish socket for server broadcasts */
    zmq::socket_t *pubSocket_;
    /** @brief Subscribe socket for receiving broadcasts */
    zmq::socket_t *subSocket_;

    /** @brief Server address for client connections */
    std::string serverAddress_;
    /** @brief Request port number */
    int reqPort_;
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
    std::map<EntityID, EntityData> serverEntities_;
    /** @brief Map of client ID to their entity ID */
    std::map<int, EntityID> clientToEntityMap_;

    /** @brief Mutex for thread-safe access to server data structures */
    mutable std::mutex serverDataMutex_;

    /** @brief Mutex for thread-safe access to client data structures */
    mutable std::mutex clientDataMutex_;

    /** @brief Queue for pending movement messages */
    std::queue<ClientMovement> movementQueue_;

    /** @brief Thread for server main loop */
    std::thread serverThread_;
    /** @brief Thread for client main loop */
    std::thread clientThread_;

    /**
     * @name Helper Methods
     * @{
     */
    /**
     * @brief Main server loop for handling client connections and messages
     */
    void serverLoop();

    /**
     * @brief Main client loop for handling server communication
     */
    void clientLoop();

    /**
     * @brief Serializes ClientMovement data to string
     * @param movement ClientMovement data to serialize
     * @return Serialized string representation
     */
    std::string serializeMovement(const ClientMovement &movement);

    /**
     * @brief Serializes ServerState data to string
     * @param state ServerState data to serialize
     * @return Serialized string representation
     */
    std::string serializeState(const ServerState &state);

    /**
     * @brief Deserializes string data to ClientMovement
     * @param data Serialized string data
     * @param movement Reference to ClientMovement to populate
     * @return True if deserialization successful, false otherwise
     */
    bool deserializeMovement(const std::string &data, ClientMovement &movement);

    /**
     * @brief Deserializes string data to ServerState
     * @param data Serialized string data
     * @param state Reference to ServerState to populate
     * @return True if deserialization successful, false otherwise
     */
    bool deserializeState(const std::string &data, ServerState &state);

    /**
     * @brief Processes the movement queue for client
     */
    void processMovementQueue();
    /** @} */
};
