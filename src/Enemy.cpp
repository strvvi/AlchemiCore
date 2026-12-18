#include "Enemy.h"
#include "Constants.h"
#include "CosmeticCatalog.h"
#include "RenderUtils.h"
#include "TextureManager.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace {
constexpr float PI = 3.14159265358979323846f;
constexpr Vec2 REACTOR_POS{Constants::CENTER_X, Constants::CENTER_Y};
const TextureManager* g_monsterSkinTexMgr = nullptr;
uint32_t g_enabledMonsterSkinsMask = 0u;
}

void Enemy::setMonsterSkinConfig(const TextureManager* texMgr, uint32_t enabledMask) {
    g_monsterSkinTexMgr = texMgr;
    g_enabledMonsterSkinsMask = enabledMask;
}

Enemy::Enemy(Vec2 startPos, float r, float maxHpVal, float spd, float contactDmg, int scoreVal, int goldVal)
    : GameObject(startPos, r),
      hp(maxHpVal),
      maxHp(maxHpVal),
      speed(spd),
      contactDamage(contactDmg),
      scoreValue(scoreVal),
      goldValue(goldVal) {}

void Enemy::updateCommonTimers(float dt) {
    animTimer += dt;

    if (statusTimer > 0.0f) {
        statusTimer -= dt;
        if (statusTimer <= 0.0f) {
            statusTimer = 0.0f;
            attachedElement = ElementType::NONE;
        }
    }

    if (slowTimer > 0.0f) {
        slowTimer = std::max(0.0f, slowTimer - dt);
    }

    if (vulnerableTimer > 0.0f) {
        vulnerableTimer = std::max(0.0f, vulnerableTimer - dt);
    }

    if (frenzyBuffTimer > 0.0f) {
        frenzyBuffTimer = std::max(0.0f, frenzyBuffTimer - dt);
    }

    if (corrosionTimer > 0.0f) {
        corrosionTimer = std::max(0.0f, corrosionTimer - dt);
        // Corrosive DoT: 14 dmg/sec (reaction damage so it bypasses Tank armor)
        takeDamage(14.0f * dt, true);
    }

    if (hitFlashTimer > 0.0f) {
        hitFlashTimer = std::max(0.0f, hitFlashTimer - dt);
    }

    if (recentReactionTimer > 0.0f) {
        recentReactionTimer = std::max(0.0f, recentReactionTimer - dt);
    }

    if (knockbackVel.lengthSq() > 1.0f) {
        float damping = std::exp(-6.5f * dt);
        knockbackVel *= damping;
    } else {
        knockbackVel = {0.0f, 0.0f};
    }
}

float Enemy::getEffectiveSpeed() const {
    float spd = (slowTimer > 0.0f) ? (speed * Constants::STEAM_SLOW_FACTOR) : speed;
    if (frenzyBuffTimer > 0.0f) spd *= 1.35f;
    return spd;
}

void Enemy::update(float dt) {
    if (!alive) {
        return;
    }
    updateCommonTimers(dt);
    if (!alive) {
        return;
    }
    Vec2 toCore = (REACTOR_POS - pos).normalized();
    vel = toCore * getEffectiveSpeed() + knockbackVel;
    pos += vel * dt;
}

void Enemy::render(SDL_Renderer* renderer) const {
    RenderUtils::drawFilledCircle(renderer, pos, radius, {180, 90, 200, 255}, 240);
    renderStatusOverlays(renderer);
}

bool Enemy::renderMonsterSkinOverride(SDL_Renderer* renderer) const {
    if (!g_monsterSkinTexMgr || g_enabledMonsterSkinsMask == 0u) return false;
    int skinId = Cosmetics::getMonsterSkinIdForEnemyType(getTypeName());
    if (skinId < 0 || (g_enabledMonsterSkinsMask & (1u << skinId)) == 0u) return false;
    const auto& info = Cosmetics::getMonsterSkinInfo(skinId);
    if (!g_monsterSkinTexMgr->get(info.spriteKey)) return false;

    // Ground shadow
    RenderUtils::drawFilledCircle(renderer, {pos.x, pos.y + radius * 0.72f}, radius * 0.78f, {20, 25, 35, 255}, 85);

    // Subtle bouncy walk animation + gentle tilt
    float bob = std::sin(animTimer * 7.5f) * (isBoss() ? 4.0f : 2.5f);
    double tiltDeg = std::sin(animTimer * 6.0f) * (isBoss() ? 3.5 : 6.0);
    float drawSize = radius * (isBoss() ? 2.45f : 2.55f);
    bool flipH = (vel.x < -8.0f);

    g_monsterSkinTexMgr->drawSprite(renderer, info.spriteKey,
                                    {pos.x, pos.y + bob}, drawSize, drawSize,
                                    tiltDeg, flipH, 255);

    // Hit-flash ring & Boss enraged ring
    if (hitFlashTimer > 0.0f) {
        RenderUtils::drawFilledCircle(renderer, {pos.x, pos.y + bob}, radius * 0.92f, Constants::COLOR_WHITE, 125);
    }
    if (isBoss() && isEnraged()) {
        RenderUtils::drawCircleOutline(renderer, {pos.x, pos.y + bob}, radius + 9.0f, Constants::COLOR_DANGER, 230, 28);
    }

    renderStatusOverlays(renderer);
    return true;
}

void Enemy::renderStatusOverlays(SDL_Renderer* renderer) const {
    // Steam / Electrolysis slow ring
    if (slowTimer > 0.0f) {
        RenderUtils::drawCircleOutline(renderer, pos, radius + 7.0f, {175, 225, 255, 255}, 180, 24);
    }

    // Vulnerability debuff aura (+30% damage taken)
    if (vulnerableTimer > 0.0f) {
        RenderUtils::drawCircleOutline(renderer, pos, radius + 10.0f, {220, 120, 255, 255}, 185, 16);
    }

    // BufferSlime Frenzy aura (+35% speed, 25% DR)
    if (frenzyBuffTimer > 0.0f) {
        RenderUtils::drawCircleOutline(renderer, pos, radius + 8.0f, Constants::COLOR_DANGER, 225, 20);
    }

    // Corrosion acid bubbles
    if (corrosionTimer > 0.0f) {
        for (int i = 0; i < 3; ++i) {
            float a = animTimer * 3.5f + static_cast<float>(i) * 2.094f;
            Vec2 bp = pos + Vec2{std::cos(a), std::sin(a)} * (radius * 0.85f);
            RenderUtils::drawFilledCircle(renderer, bp, 3.0f, Constants::COLOR_ACID, 220);
        }
    }

    // Elemental attachment aura + mini badge above enemy
    if (attachedElement != ElementType::NONE) {
        SDL_Color elemCol = getElementColor(attachedElement);
        RenderUtils::drawCircleOutline(renderer, pos, radius + 4.0f, elemCol, 220, 24);
        Vec2 badgePos{pos.x, pos.y - radius - 12.0f};
        RenderUtils::drawFilledCircle(renderer, badgePos, 5.5f, elemCol, 245);
        RenderUtils::drawCircleOutline(renderer, badgePos, 6.5f, Constants::COLOR_WHITE, 200, 12);
    }

    // Mini HP bar for damaged non-boss enemies
    if (!isBoss() && hp < maxHp) {
        float barW = std::max(24.0f, radius * 2.0f);
        float barH = 4.0f;
        float ratio = std::clamp(hp / maxHp, 0.0f, 1.0f);
        SDL_Rect bg{
            static_cast<int>(pos.x - barW * 0.5f),
            static_cast<int>(pos.y + radius + 5.0f),
            static_cast<int>(barW),
            static_cast<int>(barH)
        };
        SDL_Rect fg = bg;
        fg.w = static_cast<int>(barW * ratio);

        SDL_SetRenderDrawColor(renderer, 20, 24, 34, 210);
        SDL_RenderFillRect(renderer, &bg);
        SDL_SetRenderDrawColor(renderer, 240, 85, 85, 235);
        SDL_RenderFillRect(renderer, &fg);
    }
}

