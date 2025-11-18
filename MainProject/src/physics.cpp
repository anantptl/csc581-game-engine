// this file has extensive AI assistance

#include "physics.h"
#include "entity.h"
#include <algorithm>
#include <cmath>
#include <limits>

static inline SDL_FPoint add(SDL_FPoint a, SDL_FPoint b) {
    return {a.x + b.x, a.y + b.y};
}
static inline FloatPair addOrdered(FloatPair a, FloatPair b) {
    return {a.x + b.x, a.y + b.y};
}
static inline SDL_FPoint sub(SDL_FPoint a, SDL_FPoint b) {
    return {a.x - b.x, a.y - b.y};
}
static inline FloatPair subOrdered(FloatPair a, FloatPair b) {
    return {a.x - b.x, a.y - b.y};
}
static inline SDL_FPoint mul(SDL_FPoint a, float s) {
    return {a.x * s, a.y * s};
}
static inline FloatPair mulOrdered(SDL_FPoint a, float b) {
    return {a.x * b, a.y * b};
}
static inline float dot(SDL_FPoint a, SDL_FPoint b) {
    return a.x * b.x + a.y * b.y;
}
static inline float len(SDL_FPoint a) { return std::sqrt(dot(a, a)); }
static inline SDL_FPoint norm(SDL_FPoint a) {
    float L = len(a);
    return (L > 1e-8f) ? SDL_FPoint{a.x / L, a.y / L} : SDL_FPoint{0, 0};
}
static inline SDL_FPoint perp(SDL_FPoint e) { return {-e.y, e.x}; }
static inline float cross(SDL_FPoint a, SDL_FPoint b) {
    return a.x * b.y - a.y * b.x;
}
static inline SDL_FPoint cross(float s, SDL_FPoint v) {
    return {-s * v.y, s * v.x};
}
static inline SDL_FPoint cross(SDL_FPoint v, float s) {
    return {s * v.y, -s * v.x};
}

int Physics::gravityWeight = 200;

void Physics::applyGravity(Entity &entity, float dt) {
    auto *pData = entity.getComponent<PhysicsData>();
    if (!pData->physicsApplied || pData->inverseMass <= 0.0f || !pData->gravityApplied)
        return;

    if (pData->velocity->direction.y < 500) {
        pData->velocity->direction.y += static_cast<float>(gravityWeight) * dt;
        if (pData->velocity->direction.y > 500)
            pData->velocity->direction.y = 500;
    }
}

// void Physics::integrateForces(Entity &e, float dt) {
//     if (!e.physicsApplied || e.inverseMass <= 0.0f) {
//         e.acceleration->direction = {0.0f, 0.0f};
//         return;
//     }

//     e.velocity->direction.x += e.acceleration->direction.x * dt;
//     e.velocity->direction.y += e.acceleration->direction.y * dt;

//     e.position->x += e.velocity->direction.x * dt;
//     e.position->y += e.velocity->direction.y * dt;

//     e.rotation += e.angularVelocity * dt;

//     e.acceleration->direction = {0.0f, 0.0f};
// }

void Physics::updateWorldVertices(Entity &entity) {
    auto *pData = entity.getComponent<PhysicsData>();
    if (pData->shape != SHAPE_POLYGON || pData->verticesStable.empty())
        return;

    SDL_FPoint c{0, 0};
    for (auto &v : pData->verticesStable) {
        c.x += v.x;
        c.y += v.y;
    }
    float invN = 1.0f / (float)pData->verticesStable.size();
    c.x *= invN;
    c.y *= invN;

    const float cs = std::cos(pData->rotation);
    const float sn = std::sin(pData->rotation);

    pData->vertices.resize(pData->verticesStable.size());
    for (size_t i = 0; i < pData->verticesStable.size(); ++i) {
        SDL_FPoint local = sub(pData->verticesStable[i], c);
        SDL_FPoint rot = {cs * local.x - sn * local.y,
                          sn * local.x + cs * local.y};
        pData->vertices[i] = {pData->position->x + rot.x, pData->position->y + rot.y};
    }
}

