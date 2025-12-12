#pragma once

#include "Entity.h"

struct Intersect {
    bool result = false;
    Vec2f position;
};

namespace Physics {
    Vec2f normalize(const Vec2f& v);


    
    Vec2f GetOverlap(Entity* a, Entity* b);
    Vec2f GetPreviousOverlap(Entity* a, Entity* b);
    bool IsInside(const Vec2f& pos, Entity* e);
    Intersect LineIntersection(const Vec2f& a, const Vec2f& b, const Vec2f& c, const Vec2f& d);
    bool EntityIntersect(const Vec2f& a, const Vec2f& b, Entity* e);
}