bool Enemy::takeDamage(float amount, bool isReactionDamage) {
    if (!alive || amount <= 0.0f) {
        return false;
    }
    float mult = (vulnerableTimer > 0.0f) ? 1.30f : 1.0f;
    if (frenzyBuffTimer > 0.0f) mult *= 0.75f;
    hp -= amount * mult;
    hitFlashTimer = 0.09f;
    if (isReactionDamage) {
        recentReactionTimer = 0.5f;
    }
    if (hp <= 0.0f) {
        hp = 0.0f;
        alive = false;
        return true;
    }
    return false;
}

void Enemy::heal(float amount) {
    if (alive && amount > 0.0f) {
        hp = std::min(maxHp, hp + amount);
    }
}

void Enemy::applyElement(ElementType elem) {
    if (elem != ElementType::NONE) {
        attachedElement = elem;
        statusTimer = Constants::STATUS_DURATION;
    }
}

void Enemy::clearElement() {
    attachedElement = ElementType::NONE;
    statusTimer = 0.0f;
}

void Enemy::applySlow(float duration) {
    slowTimer = std::max(slowTimer, duration);
}

void Enemy::applyCorrosion(float duration) {
    corrosionTimer = std::max(corrosionTimer, duration);
}

void Enemy::applyVulnerable(float duration) {
    vulnerableTimer = std::max(vulnerableTimer, duration);
}

void Enemy::applyKnockback(Vec2 impulse) {
    if (isBoss()) {
        // Bosses have high knockback tenacity (80% resistance) and capped knockback velocity
        knockbackVel += impulse * 0.20f;
        float lenSq = knockbackVel.lengthSq();
        constexpr float MAX_BOSS_KB = 140.0f;
        if (lenSq > MAX_BOSS_KB * MAX_BOSS_KB) {
            knockbackVel = knockbackVel * (MAX_BOSS_KB / std::sqrt(lenSq));
        }
        return;
    }
    knockbackVel += impulse;
}

void Enemy::markReactionHit() {
    recentReactionTimer = 0.5f;
}

// ============================================================================
// FastSlime
// ============================================================================

FastSlime::FastSlime(Vec2 startPos)
    : Enemy(startPos, 14.0f, 32.0f, 76.0f, 9.0f, 100, 6),
      weavePhase((startPos.x + startPos.y) * 0.02f) {}

void FastSlime::update(float dt) {
    if (!alive) {
        return;
    }
    updateCommonTimers(dt);
    if (!alive) {
        return;
    }

    Vec2 toCore = (REACTOR_POS - pos).normalized();
    Vec2 perp{-toCore.y, toCore.x};
    float weave = std::sin(animTimer * 5.0f + weavePhase) * 0.32f;

    Vec2 moveDir = (toCore + perp * weave).normalized();
    vel = moveDir * getEffectiveSpeed() + knockbackVel;
    pos += vel * dt;
}

void FastSlime::render(SDL_Renderer* renderer) const {
    Vec2 dir = (REACTOR_POS - pos).normalized();
    if (dir.lengthSq() < 1e-4f) {
        dir = {1.0f, 0.0f};
    }
    Vec2 perp{-dir.y, dir.x};

    std::vector<Vec2> tri = {
        pos + dir * (radius * 1.25f),
        pos - dir * (radius * 0.9f) + perp * (radius * 0.95f),
        pos - dir * (radius * 0.9f) - perp * (radius * 0.95f)
    };

    SDL_Color fill = (hitFlashTimer > 0.0f) ? Constants::COLOR_WHITE : SDL_Color{155, 95, 240, 255};
    SDL_Color edge = {100, 230, 255, 255};

    RenderUtils::drawFilledPolygon(renderer, tri, fill, 235);
    RenderUtils::drawPolygonOutline(renderer, tri, edge, 245);
    renderStatusOverlays(renderer);
}

// ============================================================================
// TankSlime
// ============================================================================

TankSlime::TankSlime(Vec2 startPos)
    : Enemy(startPos, 26.0f, 140.0f, 40.0f, 20.0f, 250, 8) {}

void TankSlime::update(float dt) {
    Enemy::update(dt);
}

bool TankSlime::takeDamage(float amount, bool isReactionDamage) {
    float finalDmg = isReactionDamage ? amount : (amount * 0.80f);
    return Enemy::takeDamage(finalDmg, isReactionDamage);
}

void TankSlime::render(SDL_Renderer* renderer) const {
    std::vector<Vec2> hex;
    hex.reserve(6);
    float rot = animTimer * 0.45f;
    for (int i = 0; i < 6; ++i) {
        float a = rot + static_cast<float>(i) * (PI / 3.0f);
        hex.push_back(pos + Vec2{std::cos(a), std::sin(a)} * radius);
    }

    SDL_Color fill = (hitFlashTimer > 0.0f) ? Constants::COLOR_WHITE : SDL_Color{78, 92, 118, 255};
    SDL_Color armor = {190, 205, 225, 255};

    RenderUtils::drawFilledPolygon(renderer, hex, fill, 245);
    RenderUtils::drawPolygonOutline(renderer, hex, armor, 255);
    RenderUtils::drawFilledCircle(renderer, pos, radius * 0.45f, {220, 120, 90, 255}, 210);
    renderStatusOverlays(renderer);
}

// ============================================================================
// SplitSlime
// ============================================================================

SplitSlime::SplitSlime(Vec2 startPos, MinionSpawnCallback spawnCb)
    : Enemy(startPos, 20.0f, 64.0f, 56.0f, 13.0f, 160, 8),
      splitCallback(std::move(spawnCb)) {}

void SplitSlime::update(float dt) {
    Enemy::update(dt);
}