CollisionInfo Physics::checkCollision(Entity &a,Entity &b) {
    int ellipseToPolyRes = 32;
    const bool swapped = (a.getComponent<PhysicsData>()->shape > b.getComponent<PhysicsData>()->shape);
    Entity &A = swapped ? b : a;
    Entity &B = swapped ? a : b;
    auto *pDataA = A.getComponent<PhysicsData>();
    auto *pDataB = B.getComponent<PhysicsData>();
    if (pDataA->verticesStable.empty() || pDataB->verticesStable.empty())
        return {false, {0, 0}, 0};
    std::vector<SDL_FPoint> vertsA =
        (pDataA->shape == SHAPE_ELLIPSE)
            ? approximateEllipse(*pDataA->position, *pDataA->ellipseRadii, pDataA->rotation,
                                 ellipseToPolyRes)
            : pDataA->vertices;

    std::vector<SDL_FPoint> vertsB =
        (pDataB->shape == SHAPE_ELLIPSE)
            ? approximateEllipse(*pDataB->position, *pDataB->ellipseRadii, pDataB->rotation,
                                 ellipseToPolyRes)
            : pDataB->vertices;

    CollisionInfo info{false, {0, 0}, 0};

    if (pDataA->shape == SHAPE_POLYGON && pDataB->shape == SHAPE_POLYGON) {
        info = satPolygonPolygon(vertsA, vertsB);
    } else if (pDataA->shape == SHAPE_POLYGON && pDataB->shape == SHAPE_CIRCLE) {
        info = satPolygonCircle(vertsA, *pDataB->position, pDataB->radius);
    } else if (pDataA->shape == SHAPE_CIRCLE && pDataB->shape == SHAPE_CIRCLE) {
        info = satCircleCircle(*pDataA->position, pDataA->radius, *pDataB->position, pDataB->radius);
    } else {
        return {false, {0, 0}, 0};
    }

    if (info.colliding && swapped) {
        info.normal.x = -info.normal.x;
        info.normal.y = -info.normal.y;
    }
    return info;
}

std::vector<SDL_FPoint> Physics::approximateEllipse(FloatPair center,
                                                    FloatPair radii,
                                                    float rotation,
                                                    int segments) {
    std::vector<SDL_FPoint> points;
    for (int i = 0; i < segments; i++) {
        float theta = (2.0f * M_PI * i) / segments;
        float x = radii.x * cosf(theta);
        float y = radii.y * sinf(theta);

        float rx = cosf(rotation) * x - sinf(rotation) * y;
        float ry = sinf(rotation) * x + cosf(rotation) * y;

        points.push_back({center.x + rx, center.y + ry});
    }
    return points;
}

Projection Physics::projectPolygon(const std::vector<SDL_FPoint> &vertices,
                                   SDL_FPoint axis) {
    float min = std::numeric_limits<float>::infinity();
    float max = -std::numeric_limits<float>::infinity();

    for (const auto &[x, y] : vertices) {
        const float dot = x * axis.x + y * axis.y;
        if (dot < min)
            min = dot;
        if (dot > max)
            max = dot;
    }
    return {min, max};
}

bool Physics::overlap(const Projection &a, const Projection &b) {
    return !(a.max < b.min || b.max < a.min);
}

static int clipAgainst(SDL_FPoint n, float c, SDL_FPoint face[2]) {
    SDL_FPoint out[2];
    int sp = 0;
    float d1 = dot(n, face[0]) - c;
    float d2 = dot(n, face[1]) - c;

    if (d1 >= 0)
        out[sp++] = face[0];
    if (d2 >= 0)
        out[sp++] = face[1];

    if (d1 * d2 < 0.0f) {
        float t = d1 / (d1 - d2);
        SDL_FPoint p = add(face[0], mul(sub(face[1], face[0]), t));
        out[sp++] = p;
    }
    if (sp > 0)
        face[0] = out[0];
    if (sp > 1)
        face[1] = out[1];
    return sp;
}

