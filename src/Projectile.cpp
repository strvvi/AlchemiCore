#include "Projectile.h"
#include "Constants.h"
#include "CosmeticCatalog.h"
#include "RenderUtils.h"

Projectile::Projectile(Vec2 startPos, Vec2 dir, ElementType elem, float dmg, float speed, bool isEnemyProj, bool isCritShot, int customBulletSkin)
    : GameObject(startPos, isEnemyProj ? 8.0f : (isCritShot ? Constants::PROJECTILE_RADIUS + 2.5f : Constants::PROJECTILE_RADIUS)),
      element(elem),
      damage(dmg),
      lifetime(isEnemyProj ? 3.2f : Constants::PROJECTILE_LIFETIME),
      enemyOwned(isEnemyProj),
      crit(isCritShot),
      bulletSkinId(isEnemyProj ? 0 : customBulletSkin) {
    Vec2 n = dir.normalized();
    if (n.lengthSq() < 1e-4f) {
        n = {1.0f, 0.0f};
    }
    vel = n * speed;
    trail.push_back(startPos);
}

void Projectile::update(float dt) {
    if (!alive) {
        return;
    }

    trail.push_front(pos);
    if (trail.size() > 7) {
        trail.pop_back();
    }

    pos += vel * dt;
    spinAngle += dt * 360.0f;
    lifetime -= dt;

    if (lifetime <= 0.0f ||
        pos.x < -40.0f || pos.x > Constants::SCREEN_WIDTH + 40.0f ||
        pos.y < -40.0f || pos.y > Constants::SCREEN_HEIGHT + 40.0f) {
        alive = false;
    }
}

void Projectile::render(SDL_Renderer* renderer) const {
    SDL_Color col = enemyOwned ? SDL_Color{235, 65, 165, 255} : getElementColor(element);

    // Glowing trail
    for (size_t i = 0; i < trail.size(); ++i) {
        float t = 1.0f - (static_cast<float>(i) / static_cast<float>(trail.size()));
        float r = radius * (0.35f + 0.55f * t);
        Uint8 alpha = static_cast<Uint8>(130.0f * t);
        RenderUtils::drawFilledCircle(renderer, trail[i], r, col, alpha);
    }

    // Outer glow + solid core + bright center (with golden-pink ring on Critical Hits!)
    if (crit) {
        RenderUtils::drawFilledCircle(renderer, pos, radius + 7.0f, {255, 215, 65, 255}, 90);
        RenderUtils::drawCircleOutline(renderer, pos, radius + 5.0f, {255, 130, 185, 255}, 235, 16);
    }
    RenderUtils::drawFilledCircle(renderer, pos, radius + 4.0f, col, 75);
    RenderUtils::drawFilledCircle(renderer, pos, radius, col, 245);
    SDL_Color centerCol = enemyOwned ? SDL_Color{255, 220, 120, 255}
                        : (crit ? SDL_Color{255, 245, 165, 255} : Constants::COLOR_WHITE);
    RenderUtils::drawFilledCircle(renderer, pos, radius * 0.45f, centerCol, 235);
}

void Projectile::renderWithTexture(SDL_Renderer* renderer, const TextureManager& textures) const {
    if (enemyOwned || bulletSkinId <= 0) {
        render(renderer);
        return;
    }

    const BulletSkinInfo& bInfo = Cosmetics::getBulletSkinInfo(bulletSkinId);
    if (!textures.has(bInfo.spriteKey)) {
        render(renderer);
        return;
    }

    SDL_Color col = getElementColor(element);
    // Glowing elemental trail so element type stays 100% readable!
    for (size_t i = 0; i < trail.size(); ++i) {
        float t = 1.0f - (static_cast<float>(i) / static_cast<float>(trail.size()));
        float r = radius * (0.40f + 0.55f * t);
        Uint8 alpha = static_cast<Uint8>(135.0f * t);
        RenderUtils::drawFilledCircle(renderer, trail[i], r, col, alpha);
    }

    // Outer elemental halo ring (+ golden-pink ring on Critical Hits)
    if (crit) {
        RenderUtils::drawFilledCircle(renderer, pos, radius + 11.0f, {255, 215, 65, 255}, 95);
        RenderUtils::drawCircleOutline(renderer, pos, radius + 10.0f, {255, 130, 185, 255}, 240, 18);
    }
    RenderUtils::drawFilledCircle(renderer, pos, radius + 7.5f, col, 80);
    RenderUtils::drawCircleOutline(renderer, pos, radius + 6.5f, col, 225, 18);

    // Spinning custom bullet sprite!
    float sprSize = crit ? 34.0f : 28.0f;
    textures.drawSprite(renderer, bInfo.spriteKey, pos, sprSize, sprSize, static_cast<double>(spinAngle), false, 255);
}