bool SplitSlime::takeDamage(float amount, bool isReactionDamage) {
    bool killed = Enemy::takeDamage(amount, isReactionDamage);
    if (killed && !hasSplit && splitCallback) {
        hasSplit = true;
        Vec2 perp{18.0f, -14.0f};
        float hpScale = std::max(1.0f, maxHp / 64.0f);
        float spdScale = std::max(0.85f, speed / 56.0f);
        auto c1 = std::make_unique<FastSlime>(pos + perp);
        auto c2 = std::make_unique<FastSlime>(pos - perp);
        c1->scaleStats(hpScale, damageScale, spdScale, goldScale);
        c2->scaleStats(hpScale, damageScale, spdScale, goldScale);
        splitCallback(std::move(c1));
        splitCallback(std::move(c2));
    }
    return killed;
}

void SplitSlime::render(SDL_Renderer* renderer) const {
    float wobble = std::sin(animTimer * 6.0f) * 3.0f;
    SDL_Color fill = (hitFlashTimer > 0.0f) ? Constants::COLOR_WHITE : SDL_Color{58, 195, 160, 255};
    SDL_Color core = {160, 255, 190, 255};

    // Twin-lobed cell visuals hinting that it splits on death
    RenderUtils::drawFilledCircle(renderer, {pos.x - 6.0f - wobble * 0.4f, pos.y}, radius * 0.72f, fill, 235);
    RenderUtils::drawFilledCircle(renderer, {pos.x + 6.0f + wobble * 0.4f, pos.y}, radius * 0.72f, fill, 235);
    RenderUtils::drawCircleOutline(renderer, pos, radius, core, 235, 24);
    RenderUtils::drawFilledCircle(renderer, {pos.x - 6.0f, pos.y}, 4.0f, Constants::COLOR_WHITE, 210);
    RenderUtils::drawFilledCircle(renderer, {pos.x + 6.0f, pos.y}, 4.0f, Constants::COLOR_WHITE, 210);
    renderStatusOverlays(renderer);
}

// ============================================================================
// SpitterSlime
// ============================================================================

SpitterSlime::SpitterSlime(Vec2 startPos, ProjectileSpawnCallback projCb)
    : Enemy(startPos, 18.0f, 56.0f, 52.0f, 11.0f, 180, 8),
      projectileCallback(std::move(projCb)),
      orbitSign((startPos.x < Constants::CENTER_X) ? 1.0f : -1.0f) {}

void SpitterSlime::update(float dt) {
    if (!alive) {
        return;
    }
    updateCommonTimers(dt);
    if (!alive) {
        return;
    }

    Vec2 toCore = REACTOR_POS - pos;
    float dist = toCore.length();
    Vec2 dir = toCore.normalized();
    Vec2 tangent{-dir.y * orbitSign, dir.x * orbitSign};

    if (dist > 260.0f) {
        vel = dir * getEffectiveSpeed() + knockbackVel;
    } else {
        // Orbit around reactor at mid-range while spitting acid
        vel = tangent * (getEffectiveSpeed() * 0.65f) + knockbackVel;
    }
    pos += vel * dt;

    fireTimer -= dt;
    if (fireTimer <= 0.0f && dist < 440.0f) {
        fireTimer = 2.6f;
        if (projectileCallback) {
            projectileCallback(std::make_unique<Projectile>(
                pos + dir * (radius + 6.0f), dir, ElementType::ACID, 8.0f * damageScale, 235.0f, true));
        }
    }
}

void SpitterSlime::render(SDL_Renderer* renderer) const {
    Vec2 dir = (REACTOR_POS - pos).normalized();
    std::vector<Vec2> diamond = {
        pos + dir * (radius * 1.25f),
        pos + Vec2{-dir.y, dir.x} * (radius * 0.9f),
        pos - dir * (radius * 1.0f),
        pos + Vec2{dir.y, -dir.x} * (radius * 0.9f)
    };

    SDL_Color fill = (hitFlashTimer > 0.0f) ? Constants::COLOR_WHITE : SDL_Color{215, 70, 155, 255};
    SDL_Color rim = {255, 190, 90, 255};

    RenderUtils::drawFilledPolygon(renderer, diamond, fill, 240);
    RenderUtils::drawPolygonOutline(renderer, diamond, rim, 250);
    RenderUtils::drawFilledCircle(renderer, pos + dir * (radius * 0.6f), 4.5f, Constants::COLOR_ACID, 245);
    renderStatusOverlays(renderer);
}

// ============================================================================
// ShieldSlime (70% non-reaction DR until shattered by ANY Elemental Reaction!)
// ============================================================================

ShieldSlime::ShieldSlime(Vec2 startPos)
    : Enemy(startPos, 22.0f, 88.0f, 48.0f, 16.0f, 210, 8) {}

void ShieldSlime::update(float dt) {
    Enemy::update(dt);
}

bool ShieldSlime::takeDamage(float amount, bool isReactionDamage) {
    if (shieldActive) {
        if (isReactionDamage) {
            shieldActive = false;
            return Enemy::takeDamage(amount, true);
        }
        return Enemy::takeDamage(amount * 0.30f, false);
    }
    return Enemy::takeDamage(amount, isReactionDamage);
}

void ShieldSlime::render(SDL_Renderer* renderer) const {
    SDL_Color fill = (hitFlashTimer > 0.0f) ? Constants::COLOR_WHITE : SDL_Color{45, 130, 205, 255};
    RenderUtils::drawFilledCircle(renderer, pos, radius * 0.85f, fill, 240);
    RenderUtils::drawCircleOutline(renderer, pos, radius * 0.85f, Constants::COLOR_WHITE, 220, 24);

    if (shieldActive) {
        float pulse = 0.5f + 0.5f * std::sin(animTimer * 5.0f);
        RenderUtils::drawFilledCircle(renderer, pos, radius + 5.0f, Constants::COLOR_REACTOR, static_cast<Uint8>(48 + pulse * 36));
        RenderUtils::drawCircleOutline(renderer, pos, radius + 5.0f, Constants::COLOR_REACTOR, 245, 28);
        for (int i = 0; i < 4; ++i) {
            float a = animTimer * 2.2f + static_cast<float>(i) * (PI * 0.5f);
            Vec2 node = pos + Vec2{std::cos(a), std::sin(a)} * (radius + 5.0f);
            RenderUtils::drawFilledCircle(renderer, node, 3.5f, Constants::COLOR_WHITE, 245);
        }
    }
    renderStatusOverlays(renderer);
}

// ============================================================================
// HealerSlime (Mid-range priest healing nearby allies & Boss!)
// ============================================================================

HealerSlime::HealerSlime(Vec2 startPos, AreaHealCallback healCb)
    : Enemy(startPos, 19.0f, 70.0f, 50.0f, 11.0f, 220, 8),
      healCallback(std::move(healCb)),
      orbitSign((startPos.y < Constants::CENTER_Y) ? 1.0f : -1.0f) {}

