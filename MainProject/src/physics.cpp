#include "physics.h"
#include "entity.h"
#include <cmath>

int Physics::gravityWeight = 500;

/**
 * @brief Applies gravity to an entity over time
 * @param entity The entity to apply gravity to
 * @param dtSeconds Time elapsed in seconds
 *
 * Adds gravitational acceleration to the entity's velocity.
 * Only affects entities with physicsApplied set to true.
 */
void Physics::applyGravity(Entity &entity, float dtSeconds) {
    if (!entity.physicsApplied) {
        return;
    }
    const float accelerationY = static_cast<float>(gravityWeight);
    entity.velocity->direction.y += accelerationY * dtSeconds;

    /**
     * @brief Cap velocity magnitude to 500
     */
    float mag =
        std::sqrt(entity.velocity->direction.x * entity.velocity->direction.x +
                  entity.velocity->direction.y * entity.velocity->direction.y);
    if (mag > 500.0f) {
        entity.velocity->direction.x *= 500.0f / mag;
        entity.velocity->direction.y *= 500.0f / mag;
    }
}

// /**
//  * @brief Applies gravity with floor collision detection
//  * @param entity The entity to apply gravity to
//  * @param floorY The Y coordinate of the floor
//  * @param dtSeconds Time elapsed in seconds
//  *
//  * Applies gravity and prevents the entity from falling below the floor.
//  * Stops vertical velocity when the entity hits the floor.
//  */
// void Physics::applyGravityWithFloor(Entity &entity, float floorY, float
// dtSeconds) {
//     applyGravity(entity, dtSeconds);
//     if (entity.hitbox.y + entity.hitbox.h >= floorY) {
//         entity.hitbox.y = floorY - entity.hitbox.h;
//         if (entity.velocity) {
//             entity.velocity->direction.y = 0.0f;
//         }
//     }
// }

/**
 * @brief Checks if two axis-aligned bounding boxes are intersecting
 * @param a First bounding box
 * @param b Second bounding box
 * @return True if the boxes are intersecting, false otherwise
 */
bool Physics::isAABBIntersecting(const SDL_FRect &a, const SDL_FRect &b) {
    return SDL_HasRectIntersectionFloat(&a, &b);
}


CollisionInfo Physics::checkCollision(const Entity& a, const Entity& b) {

    // the higher this is set, the better collision detection works for ellipses
    int ellipseApproximationResolution = 32;

    // Normalize order so we don’t need both A vs B and B vs A
    if (a.shape > b.shape) return checkCollision(b, a);

    if (a.shape == ShapeType::SHAPE_POLYGON && b.shape == ShapeType::SHAPE_POLYGON) {
        return satPolygonPolygon(a.vertices, b.vertices);
    }
    if (a.shape == ShapeType::SHAPE_POLYGON && b.shape == ShapeType::SHAPE_CIRCLE) {
        return satPolygonCircle(a.vertices, *b.position, b.radius);
    }
    if (a.shape == ShapeType::SHAPE_CIRCLE && b.shape == ShapeType::SHAPE_CIRCLE) {
        return satCircleCircle(*a.position, a.radius, *b.position, b.radius);
    }
    if (a.shape == ShapeType::SHAPE_POLYGON && b.shape == ShapeType::SHAPE_ELLIPSE) {
        // Approximate ellipse with polygon
        std::vector<SDL_FPoint> ellipsePoly = approximateEllipse(*b.position, b.ellipseRadii, b.rotation,
            ellipseApproximationResolution);
        return satPolygonPolygon(a.vertices, ellipsePoly);
    }
    if (a.shape == ShapeType::SHAPE_ELLIPSE && b.shape == ShapeType::SHAPE_ELLIPSE) {
        std::vector<SDL_FPoint> ellipsePolyA = approximateEllipse(*a.position, a.ellipseRadii, a.rotation,
            ellipseApproximationResolution);
        std::vector<SDL_FPoint> ellipsePolyB = approximateEllipse(*b.position, b.ellipseRadii, b.rotation,
            ellipseApproximationResolution);
        return satPolygonPolygon(ellipsePolyA, ellipsePolyB);
    }
    if (a.shape == ShapeType::SHAPE_CIRCLE && b.shape == ShapeType::SHAPE_ELLIPSE) {
        auto ellipsePoly = approximateEllipse(*b.position, b.ellipseRadii, b.rotation, 16);
        return satPolygonCircle(ellipsePoly, *a.position, a.radius);
    }
    return {false, {0,0}, 0}; // fallback
}

