#include "physics.h"
#include "entity.h"
#include <cmath>

static inline SDL_FPoint add(SDL_FPoint a, SDL_FPoint b){ return {a.x+b.x, a.y+b.y}; }
static inline OrderedPair addOrdered(OrderedPair a, OrderedPair b){ return {a.x+b.x, a.y+b.y}; }
static inline SDL_FPoint sub(SDL_FPoint a, SDL_FPoint b){ return {a.x-b.x, a.y-b.y}; }
static inline OrderedPair subOrdered(OrderedPair a, OrderedPair b){ return {a.x-b.x, a.y-b.y}; }
static inline SDL_FPoint mul(SDL_FPoint a, float s){ return {a.x*s, a.y*s}; }
static inline OrderedPair mulOrdered(SDL_FPoint a, float b){return {a.x*b, a.y*b}; }
static inline float      dot(SDL_FPoint a, SDL_FPoint b){ return a.x*b.x + a.y*b.y; }
static inline float      len(SDL_FPoint a){ return std::sqrt(dot(a,a)); }
static inline SDL_FPoint norm(SDL_FPoint a){ float L=len(a); return (L>1e-8f)? SDL_FPoint{a.x/L,a.y/L} : SDL_FPoint{0,0}; }
static inline SDL_FPoint perp(SDL_FPoint e){ return {-e.y, e.x}; }  // 90° CCW

// 2D cross helpers for torque & velocity at contact
static inline float      cross(SDL_FPoint a, SDL_FPoint b){ return a.x*b.y - a.y*b.x; }       // vec x vec -> scalar
static inline SDL_FPoint cross(float s, SDL_FPoint v){ return {-s*v.y, s*v.x}; }              // scalar x vec -> vec
static inline SDL_FPoint cross(SDL_FPoint v, float s){ return { s*v.y, -s*v.x}; }             // vec x scalar -> vec


int Physics::gravityWeight = 500;

/**
 * @brief Applies a constant downward gravitational force to an entity.
 * @param entity The entity to affect.
 * @param dtSeconds The elapsed time for this frame.
 * @role This function is part of the **Force Integration** step. It modifies an entity's
 * velocity *before* collision detection, simulating the effect of gravity over time.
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
        // contact points are world positions; no change needed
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


// Keep your project/overlap helpers as-is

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

    //initialize collision manifold - if returned, no collisions have been detected
    CollisionInfo M{false, {0,0}, 0.0f, 0};

    // --- SAT phase: axis test & least penetration
    float minOverlap = std::numeric_limits<float>::infinity();
    SDL_FPoint bestAxis{0,0}; //the axis that provided the least overlap (closest?)
    bool axisFromA = true; // check if from A or B

    // Projects both polygons onto all normals generated by P's edges.
    // If any axis separates, return false (no collision). Otherwise
    // track the smallest overlap seen so far and the axis that produced it.
    auto testAxes = [&](const std::vector<SDL_FPoint>& P,
                        const std::vector<SDL_FPoint>& Q,
                        bool fromP) -> bool {
        for (int i=0; i<(int)P.size(); ++i) {
            int j = (i+1)%(int)P.size();
            SDL_FPoint e = sub(P[j], P[i]);
            SDL_FPoint axis = norm(perp(e)); // outward for CW
            // Project both
            float minP=1e30f, maxP=-1e30f;
            for (auto& v: P){ float s=dot(v,axis); minP=std::min(minP,s); maxP=std::max(maxP,s); }
            float minQ=1e30f, maxQ=-1e30f;
            for (auto& v: Q){ float s=dot(v,axis); minQ=std::min(minQ,s); maxQ=std::max(maxQ,s); }

            if (maxP < minQ || maxQ < minP) return false; // separated

            float overlap = std::min(maxP, maxQ) - std::max(minP, minQ);
            if (overlap < minOverlap) { minOverlap = overlap; bestAxis = axis; axisFromA = fromP; }
        }
        return true;
    };

    // from the function testAxes, test all normal faces of the provided entities.
    if (!testAxes(A, B, true))  return M; // separated on axis from A
    if (!testAxes(B, A, false)) return M; // separated on axis from B

    // Orient normal from A -> B
    auto centroid = [](const std::vector<SDL_FPoint>& P){
        SDL_FPoint c{0,0}; for (auto& v: P){ c.x+=v.x; c.y+=v.y; }
        float inv = 1.0f/ (float)P.size(); c.x*=inv; c.y*=inv; return c;
    };

    SDL_FPoint cA = centroid(A);
    SDL_FPoint cB = centroid(B);

    SDL_FPoint n = bestAxis;
    if (!axisFromA) n = mul(n, -1.0f);          // use the face that produced the axis
    if (dot(sub(cB, cA), n) < 0) n = mul(n, -1.0f); // ensure A->B

    M.colliding   = true;
    M.normal      = n;
    M.penetration = minOverlap;

    // --- Reference/incident edges & clipping ---
    // Choose ref poly as the one whose face best matches n (CW outward normals)
    const std::vector<SDL_FPoint>& REF = axisFromA ? A : B;
    const std::vector<SDL_FPoint>& INC = axisFromA ? B : A;
    bool refIsA = axisFromA;

    int refIdx = bestFaceIndexCW(REF, n);
    int incIdx = bestFaceIndexCW(INC, mul(n, -1.0f));

    SDL_FPoint refV1 = REF[refIdx];
    SDL_FPoint refV2 = REF[(refIdx+1)%REF.size()];
    SDL_FPoint refDir = norm(sub(refV2, refV1));

    // Side planes along ref edge
    // Side planes along ref edge (clip keeps n·p >= c)
    float cMin = dot(refDir, refV1);          // lower bound:  t·p >= t·v1
    float cMax = dot(refDir, refV2);          // upper bound:  t·p <= t·v2  -> (-t)·p >= -t·v2
    if (cMax < cMin) std::swap(cMin, cMax);   // (defensive)



    SDL_FPoint incFace[2] = { INC[incIdx], INC[(incIdx+1)%INC.size()] };

    // First clamp to lower bound, then to upper bound
    if (clipAgainst(refDir,              cMin,  incFace) < 2) {
        // optional: set a fallback contact before returning
        return M;
    }
    if (clipAgainst(mul(refDir, -1.0f), -cMax, incFace) < 2) {
        // optional: set a fallback contact before returning
        return M;
    }

    // Face plane uses n directly (no dependence on winding)
    float faceC = dot(n, refV1);

    // Keep points behind the reference face plane
    for (int i=0; i<2; ++i) {
        float sep = dot(n, incFace[i]) - faceC;
        if (sep <= 0.0f && M.contactCount < 2) {
            M.contacts[M.contactCount++].position = incFace[i];
        }
    }

    // Fallback: if no contact survived (degenerate), use mid of reference edge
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
 * @role A specialized **Collision Detection** algorithm for polygon-circle tests. It's an
 * optimization over treating the circle as a high-vertex polygon. It tests the polygon's
 * edge normals and an additional axis from the circle's center to the closest polygon vertex.
 */
