#include "Player.h"
#include "Constants.h"
#include "RenderUtils.h"

#include <algorithm>
#include <cmath>

namespace {
constexpr float BASE_DASH_COOLDOWN = 2.0f;
constexpr float DASH_DURATION = 0.18f;
constexpr float DASH_SPEED_MULT = 3.2f;
}

Player::Player()
    : GameObject({Constants::PLAYER_SPAWN_X, Constants::PLAYER_SPAWN_Y}, 20.0f),
      profile(getCharacterProfile(CharacterId::CHIIKAWA)) {
    reset();
}

void Player::setCharacter(CharacterId id) {
    profile = getCharacterProfile(id);
    skinId = 0;
    reset();
}

void Player::setSkin(int id) {
    if (id == skinId) return;
    const SkinInfo& oldSk = Cosmetics::getSkinInfo(profile.id, skinId);
    const SkinInfo& newSk = Cosmetics::getSkinInfo(profile.id, id);

    // Swap skin stat perks cleanly (works whether called before or after reset!)
    damageMult = std::max(0.5f, damageMult - oldSk.bonusDamageMult + newSk.bonusDamageMult);
    moveSpeedMult = std::max(0.5f, moveSpeedMult - oldSk.bonusMoveSpeedMult + newSk.bonusMoveSpeedMult);
    reactionRadiusMult = std::max(0.5f, reactionRadiusMult - oldSk.bonusReactionRad + newSk.bonusReactionRad);
    critChance = std::clamp(critChance - oldSk.bonusCritChance + newSk.bonusCritChance, 0.0f, 0.95f);
    cooldownMult = std::clamp(cooldownMult + oldSk.bonusCooldownRed - newSk.bonusCooldownRed, 0.25f, 1.5f);
    float hpDiff = newSk.bonusMaxHp - oldSk.bonusMaxHp;
    maxHp = std::max(50.0f, maxHp + hpDiff);
    if (hpDiff > 0.0f) hp = std::min(maxHp, hp + hpDiff);
    else hp = std::min(hp, maxHp);

    skinId = id;
}

void Player::update(float dt) {
    emoteBubble.update(dt);
    if (fireTimer > 0.0f) fireTimer = std::max(0.0f, fireTimer - dt);
    if (dashCooldownTimer > 0.0f) dashCooldownTimer = std::max(0.0f, dashCooldownTimer - dt);
    if (skillCooldownTimer > 0.0f) skillCooldownTimer = std::max(0.0f, skillCooldownTimer - dt);
    if (invulnTimer > 0.0f) invulnTimer = std::max(0.0f, invulnTimer - dt);
    if (speedBoostTimer > 0.0f) speedBoostTimer = std::max(0.0f, speedBoostTimer - dt);

    if (stasisTimer > 0.0f) {
        stasisTimer = std::max(0.0f, stasisTimer - dt);
        vel = {0.0f, 0.0f};
        walkAnimTimer += dt * 4.0f;
        return;
    }

    if (revivingTimer > 0.0f) {
        revivingTimer -= dt;
        vel = {0.0f, 0.0f};
        walkAnimTimer += dt * 6.0f;
        if (revivingTimer <= 0.0f) {
            revivingTimer = 0.0f;
            hp = maxHp * 0.60f;
            invulnTimer = 1.2f;
            justFinishedRevive = true;
        }
        return;
    }

    float boost = (speedBoostTimer > 0.0f) ? 1.35f : 1.0f;
    float speed = Constants::PLAYER_BASE_SPEED * moveSpeedMult * boost;
    if (dashActiveTimer > 0.0f) {
        dashActiveTimer = std::max(0.0f, dashActiveTimer - dt);
        vel = dashDir * (speed * DASH_SPEED_MULT);
    } else {
        Vec2 dir = moveInput.normalized();
        vel = dir * speed;
    }

    walkAnimTimer += dt * ((vel.lengthSq() > 10.0f) ? 11.0f : 2.5f);

    if (aimDir.x > 0.08f) facingRight = true;
    else if (aimDir.x < -0.08f) facingRight = false;

    pos += vel * dt;
    pos.x = std::clamp(pos.x, Constants::PLAYFIELD_MIN_X, Constants::PLAYFIELD_MAX_X);
    pos.y = std::clamp(pos.y, Constants::PLAYFIELD_MIN_Y, Constants::PLAYFIELD_MAX_Y);
}