void HealerSlime::update(float dt) {
    if (!alive) return;
    updateCommonTimers(dt);
    if (!alive) return;

    Vec2 toCore = REACTOR_POS - pos;
    float dist = toCore.length();
    Vec2 dir = toCore.normalized();
    Vec2 tangent{-dir.y * orbitSign, dir.x * orbitSign};

    if (dist > 280.0f) {
        vel = dir * getEffectiveSpeed() + knockbackVel;
    } else {
        vel = tangent * (getEffectiveSpeed() * 0.70f) + knockbackVel;
    }
    pos += vel * dt;

    healTimer -= dt;
    if (healTimer <= 0.0f) {
        healTimer = 2.8f;
        if (healCallback) {
            healCallback(pos, 195.0f, 24.0f * damageScale);
        }
    }
}

void HealerSlime::render(SDL_Renderer* renderer) const {
    float pulse = 0.5f + 0.5f * std::sin(animTimer * 4.5f);
    SDL_Color fill = (hitFlashTimer > 0.0f) ? Constants::COLOR_WHITE : SDL_Color{42, 195, 110, 255};
    SDL_Color halo = {150, 255, 185, 255};

    RenderUtils::drawCircleOutline(renderer, pos, radius + 6.0f + pulse * 4.0f, halo, 120, 24);
    RenderUtils::drawFilledCircle(renderer, pos, radius, fill, 240);
    RenderUtils::drawCircleOutline(renderer, pos, radius, halo, 245, 24);

    // Emerald healing cross emblem
    SDL_SetRenderDrawColor(renderer, 240, 255, 245, 245);
    SDL_Rect hBar{static_cast<int>(pos.x - 8.0f), static_cast<int>(pos.y - 2.5f), 16, 5};
    SDL_Rect vBar{static_cast<int>(pos.x - 2.5f), static_cast<int>(pos.y - 8.0f), 5, 16};
    SDL_RenderFillRect(renderer, &hBar);
    SDL_RenderFillRect(renderer, &vBar);

    renderStatusOverlays(renderer);
}

// ============================================================================
// DasherSlime (Telegraphs electric flash, then high-speed lunges!)
// ============================================================================

DasherSlime::DasherSlime(Vec2 startPos, TargetQueryCallback targetCb)
    : Enemy(startPos, 16.0f, 58.0f, 66.0f, 18.0f, 190, 8),
      targetCallback(std::move(targetCb)) {}

void DasherSlime::update(float dt) {
    if (!alive) return;
    updateCommonTimers(dt);
    if (!alive) return;

    if (windupTimer > 0.0f) {
        windupTimer -= dt;
        pos += knockbackVel * dt;
        if (windupTimer <= 0.0f) {
            dashTimer = 0.42f;
        }
        return;
    }

    if (dashTimer > 0.0f) {
        dashTimer -= dt;
        vel = dashDir * (getEffectiveSpeed() * 4.2f) + knockbackVel;
        pos += vel * dt;
        return;
    }

    Vec2 goal = REACTOR_POS;
    if (targetCallback) {
        Vec2 pPos = targetCallback();
        if (Vec2::distSq(pos, pPos) < Vec2::distSq(pos, REACTOR_POS)) {
            goal = pPos;
        }
    }

    Vec2 toGoal = goal - pos;
    float dist = toGoal.length();
    Vec2 dir = (dist > 1e-3f) ? (toGoal * (1.0f / dist)) : Vec2{1.0f, 0.0f};

    dashCooldown -= dt;
    if (dashCooldown <= 0.0f && dist < 380.0f) {
        dashCooldown = 3.1f;
        windupTimer = 0.55f;
        dashDir = dir;
        vel = {0.0f, 0.0f};
        return;
    }

    vel = dir * getEffectiveSpeed() + knockbackVel;
    pos += vel * dt;
}

void DasherSlime::render(SDL_Renderer* renderer) const {
    Vec2 dir = (dashTimer > 0.0f || windupTimer > 0.0f) ? dashDir : (REACTOR_POS - pos).normalized();
    if (dir.lengthSq() < 1e-4f) dir = {1.0f, 0.0f};
    Vec2 perp{-dir.y, dir.x};

    std::vector<Vec2> spear = {
        pos + dir * (radius * 1.45f),
        pos - dir * (radius * 0.75f) + perp * (radius * 0.90f),
        pos - dir * (radius * 0.35f),
        pos - dir * (radius * 0.75f) - perp * (radius * 0.90f)
    };

    bool telegraph = (windupTimer > 0.0f);
    SDL_Color fill = (hitFlashTimer > 0.0f)
        ? Constants::COLOR_WHITE
        : (telegraph ? Constants::COLOR_ELECTRIC : SDL_Color{245, 155, 35, 255});

    if (telegraph) {
        RenderUtils::drawCircleOutline(renderer, pos, radius + 9.0f, Constants::COLOR_ELECTRIC, 240, 20);
        RenderUtils::drawLineThick(renderer, pos, pos + dashDir * 125.0f, 2.0f, Constants::COLOR_DANGER, 150);
    } else if (dashTimer > 0.0f) {
        RenderUtils::drawFilledCircle(renderer, pos - dashDir * 14.0f, radius * 0.65f, Constants::COLOR_ELECTRIC, 120);
    }

    RenderUtils::drawFilledPolygon(renderer, spear, fill, 245);
    RenderUtils::drawPolygonOutline(renderer, spear, Constants::COLOR_WHITE, 235);
    renderStatusOverlays(renderer);
}

// ============================================================================
// ElementalWardSlime (Counter-element / Reaction required for full dmg & KB!)
// ============================================================================

ElementType ElementalWardSlime::counterFor(ElementType ward) {
    switch (ward) {
        case ElementType::FIRE:     return ElementType::WATER;
        case ElementType::WATER:    return ElementType::ELECTRIC;
        case ElementType::ELECTRIC: return ElementType::ACID;
        case ElementType::ACID:
        default:                    return ElementType::FIRE;
    }
}

ElementalWardSlime::ElementalWardSlime(Vec2 startPos, ElementType wardElem)
    : Enemy(startPos, 21.0f, 94.0f, 52.0f, 16.0f, 230, 8),
      wardElement(wardElem == ElementType::NONE ? ElementType::FIRE : wardElem),
      weaknessElement(counterFor(wardElement)) {}

void ElementalWardSlime::update(float dt) {
    Enemy::update(dt);
}

bool ElementalWardSlime::canBeKnockedBackBy(ElementType incomingElem, bool isReactionDamage) const {
    return isReactionDamage || (incomingElem == weaknessElement);
}

bool ElementalWardSlime::takeElementalDamage(float amount, ElementType incomingElem, bool isReactionDamage) {
    bool effective = isReactionDamage || (incomingElem == weaknessElement);
    float finalDmg = effective ? amount : (amount * 0.10f);
    return Enemy::takeDamage(finalDmg, isReactionDamage);
}

