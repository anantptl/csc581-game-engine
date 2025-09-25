#include "physics.h"
#include "entity.h"
#include <cmath>
#include <limits>   // Added for std::numeric_limits
#include <algorithm> // Added for std::min/max

// Helper functions (unchanged)
static inline SDL_FPoint add(SDL_FPoint a, SDL_FPoint b){ return {a.x+b.x, a.y+b.y}; }
static inline OrderedPair addOrdered(OrderedPair a, OrderedPair b){ return {a.x+b.x, a.y+b.y}; }
static inline SDL_FPoint sub(SDL_FPoint a, SDL_FPoint b){ return {a.x-b.x, a.y-b.y}; }
static inline OrderedPair subOrdered(OrderedPair a, OrderedPair b){ return {a.x-b.x, a.y-b.y}; }
static inline SDL_FPoint mul(SDL_FPoint a, float s){ return {a.x*s, a.y*s}; }
static inline OrderedPair mulOrdered(SDL_FPoint a, float b){return {a.x*b, a.y*b}; }
static inline float      dot(SDL_FPoint a, SDL_FPoint b){ return a.x*b.x + a.y*b.y; }
static inline float      len(SDL_FPoint a){ return std::sqrt(dot(a,a)); }
static inline SDL_FPoint norm(SDL_FPoint a){ float L=len(a); return (L>1e-8f)? SDL_FPoint{a.x/L, a.y/L} : SDL_FPoint{0,0}; }
static inline SDL_FPoint perp(SDL_FPoint e){ return {-e.y, e.x}; }
static inline float      cross(SDL_FPoint a, SDL_FPoint b){ return a.x*b.y - a.y*b.x; }
static inline SDL_FPoint cross(float s, SDL_FPoint v){ return {-s*v.y, s*v.x}; }
static inline SDL_FPoint cross(SDL_FPoint v, float s){ return { s*v.y, -s*v.x}; }


int Physics::gravityWeight = 1;

/**
 * @brief Applies a constant downward gravitational acceleration to an entity.
 * @param entity The entity to affect.
 * @role This function is part of the **Force Accumulation** step. It adds the acceleration
 * due to gravity to the entity's total acceleration for the current frame. Note that we
 * do NOT multiply by delta time here; that happens once during integration.
 */
void Physics::applyGravity(Entity& e) {
    if (!e.physicsApplied || e.inverseMass <= 0.0f || !e.gravityApplied) return;

    // Accumulate constant gravitational acceleration (m/s^2)
    if (e.velocity->direction.y < 500) {
        e.velocity->direction.y += static_cast<float>(gravityWeight);
        if (e.velocity->direction.y > 500)
            e.velocity->direction.y = 500;
    }
}

/**
 * @brief Integrates forces and updates an entity's position and velocity.
 * @param e The entity to update.
 * @param dt The time step (delta time) for this frame, in seconds.
 * @role This function is the core of the **Integration** step. It's called after all forces
 * (like gravity) have been accumulated. It uses the semi-implicit Euler method to
 * update the entity's velocity and position based on its current acceleration,
 * effectively moving the object through space.
 */
void Physics::integrateForces(Entity& e, float dt) {
    if (!e.physicsApplied || e.inverseMass <= 0.0f) {
        // Still clear acceleration for static objects to prevent stale forces if they become dynamic.
        e.acceleration->direction = {0.0f, 0.0f};
        return;
    }

    // --- 1. Integrate Linear Motion (using Semi-Implicit Euler) ---
    // v_new = v_old + a * dt
    e.velocity->direction.x += e.acceleration->direction.x * dt;
    e.velocity->direction.y += e.acceleration->direction.y * dt;

    // p_new = p_old + v_new * dt
    e.position->x += e.velocity->direction.x * dt;
    e.position->y += e.velocity->direction.y * dt;

    // --- 2. Integrate Angular Motion ---
    // Note: To apply torque, you would create an `angularAcceleration` property
    // and integrate it here: angularVelocity += angularAcceleration * dt;
    e.rotation += e.angularVelocity * dt;

    // --- 3. Clear Accumulated Forces/Acceleration ---
    // This is crucial. Forces are re-accumulated from scratch every frame.
    e.acceleration->direction = {0.0f, 0.0f};
}