CollisionInfo Physics::satPolygonCircle(const std::vector<SDL_FPoint>& poly,
                                        OrderedPair center, float radius) {
    CollisionInfo M{false, {0,0}, 0.0f, 0};
    SDL_FPoint C{center.x, center.y};

    // SAT axes: polygon edge normals + center->closest-vertex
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

    // Collision confirmed
    M.colliding   = true;
    M.penetration = minOverlap;

    // Contact: closest point on polygon perimeter to C
    float minD2 = 1e30f; SDL_FPoint cp{0,0};
    for (size_t i=0;i<poly.size();++i){
        SDL_FPoint A = poly[i], B = poly[(i+1)%poly.size()];
        SDL_FPoint q = closestOnSeg(A,B,C);
        float d2 = dot(sub(q,C), sub(q,C));
        if (d2 < minD2){ minD2=d2; cp=q; }
    }

    SDL_FPoint n = norm(sub(C, cp)); // poly (A) -> circle (B)
    if (len(n)<1e-6f) n = norm(bestAxis);
    M.normal = n;

    M.contacts[0].position = cp;
    M.contactCount = 1;
    return M;
}


/**
 * @brief Performs collision detection between two circles.
 * @return CollisionInfo struct with collision result.
 * @role The simplest **Collision Detection** algorithm. It checks if the distance between the
 * centers is less than the sum of their radii.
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
    M.normal      = n;               // A -> B
    M.penetration = rSum - d;

    // Contact on A's boundary
    M.contacts[0].position = add(A, mul(n, rA));
    M.contactCount = 1;
    return M;
}

// A simple function to mix material properties like restitution (bounciness)
static inline float mixRestitution(float a, float b){ return std::max(a, b); }
static inline float mixFriction(float a, float b){ return std::sqrt(a*b); }


/**
 *END COLLISION DETECTION
 **********************************************************************************************************************
 *BEGIN COLLISION MANAGEMENT
 */