void ElementalWardSlime::render(SDL_Renderer* renderer) const {
    SDL_Color wardCol = getElementColor(wardElement);
    SDL_Color weakCol = getElementColor(weaknessElement);
    SDL_Color fill = (hitFlashTimer > 0.0f) ? Constants::COLOR_WHITE : wardCol;

    // Armored diamond-octagon elemental shell
    std::vector<Vec2> poly;
    poly.reserve(8);
    float rot = animTimer * 0.6f;
    for (int i = 0; i < 8; ++i) {
        float a = rot + static_cast<float>(i) * (PI / 4.0f);
        float r = radius * ((i % 2 == 0) ? 1.05f : 0.88f);
        poly.push_back(pos + Vec2{std::cos(a), std::sin(a)} * r);
    }
    RenderUtils::drawFilledPolygon(renderer, poly, fill, 235);
    RenderUtils::drawPolygonOutline(renderer, poly, Constants::COLOR_WHITE, 240);

    // Inner weakness core dot (color of the element that counters this slime!)
    RenderUtils::drawFilledCircle(renderer, pos, 7.5f, {14, 18, 28, 255}, 240);
    RenderUtils::drawFilledCircle(renderer, pos, 5.2f, weakCol, 255);
    RenderUtils::drawCircleOutline(renderer, pos, radius + 5.0f, wardCol, 180, 24);
    renderStatusOverlays(renderer);
}

// ============================================================================
// VoidRift (420 Base HP, spawns 2 minions IMMEDIATELY on arrival, then every 6s!)
// ============================================================================

VoidRift::VoidRift(Vec2 startPos, MinionSpawnCallback spawnCb)
    : Enemy(startPos, 28.0f, 420.0f, 0.0f, 0.0f, 350, 15),
      minionCallback(std::move(spawnCb)) {}

void VoidRift::spawnPortalWave() {
    ++waveCount;
    if (!minionCallback) return;
    float hpScale = std::max(1.0f, maxHp / 420.0f);
    Vec2 off1{24.0f, -18.0f};
    Vec2 off2{-24.0f, 18.0f};

    auto m1 = std::make_unique<FastSlime>(pos + off1);
    m1->scaleStats(hpScale, damageScale, 1.0f, goldScale);
    minionCallback(std::move(m1));

    std::unique_ptr<Enemy> m2;
    if (waveCount % 2 == 0) {
        m2 = std::make_unique<ShieldSlime>(pos + off2);
    } else {
        m2 = std::make_unique<FastSlime>(pos + off2);
    }
    m2->scaleStats(hpScale, damageScale, 1.0f, goldScale);
    minionCallback(std::move(m2));
}

void VoidRift::update(float dt) {
    if (!alive) return;
    updateCommonTimers(dt);
    if (!alive) return;

    // Stationary portal (immune to knockback)
    knockbackVel = {0.0f, 0.0f};
    vel = {0.0f, 0.0f};

    // Spawn first wave of 2 minions immediately as the rift appears!
    if (!initialWaveSpawned) {
        initialWaveSpawned = true;
        spawnPortalWave();
    }

    if (emergeTimer > 0.0f) {
        emergeTimer = std::max(0.0f, emergeTimer - dt);
    }

    spawnTimer -= dt;
    if (spawnTimer <= 0.0f) {
        spawnTimer = 6.0f;
        spawnPortalWave();
    }
}

void VoidRift::render(SDL_Renderer* renderer) const {
    float emergeProg = 1.0f - std::clamp(emergeTimer / 2.2f, 0.0f, 1.0f);
    float visR = 8.0f + (radius - 8.0f) * emergeProg;
    float pulse = 0.5f + 0.5f * std::sin(animTimer * 6.0f);

    SDL_Color outerCol = (hitFlashTimer > 0.0f) ? Constants::COLOR_WHITE : SDL_Color{165, 70, 255, 255};
    SDL_Color coreCol  = {18, 8, 34, 255};

    // Emerging telegraph outer ring
    if (emergeTimer > 0.0f) {
        RenderUtils::drawCircleOutline(renderer, pos, radius + 14.0f * (1.0f - emergeProg), {210, 120, 255, 255}, 200, 28);
    }

    // Swirling black-hole vortex layers
    RenderUtils::drawFilledCircle(renderer, pos, visR + 9.0f + pulse * 4.0f, outerCol, 65);
    RenderUtils::drawCircleOutline(renderer, pos, visR + 4.0f, {220, 145, 255, 255}, 235, 32);
    RenderUtils::drawFilledCircle(renderer, pos, visR, coreCol, 248);

    // Rotating void accretion arcs
    for (int i = 0; i < 4; ++i) {
        float a = animTimer * 3.2f + static_cast<float>(i) * (PI * 0.5f);
        Vec2 p1 = pos + Vec2{std::cos(a), std::sin(a)} * (visR * 0.55f);
        Vec2 p2 = pos + Vec2{std::cos(a + 0.55f), std::sin(a + 0.55f)} * (visR * 1.05f);
        RenderUtils::drawLineThick(renderer, p1, p2, 2.5f, outerCol, 225);
    }
    renderStatusOverlays(renderer);
}

// ============================================================================
// 6 Classic Roguelike Archetype Enemies (Ch.3 ~ Ch.8+)
// ============================================================================

BomberSlime::BomberSlime(Vec2 startPos, HazardSpawnCallback hazardCb)
    : Enemy(startPos, 18.0f, 62.0f, 62.0f, 16.0f, 200, 8),
      hazardCallback(std::move(hazardCb)) {}

void BomberSlime::update(float dt) {
    Enemy::update(dt);
    if (!alive) return;
    if (!hasDroppedBomb && Vec2::dist(pos, REACTOR_POS) < 125.0f) {
        hasDroppedBomb = true;
        if (hazardCallback) hazardCallback(pos, 72.0f, 1.05f, 22.0f * damageScale);
    }
}

bool BomberSlime::takeDamage(float amount, bool isReactionDamage) {
    bool killed = Enemy::takeDamage(amount, isReactionDamage);
    if (killed && !hasDroppedBomb && hazardCallback) {
        hasDroppedBomb = true;
        hazardCallback(pos, 68.0f, 0.95f, 20.0f * damageScale);
    }
    return killed;
}

void BomberSlime::render(SDL_Renderer* renderer) const {
    float blink = 0.5f + 0.5f * std::sin(animTimer * 12.0f);
    SDL_Color fill = (hitFlashTimer > 0.0f) ? Constants::COLOR_WHITE
                                            : SDL_Color{static_cast<Uint8>(210 + blink * 45), 55, 35, 255};
    RenderUtils::drawFilledCircle(renderer, pos, radius, fill, 245);
    RenderUtils::drawCircleOutline(renderer, pos, radius + 3.0f, Constants::COLOR_ELECTRIC, 230, 20);
    RenderUtils::drawFilledCircle(renderer, pos, 6.0f, Constants::COLOR_ELECTRIC, 245);
    renderStatusOverlays(renderer);
}

SniperSlime::SniperSlime(Vec2 startPos, ProjectileSpawnCallback projCb, TargetQueryCallback playerPosCb)
    : Enemy(startPos, 17.0f, 58.0f, 46.0f, 10.0f, 220, 8),
      projectileCallback(std::move(projCb)),
      playerPosCallback(std::move(playerPosCb)) {}

