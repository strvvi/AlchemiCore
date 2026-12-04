#pragma once

#include "GameObject.h"

class ReactorCore : public GameObject {
public:
    ReactorCore();

    void update(float dt) override;
    void render(SDL_Renderer* renderer) const override;

    void takeDamage(float amount);
    void heal(float amount);
    void activateShield(float duration);
    void setMaxHp(float newMaxHp);
    void increaseMaxHp(float delta);
    void reset();

    float getHp() const { return hp; }
    float getMaxHp() const { return maxHp; }
    bool isDestroyed() const { return hp <= 0.0f; }
    bool hasShield() const { return shieldTimer > 0.0f; }
    float getShieldTime() const { return shieldTimer; }

private:
    float hp;
    float maxHp;
    float pulseTimer = 0.0f;
    float damageFlashTimer = 0.0f;
    float shieldTimer = 0.0f;
};
