// this file was restructred from a file that had extensive AI assistance

#pragma once
#include "../Config.h"
#include "../Server_Files/ServerJobSystem.h"
#include "../Server_Files/ServerEntityManager.h"
#include "../Server_Files/Server_Networking.h"
#include "../data_structs.h"
#include "../Server_Files/ServerRenderer.h"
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

    static void createArbitraryStaticPlatform(int textureID, float x, float y, float w, float h);

    static void createDeathBox(float x, float y, float w, float h, int textureID);

    /**
     * @brief Create and register a moving platform entity.
     *
     * @param texture Texture identifier to use for the moving platform.
     * @return Pointer to the created platform entity (owned/managed by the
     * entity system).
     */
    static Entity *createMovingPlatform(int texture, float startingX = 600.0f, float startingY = 300.0f);

  private:
};

/** @brief Global access to the networking subsystem singleton. */
inline Server_Networking &serverNetworkManager = Server_Networking::getInstance();
/** @brief Global access to the entity manager singleton. */
inline ServerEntityManager &serverEntityManager = ServerEntityManager::getInstance();
/** @brief Global access to the window manager singleton. */
inline ServerRenderer &serverRenderer = ServerRenderer::getInstance();
/** @brief Global access to the job system singleton. */
inline ServerJobSystem &serverJobSystem = ServerJobSystem::getInstance();
