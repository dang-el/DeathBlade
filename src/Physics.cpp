#include "Physics.h"
#include <iostream>
namespace Physics {

Vec2f normalize(const Vec2f& v) {
    float length = sqrt(v.x * v.x + v.y * v.y);
    if (length != 0) {
        return Vec2f(v.x / length, v.y / length);
    }
    return Vec2f(0, 0);
}

Vec2f GetOverlap(Entity* a, Entity* b) {
    CBoundingBox& bbA = a->get<CBoundingBox>();
    CBoundingBox& bbB = b->get<CBoundingBox>();
    CTransform& transformA = a->get<CTransform>();
    CTransform& transformB = b->get<CTransform>();

    Vec2f sizeA = bbA.size;
    Vec2f sizeB = bbB.size;

    Vec2f posA = transformA.pos;
    Vec2f posB = transformB.pos;

    float halfWidthA = sizeA.x * 0.5f;
    float halfHeightA = sizeA.y * 0.5f;
    float halfWidthB = sizeB.x * 0.5f;
    float halfHeightB = sizeB.y * 0.5f;

    float leftA = posA.x - halfWidthA;
    float rightA = posA.x + halfWidthA;
    float topA = posA.y - halfHeightA;
    float bottomA = posA.y + halfHeightA;

    float leftB = posB.x - halfWidthB;
    float rightB = posB.x + halfWidthB;
    float topB = posB.y - halfHeightB;
    float bottomB = posB.y + halfHeightB;


    float overlapX = std::max(0.0f, std::min(rightA, rightB) - std::max(leftA, leftB));
    float overlapY = std::max(0.0f, std::min(bottomA, bottomB) - std::max(topA, topB));

    return Vec2f(overlapX, overlapY);
}


Vec2f GetPreviousOverlap(Entity* a, Entity* b) {
    CBoundingBox& bbA = a->get<CBoundingBox>();
    CBoundingBox& bbB = b->get<CBoundingBox>();
    CTransform& transformA = a->get<CTransform>();
    CTransform& transformB = b->get<CTransform>();
    Vec2f sizeA = bbA.size;
    Vec2f sizeB = bbB.size;

    float halfWidthA = sizeA.x * 0.5f;
    float halfHeightA = sizeA.y * 0.5f;
    float halfWidthB = sizeB.x * 0.5f;
    float halfHeightB = sizeB.y * 0.5f;

    float leftA = transformA.prevPos.x - halfWidthA;
    float rightA = transformA.prevPos.x + halfWidthA;
    float topA = transformA.prevPos.y - halfHeightA;
    float bottomA = transformA.prevPos.y + halfHeightA;

    float leftB = transformB.pos.x - halfWidthB;
    float rightB = transformB.pos.x + halfWidthB;
    float topB = transformB.pos.y - halfHeightB;
    float bottomB = transformB.pos.y + halfHeightB;

    return Vec2f(
        std::max(0.0f, std::min(rightA, rightB) - std::max(leftA, leftB)),
        std::max(0.0f, std::min(bottomA, bottomB) - std::max(topA, topB))
    );
}

bool IsInside(const Vec2f& pos, Entity* e) {
    Vec2f halfsize = e->get<CBoundingBox>().halfSize;
    Vec2f epos = e->get<CTransform>().pos;
    const float l = epos.x - halfsize.x; const float r = epos.x + halfsize.x;
    const float t = epos.y - halfsize.y; const float b = epos.y + halfsize.y;
    return (pos.x > l && pos.x < r) && (pos.y > t && pos.y < b);
}

Intersect LineIntersection(const Vec2f& a, const Vec2f& b, const Vec2f& c, const Vec2f& d) {
    Vec2f abDirection = b - a;
    Vec2f cdDirection = d - c;

    float denominator = abDirection.x * cdDirection.y - abDirection.y * cdDirection.x;
    if (denominator == 0) {
        return {false, Vec2f(0.0f, 0.0f)};
    }

    Vec2f ac = c - a;
    float abScaler = (ac.x * cdDirection.y - ac.y * cdDirection.x) / denominator;
    float cdScaler = (ac.x * abDirection.y - ac.y * abDirection.x) / denominator;

    if (abScaler >= 0 && abScaler <= 1 && cdScaler >= 0 && cdScaler <= 1) {
        Vec2f intersectionPoint = a + abDirection * abScaler;
        return {true, intersectionPoint};
    }

    return {false, Vec2f(0.0f, 0.0f)};
}

bool EntityIntersect(const Vec2f& a, const Vec2f& b, Entity* e) {
    CTransform& ct = e->get<CTransform>();
    CBoundingBox& bb = e->get<CBoundingBox>();

    Vec2f topLeft(ct.pos.x - bb.halfSize.x, ct.pos.y - bb.halfSize.y);
    Vec2f topRight(ct.pos.x + bb.halfSize.x, ct.pos.y - bb.halfSize.y);
    Vec2f bottomLeft(ct.pos.x - bb.halfSize.x, ct.pos.y + bb.halfSize.y);
    Vec2f bottomRight(ct.pos.x + bb.halfSize.x, ct.pos.y + bb.halfSize.y);

    return LineIntersection(a, b, topLeft, topRight).result ||
           LineIntersection(a, b, topRight, bottomRight).result ||
           LineIntersection(a, b, bottomRight, bottomLeft).result ||
           LineIntersection(a, b, bottomLeft, topLeft).result;
}

}