/**
 * @brief Resolves a collision by applying impulses to change entity velocities.
 * @param A The first entity.
 * @param B The second entity.
 * @param collisionManifold The CollisionInfo manifold from the detection phase.
 * @role This is the heart of the **Collision Resolution** phase. It uses the principles of
 * conservation of momentum to calculate and apply forces (as instantaneous changes
 * in velocity called impulses) at the points of contact.
 *
 * The process is broken into two main parts:
 * 1. **Normal Impulse:** This is the primary impulse that pushes the objects apart
 * along the collision normal. It stops them from passing through each other and
 * handles the "bounciness" (restitution).
 * 2. **Friction Impulse:** This impulse is applied perpendicular (tangent) to the
 * collision normal. It simulates the friction between the surfaces, slowing down
 * relative sliding motion and making interactions feel more natural.
 */
void Physics::resolveCollision(Entity& A, Entity& B, const CollisionInfo& collisionManifold) {
    if (!collisionManifold.colliding || collisionManifold.contactCount == 0 || (A.inverseMass + B.inverseMass <= 0.0f)) {
        return;
    }

    const float invMA = A.inverseMass;
    const float invMB = B.inverseMass;
    const float invIA = A.inverseInertia;
    const float invIB = B.inverseInertia;
    const float restitutionThreshold = 1.0f;

    // Loop through all contact points (usually 1 or 2)
    for (int i = 0; i < collisionManifold.contactCount; ++i) {
        SDL_FPoint p = collisionManifold.contacts[i].position;

        // Vectors from centers of mass to the contact point
        SDL_FPoint centerToContactA = sub(p, {A.position->x, A.position->y});
        SDL_FPoint center = sub(p, {B.position->x, B.position->y});

        // Relative velocity at the contact point
        SDL_FPoint vA = add({A.velocity->direction.x, A.velocity->direction.y}, cross(A.angularVelocity, centerToContactA));
        SDL_FPoint vB = add({B.velocity->direction.x, B.velocity->direction.y}, cross(B.angularVelocity, center));
        SDL_FPoint rv = sub(vB, vA);
        float velAlongN = dot(rv, collisionManifold.normal);

        // --- Do not resolve if velocities are separating ---
        if (velAlongN > 0.0f) {
            continue;
        }

        // --- 1. Calculate and apply Normal Impulse (for bounce) ---
        float e = mixRestitution(A.restitution, B.restitution);
        if (std::fabs(velAlongN) < restitutionThreshold) {
            e = 0.0f; // Don't bounce for very small impacts
        }

        // Effective mass in the direction of the normal
        float rnA = cross(centerToContactA, collisionManifold.normal);
        float rnB = cross(center, collisionManifold.normal);
        float invMassN = invMA + invMB + (rnA * rnA * invIA) + (rnB * rnB * invIB);

        // Calculate impulse magnitude
        float jn = (-(1.0f + e) * velAlongN) / invMassN;
        jn /= (float)collisionManifold.contactCount; // Distribute impulse over all contacts
        SDL_FPoint impulseN = mul(collisionManifold.normal, jn);

        // Apply normal impulse to linear and angular velocities
        A.velocity->direction = subOrdered(A.velocity->direction, mulOrdered(impulseN, invMA));
        A.angularVelocity -= invIA * cross(centerToContactA, impulseN);
        B.velocity->direction = addOrdered(B.velocity->direction, mulOrdered(impulseN, invMB));
        B.angularVelocity += invIB * cross(center, impulseN);

        // --- 2. Calculate and apply Friction Impulse (tangential) ---

        // Re-calculate relative velocity after normal impulse
        vA = add({A.velocity->direction.x, A.velocity->direction.y}, cross(A.angularVelocity, centerToContactA));
        vB = add({B.velocity->direction.x, B.velocity->direction.y}, cross(B.angularVelocity, center));
        rv = sub(vB, vA);

        // Tangent vector
        SDL_FPoint t = norm(sub(rv, mul(collisionManifold.normal, dot(rv, collisionManifold.normal))));
        if (len(t) < 1e-6f) continue; // No friction if no tangential motion

        // Effective mass in the direction of the tangent
        float rtA = cross(centerToContactA, t);
        float rtB = cross(center, t);
        float invMassT = invMA + invMB + (rtA * rtA * invIA) + (rtB * rtB * invIB);

        // Calculate tangential impulse magnitude
        float jt = -dot(rv, t) / invMassT;
        jt /= (float)collisionManifold.contactCount; // Distribute impulse

        // Clamp friction impulse by Coulomb's law (μ * jn)
        float muS = mixFriction(A.staticFriction, B.staticFriction);
        SDL_FPoint impulseT;
        if (std::fabs(jt) <= jn * muS) {
            impulseT = mul(t, jt); // Static friction
        } else {
            float muD = mixFriction(A.dynamicFriction, B.dynamicFriction);
            impulseT = mul(t, -jn * muD); // Dynamic (kinetic) friction
        }

        // Apply friction impulse
        A.velocity->direction = subOrdered(A.velocity->direction, mulOrdered(impulseT, invMA));
        A.angularVelocity -= invIA * cross(centerToContactA, impulseT);
        B.velocity->direction = addOrdered(B.velocity->direction, mulOrdered(impulseT, invMB));
        B.angularVelocity += invIB * cross(center, impulseT);
    }
}