void Player::renderAimAssist(SDL_Renderer* renderer, Vec2 aimTarget) const {
    if (isIncapacitated()) return;

    SDL_Color elemCol = getElementColor(currentElement);
    Vec2 diff = aimTarget - pos;
    float dist = std::clamp(diff.length(), 60.0f, 460.0f);
    Vec2 dir = (diff.lengthSq() > 1e-4f) ? diff.normalized() : aimDir;

    // Main dotted aiming guide line from player toward cursor
    constexpr float step = 16.0f;
    for (float d = radius + 16.0f; d < dist; d += step) {
        float fade = 1.0f - (d / (dist + 60.0f));
        Vec2 p = pos + dir * d;
        RenderUtils::drawFilledCircle(renderer, p, 2.3f, elemCol, static_cast<Uint8>(165.0f * fade));
    }

    // Side spread lines when Multishot > 1
    int count = 1 + multishotLevel;
    if (count > 1) {
        float baseAngle = std::atan2(dir.y, dir.x);
        constexpr float spreadStep = 0.14f;
        float halfSpan = static_cast<float>(count - 1) * 0.5f * spreadStep;
        for (int side : {-1, 1}) {
            float a = baseAngle + side * halfSpan;
            Vec2 sDir{std::cos(a), std::sin(a)};
            for (float d = radius + 24.0f; d < std::min(dist, 240.0f); d += 24.0f) {
                RenderUtils::drawFilledCircle(renderer, pos + sDir * d, 1.8f, elemCol, 80);
            }
        }
    }

    // Crisp tactical crosshair reticle at aimTarget
    RenderUtils::drawCircleOutline(renderer, aimTarget, 11.0f, elemCol, 210, 20);
    RenderUtils::drawLineThick(renderer, {aimTarget.x - 16.0f, aimTarget.y}, {aimTarget.x - 6.0f, aimTarget.y}, 2.0f, Constants::COLOR_WHITE, 210);
    RenderUtils::drawLineThick(renderer, {aimTarget.x + 6.0f, aimTarget.y},  {aimTarget.x + 16.0f, aimTarget.y}, 2.0f, Constants::COLOR_WHITE, 210);
    RenderUtils::drawLineThick(renderer, {aimTarget.x, aimTarget.y - 16.0f}, {aimTarget.x, aimTarget.y - 6.0f}, 2.0f, Constants::COLOR_WHITE, 210);
    RenderUtils::drawLineThick(renderer, {aimTarget.x, aimTarget.y + 6.0f},  {aimTarget.x, aimTarget.y + 16.0f}, 2.0f, Constants::COLOR_WHITE, 210);
}

void Player::render(SDL_Renderer* renderer) const {
    SDL_Color elemCol = getElementColor(currentElement);
    RenderUtils::drawFilledCircle(renderer, pos, radius + 6.0f, elemCol, 45);
    RenderUtils::drawFilledCircle(renderer, pos, radius, {28, 42, 62, 255}, 255);
    RenderUtils::drawCircleOutline(renderer, pos, radius, elemCol, 245, 28);
}