/**
 * @brief Updates an entity's world-space vertices based on its position and rotation.
 * @param e The entity to update.
 * @role This function must be called each frame *after* integration and *before*
 * `checkCollision` to ensure collision shapes are correctly positioned.
 */
void Physics::updateWorldVertices(Entity& e) {
    if (e.shape != SHAPE_POLYGON || e.verticesStable.empty()) return;

    // 1) Centroid of the stable points (used as local origin)
    SDL_FPoint c{0,0};
    for (auto& v : e.verticesStable) { c.x += v.x; c.y += v.y; }
    float invN = 1.0f / (float)e.verticesStable.size();
    c.x *= invN; c.y *= invN;

    // 2) Precompute rotation from the entity's current state
    const float cs = std::cos(e.rotation);
    const float sn = std::sin(e.rotation);

    // 3) Rotate around centroid, then translate to entity.position
    e.vertices.resize(e.verticesStable.size());
    for (size_t i = 0; i < e.verticesStable.size(); ++i) {
        SDL_FPoint local = sub(e.verticesStable[i], c);
        SDL_FPoint rot   = { cs*local.x - sn*local.y,
                             sn*local.x + cs*local.y };
        e.vertices[i]    = { e.position->x + rot.x, e.position->y + rot.y };
    }
}


// --- COLLISION DETECTION & RESOLUTION (Largely Unchanged) ---
// Your existing collision detection, resolution, and correction code is well-structured
// and does not need to be changed to accommodate the new acceleration model.
// The separation of concerns is correct:
// - Detection finds the collision manifold.
// - Resolution modifies VELOCITY via impulses.
// - Correction modifies POSITION directly.

/* ... your existing functions from checkCollision down to positionalCorrection remain here, unchanged ... */

/**
 * @brief The main entry point for collision detection between two entities.
 * @param a The first entity.
 * @param b The second entity.
 * @return A CollisionInfo struct containing all details of the collision.
 * @role This is the primary function for the **Collision Detection** phase. It acts as a
 * dispatcher, identifying the shapes of the two entities and calling the appropriate
 * specialized algorithm (e.g., polygon-vs-polygon, circle-vs-circle) to perform
 * the actual Separating Axis Theorem (SAT) tests.
 */
CollisionInfo Physics::checkCollision(const Entity& a, const Entity& b) {
    int ellipseToPolyRes = 32;

    const bool swapped = (a.shape > b.shape);      // ← track if we swapped
    const Entity& A = swapped ? b : a;
    const Entity& B = swapped ? a : b;

    std::vector<SDL_FPoint> vertsA =
        (A.shape == SHAPE_ELLIPSE)
          ? approximateEllipse(*A.position, A.ellipseRadii, A.rotation, ellipseToPolyRes)
          : A.vertices;

    std::vector<SDL_FPoint> vertsB =
        (B.shape == SHAPE_ELLIPSE)
          ? approximateEllipse(*B.position, B.ellipseRadii, B.rotation, ellipseToPolyRes)
          : B.vertices;

    CollisionInfo info{false, {0,0}, 0};

    if (A.shape == SHAPE_POLYGON && B.shape == SHAPE_POLYGON) {
        info = satPolygonPolygon(vertsA, vertsB);  // normal is A->B here
    } else if (A.shape == SHAPE_POLYGON && B.shape == SHAPE_CIRCLE) {
        info = satPolygonCircle(vertsA, *B.position, B.radius); // poly(A)->circle(B)
    } else if (A.shape == SHAPE_CIRCLE && B.shape == SHAPE_CIRCLE) {
        info = satCircleCircle(*A.position, A.radius, *B.position, B.radius); // A->B
    } else {
        return {false, {0,0}, 0};
    }

    // If we swapped a and b at the top, the SAT normal is B(original)->A(original).
    // Flip it so that the returned normal is ALWAYS from original 'a' to original 'b'.
    if (info.colliding && swapped) {
        info.normal.x = -info.normal.x;
        info.normal.y = -info.normal.y;
    }
    return info;
}



