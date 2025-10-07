// this file has extensive AI assistance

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
    /**
     * @brief Applies gravitational acceleration to the entity's velocity
     * @param e Entity to update
     * @param dt Delta time in seconds
     */
    static void applyGravity(Entity &e, float dt);

    /**
     * @brief Integrates accumulated forces and updates velocity/position
     * @param e Entity to integrate
     * @param dt Delta time in seconds
     */
    static void integrateForces(Entity &e, float dt);

    // Note: Floor-based gravity helper removed from the interface. Use
    // collision and manifold utilities with integration for ground handling.

    /**
     * @brief Checks if two axis-aligned bounding boxes are intersecting
     * @param a First bounding box
     * @param b Second bounding box
     * @return True if the boxes are intersecting, false otherwise
     */
    static bool isAABBIntersecting(const SDL_FRect &a, const SDL_FRect &b);

    /**
     * @brief Computes broad- and narrow-phase collision information between
     * entities
     * @param a First entity
     * @param b Second entity
     * @return CollisionInfo describing contact state and manifold data
     */
    static CollisionInfo checkCollision(const Entity &a, const Entity &b);

    /**
     * @brief Resolves a detected collision between two entities
     * @param entityA First entity (may be moved/velocity adjusted)
     * @param entityB Second entity (may be moved/velocity adjusted)
     * @param collision Collision information to resolve
     */
    static void resolveCollision(Entity &entityA, Entity &entityB,
                                 const CollisionInfo &collision);

    /**
     * @brief Updates cached world-space polygon vertices for an entity
     * @param e Entity whose world vertices should be regenerated
     */
    static void updateWorldVertices(Entity &e);

    /**
     * @brief Clips interpenetration along the collision normal
     * @param A First entity
     * @param B Second entity
     * @param M Collision information including normal and depth
     */
    static void clipIntoNormal(Entity &A, Entity &B, const CollisionInfo &M);

    /**
     * @brief Advances physics for a set of entities
     * @param ents Collection of entity pointers to simulate
     * @param dt Delta time in seconds
     */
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

    /**
     * @brief Applies positional correction to separate interpenetrating
     * entities
     * @param A First entity
     * @param B Second entity
     * @param M Collision info used to determine separation vector
     */
    static void positionalCorrection(Entity &A, Entity &B,
                                     const CollisionInfo &M);

  private:
    /** @brief Global gravity strength value */
    static int gravityWeight;

    /**
     * @brief Projects a polygon onto an axis for SAT
     * @param vertices World-space polygon vertices
     * @param axis Normalized axis to project onto
     * @return Projection interval on the axis
     */
    static Projection projectPolygon(const std::vector<SDL_FPoint> &vertices,
                                     SDL_FPoint axis);

    /**
     * @brief Tests whether two projection intervals overlap
     * @param a First projection interval
     * @param b Second projection interval
     * @return True if intervals overlap
     */
    static bool overlap(const Projection &a, const Projection &b);

    /**
     * @brief SAT narrow-phase for polygon vs polygon
     * @param polyA Vertices of polygon A
     * @param polyB Vertices of polygon B
     * @return CollisionInfo describing contact state and manifold
     */
    static CollisionInfo
    satPolygonPolygon(const std::vector<SDL_FPoint> &polyA,
                      const std::vector<SDL_FPoint> &polyB);

    /**
     * @brief SAT narrow-phase for polygon vs circle
     * @param poly Vertices of polygon
     * @param center Circle center in world space
     * @param radius Circle radius
     * @return CollisionInfo describing contact state and manifold
     */
    static CollisionInfo satPolygonCircle(const std::vector<SDL_FPoint> &poly,
                                          OrderedPair center, float radius);

    /**
     * @brief SAT narrow-phase for circle vs circle
     * @param posA Center of circle A
     * @param rA Radius of circle A
     * @param posB Center of circle B
     * @param rB Radius of circle B
     * @return CollisionInfo describing contact state and manifold
     */
    static CollisionInfo satCircleCircle(OrderedPair posA, float rA,
                                         OrderedPair posB, float rB);

    /**
     * @brief Approximates an ellipse with a polygon for collision use
     * @param center Ellipse center
     * @param radii Ellipse radii along x/y
     * @param rotation Rotation in radians
     * @param segments Number of segments to approximate the ellipse
     * @return Vertex list representing the polygonal approximation
     */
    static std::vector<SDL_FPoint> approximateEllipse(OrderedPair center,
                                                      OrderedPair radii,
                                                      float rotation,
                                                      int segments);
};