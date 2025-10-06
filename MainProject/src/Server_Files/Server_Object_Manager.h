#pragma once
#include "../Config.h"
#include "../JobSystem.h"
#include "../entity_manager.h"
#include "../network_manager.h"
#include "../structs.h"
#include "../window_manager.h"

class Server_Object_Manager {
  public:
    static void initialize();

    static void createStaticPlatforms(int texture);

    static Entity *createMovingPlatform(int texture);

  private:
};

inline NetworkManager &networkManager = NetworkManager::getInstance();
inline EntityManager &entityManager = EntityManager::getInstance();
inline WindowManager &windowManager = WindowManager::getInstance();
inline JobSystem &jobSystem = JobSystem::getInstance();
inline Config &config = Config::getInstance();