/**
 * @brief Generates a polygon approximation of an ellipse.
 * @role A utility function used within `checkCollision` to allow ellipses to be treated
 * as polygons for the purpose of collision detection.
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

/**
 * @brief Projects a polygon's vertices onto a single axis.
 * @param vertices The vertices of the polygon.
 * @param axis The axis to project onto.
 * @return A Projection struct containing the min and max scalar values of the projection.
 * @role A fundamental helper for SAT. SAT works by projecting shapes onto axes and checking
 * for overlaps. This function performs that projection for a polygon.
 */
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

/**
 * @brief Checks if two 1D projections (from projectPolygon) overlap.
 * @return True if they overlap, false otherwise.
 * @role A fundamental helper for SAT. If a gap is found between the projections of two
 * shapes on *any* axis, then the shapes are not colliding.
 */
bool Physics::overlap(const Projection& a, const Projection& b) {
    return !(a.max < b.min || b.max < a.min);
}


// Clip segment 'face' to half-space n·p >= c. Returns remaining points (0..2).
static int clipAgainst(SDL_FPoint n, float c, SDL_FPoint face[2]) {
    SDL_FPoint out[2]; int sp = 0;
    float d1 = dot(n, face[0]) - c;
    float d2 = dot(n, face[1]) - c;

    if (d1 >= 0) out[sp++] = face[0];
    if (d2 >= 0) out[sp++] = face[1];

    if (d1 * d2 < 0.0f) {
        float t = d1 / (d1 - d2);
        SDL_FPoint p = add(face[0], mul(sub(face[1], face[0]), t));
        out[sp++] = p;
    }
    if (sp > 0) face[0] = out[0];
    if (sp > 1) face[1] = out[1];
    return sp;
}

// Find edge whose outward normal (for CW winding: n = {-e.y, e.x}) is most aligned with 'axis'
static int bestFaceIndexCW(const std::vector<SDL_FPoint>& poly, SDL_FPoint axis) {
    int best = 0; float bestDot = -1e30f;
    for (int i = 0; i < (int)poly.size(); ++i) {
        int j = (i+1) % (int)poly.size();
        SDL_FPoint e = sub(poly[j], poly[i]);
        SDL_FPoint n = norm(perp(e)); // for CW vertices, this is outward
        float d = dot(n, axis);
        if (d > bestDot) { bestDot = d; best = i; }
    }
    return best;
}


/**
 * @brief Performs SAT collision detection between two convex polygons.
 * @param A Vertices of the first polygon.
 * @param B Vertices of the second polygon.
 * @return CollisionInfo struct with collision result.
 * @role This is a core **Collision Detection** algorithm. Its goals are:
 * 1. To determine if the polygons are intersecting by checking for overlap on all potential separating axes.
 * 2. If they are intersecting, to calculate the **Minimum Translation Vector (MTV)**, which gives us the collision `normal` and `penetration` depth.
 * 3. To find the precise **contact points** of the collision using edge clipping. These points are essential for correctly calculating rotational effects (torque) during collision resolution.
 */