/**
 * @param center
 * @param radii
 * @param rotation
 * @param segments
 * @return
 */
std::vector<SDL_FPoint> Physics::approximateEllipse(OrderedPair center,
                                           OrderedPair radii,
                                           float rotation,
                                           int segments) {
    std::vector<SDL_FPoint> points;
    for (int i = 0; i < segments; i++) {
        float theta = (2.0f * M_PI * i) / segments;
        float x = radii.x * cosf(theta);
        float y = radii.y * sinf(theta);

        // Apply rotation
        float rx = cosf(rotation) * x - sinf(rotation) * y;
        float ry = sinf(rotation) * x + cosf(rotation) * y;

        points.push_back({center.x + rx, center.y + ry});
    }
    return points;
}

Projection Physics::projectPolygon(const std::vector<SDL_FPoint>& vertices, SDL_FPoint axis) {
    float min = std::numeric_limits<float>::infinity();
    float max = -std::numeric_limits<float>::infinity();

    for (const auto&[x, y] : vertices) {
        const float dot = x * axis.x + y * axis.y; // project vertex onto axis
        if (dot < min) min = dot;
        if (dot > max) max = dot;
    }
    return {min, max};
}

bool Physics::overlap(const Projection& a, const Projection& b) {
    return !(a.max < b.min || b.max < a.min);
}

CollisionInfo Physics::satCollision(const std::vector<SDL_FPoint>& polyA,
                  const std::vector<SDL_FPoint>& polyB) {
    std::vector<SDL_FPoint> axes;
    CollisionInfo result{true, {0,0}, std::numeric_limits<float>::infinity()};
    // Collect normals from both polygons
    auto addNormals = [&](const std::vector<SDL_FPoint>& poly) {
        for (size_t i = 0; i < poly.size(); i++) {
            SDL_FPoint p1 = poly[i];
            SDL_FPoint p2 = poly[(i+1) % poly.size()];
            SDL_FPoint edge = {p2.x - p1.x, p2.y - p1.y};
            SDL_FPoint normal = {-edge.y, edge.x}; // perpendicular
            float len = std::sqrt(normal.x*normal.x + normal.y*normal.y);
            normal.x /= len; normal.y /= len;
            axes.push_back(normal);
        }
    };

    addNormals(polyA);
    addNormals(polyB);

    // Test projections
    for (const SDL_FPoint& axis : axes) {
        Projection projA = projectPolygon(polyA, axis);
        Projection projB = projectPolygon(polyB, axis);

        if (!overlap(projA, projB)) {
            return {false, {0,0}, 0}; // early out
        }

        float overlapAmt = std::min(projA.max, projB.max) - std::max(projA.min, projB.min);
        if (overlapAmt < result.penetration) {
            result.penetration = overlapAmt;
            result.normal = axis;
        }
    }
    return result;
}

CollisionInfo Physics::satPolygonPolygon(const std::vector<SDL_FPoint>& polyA,
                                const std::vector<SDL_FPoint>& polyB) {
    CollisionInfo result{true, {0,0}, std::numeric_limits<float>::infinity()};

    auto addAxes = [&](const std::vector<SDL_FPoint>& poly) {
        for (size_t i = 0; i < poly.size(); i++) {
            SDL_FPoint p1 = poly[i];
            SDL_FPoint p2 = poly[(i+1) % poly.size()];
            SDL_FPoint edge = {p2.x - p1.x, p2.y - p1.y};

            // perpendicular (normal)
            SDL_FPoint axis = {-edge.y, edge.x};
            float len = std::sqrt(axis.x*axis.x + axis.y*axis.y);
            axis.x /= len; axis.y /= len; // normalize

            // Test this axis
            Projection projA = projectPolygon(polyA, axis);
            Projection projB = projectPolygon(polyB, axis);

            if (!overlap(projA, projB)) {
                result.colliding = false;
                result.penetration = 0;
                result.normal = {0,0};
                return result; // early exit
            }

            // Compute overlap amount
            float overlapAmt = std::min(projA.max, projB.max) - std::max(projA.min, projB.min);
            if (overlapAmt < result.penetration) {
                result.penetration = overlapAmt;
                result.normal = axis;
            }
        }
        return result;
    };

    // Test all edge normals of A
    result = addAxes(polyA);
    if (!result.colliding) return result;

    // Test all edge normals of B
    result = addAxes(polyB);
    return result;
}