static int bestFaceIndexCW(const std::vector<SDL_FPoint> &poly,
                           SDL_FPoint axis) {
    int best = 0;
    float bestDot = -1e30f;
    for (int i = 0; i < (int)poly.size(); ++i) {
        int j = (i + 1) % (int)poly.size();
        SDL_FPoint e = sub(poly[j], poly[i]);
        SDL_FPoint n = norm(perp(e));
        float d = dot(n, axis);
        if (d > bestDot) {
            bestDot = d;
            best = i;
        }
    }
    return best;
}

CollisionInfo Physics::satPolygonPolygon(const std::vector<SDL_FPoint> &A,
                                         const std::vector<SDL_FPoint> &B) {
    CollisionInfo M{false, {0, 0}, 0.0f, 0};

    float minOverlap = std::numeric_limits<float>::infinity();
    SDL_FPoint bestAxis{0, 0};
    bool axisFromA = true;

    auto testAxes = [&](const std::vector<SDL_FPoint> &P,
                        const std::vector<SDL_FPoint> &Q, bool fromP) -> bool {
        for (int i = 0; i < (int)P.size(); ++i) {
            int j = (i + 1) % (int)P.size();
            SDL_FPoint e = sub(P[j], P[i]);
            SDL_FPoint axis = norm(perp(e));
            float minP = 1e30f, maxP = -1e30f;
            for (auto &v : P) {
                float s = dot(v, axis);
                minP = std::min(minP, s);
                maxP = std::max(maxP, s);
            }
            float minQ = 1e30f, maxQ = -1e30f;
            for (auto &v : Q) {
                float s = dot(v, axis);
                minQ = std::min(minQ, s);
                maxQ = std::max(maxQ, s);
            }

            if (maxP < minQ || maxQ < minP)
                return false;

            float overlap = std::min(maxP, maxQ) - std::max(minP, minQ);
            if (overlap < minOverlap) {
                minOverlap = overlap;
                bestAxis = axis;
                axisFromA = fromP;
            }
        }
        return true;
    };

    if (!testAxes(A, B, true))
        return M;
    if (!testAxes(B, A, false))
        return M;

    auto centroid = [](const std::vector<SDL_FPoint> &P) {
        SDL_FPoint c{0, 0};
        for (auto &v : P) {
            c.x += v.x;
            c.y += v.y;
        }
        float inv = 1.0f / (float)P.size();
        c.x *= inv;
        c.y *= inv;
        return c;
    };
    SDL_FPoint cA = centroid(A);
    SDL_FPoint cB = centroid(B);
    SDL_FPoint n = bestAxis;
    if (!axisFromA)
        n = mul(n, -1.0f);
    if (dot(sub(cB, cA), n) < 0)
        n = mul(n, -1.0f);

    M.colliding = true;
    M.normal = n;
    M.penetration = minOverlap;

    const std::vector<SDL_FPoint> &REF = axisFromA ? A : B;
    const std::vector<SDL_FPoint> &INC = axisFromA ? B : A;
    int refIdx = bestFaceIndexCW(REF, n);
    int incIdx = bestFaceIndexCW(INC, mul(n, -1.0f));
    SDL_FPoint refV1 = REF[refIdx];
    SDL_FPoint refV2 = REF[(refIdx + 1) % REF.size()];
    SDL_FPoint refDir = norm(sub(refV2, refV1));
    float cMin = dot(refDir, refV1);
    float cMax = dot(refDir, refV2);
    if (cMax < cMin)
        std::swap(cMin, cMax);
    SDL_FPoint incFace[2] = {INC[incIdx], INC[(incIdx + 1) % INC.size()]};
    if (clipAgainst(refDir, cMin, incFace) < 2)
        return M;
    if (clipAgainst(mul(refDir, -1.0f), -cMax, incFace) < 2)
        return M;
    float faceC = dot(n, refV1);
    for (int i = 0; i < 2; ++i) {
        float sep = dot(n, incFace[i]) - faceC;
        if (sep <= 0.0f && M.contactCount < 2) {
            M.contacts[M.contactCount++] = incFace[i];
        }
    }
    if (M.contactCount == 0) {
        M.contacts[0] = {(refV1.x + refV2.x) * 0.5f,
                         (refV1.y + refV2.y) * 0.5f};
        M.contactCount = 1;
    }
    return M;
}

