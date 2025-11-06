//
// Created by eh396 on 11/4/25.
//

#include "UUID.h"

int UUID::seed = 0;

void UUID::setSeed(int s) {
    seed = s;
}

unsigned __int128 UUID::genUUID() {
    static std::mt19937_64 gen(std::random_device{}());
    uint64_t high = gen();
    uint64_t low  = gen();
    return (static_cast<__uint128_t>(high) << 64) | low;
}
