#pragma once

#include "GameObject.h"

enum class PowerUpType {
    HEAL_CORE = 0, // Restores +15 Reactor HP
    SHIELD_CORE    // Grants 6 seconds of Reactor damage immunity
};

// Collectible arena pickup that inherits from GameObject.
class PowerUp : public GameObject {
public:
    PowerUp(Vec2 startPos, PowerUpType powerUpType);
    ~PowerUp() override = default;

    void update(float dt) override;
    void render(SDL_Renderer* renderer) const override;

    PowerUpType getType() const { return type; }
    float getRemainingLife() const { return lifetime; }

private:
    PowerUpType type;
    float lifetime = 10.0f;
    float animTimer = 0.0f;
};
