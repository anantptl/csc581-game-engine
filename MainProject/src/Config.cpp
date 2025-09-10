#include "Config.h"
#include <iostream>

/**
 * @brief Private constructor to enforce singleton pattern
 */
Config::Config() {
}

/**
 * @brief Private destructor
 */
Config::~Config() {
}

Config &Config::getInstance() {
    static Config instance;
    return instance;
}

