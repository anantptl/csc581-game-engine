#pragma once
#include "structs.h"

class Entity;

class Physics {
    public:

    static void setGravity(const int gravity) { gravityWeight = gravity; }
    static int getGravity() { return gravityWeight; }

    static void applyGravity(Entity &entity, float dtSeconds = 1.0f);

    static void applyGravityWithFloor(Entity &entity, float floorY, float dtSeconds = 1.0f);

    static bool isAABBIntersecting(const BoundingBox &a, const BoundingBox &b);

    // overlapX: The penetration depth along the X axis (how much the boxes are intruding horizontally). Always a positive scalar.
    // overlapY: The penetration depth along the Y axis (vertical intrusion). Always a positive scalar.
    // normalX: The X component of the minimal separation direction. It’s an integer in { -1, 0, 1 }:
    // -1 means “push the first box left” to separate.
    // 1 means “push the first box right.”
    // 0 means no separation along X (Y-axis resolution chosen).
    // normalY: The Y component of the minimal separation direction. Also in { -1, 0, 1 }:
    // -1 means “push the first box up.”
    // 1 means “push the first box down.”
    // 0 means no separation along Y (X-axis resolution chosen).

    static CollisionManifold getAABBManifold(const BoundingBox &a, const BoundingBox &b);

    private:
    static int gravityWeight;
};