CollisionInfo Physics::satPolygonPolygon(const std::vector<SDL_FPoint>& A,
                                         const std::vector<SDL_FPoint>& B) {
    CollisionInfo M{false, {0,0}, 0.0f, 0};

    float minOverlap = std::numeric_limits<float>::infinity();
    SDL_FPoint bestAxis{0,0};
    bool axisFromA = true;

    auto testAxes = [&](const std::vector<SDL_FPoint>& P,
                        const std::vector<SDL_FPoint>& Q,
                        bool fromP) -> bool {
        for (int i=0; i<(int)P.size(); ++i) {
            int j = (i+1)%(int)P.size();
            SDL_FPoint e = sub(P[j], P[i]);
            SDL_FPoint axis = norm(perp(e));
            float minP=1e30f, maxP=-1e30f;
            for (auto& v: P){ float s=dot(v,axis); minP=std::min(minP,s); maxP=std::max(maxP,s); }
            float minQ=1e30f, maxQ=-1e30f;
            for (auto& v: Q){ float s=dot(v,axis); minQ=std::min(minQ,s); maxQ=std::max(maxQ,s); }

            if (maxP < minQ || maxQ < minP) return false;

            float overlap = std::min(maxP, maxQ) - std::max(minP, minQ);
            if (overlap < minOverlap) { minOverlap = overlap; bestAxis = axis; axisFromA = fromP; }
        }
        return true;
    };

    if (!testAxes(A, B, true))  return M;
    if (!testAxes(B, A, false)) return M;

    auto centroid = [](const std::vector<SDL_FPoint>& P){
        SDL_FPoint c{0,0}; for (auto& v: P){ c.x+=v.x; c.y+=v.y; }
        float inv = 1.0f/ (float)P.size(); c.x*=inv; c.y*=inv; return c;
    };
    SDL_FPoint cA = centroid(A);
    SDL_FPoint cB = centroid(B);
    SDL_FPoint n = bestAxis;
    if (!axisFromA) n = mul(n, -1.0f);
    if (dot(sub(cB, cA), n) < 0) n = mul(n, -1.0f);

    M.colliding   = true;
    M.normal      = n;
    M.penetration = minOverlap;

    const std::vector<SDL_FPoint>& REF = axisFromA ? A : B;
    const std::vector<SDL_FPoint>& INC = axisFromA ? B : A;
    int refIdx = bestFaceIndexCW(REF, n);
    int incIdx = bestFaceIndexCW(INC, mul(n, -1.0f));
    SDL_FPoint refV1 = REF[refIdx];
    SDL_FPoint refV2 = REF[(refIdx+1)%REF.size()];
    SDL_FPoint refDir = norm(sub(refV2, refV1));
    float cMin = dot(refDir, refV1);
    float cMax = dot(refDir, refV2);
    if (cMax < cMin) std::swap(cMin, cMax);
    SDL_FPoint incFace[2] = { INC[incIdx], INC[(incIdx+1)%INC.size()] };
    if (clipAgainst(refDir, cMin, incFace) < 2) return M;
    if (clipAgainst(mul(refDir, -1.0f), -cMax, incFace) < 2) return M;
    float faceC = dot(n, refV1);
    for (int i=0; i<2; ++i) {
        float sep = dot(n, incFace[i]) - faceC;
        if (sep <= 0.0f && M.contactCount < 2) {
            M.contacts[M.contactCount++].position = incFace[i];
        }
    }
    if (M.contactCount == 0) {
        M.contacts[0].position = { (refV1.x+refV2.x)*0.5f, (refV1.y+refV2.y)*0.5f };
        M.contactCount = 1;
    }
    return M;
}


static SDL_FPoint closestOnSeg(SDL_FPoint A, SDL_FPoint B, SDL_FPoint P){
    SDL_FPoint AB = sub(B,A);
    float t = dot(sub(P,A), AB) / std::max(1e-8f, dot(AB,AB));
    t = std::fmax(0.f, std::fmin(1.f, t));
    return add(A, mul(AB, t));
}

/**
 * @brief Performs SAT collision detection between a polygon and a circle.
 * @return CollisionInfo struct with collision result.
 * @role A specialized **Collision Detection** algorithm for polygon-circle tests.
 */
CollisionInfo Physics::satPolygonCircle(const std::vector<SDL_FPoint>& poly,
                                        OrderedPair center, float radius) {
    CollisionInfo M{false, {0,0}, 0.0f, 0};
    SDL_FPoint C{center.x, center.y};
    float minOverlap = std::numeric_limits<float>::infinity();
    SDL_FPoint bestAxis{0,0};
    auto testAxis = [&](SDL_FPoint axis)->bool{
        axis = norm(axis);
        Projection pP = projectPolygon(poly, axis);
        float c = dot(C, axis);
        Projection pC{c - radius, c + radius};
        if (!overlap(pP, pC)) return false;
        float ov = std::min(pP.max, pC.max) - std::max(pP.min, pC.min);
        if (ov < minOverlap){ minOverlap = ov; bestAxis = axis; }
        return true;
    };

    for (size_t i=0;i<poly.size();++i){
        SDL_FPoint e = sub(poly[(i+1)%poly.size()], poly[i]);
        if (!testAxis(perp(e))) return M;
    }
    float best = 1e30f; SDL_FPoint closest = poly[0];
    for (auto& v: poly){ float d=dot(sub(v,C),sub(v,C)); if (d<best){best=d; closest=v;} }
    SDL_FPoint extra = sub(closest, C);
    if (len(extra)>1e-6f) testAxis(extra);

    M.colliding   = true;
    M.penetration = minOverlap;
    float minD2 = 1e30f; SDL_FPoint cp{0,0};
    for (size_t i=0;i<poly.size();++i){
        SDL_FPoint A = poly[i], B = poly[(i+1)%poly.size()];
        SDL_FPoint q = closestOnSeg(A,B,C);
        float d2 = dot(sub(q,C), sub(q,C));
        if (d2 < minD2){ minD2=d2; cp=q; }
    }
    SDL_FPoint n = norm(sub(C, cp));
    if (len(n)<1e-6f) n = norm(bestAxis);
    M.normal = n;
    M.contacts[0].position = cp;
    M.contactCount = 1;
    return M;
}


