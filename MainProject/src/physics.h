#pragma once
#include <vector>

#include "structs.h"

class Entity;

/**
 * @class Physics
 * @brief Static class providing physics simulation and collision detection
 *
 * Handles gravity simulation, collision detection between bounding boxes,
 * and collision resolution. All methods are static for easy access throughout
 * the application.
 */
class Physics {
  public:
    /**
     * @brief Sets the global gravity strength
     * @param gravity The gravity value to set
     */
    static void setGravity(const int gravity) { gravityWeight = gravity; }

    /**
     * @brief Gets the current global gravity strength
     * @return The current gravity value
     */
    static int getGravity() { return gravityWeight; }

    /**
     * @brief Applies gravity to an entity over time
     * @param e The entity to apply gravity to
     * @param dt
     *
     * Adds gravitational acceleration to the entity's velocity.
     * Only affects entities with physicsApplied set to true.
     */
    static void applyGravity(Entity &e, float dt);

    static void integrateForces(Entity &e, float dt);

    /**
     * @brief Applies gravity with floor collision detection
     * @param entity The entity to apply gravity to
     * @param floorY The Y coordinate of the floor
     * @param dtSeconds Time elapsed in seconds (default: 1.0f)
     *
     * Applies gravity and prevents the entity from falling below the floor.
     * Stops vertical velocity when the entity hits the floor.
     */
    /**
     * @brief static void applyGravityWithFloor(Entity &entity, float floorY,
     * float dtSeconds = 1.0f);
     */

    /**
     * @brief Checks if two axis-aligned bounding boxes are intersecting
     * @param a First bounding box
     * @param b Second bounding box
     * @return True if the boxes are intersecting, false otherwise
     */
    static bool isAABBIntersecting(const SDL_FRect &a, const SDL_FRect &b);

    static CollisionInfo checkCollision(const Entity &a, const Entity &b);

    static void resolveCollision(Entity &entityA, Entity &entityB,
                                 const CollisionInfo &collision);
    static void updateWorldVertices(Entity &e);

    static void clipIntoNormal(Entity &A, Entity &B, const CollisionInfo &M);

    static void stepPhysics(std::vector<Entity *> &ents, float dt);

    /**
     * @brief Calculates collision manifold between two bounding boxes
     * @param a First bounding box
     * @param b Second bounding box
     * @return CollisionManifold containing collision information
     *
     * Returns detailed collision information including:
     * - overlapX: Penetration depth along X axis (positive scalar)
     * - overlapY: Penetration depth along Y axis (positive scalar)
     * - normalX: X component of separation direction (-1, 0, or 1)
     * - normalY: Y component of separation direction (-1, 0, or 1)
     *
     * Normal values indicate which direction to push the first box to separate:
     * -1 = push left/up, 1 = push right/down, 0 = no separation along that axis
     */
    static CollisionManifold getAABBManifold(const SDL_FRect &a,
                                             const SDL_FRect &b);

    static void positionalCorrection(Entity &A, Entity &B,
                                     const CollisionInfo &M);

  private:
    /** @brief Global gravity strength value */
    static int gravityWeight;

    static Projection projectPolygon(const std::vector<SDL_FPoint> &vertices,
                                     SDL_FPoint axis);

    static bool overlap(const Projection &a, const Projection &b);

    static CollisionInfo
    satPolygonPolygon(const std::vector<SDL_FPoint> &polyA,
                      const std::vector<SDL_FPoint> &polyB);

    static CollisionInfo satPolygonCircle(const std::vector<SDL_FPoint> &poly,
                                          OrderedPair center, float radius);

    static CollisionInfo satCircleCircle(OrderedPair posA, float rA,
                                         OrderedPair posB, float rB);

    static std::vector<SDL_FPoint> approximateEllipse(OrderedPair center,
                                                      OrderedPair radii,
                                                      float rotation,
                                                      int segments);
};