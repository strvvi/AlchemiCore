#include "PowerUp.h"
#include "Constants.h"
#include "RenderUtils.h"

#include <cmath>
#include <vector>

PowerUp::PowerUp(Vec2 startPos, PowerUpType powerUpType)
    : GameObject(startPos, 15.0f),
      type(powerUpType) {}

void PowerUp::update(float dt) {
    if (!alive) {
        return;
    }

    animTimer += dt;
    lifetime -= dt;
    if (lifetime <= 0.0f) {
        alive = false;
    }
}

void PowerUp::render(SDL_Renderer* renderer) const {
    if (!alive) {
        return;
    }

    // Blink rapidly during the final 2.5 seconds before disappearing
    if (lifetime < 2.5f && static_cast<int>(animTimer * 10.0f) % 2 == 0) {
        return;
    }

    const float bobOffset = std::sin(animTimer * 4.5f) * 3.0f;
    const Vec2 drawPos{pos.x, pos.y + bobOffset};
    const float pulse = 0.5f + 0.5f * std::sin(animTimer * 6.0f);

    if (type == PowerUpType::HEAL_CORE) {
        SDL_Color green = Constants::COLOR_ACID;
        RenderUtils::drawFilledCircle(renderer, drawPos, radius + 6.0f + pulse * 3.0f, green, 45);
        RenderUtils::drawFilledCircle(renderer, drawPos, radius, {18, 44, 34, 255}, 240);
        RenderUtils::drawCircleOutline(renderer, drawPos, radius, green, 255, 24);

        // White medical cross '+'
        RenderUtils::drawLineThick(renderer, {drawPos.x - 6.0f, drawPos.y}, {drawPos.x + 6.0f, drawPos.y}, 3.0f, Constants::COLOR_WHITE, 250);
        RenderUtils::drawLineThick(renderer, {drawPos.x, drawPos.y - 6.0f}, {drawPos.x, drawPos.y + 6.0f}, 3.0f, Constants::COLOR_WHITE, 250);
    } else {
        SDL_Color shieldCol = Constants::COLOR_REACTOR;
        SDL_Color gold = Constants::COLOR_ELECTRIC;
        RenderUtils::drawFilledCircle(renderer, drawPos, radius + 6.0f + pulse * 3.0f, shieldCol, 45);

        // Diamond barrier emblem
        std::vector<Vec2> diamond = {
            {drawPos.x, drawPos.y - radius},
            {drawPos.x + radius * 0.85f, drawPos.y},
            {drawPos.x, drawPos.y + radius},
            {drawPos.x - radius * 0.85f, drawPos.y}
        };
        RenderUtils::drawFilledPolygon(renderer, diamond, {20, 42, 64, 255}, 240);
        RenderUtils::drawPolygonOutline(renderer, diamond, shieldCol, 255);
        RenderUtils::drawCircleOutline(renderer, drawPos, radius * 0.45f, gold, 245, 16);
    }
}