/**
 * @brief Performs collision detection between two circles.
 * @return CollisionInfo struct with collision result.
 * @role The simplest **Collision Detection** algorithm.
 */
CollisionInfo Physics::satCircleCircle(OrderedPair posA, float rA,
                                       OrderedPair posB, float rB) {
    CollisionInfo M{false, {0,0}, 0.0f, 0};
    SDL_FPoint A{posA.x, posA.y}, B{posB.x, posB.y};
    SDL_FPoint AB = sub(B, A);
    float d2 = dot(AB,AB), rSum = rA + rB;
    if (d2 > rSum*rSum) return M;
    float d = std::sqrt(std::max(d2, 1e-8f));
    SDL_FPoint n = (d>1e-6f) ? SDL_FPoint{AB.x/d, AB.y/d} : SDL_FPoint{1,0};
    M.colliding   = true;
    M.normal      = n;
    M.penetration = rSum - d;
    M.contacts[0].position = add(A, mul(n, rA));
    M.contactCount = 1;
    return M;
}

static inline float mixRestitution(float a, float b){ return std::max(a, b); }
static inline float mixFriction(float a, float b){ return std::sqrt(a*b); }


/**
 * @brief Resolves a collision by applying impulses to change entity velocities.
 * @role This is the heart of the **Collision Resolution** phase. It uses impulses
 * (instantaneous changes in velocity) to resolve collisions. It should NOT use
 * acceleration, as collisions happen too fast to be modeled as a force over time.
 */