void SniperSlime::update(float dt) {
    if (!alive) return;
    updateCommonTimers(dt);
    if (!alive) return;

    Vec2 target = playerPosCallback ? playerPosCallback() : REACTOR_POS;
    Vec2 toCore = REACTOR_POS - pos;
    float distCore = toCore.length();

    if (aimLockTimer > 0.0f) {
        aimLockTimer -= dt;
        pos += knockbackVel * dt;
        if (aimLockTimer <= 0.0f && projectileCallback) {
            projectileCallback(std::make_unique<Projectile>(
                pos + lockedDir * (radius + 6.0f), lockedDir, ElementType::WATER, 12.0f * damageScale, 420.0f, true));
        }
        return;
    }

    if (distCore > 330.0f) {
        vel = toCore.normalized() * getEffectiveSpeed() + knockbackVel;
    } else {
        vel = knockbackVel;
    }
    pos += vel * dt;

    shotCooldown -= dt;
    if (shotCooldown <= 0.0f) {
        shotCooldown = 3.2f;
        aimLockTimer = 0.85f;
        lockedDir = (target - pos).normalized();
        if (lockedDir.lengthSq() < 1e-4f) lockedDir = {1.0f, 0.0f};
    }
}

void SniperSlime::render(SDL_Renderer* renderer) const {
    if (aimLockTimer > 0.0f) {
        RenderUtils::drawLineThick(renderer, pos, pos + lockedDir * 480.0f, 2.0f, Constants::COLOR_DANGER, 185);
    }
    SDL_Color fill = (hitFlashTimer > 0.0f) ? Constants::COLOR_WHITE : SDL_Color{65, 195, 255, 255};
    RenderUtils::drawFilledCircle(renderer, pos, radius, fill, 240);
    RenderUtils::drawCircleOutline(renderer, pos, radius + 3.0f, Constants::COLOR_WHITE, 235, 18);
    RenderUtils::drawFilledCircle(renderer, pos + lockedDir * 8.0f, 4.5f, Constants::COLOR_DANGER, 245);
    renderStatusOverlays(renderer);
}

GravitySlime::GravitySlime(Vec2 startPos, GravityPullCallback pullCb)
    : Enemy(startPos, 23.0f, 115.0f, 42.0f, 14.0f, 250, 8),
      pullCallback(std::move(pullCb)) {}

void GravitySlime::update(float dt) {
    Enemy::update(dt);
    if (!alive) return;
    pulseCycle += dt;
    if (pullCallback && std::fmod(pulseCycle, 3.4f) < 1.3f) {
        pullCallback(pos, 230.0f, 145.0f * dt);
    }
}

void GravitySlime::render(SDL_Renderer* renderer) const {
    bool pulling = std::fmod(pulseCycle, 3.4f) < 1.3f;
    if (pulling) {
        float shrink = 1.0f - std::fmod(animTimer * 2.2f, 1.0f);
        RenderUtils::drawCircleOutline(renderer, pos, 40.0f + 190.0f * shrink, {185, 85, 255, 255}, 145, 32);
    }
    SDL_Color fill = (hitFlashTimer > 0.0f) ? Constants::COLOR_WHITE : SDL_Color{120, 45, 200, 255};
    RenderUtils::drawFilledCircle(renderer, pos, radius, fill, 245);
    RenderUtils::drawCircleOutline(renderer, pos, radius + 4.0f, {220, 140, 255, 255}, 240, 24);
    RenderUtils::drawFilledCircle(renderer, pos, 7.0f, {25, 10, 45, 255}, 250);
    renderStatusOverlays(renderer);
}

TrailSlime::TrailSlime(Vec2 startPos, HazardSpawnCallback hazardCb)
    : Enemy(startPos, 17.0f, 76.0f, 58.0f, 13.0f, 210, 8),
      hazardCallback(std::move(hazardCb)) {}

void TrailSlime::update(float dt) {
    Enemy::update(dt);
    if (!alive) return;
    trailTimer -= dt;
    if (trailTimer <= 0.0f) {
        trailTimer = 2.1f;
        if (hazardCallback) hazardCallback(pos, 46.0f, 1.15f, 15.0f * damageScale);
    }
}

void TrailSlime::render(SDL_Renderer* renderer) const {
    SDL_Color fill = (hitFlashTimer > 0.0f) ? Constants::COLOR_WHITE : SDL_Color{90, 215, 65, 255};
    RenderUtils::drawFilledCircle(renderer, pos, radius, fill, 240);
    RenderUtils::drawCircleOutline(renderer, pos, radius + 3.0f, Constants::COLOR_ACID, 235, 20);
    renderStatusOverlays(renderer);
}

BufferSlime::BufferSlime(Vec2 startPos, AreaBuffCallback buffCb)
    : Enemy(startPos, 20.0f, 82.0f, 48.0f, 11.0f, 260, 8),
      buffCallback(std::move(buffCb)),
      orbitSign((startPos.x < Constants::CENTER_X) ? 1.0f : -1.0f) {}

void BufferSlime::update(float dt) {
    if (!alive) return;
    updateCommonTimers(dt);
    if (!alive) return;

    Vec2 toCore = REACTOR_POS - pos;
    float dist = toCore.length();
    Vec2 dir = toCore.normalized();
    Vec2 tangent{-dir.y * orbitSign, dir.x * orbitSign};
    vel = (dist > 295.0f ? dir : tangent * 0.72f) * getEffectiveSpeed() + knockbackVel;
    pos += vel * dt;

    buffTimer -= dt;
    if (buffTimer <= 0.0f) {
        buffTimer = 2.6f;
        if (buffCallback) buffCallback(pos, 225.0f, 3.2f);
    }
}

void BufferSlime::render(SDL_Renderer* renderer) const {
    float pulse = 0.5f + 0.5f * std::sin(animTimer * 6.0f);
    SDL_Color fill = (hitFlashTimer > 0.0f) ? Constants::COLOR_WHITE : SDL_Color{235, 65, 95, 255};
    RenderUtils::drawCircleOutline(renderer, pos, radius + 8.0f + pulse * 5.0f, Constants::COLOR_DANGER, 150, 24);
    RenderUtils::drawFilledCircle(renderer, pos, radius, fill, 245);
    RenderUtils::drawCircleOutline(renderer, pos, radius, Constants::COLOR_ELECTRIC, 245, 24);
    RenderUtils::drawFilledCircle(renderer, pos, 6.5f, Constants::COLOR_ELECTRIC, 245);
    renderStatusOverlays(renderer);
}

BlinkSlime::BlinkSlime(Vec2 startPos, ProjectileSpawnCallback projCb, TargetQueryCallback playerPosCb)
    : Enemy(startPos, 17.0f, 74.0f, 60.0f, 14.0f, 240, 8),
      projectileCallback(std::move(projCb)),
      playerPosCallback(std::move(playerPosCb)) {}