static SDL_FPoint closestOnSeg(SDL_FPoint A, SDL_FPoint B, SDL_FPoint P) {
    SDL_FPoint AB = sub(B, A);
    float t = dot(sub(P, A), AB) / std::max(1e-8f, dot(AB, AB));
    t = std::fmax(0.f, std::fmin(1.f, t));
    return add(A, mul(AB, t));
}

CollisionInfo Physics::satPolygonCircle(const std::vector<SDL_FPoint> &poly,
                                        FloatPair center, float radius) {
    CollisionInfo M{false, {0, 0}, 0.0f, 0};
    SDL_FPoint C{center.x, center.y};
    float minOverlap = std::numeric_limits<float>::infinity();
    SDL_FPoint bestAxis{0, 0};
    auto testAxis = [&](SDL_FPoint axis) -> bool {
        axis = norm(axis);
        Projection pP = projectPolygon(poly, axis);
        float c = dot(C, axis);
        Projection pC{c - radius, c + radius};
        if (!overlap(pP, pC))
            return false;
        float ov = std::min(pP.max, pC.max) - std::max(pP.min, pC.min);
        if (ov < minOverlap) {
            minOverlap = ov;
            bestAxis = axis;
        }
        return true;
    };

    for (size_t i = 0; i < poly.size(); ++i) {
        SDL_FPoint e = sub(poly[(i + 1) % poly.size()], poly[i]);
        if (!testAxis(perp(e)))
            return M;
    }
    float best = 1e30f;
    SDL_FPoint closest = poly[0];
    for (auto &v : poly) {
        float d = dot(sub(v, C), sub(v, C));
        if (d < best) {
            best = d;
            closest = v;
        }
    }
    SDL_FPoint extra = sub(closest, C);
    if (len(extra) > 1e-6f)
        testAxis(extra);

    M.colliding = true;
    M.penetration = minOverlap;
    float minD2 = 1e30f;
    SDL_FPoint cp{0, 0};
    for (size_t i = 0; i < poly.size(); ++i) {
        SDL_FPoint A = poly[i], B = poly[(i + 1) % poly.size()];
        SDL_FPoint q = closestOnSeg(A, B, C);
        float d2 = dot(sub(q, C), sub(q, C));
        if (d2 < minD2) {
            minD2 = d2;
            cp = q;
        }
    }
    SDL_FPoint n = norm(sub(C, cp));
    if (len(n) < 1e-6f)
        n = norm(bestAxis);
    M.normal = n;
    M.contacts[0] = cp;
    M.contactCount = 1;
    return M;
}

CollisionInfo Physics::satCircleCircle(FloatPair posA, float rA, FloatPair posB,
                                       float rB) {
    CollisionInfo M{false, {0, 0}, 0.0f, 0};
    SDL_FPoint A{posA.x, posA.y}, B{posB.x, posB.y};
    SDL_FPoint AB = sub(B, A);
    float d2 = dot(AB, AB), rSum = rA + rB;
    if (d2 > rSum * rSum)
        return M;
    float d = std::sqrt(std::max(d2, 1e-8f));
    SDL_FPoint n =
        (d > 1e-6f) ? SDL_FPoint{AB.x / d, AB.y / d} : SDL_FPoint{1, 0};
    M.colliding = true;
    M.normal = n;
    M.penetration = rSum - d;
    M.contacts[0] = add(A, mul(n, rA));
    M.contactCount = 1;
    return M;
}

