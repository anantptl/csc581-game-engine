//
// Created by eh396 on 11/4/25.
//

#include "UUID.h"

int UUID::seed = 0;

void UUID::setSeed(int s) {
    seed = s;
}

unsigned __int128 UUID::genUUID() {
    std::mt19937_64 gen(seed);
    return ((__uint128_t)gen() << 64) | gen();
}