void BlinkSlime::update(float dt) {
    if (!alive) return;
    updateCommonTimers(dt);
    if (!alive) return;
    if (blinkFlash > 0.0f) blinkFlash = std::max(0.0f, blinkFlash - dt);

    Vec2 target = playerPosCallback ? playerPosCallback() : REACTOR_POS;
    Vec2 toCore = (REACTOR_POS - pos).normalized();
    vel = toCore * getEffectiveSpeed() + knockbackVel;
    pos += vel * dt;

    blinkTimer -= dt;
    if (blinkTimer <= 0.0f) {
        blinkTimer = 3.4f;
        blinkFlash = 0.35f;
        float ang = animTimer * 2.7f;
        Vec2 dest = target + Vec2{std::cos(ang), std::sin(ang)} * 185.0f;
        pos.x = std::clamp(dest.x, 70.0f, static_cast<float>(Constants::SCREEN_WIDTH) - 70.0f);
        pos.y = std::clamp(dest.y, 70.0f, static_cast<float>(Constants::SCREEN_HEIGHT) - 70.0f);

        if (projectileCallback) {
            Vec2 dir = (target - pos).normalized();
            float baseA = std::atan2(dir.y, dir.x);
            for (int k = -1; k <= 1; ++k) {
                float a = baseA + static_cast<float>(k) * 0.24f;
                Vec2 d{std::cos(a), std::sin(a)};
                projectileCallback(std::make_unique<Projectile>(
                    pos + d * (radius + 5.0f), d, ElementType::ELECTRIC, 9.0f * damageScale, 265.0f, true));
            }
        }
    }
}

void BlinkSlime::render(SDL_Renderer* renderer) const {
    SDL_Color fill = (hitFlashTimer > 0.0f || blinkFlash > 0.0f) ? Constants::COLOR_WHITE : SDL_Color{170, 95, 255, 255};
    RenderUtils::drawFilledCircle(renderer, pos, radius, fill, 235);
    RenderUtils::drawCircleOutline(renderer, pos, radius + 4.0f, Constants::COLOR_REACTOR, 240, 20);
    renderStatusOverlays(renderer);
}

// ============================================================================
// BossSlime (2200 Base HP, 3-Way Sniper, 3-Beat Tracking Red Circles,
//            Cross-Laser Sweep, Phase 2 Enrage Shield + 12-Bullet Spiral + Charge!)
// ============================================================================

BossSlime::BossSlime(Vec2 startPos,
                     MinionSpawnCallback spawnCb,
                     ProjectileSpawnCallback projCb,
                     HazardSpawnCallback hazardCb,
                     TargetQueryCallback playerPosCb,
                     LaserStrikeCallback laserCb)
    : Enemy(startPos, 50.0f, 2200.0f, 34.0f, 44.0f, 3000, 50),
      minionCallback(std::move(spawnCb)),
      projectileCallback(std::move(projCb)),
      hazardCallback(std::move(hazardCb)),
      playerPosCallback(std::move(playerPosCb)),
      laserCallback(std::move(laserCb)) {}

bool BossSlime::takeDamage(float amount, bool isReactionDamage) {
    float eff = (enrageShieldTimer > 0.0f) ? (amount * 0.35f) : amount;
    bool killed = Enemy::takeDamage(eff, isReactionDamage);
    if (killed && deathBurstCount > 0 && !hasDeathBurst && minionCallback) {
        hasDeathBurst = true;
        float hpScale = std::max(0.85f, (maxHp / 1400.0f) * 0.65f);
        for (int i = 0; i < deathBurstCount; ++i) {
            float angle = static_cast<float>(i) * (2.0f * PI / static_cast<float>(deathBurstCount));
            Vec2 bDir{std::cos(angle), std::sin(angle)};
            auto mini = std::make_unique<FastSlime>(pos + bDir * 24.0f);
            mini->scaleStats(hpScale, damageScale * 0.85f, 1.08f, goldScale);
            // Burst outward in 360 deg, then damp & swoop inward toward Player/ReactorCore!
            mini->applyKnockback(bDir * 340.0f);
            minionCallback(std::move(mini));
        }
        if (onDeathBurst) {
            onDeathBurst();
        }
    }
    return killed;
}

