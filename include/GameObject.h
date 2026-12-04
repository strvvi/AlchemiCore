#pragma once

#include "Vec2.h"
#include <SDL.h>

// Abstract base class for all dynamic entities in AlchemiCore.
class GameObject {
protected:
    Vec2 pos;
    Vec2 vel;
    float radius;
    bool alive = true;

public:
    GameObject(Vec2 p, float r) : pos(p), vel{0.0f, 0.0f}, radius(r) {}
    virtual ~GameObject() = default;

    virtual void update(float dt) = 0;
    virtual void render(SDL_Renderer* renderer) const = 0;

    Vec2 getPos() const { return pos; }
    Vec2 getVel() const { return vel; }
    float getRadius() const { return radius; }
    bool isAlive() const { return alive; }
    void kill() { alive = false; }
};