void Physics::resolveCollision(Entity& entityA, Entity& entityB, const CollisionInfo& collision) {
    if (!collision.colliding || collision.contactCount == 0 || (entityA.inverseMass + entityB.inverseMass <= 0.0f)) {
        return;
    }

    const float invMassA   = entityA.inverseMass;
    const float invMassB   = entityB.inverseMass;
    const float invInertiaA = entityA.inverseInertia;
    const float invInertiaB = entityB.inverseInertia;
    const float restitutionThreshold = 1.0f;

    for (int contactIndex = 0; contactIndex < collision.contactCount; ++contactIndex) {
        SDL_FPoint contactPoint = collision.contacts[contactIndex].position;

        // Relative position from centers of mass to contact point
        SDL_FPoint relPosA = sub(contactPoint, {entityA.position->x, entityA.position->y});
        SDL_FPoint relPosB = sub(contactPoint, {entityB.position->x, entityB.position->y});

        // Velocities at contact points
        SDL_FPoint velAtContactA = add({entityA.velocity->direction.x, entityA.velocity->direction.y},
                                       cross(entityA.angularVelocity, relPosA));
        SDL_FPoint velAtContactB = add({entityB.velocity->direction.x, entityB.velocity->direction.y},
                                       cross(entityB.angularVelocity, relPosB));

        // Relative velocity (B relative to A)
        SDL_FPoint relativeVelocity = sub(velAtContactB, velAtContactA);
        float normalRelativeVel = dot(relativeVelocity, collision.normal);

        // Ignore if objects are separating
        if (normalRelativeVel > 0.0f) continue;

        // Restitution (bounciness)
        float restitution = 0; // mixRestitution(entityA.restitution, entityB.restitution);
        if (std::fabs(normalRelativeVel) < restitutionThreshold) restitution = 0.0f;

        // Effective mass along the normal
        float relNormalA = cross(relPosA, collision.normal);
        float relNormalB = cross(relPosB, collision.normal);
        float invMassNormal = invMassA + invMassB + (relNormalA * relNormalA * invInertiaA) + (relNormalB * relNormalB * invInertiaB);

        // Impulse magnitude along the normal
        float normalImpulseMag = (-(1.0f + restitution) * normalRelativeVel) / invMassNormal;
        normalImpulseMag /= (float)collision.contactCount;

        SDL_FPoint normalImpulse = mul(collision.normal, normalImpulseMag);

        // Apply normal impulse
        entityA.velocity->direction = subOrdered(entityA.velocity->direction, mulOrdered(normalImpulse, invMassA));
        entityA.angularVelocity -= invInertiaA * cross(relPosA, normalImpulse);

        if (!entityB.physicsApplied && (collision.normal.y > 0.99f || collision.normal.y < -0.99f)) {
            entityA.velocity->direction.y = 0;
        } else if (!entityB.physicsApplied && (collision.normal.x < -0.99f || collision.normal.x > 0.99f)) {
            entityA.velocity->direction.x = 0;
        }

        entityB.velocity->direction = addOrdered(entityB.velocity->direction, mulOrdered(normalImpulse, invMassB));
        entityB.angularVelocity += invInertiaB * cross(relPosB, normalImpulse);

        // Recalculate relative velocity after applying normal impulse
        velAtContactA = add({entityA.velocity->direction.x, entityA.velocity->direction.y}, cross(entityA.angularVelocity, relPosA));
        velAtContactB = add({entityB.velocity->direction.x, entityB.velocity->direction.y}, cross(entityB.angularVelocity, relPosB));
        relativeVelocity = sub(velAtContactB, velAtContactA);

        // Tangent vector for friction
        SDL_FPoint tangent = norm(sub(relativeVelocity, mul(collision.normal, dot(relativeVelocity, collision.normal))));
        if (len(tangent) < 1e-6f) continue;

        // Effective mass along the tangent
        float relTangentA = cross(relPosA, tangent);
        float relTangentB = cross(relPosB, tangent);
        float invMassTangent = invMassA + invMassB + (relTangentA * relTangentA * invInertiaA) + (relTangentB * relTangentB * invInertiaB);

        // Tangential impulse magnitude
        float tangentImpulseMag = -dot(relativeVelocity, tangent) / invMassTangent;
        tangentImpulseMag /= (float)collision.contactCount;

        // Coulomb friction clamp
        float staticFriction = mixFriction(entityA.staticFriction, entityB.staticFriction);
        SDL_FPoint tangentImpulse;
        if (std::fabs(tangentImpulseMag) <= normalImpulseMag * staticFriction) {
            tangentImpulse = mul(tangent, tangentImpulseMag); // Static friction
        } else {
            float dynamicFriction = mixFriction(entityA.dynamicFriction, entityB.dynamicFriction);
            tangentImpulse = mul(tangent, -normalImpulseMag * dynamicFriction); // Dynamic friction
        }

        // Apply tangential impulse
        entityA.velocity->direction = subOrdered(entityA.velocity->direction, mulOrdered(tangentImpulse, invMassA));
        entityA.angularVelocity -= invInertiaA * cross(relPosA, tangentImpulse);
        entityB.velocity->direction = addOrdered(entityB.velocity->direction, mulOrdered(tangentImpulse, invMassB));
        entityB.angularVelocity += invInertiaB * cross(relPosB, tangentImpulse);
    }
}


/**
 * @brief Directly modifies entity positions to resolve penetration.
 * @role This is the **Positional Correction** phase. It cleans up the current frame's
 * visual error by manually pushing objects apart, which is essential for a rigid feel.
 */
void Physics::positionalCorrection(Entity& A, Entity& B, const CollisionInfo& M) {
    if (!M.colliding) return;
    const float slop = 0.0001f;
    const float percent = 1.0f;
    float invMA = A.inverseMass, invMB = B.inverseMass;
    float invSum = invMA + invMB;
    if (invSum <= 0.0f) return;
    float correctionMag = std::max(M.penetration - slop, 0.0f) * (percent / invSum);
    SDL_FPoint corr = mul(M.normal, correctionMag);
    if (A.physicsApplied && invMA > 0.0f) {
        A.position->x -= corr.x * invMA;
        A.position->y -= corr.y * invMA;
    }
    if (B.physicsApplied && invMB > 0.0f) {
        B.position->x += corr.x * invMB;
        B.position->y += corr.y * invMB;
    }
}