void Player::renderWithSprite(SDL_Renderer* renderer, const TextureManager& textures, Vec2 aimTarget) const {
    renderAimAssist(renderer, aimTarget);

    SDL_Color elemCol = getElementColor(currentElement);

    // Ground shadow + active elemental ring
    Vec2 footPos{pos.x, pos.y + 18.0f};
    RenderUtils::drawFilledCircle(renderer, footPos, 16.0f, {8, 12, 20, 255}, 125);
    RenderUtils::drawFilledCircle(renderer, pos, radius + 12.0f, elemCol, 36);
    RenderUtils::drawCircleOutline(renderer, pos, radius + 9.0f, elemCol, 205, 32);

    float bobY = std::sin(walkAnimTimer) * 2.5f;
    double tiltDeg = (vel.lengthSq() > 10.0f) ? (std::sin(walkAnimTimer) * 5.5) : 0.0;

    // Blink briefly during post-hit i-frames
    Uint8 spriteAlpha = 255;
    if (invulnTimer > 0.0f && !isIncapacitated() && static_cast<int>(invulnTimer * 16.0f) % 2 == 0) {
        spriteAlpha = 135;
    }

    if (!textures.drawCharacterSprite(renderer, profile.id, skinId, {pos.x, pos.y + bobY}, 66.0f, 66.0f, tiltDeg, facingRight, spriteAlpha)) {
        render(renderer);
    }

    // Golden Stasis dome (金身)
    if (stasisTimer > 0.0f) {
        RenderUtils::drawFilledCircle(renderer, pos, radius + 18.0f, {255, 215, 65, 255}, 95);
        RenderUtils::drawCircleOutline(renderer, pos, radius + 18.0f, {255, 235, 130, 255}, 250, 32);
        RenderUtils::drawCircleOutline(renderer, pos, radius + 22.0f, Constants::COLOR_WHITE, 190, 32);
    }

    // Reviving golden magic circle (復活甲讀條中!)
    if (revivingTimer > 0.0f) {
        float pulse = 0.5f + 0.5f * std::sin(walkAnimTimer * 2.0f);
        RenderUtils::drawFilledCircle(renderer, pos, radius + 24.0f, {255, 205, 65, 255}, 65);
        RenderUtils::drawCircleOutline(renderer, pos, radius + 22.0f + pulse * 5.0f, {255, 230, 110, 255}, 255, 36);
        RenderUtils::drawCircleOutline(renderer, pos, radius + 14.0f, Constants::COLOR_ACID, 230, 24);
    }
}

DamageOutcome Player::takeDamage(float amount, ClutchGearId equippedGear, bool& outGearTriggered) {
    outGearTriggered = false;
    if (amount <= 0.0f || isInvulnerable()) {
        return DamageOutcome::IGNORED;
    }

    float hpBefore = hp;
    if (hpBefore - amount > 0.0f) {
        hp = hpBefore - amount;
        invulnTimer = 0.65f;
        return DamageOutcome::DAMAGED;
    }

    // Lethal damage! Check equipped Clutch Survival Gear!
    if (equippedGear == ClutchGearId::REVIVE_ARMOR) {
        hp = 1.0f;
        revivingTimer = 2.0f;
        outGearTriggered = true;
        return DamageOutcome::TRIGGERED_REVIVE;
    }
    if (equippedGear == ClutchGearId::DEATH_DEFIANCE) {
        // Negate lethal blow: preserve exact pre-hit HP + 1.5s invulnerability & speed boost!
        hp = hpBefore;
        invulnTimer = 1.5f;
        speedBoostTimer = 1.8f;
        outGearTriggered = true;
        return DamageOutcome::TRIGGERED_UNDYING;
    }

    hp = 0.0f;
    alive = false;
    return DamageOutcome::DIED;
}

void Player::heal(float amount) {
    if (amount > 0.0f && alive) {
        hp = std::min(maxHp, hp + amount);
    }
}

bool Player::activateStasis(float duration) {
    if (isIncapacitated() || !alive) return false;
    stasisTimer = duration;
    return true;
}

bool Player::consumeJustFinishedRevive() {
    if (justFinishedRevive) {
        justFinishedRevive = false;
        return true;
    }
    return false;
}

void Player::setMoveInput(Vec2 inputDir) { moveInput = inputDir; }