/**
 * @brief Updates an entity's world-space vertices based on its position and rotation.
 * @param e The entity to update.
 * @role This function must be called each frame *before* `checkCollision` to ensure the collision shapes are
 * synchronized with their parent entities.
 */
void Physics::updateWorldVertices(Entity& e) {
    if (e.shape != SHAPE_POLYGON) return;
    if (e.verticesStable.empty()) return;

    // 1) centroid of the stable points (used as local origin)
    SDL_FPoint c{0,0};
    for (auto& v : e.verticesStable) { c.x += v.x; c.y += v.y; }
    float invN = 1.0f / (float)e.verticesStable.size();
    c.x *= invN; c.y *= invN;

    // 2) precompute rotation
    e.rotation = 0.0f; // do not rotate for now
    const float cs = std::cos(e.rotation);
    const float sn = std::sin(e.rotation);

    // 3) rotate around centroid, then translate to entity.position
    e.vertices.resize(e.verticesStable.size());
    for (size_t i = 0; i < e.verticesStable.size(); ++i) {
        SDL_FPoint local = sub(e.verticesStable[i], c);      // recenter
        SDL_FPoint rot   = { cs*local.x - sn*local.y,
                             sn*local.x + cs*local.y };
        e.vertices[i]    = { e.position->x + rot.x, e.position->y + rot.y };
    }
}




/**
 * @brief Directly modifies entity positions to resolve penetration.
 * @param A The first entity.
 * @param B The second entity.
 * @param M The CollisionInfo manifold.
 * @role This is the **Positional Correction** phase. Because the simulation runs in discrete
 * time steps, objects will have already penetrated each other slightly by the time a
 * collision is detected. `resolveCollision` only fixes their velocities for the *next*
 * frame. This function cleans up the current frame's visual error by manually pushing
 * the objects apart along the collision normal, ensuring they don't appear "sunk" into
 * one another. It is essential for creating a "rigid" and non-squishy feel.
 */
void Physics::positionalCorrection(Entity& A, Entity& B, const CollisionInfo& M) {
    if (!M.colliding) return;
    const float slop = 0.01f;    // Small allowance to prevent jitter
    const float percent = 1.0f;  // CORRECT 80% of penetration per frame

    float invMA = A.inverseMass, invMB = B.inverseMass;
    float invSum = invMA + invMB;
    if (invSum <= 0.0f) return;

    // `std::max` ensures we don't try to "correct" a non-penetration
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

// legacy collision code

// /**
//  * @brief Checks if two axis-aligned bounding boxes are intersecting
//  * @param a First bounding box
//  * @param b Second bounding box
//  * @return True if the boxes are intersecting, false otherwise
//  */
// bool Physics::isAABBIntersecting(const SDL_FRect &a, const SDL_FRect &b) {
//     return SDL_HasRectIntersectionFloat(&a, &b);
// }

// /**
//  * @brief Calculates collision manifold between two bounding boxes
//  * @param a First bounding box
//  * @param b Second bounding box
//  * @return CollisionManifold containing collision information
//  *
//  * Returns detailed collision information including penetration depths
//  * and separation normals for collision resolution.
//  */
// CollisionManifold Physics::getAABBManifold(const SDL_FRect &a,
//                                            const SDL_FRect &b) {
//     CollisionManifold m{false, 0.0f, 0.0f, 0, 0};
//
//     SDL_FRect intersection;
//     if (!SDL_GetRectIntersectionFloat(&a, &b, &intersection)) {
//         return m;
//     }
//
//     m.colliding = true;
//     m.overlapX = intersection.w;
//     m.overlapY = intersection.h;
//
//     const float axCenter = a.x + a.w * 0.5f;
//     const float bxCenter = b.x + b.w * 0.5f;
//     const float ayCenter = a.y + a.h * 0.5f;
//     const float byCenter = b.y + b.h * 0.5f;
//
//     const float dx = axCenter - bxCenter;
//     const float dy = ayCenter - byCenter;
//
//     if (intersection.w < intersection.h) {
//         m.normalX = (dx < 0.0f) ? -1 : 1;
//         m.normalY = 0;
//     } else {
//         m.normalX = 0;
//         m.normalY = (dy < 0.0f) ? -1 : 1;
//     }
//
//     return m;
// }