static inline float mixRestitution(float a, float b) { return std::max(a, b); }
static inline float mixFriction(float a, float b) { return std::sqrt(a * b); }

void Physics::resolveCollision(Entity &entityA, Entity &entityB,
                               const CollisionInfo &collision) {
    auto *pDataA = entityA.getComponent<PhysicsData>();
    auto *pDataB = entityB.getComponent<PhysicsData>();

    if (!collision.colliding || collision.contactCount == 0 ||
        (pDataA->inverseMass + pDataB->inverseMass <= 0.0f)) {
        return;
    }

    std::scoped_lock lk(entityA.mtx, entityB.mtx);

    const float invMassA = pDataA->inverseMass;
    const float invMassB = pDataB->inverseMass;
    const float invInertiaA = pDataA->inverseInertia;
    const float invInertiaB = pDataB->inverseInertia;
    const float restitutionThreshold = 1.0f;

    for (int contactIndex = 0; contactIndex < collision.contactCount;
         ++contactIndex) {
        SDL_FPoint contactPoint = collision.contacts[contactIndex];

        SDL_FPoint relPosA =
            sub(contactPoint, {pDataA->position->x, pDataA->position->y});
        SDL_FPoint relPosB =
            sub(contactPoint, {pDataB->position->x, pDataB->position->y});

        SDL_FPoint velAtContactA =
            add({pDataA->velocity->direction.x, pDataA->velocity->direction.y},
                cross(pDataA->angularVelocity, relPosA));
        SDL_FPoint velAtContactB =
            add({pDataB->velocity->direction.x, pDataB->velocity->direction.y},
                cross(pDataB->angularVelocity, relPosB));

        SDL_FPoint relativeVelocity = sub(velAtContactB, velAtContactA);
        float normalRelativeVel = dot(relativeVelocity, collision.normal);

        if (normalRelativeVel > 0.0f)
            continue;

        float restitution = 0;
        if (std::fabs(normalRelativeVel) < restitutionThreshold)
            restitution = 0.0f;

        float relNormalA = cross(relPosA, collision.normal);
        float relNormalB = cross(relPosB, collision.normal);
        float invMassNormal = invMassA + invMassB +
                              (relNormalA * relNormalA * invInertiaA) +
                              (relNormalB * relNormalB * invInertiaB);

        float normalImpulseMag =
            (-(1.0f + restitution) * normalRelativeVel) / invMassNormal;
        normalImpulseMag /= (float)collision.contactCount;

        SDL_FPoint normalImpulse = mul(collision.normal, normalImpulseMag);

        pDataA->velocity->direction = subOrdered(
            pDataA->velocity->direction, mulOrdered(normalImpulse, invMassA));
        pDataA->angularVelocity -= invInertiaA * cross(relPosA, normalImpulse);

        if (!pDataB->physicsApplied &&
            (collision.normal.y > 0.99f || collision.normal.y < -0.99f)) {
            pDataA->velocity->direction.y = 0;
        } else if (!pDataB->physicsApplied && (collision.normal.x < -0.99f ||
                                               collision.normal.x > 0.99f)) {
            pDataA->velocity->direction.x = 0;
        }

        pDataB->velocity->direction = addOrdered(
            pDataB->velocity->direction, mulOrdered(normalImpulse, invMassB));
        pDataB->angularVelocity += invInertiaB * cross(relPosB, normalImpulse);

        velAtContactA =
            add({pDataA->velocity->direction.x, pDataA->velocity->direction.y},
                cross(pDataA->angularVelocity, relPosA));
        velAtContactB =
            add({pDataB->velocity->direction.x, pDataB->velocity->direction.y},
                cross(pDataB->angularVelocity, relPosB));
        relativeVelocity = sub(velAtContactB, velAtContactA);

        SDL_FPoint tangent = norm(sub(
            relativeVelocity,
            mul(collision.normal, dot(relativeVelocity, collision.normal))));
        if (len(tangent) < 1e-6f)
            continue;

        float relTangentA = cross(relPosA, tangent);
        float relTangentB = cross(relPosB, tangent);
        float invMassTangent = invMassA + invMassB +
                               (relTangentA * relTangentA * invInertiaA) +
                               (relTangentB * relTangentB * invInertiaB);

        float tangentImpulseMag =
            -dot(relativeVelocity, tangent) / invMassTangent;
        tangentImpulseMag /= (float)collision.contactCount;

        float staticFriction =
            mixFriction(pDataA->staticFriction, pDataB->staticFriction);
        SDL_FPoint tangentImpulse;
        if (std::fabs(tangentImpulseMag) <= normalImpulseMag * staticFriction) {
            tangentImpulse = mul(tangent, tangentImpulseMag);
        } else {
            float dynamicFriction =
                mixFriction(pDataA->dynamicFriction, pDataB->dynamicFriction);
            tangentImpulse = mul(tangent, -normalImpulseMag * dynamicFriction);
        }

        pDataA->velocity->direction = subOrdered(
            pDataA->velocity->direction, mulOrdered(tangentImpulse, invMassA));
        pDataA->angularVelocity -= invInertiaA * cross(relPosA, tangentImpulse);
        pDataB->velocity->direction = addOrdered(
            pDataB->velocity->direction, mulOrdered(tangentImpulse, invMassB));
        pDataB->angularVelocity += invInertiaB * cross(relPosB, tangentImpulse);
    }
}