void Player::setAimTarget(Vec2 worldTarget) {
    Vec2 diff = worldTarget - pos;
    if (diff.lengthSq() > 1e-4f) {
        aimDir = diff.normalized();
    }
}

void Player::setElement(ElementType elem) {
    if (elem != ElementType::NONE) currentElement = elem;
}

void Player::cycleElement(int delta) {
    constexpr ElementType order[4] = {
        ElementType::FIRE, ElementType::WATER, ElementType::ELECTRIC, ElementType::ACID
    };
    int idx = 0;
    for (int i = 0; i < 4; ++i) {
        if (order[i] == currentElement) { idx = i; break; }
    }
    idx = (idx + delta) % 4;
    if (idx < 0) idx += 4;
    currentElement = order[idx];
}

bool Player::tryFire(std::vector<std::unique_ptr<Projectile>>& outProjectiles) {
    if (!canFire()) return false;
    fireTimer = Constants::PLAYER_BASE_FIRE_COOLDOWN / fireRateMult;
    Vec2 muzzle = pos + aimDir * (radius + 12.0f);
    float dmg = Constants::PROJECTILE_BASE_DAMAGE * damageMult;
    bool isCrit = false;
    if (critChance > 0.0f) {
        critRngState = critRngState * 1664525u + 1013904223u;
        float roll = static_cast<float>((critRngState >> 8) & 0xFFFFu) / 65536.0f;
        if (roll < critChance) {
            dmg *= 1.75f;
            isCrit = true;
        }
    }

    int count = 1 + multishotLevel;
    float baseAngle = std::atan2(aimDir.y, aimDir.x);
    constexpr float spreadStep = 0.14f;

    for (int i = 0; i < count; ++i) {
        float offset = (static_cast<float>(i) - (static_cast<float>(count - 1) * 0.5f)) * spreadStep;
        float a = baseAngle + offset;
        Vec2 dir{std::cos(a), std::sin(a)};
        outProjectiles.push_back(std::make_unique<Projectile>(muzzle, dir, currentElement, dmg,
                                                              Constants::PROJECTILE_SPEED, false, isCrit, bulletSkinId));
    }
    return true;
}

bool Player::tryDash() {
    if (dashCooldownTimer > 0.0f || dashActiveTimer > 0.0f || isIncapacitated()) return false;
    dashDir = (moveInput.lengthSq() > 1e-4f) ? moveInput.normalized() : aimDir;
    dashActiveTimer = DASH_DURATION;
    dashCooldownTimer = BASE_DASH_COOLDOWN * cooldownMult;
    return true;
}

float Player::getDashCooldownRatio() const {
    float maxCd = std::max(0.1f, BASE_DASH_COOLDOWN * cooldownMult);
    return 1.0f - std::clamp(dashCooldownTimer / maxCd, 0.0f, 1.0f);
}

void Player::consumeSkillCooldown() {
    skillCooldownTimer = profile.skillCooldown * cooldownMult;
}

float Player::getSkillCooldownRatio() const {
    float maxCd = std::max(0.1f, profile.skillCooldown * cooldownMult);
    return 1.0f - std::clamp(skillCooldownTimer / maxCd, 0.0f, 1.0f);
}

void Player::teleportClamped(Vec2 targetPos) {
    pos.x = std::clamp(targetPos.x, Constants::PLAYFIELD_MIN_X, Constants::PLAYFIELD_MAX_X);
    pos.y = std::clamp(targetPos.y, Constants::PLAYFIELD_MIN_Y, Constants::PLAYFIELD_MAX_Y);
}

void Player::respawnAt(Vec2 spawnPos, float spawnInvuln) {
    teleportClamped(spawnPos);
    vel = {0.0f, 0.0f};
    hp = maxHp;
    alive = true;
    revivingTimer = 0.0f;
    stasisTimer = 0.0f;
    justFinishedRevive = false;
    invulnTimer = spawnInvuln;
}