void BossSlime::update(float dt) {
    if (!alive) {
        return;
    }

    if (enrageShieldTimer > 0.0f) {
        enrageShieldTimer = std::max(0.0f, enrageShieldTimer - dt);
    }

    if (!enraged && hp <= maxHp * 0.50f) {
        enraged = true;
        pendingEnrageEvent = true;
        enrageShieldTimer = 2.5f;
        speed *= 1.28f;
    }

    updateCommonTimers(dt);
    if (!alive) {
        return;
    }

    Vec2 playerPos = playerPosCallback ? playerPosCallback() : REACTOR_POS;

    // Movement: either telegraphing/executing Phase 2 Bull-Charge, or advancing & orbiting at safe siege distance!
    if (chargeWindupTimer > 0.0f) {
        chargeWindupTimer -= dt;
        pos += knockbackVel * dt;
        if (chargeWindupTimer <= 0.0f) {
            chargeActiveTimer = 0.52f;
        }
    } else if (chargeActiveTimer > 0.0f) {
        chargeActiveTimer -= dt;
        vel = chargeDir * 255.0f + knockbackVel;
        pos += vel * dt;
        pos.x = std::clamp(pos.x, 60.0f, static_cast<float>(Constants::SCREEN_WIDTH) - 60.0f);
        pos.y = std::clamp(pos.y, 60.0f, static_cast<float>(Constants::SCREEN_HEIGHT) - 60.0f);
    } else {
        Vec2 toCore = REACTOR_POS - pos;
        float distCore = toCore.length();
        Vec2 dirCore = (distCore > 1e-3f) ? (toCore * (1.0f / distCore)) : Vec2{0.0f, 1.0f};
        if (distCore > 185.0f) {
            vel = dirCore * getEffectiveSpeed() + knockbackVel;
        } else {
            // Strafe menacingly around the Reactor instead of suiciding on contact!
            Vec2 tangent{-dirCore.y, dirCore.x};
            vel = tangent * (getEffectiveSpeed() * 1.15f) + knockbackVel;
        }
        pos += vel * dt;
    }

    // Keep Boss inside the arena so knockback can never push it off-screen
    pos.x = std::clamp(pos.x, 48.0f, static_cast<float>(Constants::SCREEN_WIDTH) - 48.0f);
    pos.y = std::clamp(pos.y, 48.0f, static_cast<float>(Constants::SCREEN_HEIGHT) - 48.0f);

    // 1) Phase 1+2: 3-Way Fan Sniper Volley aimed at Player / Reactor!
    if (projectileCallback) {
        sniperTimer -= dt;
        if (sniperTimer <= 0.0f) {
            sniperTimer = enraged ? 1.85f : 2.65f;
            Vec2 aimTarget = (volleyCounter % 2 == 0) ? playerPos : REACTOR_POS;
            Vec2 baseDir = (aimTarget - pos).normalized();
            if (baseDir.lengthSq() < 1e-4f) baseDir = {0.0f, 1.0f};
            float baseAngle = std::atan2(baseDir.y, baseDir.x);

            constexpr ElementType cycleElems[3] = {ElementType::FIRE, ElementType::ELECTRIC, ElementType::ACID};
            ElementType shotElem = cycleElems[volleyCounter % 3];
            ++volleyCounter;

            for (int k = -1; k <= 1; ++k) {
                float a = baseAngle + static_cast<float>(k) * 0.26f;
                Vec2 sDir{std::cos(a), std::sin(a)};
                projectileCallback(std::make_unique<Projectile>(
                    pos + sDir * (radius + 8.0f), sDir, shotElem, 10.0f * damageScale, 275.0f, true));
            }
        }
    }

    // 2) Phase 1+2: 3-Beat Tracking Red Circle Barrage under Player!
    if (hazardCallback) {
        if (hazardBurstRemaining > 0) {
            hazardSubTimer -= dt;
            if (hazardSubTimer <= 0.0f) {
                hazardSubTimer = 0.55f;
                --hazardBurstRemaining;
                hazardCallback(playerPos, enraged ? 68.0f : 62.0f, 1.15f, 24.0f * damageScale);
            }
        } else {
            hazardTimer -= dt;
            if (hazardTimer <= 0.0f) {
                hazardTimer = enraged ? 4.4f : 5.6f;
                hazardBurstRemaining = enraged ? 3 : 2;
                hazardSubTimer = 0.0f;
            }
        }
    }

    // 2.5) Telegraphed Cross-Laser Sweep (0.85s red warning cross -> full-screen laser strike!)
    if (laserCallback) {
        if (crossLaserTelegraph > 0.0f) {
            crossLaserTelegraph -= dt;
            if (crossLaserTelegraph <= 0.0f) {
                for (int i = 0; i < 2; ++i) {
                    float a = crossLaserAngle + static_cast<float>(i) * (PI * 0.5f);
                    Vec2 d{std::cos(a), std::sin(a)};
                    laserCallback(pos - d * 750.0f, pos + d * 750.0f, 26.0f * damageScale);
                }
            }
        } else {
            crossLaserCooldown -= dt;
            if (crossLaserCooldown <= 0.0f) {
                crossLaserCooldown = enraged ? 5.2f : 7.4f;
                crossLaserTelegraph = 0.85f;
                Vec2 toP = (playerPos - pos).normalized();
                crossLaserAngle = std::atan2(toP.y, toP.x);
            }
        }
    }

    // 3) Phase 1+2: Summon Elite Escorts (ShieldSlime + DasherSlime)
    summonTimer -= dt;
    if (summonTimer <= 0.0f) {
        summonTimer = enraged ? 5.2f : 6.8f;
        if (minionCallback) {
            Vec2 offset1{radius + 22.0f, -26.0f};
            Vec2 offset2{-radius - 22.0f, 26.0f};
            float hpScale = std::max(1.0f, maxHp / 2200.0f);
            auto g1 = std::make_unique<ShieldSlime>(pos + offset1);
            auto g2 = std::make_unique<DasherSlime>(pos + offset2, playerPosCallback);
            g1->scaleStats(hpScale, damageScale, 1.0f, goldScale);
            g2->scaleStats(hpScale, damageScale, 1.0f, goldScale);
            minionCallback(std::move(g1));
            minionCallback(std::move(g2));
        }
    }

    // 4) Phase 2 Exclusive: 12-Bullet Rotating Spiral Barrage + Telegraphed Bull-Charge!
    if (enraged) {
        if (projectileCallback) {
            barrageTimer -= dt;
            if (barrageTimer <= 0.0f) {
                barrageTimer = 2.8f;
                constexpr int BULLETS = 12;
                for (int i = 0; i < BULLETS; ++i) {
                    float angle = animTimer * 1.6f + static_cast<float>(i) * (2.0f * PI / BULLETS);
                    Vec2 bDir{std::cos(angle), std::sin(angle)};
                    projectileCallback(std::make_unique<Projectile>(
                        pos + bDir * (radius + 8.0f), bDir, ElementType::FIRE, 10.5f * damageScale, 250.0f, true));
                }
            }
        }

        if (chargeWindupTimer <= 0.0f && chargeActiveTimer <= 0.0f) {
            chargeCooldown -= dt;
            if (chargeCooldown <= 0.0f) {
                chargeCooldown = 5.4f;
                chargeWindupTimer = 0.65f;
                chargeDir = (playerPos - pos).normalized();
                if (chargeDir.lengthSq() < 1e-4f) chargeDir = {1.0f, 0.0f};
            }
        }
    }
}

void BossSlime::render(SDL_Renderer* renderer) const {
    float pulse = 0.5f + 0.5f * std::sin(animTimer * (enraged ? 8.0f : 4.0f));

    if (chargeWindupTimer > 0.0f) {
        RenderUtils::drawLineThick(renderer, pos, pos + chargeDir * 195.0f, 4.0f, Constants::COLOR_DANGER, 185);
        RenderUtils::drawCircleOutline(renderer, pos, radius + 20.0f, Constants::COLOR_ELECTRIC, 245, 32);
    }
    if (crossLaserTelegraph > 0.0f) {
        for (int i = 0; i < 2; ++i) {
            float a = crossLaserAngle + static_cast<float>(i) * (PI * 0.5f);
            Vec2 d{std::cos(a), std::sin(a)};
            RenderUtils::drawLineThick(renderer, pos - d * 750.0f, pos + d * 750.0f, 3.0f, Constants::COLOR_DANGER, 195);
        }
    }

    std::vector<Vec2> oct;
    oct.reserve(8);
    float rot = animTimer * (enraged ? 0.95f : 0.35f);
    for (int i = 0; i < 8; ++i) {
        float a = rot + static_cast<float>(i) * (PI / 4.0f);
        float r = radius + ((i % 2 == 0) ? 7.0f : -3.0f);
        oct.push_back(pos + Vec2{std::cos(a), std::sin(a)} * r);
    }

    SDL_Color baseFill = enraged ? SDL_Color{215, 32, 48, 255} : SDL_Color{150, 32, 86, 255};
    SDL_Color fill = (hitFlashTimer > 0.0f) ? Constants::COLOR_WHITE : baseFill;
    SDL_Color rim = enraged ? Constants::COLOR_ELECTRIC : SDL_Color{255, 95, 145, 255};

    RenderUtils::drawFilledCircle(renderer, pos, radius + 12.0f + pulse * 5.0f, rim, enraged ? 78 : 48);
    RenderUtils::drawFilledPolygon(renderer, oct, fill, 250);
    RenderUtils::drawPolygonOutline(renderer, oct, rim, 255);
    RenderUtils::drawFilledCircle(renderer, pos, radius * 0.38f, {255, 200, 70, 255}, 235);

    if (enrageShieldTimer > 0.0f) {
        RenderUtils::drawFilledCircle(renderer, pos, radius + 16.0f, Constants::COLOR_ELECTRIC, 65);
        RenderUtils::drawCircleOutline(renderer, pos, radius + 16.0f, Constants::COLOR_WHITE, 250, 36);
    }

    renderStatusOverlays(renderer);
}
