#include "ReactorCore.h"
#include "Constants.h"
#include "RenderUtils.h"

#include <algorithm>
#include <cmath>

ReactorCore::ReactorCore()
    : GameObject({Constants::CENTER_X, Constants::CENTER_Y}, Constants::REACTOR_RADIUS),
      hp(Constants::REACTOR_MAX_HP),
      maxHp(Constants::REACTOR_MAX_HP) {}

void ReactorCore::update(float dt) {
    pulseTimer += dt;
    if (damageFlashTimer > 0.0f) {
        damageFlashTimer = std::max(0.0f, damageFlashTimer - dt);
    }
    if (shieldTimer > 0.0f) {
        shieldTimer = std::max(0.0f, shieldTimer - dt);
    }
}

void ReactorCore::render(SDL_Renderer* renderer) const {
    const float hpRatio = std::clamp(hp / maxHp, 0.0f, 1.0f);
    const float pulse = 0.5f + 0.5f * std::sin(pulseTimer * 3.5f);

    SDL_Color coreColor = (damageFlashTimer > 0.0f)
        ? Constants::COLOR_DANGER
        : Constants::COLOR_REACTOR;

    // Outer ambient shield halo
    RenderUtils::drawFilledCircle(renderer, pos, radius + 16.0f + pulse * 6.0f, coreColor, 32);
    RenderUtils::drawCircleOutline(renderer, pos, radius + 12.0f + pulse * 4.0f, coreColor, 110, 40);

    // Outer reactor casing
    RenderUtils::drawFilledCircle(renderer, pos, radius, {20, 32, 48, 255}, 240);
    RenderUtils::drawCircleOutline(renderer, pos, radius, coreColor, 230, 40);

    // Inner energy fill proportional to remaining HP
    float innerRadius = std::max(4.0f, (radius - 7.0f) * hpRatio);
    RenderUtils::drawFilledCircle(renderer, pos, innerRadius, coreColor, 180);

    // Bright central nucleus
    RenderUtils::drawFilledCircle(renderer, pos, 8.0f + pulse * 2.5f, Constants::COLOR_WHITE, 220);

    // Rotating containment ring ticks
    constexpr int NUM_TICKS = 6;
    for (int i = 0; i < NUM_TICKS; ++i) {
        float angle = pulseTimer * 0.9f + static_cast<float>(i) * (6.2831853f / NUM_TICKS);
        Vec2 p1 = pos + Vec2{std::cos(angle), std::sin(angle)} * (radius - 4.0f);
        Vec2 p2 = pos + Vec2{std::cos(angle), std::sin(angle)} * (radius + 5.0f);
        RenderUtils::drawLineThick(renderer, p1, p2, 2.0f, coreColor, 210);
    }

    // Active temporary shield barrier (from SHIELD_CORE PowerUp)
    if (shieldTimer > 0.0f) {
        RenderUtils::drawFilledCircle(renderer, pos, radius + 22.0f, Constants::COLOR_ELECTRIC, 28);
        RenderUtils::drawCircleOutline(renderer, pos, radius + 20.0f + pulse * 3.0f, Constants::COLOR_ELECTRIC, 235, 48);
        RenderUtils::drawCircleOutline(renderer, pos, radius + 24.0f, Constants::COLOR_REACTOR, 180, 48);
    }
}

void ReactorCore::takeDamage(float amount) {
    if (amount <= 0.0f) {
        return;
    }
    // Shield absorbs incoming damage completely
    if (shieldTimer > 0.0f) {
        return;
    }
    hp = std::max(0.0f, hp - amount);
    damageFlashTimer = Constants::REACTOR_DAMAGE_FLASH_DURATION;
    if (hp <= 0.0f) {
        alive = false;
    }
}

void ReactorCore::activateShield(float duration) {
    if (duration > 0.0f) {
        shieldTimer = std::max(shieldTimer, duration);
    }
}

void ReactorCore::setMaxHp(float newMaxHp) {
    maxHp = std::max(10.0f, newMaxHp);
    hp = maxHp;
}

void ReactorCore::increaseMaxHp(float delta) {
    if (delta <= 0.0f) return;
    maxHp += delta;
    hp = std::min(maxHp, hp + delta);
}

void ReactorCore::heal(float amount) {
    if (amount <= 0.0f) {
        return;
    }
    hp = std::min(maxHp, hp + amount);
    if (hp > 0.0f) {
        alive = true;
    }
}

void ReactorCore::reset() {
    hp = maxHp;
    pulseTimer = 0.0f;
    damageFlashTimer = 0.0f;
    shieldTimer = 0.0f;
    alive = true;
}