void Player::applyEquipment(EquipmentId id) {
    switch (id) {
        case EquipmentId::ATTACK_SPEED:     fireRateMult *= 1.18f; break;
        case EquipmentId::POWER_BADGE:      damageMult *= 1.20f; break;
        case EquipmentId::COOLDOWN_WATCH:   cooldownMult = std::max(0.25f, cooldownMult * 0.82f); break;
        case EquipmentId::MULTISHOT:        multishotLevel = std::min(multishotLevel + 1, 6); break;
        case EquipmentId::REACTION_CRYSTAL: reactionRadiusMult *= 1.20f; extraChainJumps += 1; break;
        case EquipmentId::MOVE_BOOTS:       moveSpeedMult *= 1.14f; cooldownMult = std::max(0.25f, cooldownMult * 0.92f); break;
        case EquipmentId::CRIT_LENS:        critChance = std::min(0.95f, critChance + 0.15f); break;
        case EquipmentId::CORE_REPAIR:      maxHp += 20.0f; heal(35.0f); break;
        case EquipmentId::COUNT:
        default: break;
    }
}

void Player::removeEquipment(EquipmentId id) {
    switch (id) {
        case EquipmentId::ATTACK_SPEED:
            fireRateMult = std::max(profile.fireRateMult, fireRateMult / 1.18f);
            break;
        case EquipmentId::POWER_BADGE:
            damageMult = std::max(profile.damageMult, damageMult / 1.20f);
            break;
        case EquipmentId::COOLDOWN_WATCH:
            cooldownMult = std::min(profile.cooldownMult, cooldownMult / 0.82f);
            break;
        case EquipmentId::MULTISHOT:
            multishotLevel = std::max(0, multishotLevel - 1);
            break;
        case EquipmentId::REACTION_CRYSTAL:
            reactionRadiusMult = std::max(profile.reactionRadiusMult, reactionRadiusMult / 1.20f);
            extraChainJumps = std::max(profile.extraChainJumps, extraChainJumps - 1);
            break;
        case EquipmentId::MOVE_BOOTS:
            moveSpeedMult = std::max(profile.moveSpeedMult, moveSpeedMult / 1.14f);
            cooldownMult = std::min(profile.cooldownMult, cooldownMult / 0.92f);
            break;
        case EquipmentId::CRIT_LENS:
            critChance = std::max(0.0f, critChance - 0.15f);
            break;
        case EquipmentId::CORE_REPAIR:
        case EquipmentId::COUNT:
        default:
            break;
    }
}

void Player::reset() {
    pos = {Constants::PLAYER_SPAWN_X, Constants::PLAYER_SPAWN_Y};
    vel = {0.0f, 0.0f};
    moveInput = {0.0f, 0.0f};
    aimDir = {0.0f, -1.0f};
    dashDir = {0.0f, -1.0f};
    currentElement = ElementType::FIRE;

    const SkinInfo& sk = Cosmetics::getSkinInfo(profile.id, skinId);
    maxHp = 100.0f + sk.bonusMaxHp;
    hp = maxHp;
    invulnTimer = 0.0f;
    speedBoostTimer = 0.0f;
    stasisTimer = 0.0f;
    revivingTimer = 0.0f;
    justFinishedRevive = false;

    fireTimer = 0.0f;
    dashActiveTimer = 0.0f;
    dashCooldownTimer = 0.0f;
    skillCooldownTimer = 0.0f;

    fireRateMult = profile.fireRateMult;
    moveSpeedMult = profile.moveSpeedMult + sk.bonusMoveSpeedMult;
    reactionRadiusMult = profile.reactionRadiusMult + sk.bonusReactionRad;
    damageMult = profile.damageMult + sk.bonusDamageMult;
    critChance = std::clamp(profile.baseCritChance + sk.bonusCritChance, 0.0f, 0.95f);
    cooldownMult = std::max(0.25f, profile.cooldownMult - sk.bonusCooldownRed);
    extraChainJumps = profile.extraChainJumps;
    multishotLevel = 0;
    alive = true;
}