CollisionInfo Physics::satPolygonCircle(const std::vector<SDL_FPoint>& poly,
                               OrderedPair center, float radius) {
    CollisionInfo result{true, {0,0}, std::numeric_limits<float>::infinity()};

    auto testAxis = [&](SDL_FPoint axis) {
        float len = std::sqrt(axis.x*axis.x + axis.y*axis.y);
        axis.x /= len; axis.y /= len;

        // Project polygon
        Projection projPoly = projectPolygon(poly, axis);

        // Project circle
        float c = center.x * axis.x + center.y * axis.y;
        Projection projCircle{c - radius, c + radius};

        if (!overlap(projPoly, projCircle)) {
            result.colliding = false;
            result.penetration = 0;
            result.normal = {0,0};
            return false;
        }

        float overlapAmt = std::min(projPoly.max, projCircle.max) -
                           std::max(projPoly.min, projCircle.min);
        if (overlapAmt < result.penetration) {
            result.penetration = overlapAmt;
            result.normal = axis;
        }
        return true;
    };

    // Polygon edge normals
    for (size_t i = 0; i < poly.size(); i++) {
        SDL_FPoint p1 = poly[i];
        SDL_FPoint p2 = poly[(i+1) % poly.size()];
        SDL_FPoint edge = {p2.x - p1.x, p2.y - p1.y};
        SDL_FPoint axis = {-edge.y, edge.x};
        if (!testAxis(axis)) return result;
    }

    // Extra axis: center → closest vertex
    float minDist = std::numeric_limits<float>::infinity();
    SDL_FPoint closest = poly[0];
    for (auto& v : poly) {
        float dx = v.x - center.x;
        float dy = v.y - center.y;
        float dist = dx*dx + dy*dy;
        if (dist < minDist) {
            minDist = dist;
            closest = v;
        }
    }
    SDL_FPoint axis = {closest.x - center.x, closest.y - center.y};
    testAxis(axis);

    return result;
}


CollisionInfo Physics::satCircleCircle(OrderedPair posA, float rA,
                              OrderedPair posB, float rB) {
    float dx = posB.x - posA.x;
    float dy = posB.y - posA.y;
    float distSq = dx*dx + dy*dy;
    float rSum = rA + rB;

    if (distSq > rSum * rSum) {
        return {false, {0,0}, 0};
    }

    float dist = std::sqrt(distSq);
    SDL_FPoint normal = { dx / dist, dy / dist };
    float penetration = rSum - dist;

    return {true, normal, penetration};
}



/**
 * @brief Calculates collision manifold between two bounding boxes
 * @param a First bounding box
 * @param b Second bounding box
 * @return CollisionManifold containing collision information
 *
 * Returns detailed collision information including penetration depths
 * and separation normals for collision resolution.
 */
CollisionManifold Physics::getAABBManifold(const SDL_FRect &a,
                                           const SDL_FRect &b) {
    CollisionManifold m{false, 0.0f, 0.0f, 0, 0};

    SDL_FRect intersection;
    if (!SDL_GetRectIntersectionFloat(&a, &b, &intersection)) {
        return m;
    }

    m.colliding = true;
    m.overlapX = intersection.w;
    m.overlapY = intersection.h;

    const float axCenter = a.x + a.w * 0.5f;
    const float bxCenter = b.x + b.w * 0.5f;
    const float ayCenter = a.y + a.h * 0.5f;
    const float byCenter = b.y + b.h * 0.5f;

    const float dx = axCenter - bxCenter;
    const float dy = ayCenter - byCenter;

    if (intersection.w < intersection.h) {
        m.normalX = (dx < 0.0f) ? -1 : 1;
        m.normalY = 0;
    } else {
        m.normalX = 0;
        m.normalY = (dy < 0.0f) ? -1 : 1;
    }

    return m;
}
