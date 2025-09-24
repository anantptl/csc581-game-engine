#include "physics.h"
#include "entity.h"
#include <cmath>

static inline SDL_FPoint add(SDL_FPoint a, SDL_FPoint b){ return {a.x+b.x, a.y+b.y}; }
static inline SDL_FPoint sub(SDL_FPoint a, SDL_FPoint b){ return {a.x-b.x, a.y-b.y}; }
static inline SDL_FPoint mul(SDL_FPoint a, float s){ return {a.x*s, a.y*s}; }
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

/**
 * @brief more advanced check that provides a return of collision info that can be expanded into a manifold later
 * @param a
 * @param b
 * @return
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

CollisionInfo Physics::satPolygonPolygon(const std::vector<SDL_FPoint>& A,
                                         const std::vector<SDL_FPoint>& B) {
    CollisionInfo M{false, {0,0}, 0.0f, 0};

    // --- SAT phase: axis test & least penetration
    float minOverlap = std::numeric_limits<float>::infinity();
    SDL_FPoint bestAxis{0,0};
    bool axisFromA = true;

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

    if (!testAxes(A, B, true))  return M;
    if (!testAxes(B, A, false)) return M;

    // Orient normal from A -> B
    auto centroid = [](const std::vector<SDL_FPoint>& P){
        SDL_FPoint c{0,0}; for (auto& v: P){ c.x+=v.x; c.y+=v.y; }
        float inv = 1.0f/ (float)P.size(); c.x*=inv; c.y*=inv; return c;
    };
    SDL_FPoint cA = centroid(A), cB = centroid(B);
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
    float negSideC = -dot(refDir, refV1);
    float posSideC =  dot(refDir, refV2);

    // Face plane uses n directly (no dependence on winding)
    float faceC = dot(n, refV1);

    SDL_FPoint incFace[2] = { INC[incIdx], INC[(incIdx+1)%INC.size()] };

    if (clipAgainst( mul(refDir,-1.0f), negSideC, incFace) < 2) return M;
    if (clipAgainst( refDir,            posSideC, incFace) < 2) return M;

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

// Mix material properties
static inline float mixRestitution(float a, float b){ return 0.0f; }     // common choice
static inline float mixFriction(float a, float b){ return std::sqrt(a*b); }       // geometric mean

void Physics::resolveCollision(Entity& A, Entity& B, const CollisionInfo& M) {
    if (!M.colliding || M.contactCount == 0) return;

    const float restitutionThreshold = 1.0f; // don't bounce at very low impact speeds

    float invMA = A.inverseMass, invMB = B.inverseMass;
    float invIA = A.inverseInertia, invIB = B.inverseInertia;

    // For each contact point
    for (int i=0; i<M.contactCount; ++i) {
        SDL_FPoint p = M.contacts[i].position;

        // r vectors from centers to contact
        SDL_FPoint rA = { p.x - A.position->x, p.y - A.position->y };
        SDL_FPoint rB = { p.x - B.position->x, p.y - B.position->y };

        // Velocities at contact: v + ω×r
        SDL_FPoint vA = add(SDL_FPoint{A.velocity->direction.x, A.velocity->direction.y},
                            cross(A.angularVelocity, rA));
        SDL_FPoint vB = add(SDL_FPoint{B.velocity->direction.x, B.velocity->direction.y},
                            cross(B.angularVelocity, rB));

        SDL_FPoint rv = sub(vB, vA);
        float velAlongN2 = dot(rv, M.normal);
        if (velAlongN2 < 0.0f) {
            float rnA = cross(rA, M.normal);
            float rnB = cross(rB, M.normal);
            float invMassN = invMA + invMB + rnA*rnA*invIA + rnB*rnB*invIB;
            float j_fix = (-velAlongN2) / std::max(1e-8f, invMassN);
            SDL_FPoint fixImpulse = mul(M.normal, j_fix);

            if (invMA > 0.0f) {
                A.velocity->direction.x -= fixImpulse.x * invMA;
                A.velocity->direction.y -= fixImpulse.y * invMA;
                A.angularVelocity       -= invIA * cross(rA, fixImpulse);
            }
            if (invMB > 0.0f) {
                B.velocity->direction.x += fixImpulse.x * invMB;
                B.velocity->direction.y += fixImpulse.y * invMB;
                B.angularVelocity       += invIB * cross(rB, fixImpulse);
            }
        }
        float e = 0.0f; //mixRestitution(A.restitution, B.restitution);
        if (std::fabs(velAlongN2) < restitutionThreshold) e = 0.0f;

        // Effective mass along normal
        float rnA = cross(rA, M.normal);
        float rnB = cross(rB, M.normal);
        float invMassN = invMA + invMB + rnA*rnA*invIA + rnB*rnB*invIB;

        float jn = (invMassN > 0.0f) ? (-(1.0f + e) * velAlongN2) / invMassN : 0.0f;
        if (jn < 0.0f) jn = 0.0f;
        SDL_FPoint impulseN = mul(M.normal, jn);

        // Apply normal impulse
        if (invMA > 0.0f) {
            A.velocity->direction.x -= impulseN.x * invMA;
            A.velocity->direction.y -= impulseN.y * invMA;
            A.angularVelocity       -= invIA * cross(rA, impulseN);
        }
        if (invMB > 0.0f) {
            B.velocity->direction.x += impulseN.x * invMB;
            B.velocity->direction.y += impulseN.y * invMB;
            B.angularVelocity       += invIB * cross(rB, impulseN);
        }

        // Recompute rv after normal impulse (for friction)
        vA = add(SDL_FPoint{A.velocity->direction.x, A.velocity->direction.y},
                 cross(A.angularVelocity, rA));
        vB = add(SDL_FPoint{B.velocity->direction.x, B.velocity->direction.y},
                 cross(B.angularVelocity, rB));
        rv = sub(vB, vA);

        // Tangent direction
        SDL_FPoint t = sub(rv, mul(M.normal, dot(rv, M.normal)));
        t = norm(t);

        float rtA = cross(rA, t);
        float rtB = cross(rB, t);
        float invMassT = invMA + invMB + rtA*rtA*invIA + rtB*rtB*invIB;

        float jt = (invMassT > 0.0f) ? (-dot(rv, t)) / invMassT : 0.0f;

        float muS = mixFriction(A.staticFriction,  B.staticFriction);
        float muD = mixFriction(A.dynamicFriction, B.dynamicFriction);

        SDL_FPoint impulseT;
        if (std::fabs(jt) <= muS * jn) {
            // Static friction: no slip
            impulseT = mul(t, jt);
        } else {
            // Kinetic friction: slip with μ_k
            impulseT = mul(t, -muD * jn * (jt > 0 ? 1.0f : -1.0f));
        }

        if (invMA > 0.0f) {
            A.velocity->direction.x -= impulseT.x * invMA;
            A.velocity->direction.y -= impulseT.y * invMA;
            A.angularVelocity       -= invIA * cross(rA, impulseT);
        }
        if (invMB > 0.0f) {
            B.velocity->direction.x += impulseT.x * invMB;
            B.velocity->direction.y += impulseT.y * invMB;
            B.angularVelocity       += invIB * cross(rB, impulseT);
        }
    }
}

void Physics::updateWorldVertices(Entity& e) {
    if (e.shape != SHAPE_POLYGON) return;
    if (e.verticesStable.empty()) return;

    // 1) centroid of the stable points (used as local origin)
    SDL_FPoint c{0,0};
    for (auto& v : e.verticesStable) { c.x += v.x; c.y += v.y; }
    float invN = 1.0f / (float)e.verticesStable.size();
    c.x *= invN; c.y *= invN;

    // 2) precompute rotation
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


// void Physics::stepPhysics(std::vector<Entity*>& ents, float dt) {
//     // A) Integrate forces (gravity) & free motion
//     for (auto* e : ents) {
//         if (!e->physicsApplied) continue;
//         Physics::applyGravity(*e, dt); // your function
//         e->position->x += e->velocity->direction.x * dt;
//         e->position->y += e->velocity->direction.y * dt;
//         e->rotation    += e->angularVelocity * dt;
//
//         // IMPORTANT: rotate/translate your polygon vertices for this frame.
//         // If you already do this elsewhere, keep doing that. If not, I can give you a helper that
//         // rebuilds e->vertices from e->verticesStable using e->position & e->rotation.
//     }
//
//     // B) Narrowphase collisions
//     std::vector<Pair> contacts; contacts.reserve(64);
//
//     for (size_t i=0;i<ents.size();++i){
//         for (size_t j=i+1;j<ents.size();++j){
//             CollisionInfo info = Physics::checkCollision(*ents[i], *ents[j]);
//             if (info.colliding) contacts.push_back({ents[i], ents[j], info});
//         }
//     }
//
//     // C) Iterative impulse solve (do a few iterations for stacking stability)
//     const int iterations = 10;
//     for (int it=0; it<iterations; ++it) {
//         for (auto& c : contacts) Physics::resolveCollision(*c.A, *c.B, c.M);
//     }
//
//     // D) Positional correction
//     for (auto& c : contacts) Physics::positionalCorrection(*c.A, *c.B, c.M);
// }

void Physics::clipIntoNormal(Entity& A, Entity& B, const CollisionInfo& M) {
    if (!M.colliding || M.contactCount == 0) return;
    const SDL_FPoint n = M.normal;

    // For A: into B if vA·n > 0 (since n is A->B)
    float va_n = A.velocity->direction.x*n.x + A.velocity->direction.y*n.y;
    if (A.physicsApplied && va_n > 0.0f) {
        A.velocity->direction.x -= va_n * n.x;
        A.velocity->direction.y -= va_n * n.y;
    }

    // For B: into A if vB·n < 0
    float vb_n = B.velocity->direction.x*n.x + B.velocity->direction.y*n.y;
    if (B.physicsApplied && vb_n < 0.0f) {
        B.velocity->direction.x -= vb_n * n.x;
        B.velocity->direction.y -= vb_n * n.y;
    }
}


void Physics::positionalCorrection(Entity& A, Entity& B, const CollisionInfo& M) {
    if (!M.colliding) return;
    const float slop = 0.0f;     // penetration allowance (pixels)
    const float percent = 0.5f;   // 20% correction

    float invMA = A.inverseMass, invMB = B.inverseMass;
    float invSum = invMA + invMB;
    if (invSum <= 0.0f) return;

    float correctionMag = std::max(M.penetration - slop, 0.0f) * percent;
    SDL_FPoint corr = mul(M.normal, correctionMag);

    if (A.physicsApplied && invMA > 0.0f) {
        A.position->x -= corr.x * (invMA / invSum);
        A.position->y -= corr.y * (invMA / invSum);
    }
    if (B.physicsApplied && invMB > 0.0f) {
        B.position->x += corr.x * (invMB / invSum);
        B.position->y += corr.y * (invMB / invSum);
    }
}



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