void Physics::positionalCorrection(Entity &A, Entity &B,
                                   const CollisionInfo &M) {
    if (!M.colliding)
        return;

    auto *pDataA = A.getComponent<PhysicsData>();
    auto *pDataB = B.getComponent<PhysicsData>();

    std::scoped_lock lk(A.mtx, B.mtx);
    const float slop = 0.00003f;
    const float percent = 1.0f;
    float invMA = pDataA->inverseMass, invMB = pDataB->inverseMass;
    float invSum = invMA + invMB;
    if (invSum <= 0.0f)
        return;
    float correctionMag =
        std::max(M.penetration - slop, 0.0f) * (percent / invSum);
    SDL_FPoint corr = mul(M.normal, correctionMag);
    if (pDataA->physicsApplied && invMA > 0.0f) {
        pDataA->position->x -= corr.x * invMA;
        pDataA->position->y -= corr.y * invMA;
    }
    if (pDataB->physicsApplied && invMB > 0.0f) {
        pDataB->position->x += corr.x * invMB;
        pDataB->position->y += corr.y * invMB;
    }
}

void Physics::UpdateEntity(Entity &entity, float deltaTime) {
    auto *pData = entity.getComponent<PhysicsData>();
    std::unique_ptr<Velocity>::pointer velocity = pData->velocity.get();
    std::unique_ptr<Acceleration>::pointer acceleration = pData->acceleration.get();
    bool physicsApplied = pData->physicsApplied;
    std::unique_ptr<FloatPair>::pointer position = pData->position.get();
    std::vector<SDL_FPoint> &vertices = pData->vertices;
    std::vector<SDL_FPoint> &verticesStable = pData->verticesStable;

    if ((velocity || acceleration) &&
    physicsApplied) {
        velocity->direction.x +=
            acceleration->direction.x * deltaTime;
        velocity->direction.y +=
            acceleration->direction.y * deltaTime;
        // Clear per-frame acceleration to avoid unbounded accumulation
        acceleration->direction = {0.0f, 0.0f};
        position->x += velocity->direction.x * deltaTime;
        position->y += velocity->direction.y * deltaTime;
    } else if (velocity) {
        position->x += velocity->direction.x *
                               velocity->magnitude * deltaTime;
        position->y += velocity->direction.y *
                               velocity->magnitude * deltaTime;
    }

    if (!vertices.empty()) {
        for (int i = 0; i < vertices.size(); i++) {
            vertices[i].x =
                verticesStable[i].x + position->x;
            vertices[i].y =
                verticesStable[i].y + position->y;
        }
    }
}