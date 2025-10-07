#pragma once
#include "../Config.h"
#include "ServerJobSystem.h"
#include "ServerEntityManager.h"
#include "Server_Networking.h"
#include "../structs.h"
#include "ServerRenderer.h"
#include "../debug_system.h"

/**
 * @class Server_Object_Manager
 * @brief Provides factory/setup helpers for server-side game objects.
 */
class Server_Object_Manager {
  public:
    /**
     * @brief Initialize server object systems and required resources.
     *
     * Should be called once during server startup before creating objects.
     */
    static void initialize();

    /**
     * @brief Create and register all static platforms.
     *
     * @param texture Texture identifier to use for created static platforms.
     */
    static void createStaticPlatforms(int texture);

    /**
     * @brief Create and register a moving platform entity.
     *
     * @param texture Texture identifier to use for the moving platform.
     * @return Pointer to the created platform entity (owned/managed by the
     * entity system).
     */
    static Entity *createMovingPlatform(int texture);

  private:
};

/** @brief Global access to the networking subsystem singleton. */
inline Server_Networking &serverNetworkManager = Server_Networking::getInstance();
/** @brief Global access to the entity manager singleton. */
inline ServerEntityManager &entityManager = ServerEntityManager::getInstance();
/** @brief Global access to the window manager singleton. */
inline ServerRenderer &serverRenderer = ServerRenderer::getInstance();
/** @brief Global access to the job system singleton. */
inline ServerJobSystem &jobSystem = ServerJobSystem::getInstance();
/** @brief Global access to the immutable configuration singleton. */
inline Config &config = Config::getInstance();