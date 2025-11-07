//
// Created by eh396 on 11/4/25.
//

#pragma once
#include <random>

class UUID {
public:
    static void setSeed(int s);

    static __uint128_t genUUID();
private:
    static int seed;
};


