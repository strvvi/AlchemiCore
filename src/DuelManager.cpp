#include "DuelManager.h"
#include "Constants.h"
#include "RenderUtils.h"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace {
constexpr float SMART_AIM_RANGE = 430.0f;
constexpr Vec2 BLUE_TOWER_POS{295.0f, 360.0f};
constexpr Vec2 RED_TOWER_POS{985.0f, 360.0f};
constexpr Vec2 BLUE_SPAWN_POS{205.0f, 360.0f};
constexpr Vec2 RED_SPAWN_POS{1075.0f, 360.0f};

bool pointIn(Vec2 p, const SDL_Rect& r) {
    return p.x >= r.x && p.x <= (r.x + r.w) && p.y >= r.y && p.y <= (r.y + r.h);
}
} // namespace

// ============================================================================
// DefenseTower
// ============================================================================

void DefenseTower::takeDamage(float dmg) {
    if (dmg <= 0.0f || hp <= 0.0f) return;
    hp = std::max(0.0f, hp - dmg);
    damageFlash = 0.16f;
}

void DefenseTower::update(float dt) {
    pulseTimer += dt;
    if (fireCooldown > 0.0f) fireCooldown = std::max(0.0f, fireCooldown - dt);
    if (damageFlash > 0.0f) damageFlash = std::max(0.0f, damageFlash - dt);
}

void DefenseTower::render(SDL_Renderer* renderer) const {
    SDL_Color teamCol = (team == TeamSide::BLUE) ? Constants::COLOR_REACTOR : SDL_Color{255, 95, 125, 255};
    SDL_Color coreCol = (damageFlash > 0.0f) ? Constants::COLOR_WHITE : teamCol;

    // Subtle tower aggro range indicator ring
    RenderUtils::drawCircleOutline(renderer, pos, attackRange, teamCol, 48, 56);

    float pulse = 0.5f + 0.5f * std::sin(pulseTimer * 3.5f);
    RenderUtils::drawFilledCircle(renderer, pos, radius + 12.0f + pulse * 4.0f, teamCol, 36);
    RenderUtils::drawFilledCircle(renderer, pos, radius, {18, 28, 44, 255}, 245);
    RenderUtils::drawCircleOutline(renderer, pos, radius, coreCol, 245, 36);

    float hpRatio = std::clamp(hp / maxHp, 0.0f, 1.0f);
    RenderUtils::drawFilledCircle(renderer, pos, std::max(5.0f, (radius - 7.0f) * hpRatio), coreCol, 195);
    RenderUtils::drawFilledCircle(renderer, pos, 8.0f + pulse * 2.0f, Constants::COLOR_WHITE, 235);

    // Overhead Tower HP Bar
    int bw = 88;
    int bh = 9;
    SDL_Rect bg{static_cast<int>(pos.x - bw / 2), static_cast<int>(pos.y - radius - 20.0f), bw, bh};
    SDL_Rect fg{bg.x + 1, bg.y + 1, static_cast<int>((bw - 2) * hpRatio), bh - 2};
    SDL_SetRenderDrawColor(renderer, 14, 20, 32, 230);
    SDL_RenderFillRect(renderer, &bg);
    SDL_SetRenderDrawColor(renderer, teamCol.r, teamCol.g, teamCol.b, 245);
    SDL_RenderFillRect(renderer, &fg);
    SDL_SetRenderDrawColor(renderer, 220, 235, 250, 200);
    SDL_RenderDrawRect(renderer, &bg);
}

// ============================================================================
// LaneMinion & DuelProjectile
// ============================================================================

void LaneMinion::applyElement(ElementType elem) {
    if (elem != ElementType::NONE) {
        attachedElement = elem;
        statusTimer = 4.0f;
    }
}

void LaneMinion::clearElement() {
    attachedElement = ElementType::NONE;
    statusTimer = 0.0f;
}

bool LaneMinion::takeDamage(float amount) {
    if (!alive || amount <= 0.0f) return false;
    float mult = (vulnerableTimer > 0.0f) ? 1.30f : 1.0f;
    hp -= amount * mult;
    hitFlashTimer = 0.09f;
    if (hp <= 0.0f) {
        hp = 0.0f;
        alive = false;
        return true;
    }
    return false;
}

void LaneMinion::render(SDL_Renderer* renderer) const {
    if (!alive) return;
    SDL_Color teamCol = (team == TeamSide::BLUE) ? SDL_Color{70, 175, 255, 255} : SDL_Color{245, 85, 115, 255};
    SDL_Color fill = (hitFlashTimer > 0.0f) ? Constants::COLOR_WHITE : teamCol;

    if (ranged) {
        std::vector<Vec2> dia = {
            {pos.x, pos.y - radius * 1.15f},
            {pos.x + radius * 1.15f, pos.y},
            {pos.x, pos.y + radius * 1.15f},
            {pos.x - radius * 1.15f, pos.y}
        };
        RenderUtils::drawFilledPolygon(renderer, dia, fill, 235);
        RenderUtils::drawPolygonOutline(renderer, dia, Constants::COLOR_WHITE, 210);
    } else {
        RenderUtils::drawFilledCircle(renderer, pos, radius, fill, 235);
        RenderUtils::drawCircleOutline(renderer, pos, radius, Constants::COLOR_WHITE, 210, 20);
    }

    if (attachedElement != ElementType::NONE) {
        SDL_Color ec = getElementColor(attachedElement);
        RenderUtils::drawCircleOutline(renderer, pos, radius + 4.0f, ec, 230, 18);
        RenderUtils::drawFilledCircle(renderer, {pos.x, pos.y - radius - 9.0f}, 4.5f, ec, 245);
    }

    if (hp < maxHp) {
        int bw = 28;
        float ratio = std::clamp(hp / maxHp, 0.0f, 1.0f);
        SDL_Rect bg{static_cast<int>(pos.x - bw / 2), static_cast<int>(pos.y + radius + 4.0f), bw, 4};
        SDL_Rect fg{bg.x, bg.y, static_cast<int>(bw * ratio), 4};
        SDL_SetRenderDrawColor(renderer, 16, 20, 30, 210);
        SDL_RenderFillRect(renderer, &bg);
        SDL_SetRenderDrawColor(renderer, teamCol.r, teamCol.g, teamCol.b, 240);
        SDL_RenderFillRect(renderer, &fg);
    }
}

void DuelProjectile::update(float dt) {
    if (!alive) return;
    pos += vel * dt;
    lifetime -= dt;
    if (lifetime <= 0.0f || pos.x < -30.0f || pos.x > Constants::SCREEN_WIDTH + 30.0f ||
        pos.y < -30.0f || pos.y > Constants::SCREEN_HEIGHT + 30.0f) {
        alive = false;
    }
}

void DuelProjectile::render(SDL_Renderer* renderer) const {
    if (!alive) return;
    SDL_Color col = (element != ElementType::NONE)
        ? getElementColor(element)
        : ((team == TeamSide::BLUE) ? Constants::COLOR_REACTOR : SDL_Color{255, 95, 130, 255});
    RenderUtils::drawFilledCircle(renderer, pos, radius + 3.5f, col, 75);
    RenderUtils::drawFilledCircle(renderer, pos, radius, col, 245);
    RenderUtils::drawFilledCircle(renderer, pos, radius * 0.45f, Constants::COLOR_WHITE, 235);
}

// ============================================================================
// DuelManager
// ============================================================================

DuelManager::DuelManager() {
    startMatch(CharacterId::CHIIKAWA, CharacterId::USAGI, DuelMode::VS_AI);
}

void DuelManager::recordNetEffect(uint8_t kind, ElementType elem, float x1, float y1, float x2, float y2) {
    if (duelMode != DuelMode::NET_HOST) return;
    if (pendingNetEffects.size() < static_cast<size_t>(NetDuelSnapshot::MAX_EFFECTS)) {
        pendingNetEffects.push_back({kind, static_cast<uint8_t>(elem), x1, y1, x2, y2});
    }
}

void DuelManager::startMatch(CharacterId p1Char, CharacterId p2Char, DuelMode mode) {
    duelMode = mode;
    p2IsAi = (mode == DuelMode::VS_AI);
    matchOver = false;
    winner = TeamSide::BLUE;
    matchTime = 0.0f;
    waveTimer = 1.2f;
    goldTickTimer = 1.0f;
    hitStopTimer = 0.0f;
    shakeTimer = 0.0f;
    shakeIntensity = 0.0f;
    activeCutIn.active = false;
    netSnapshotTick = 0;
    pendingNetSfxMask = 0;
    pendingNetEffects.clear();
    remoteP2Move = {0.0f, 0.0f};
    remoteP2Aim = BLUE_TOWER_POS;

    minions.clear();
    projectiles.clear();
    particles.clear();

    blueTower = {TeamSide::BLUE, BLUE_TOWER_POS, 38.0f, 650.0f, 650.0f, 195.0f, 0.0f, 0.0f, 0.0f};
    redTower  = {TeamSide::RED,  RED_TOWER_POS,  38.0f, 650.0f, 650.0f, 195.0f, 0.0f, 0.0f, 0.0f};

    auto initFighter = [](DuelFighterState& f, TeamSide side, CharacterId cid, Vec2 startPos, Vec2 initialAim) {
        f.team = side;
        f.hero.setCharacter(cid);
        f.hero.respawnAt(startPos, 1.5f);
        f.hero.setAimTarget(initialAim);
        f.shop.reset();
        f.shop.addGold(40); // Starting pocket gold
        f.attachedElement = ElementType::NONE;
        f.elemStatusTimer = 0.0f;
        f.slowTimer = 0.0f;
        f.corrosionTimer = 0.0f;
        f.vulnerableTimer = 0.0f;
        f.respawnTimer = 0.0f;
        f.maxRespawnTime = 4.0f;
        f.shopOpen = false;
        f.shopSellMode = false;
        f.shopCursor = 0;
        f.shopMsg.clear();
        f.kills = 0;
        f.deaths = 0;
        f.minionKills = 0;
        f.autoAimTarget = initialAim;
    };

    initFighter(p1, TeamSide::BLUE, p1Char, {365.0f, 360.0f}, RED_TOWER_POS);
    initFighter(p2, TeamSide::RED,  p2Char, {915.0f, 360.0f}, BLUE_TOWER_POS);
}

ReactionType DuelManager::lookupPairReaction(ElementType a, ElementType b) const {
    if (a == ElementType::NONE || b == ElementType::NONE || a == b) return ReactionType::NONE;
    int x = static_cast<int>(a), y = static_cast<int>(b);
    if (x > y) std::swap(x, y);
    ElementType e1 = static_cast<ElementType>(x);
    ElementType e2 = static_cast<ElementType>(y);
    if (e1 == ElementType::FIRE  && e2 == ElementType::WATER)    return ReactionType::STEAM_BLAST;
    if (e1 == ElementType::FIRE  && e2 == ElementType::ELECTRIC) return ReactionType::OVERLOAD;
    if (e1 == ElementType::FIRE  && e2 == ElementType::ACID)     return ReactionType::COMBUSTION;
    if (e1 == ElementType::WATER && e2 == ElementType::ELECTRIC) return ReactionType::ELECTRO_CHARGE;
    if (e1 == ElementType::WATER && e2 == ElementType::ACID)     return ReactionType::CORROSION;
    if (e1 == ElementType::ELECTRIC && e2 == ElementType::ACID)  return ReactionType::ELECTROLYSIS;
    return ReactionType::NONE;
}

void DuelManager::spawnMinionWave() {
    auto addMinion = [this](TeamSide side, Vec2 pos, bool ranged) {
        LaneMinion m;
        m.team = side;
        m.ranged = ranged;
        m.pos = pos;
        m.radius = ranged ? 12.0f : 14.0f;
        float growth = 1.0f + matchTime / 140.0f;
        m.maxHp = (ranged ? 38.0f : 54.0f) * growth;
        m.hp = m.maxHp;
        m.speed = ranged ? 58.0f : 68.0f;
        m.goldValue = ranged ? 8 : 6;
        minions.push_back(m);
    };

    // Blue wave
    addMinion(TeamSide::BLUE, {BLUE_TOWER_POS.x + 56.0f, 325.0f}, false);
    addMinion(TeamSide::BLUE, {BLUE_TOWER_POS.x + 56.0f, 395.0f}, false);
    addMinion(TeamSide::BLUE, {BLUE_TOWER_POS.x + 28.0f, 360.0f}, true);

    // Red wave
    addMinion(TeamSide::RED, {RED_TOWER_POS.x - 56.0f, 325.0f}, false);
    addMinion(TeamSide::RED, {RED_TOWER_POS.x - 56.0f, 395.0f}, false);
    addMinion(TeamSide::RED, {RED_TOWER_POS.x - 28.0f, 360.0f}, true);
}

Vec2 DuelManager::computeSmartAimTarget(const DuelFighterState& attacker) const {
    const Vec2 origin = attacker.hero.getPos();
    const DuelFighterState& enemyHero = (attacker.team == TeamSide::BLUE) ? p2 : p1;
    const DefenseTower& enemyTower = (attacker.team == TeamSide::BLUE) ? redTower : blueTower;

    float bestScore = 1e9f;
    Vec2 bestPos = origin + ((attacker.team == TeamSide::BLUE) ? Vec2{220.0f, 0.0f} : Vec2{-220.0f, 0.0f});
    bool found = false;

    // Priority 1: Enemy Hero inside smart-aim range (slight priority weight so PvP duels feel snappy!)
    if (enemyHero.respawnTimer <= 0.0f && enemyHero.hero.isAlive()) {
        float d = Vec2::dist(origin, enemyHero.hero.getPos());
        if (d <= SMART_AIM_RANGE) {
            bestScore = d * 0.78f;
            bestPos = enemyHero.hero.getPos();
            found = true;
        }
    }

    // Priority 2: Enemy Minions inside smart-aim range
    for (const auto& m : minions) {
        if (!m.alive || m.team == attacker.team) continue;
        float d = Vec2::dist(origin, m.pos);
        if (d <= SMART_AIM_RANGE && d < bestScore) {
            bestScore = d;
            bestPos = m.pos;
            found = true;
        }
    }

    // Priority 3: Enemy Tower inside range
    if (!enemyTower.isDestroyed()) {
        float d = Vec2::dist(origin, enemyTower.pos);
        if (d <= SMART_AIM_RANGE + 35.0f && (!found || d < bestScore)) {
            bestPos = enemyTower.pos;
            found = true;
        }
    }

    if (!found && attacker.hero.getVel().lengthSq() > 16.0f) {
        bestPos = origin + attacker.hero.getVel().normalized() * 200.0f;
    }
    return bestPos;
}

void DuelManager::fireFighterProjectiles(DuelFighterState& attacker, AudioManager& audio) {
    if (attacker.respawnTimer > 0.0f || !attacker.hero.canFire()) return;

    std::vector<std::unique_ptr<Projectile>> spawned;
    if (!attacker.hero.tryFire(spawned)) return;

    for (auto& sp : spawned) {
        if (!sp) continue;
        DuelProjectile dp;
        dp.team = attacker.team;
        dp.pos = sp->getPos();
        dp.vel = sp->getVel();
        dp.radius = sp->getRadius();
        dp.damage = sp->getDamage() * 0.85f; // Tuned for crisp PvP TTK
        dp.element = sp->getElement();
        dp.lifetime = 1.6f;
        projectiles.push_back(dp);
    }
    audio.playSfx("shoot");
    recordNetSfx(NET_SFX_SHOOT);
}

void DuelManager::triggerFighterStasis(DuelFighterState& fighter, AudioManager& audio) {
    if (fighter.respawnTimer > 0.0f) return;
    if (fighter.shop.getReadyClutchGear() != ClutchGearId::STASIS_SHIELD) return;
    if (fighter.hero.activateStasis(2.0f)) {
        fighter.shop.triggerClutchCooldown(ClutchGearId::STASIS_SHIELD);
        audio.playSfx("ult");
        particles.spawnShockwave(fighter.hero.getPos(), 92.0f, {255, 220, 80, 255}, Constants::COLOR_REACTOR, 0.35f);
        particles.spawnFloatingText(fighter.hero.getPos() + Vec2{0.0f, -28.0f}, "凝時屏障！2秒無敵！", {255, 225, 85, 255}, 2, 1.0f);
    }
}

void DuelManager::triggerFighterSkill(DuelFighterState& attacker,
                                      DuelFighterState& enemyHero,
                                      DefenseTower& friendlyTower,
                                      AudioManager& audio) {
    if (attacker.respawnTimer > 0.0f || !attacker.hero.canUseSkill()) return;
    attacker.hero.consumeSkillCooldown();

    const CharacterProfile& prof = attacker.hero.getProfile();
    const Vec2 pPos = attacker.hero.getPos();

    activeCutIn.active = true;
    activeCutIn.maxDuration = 0.65f;
    activeCutIn.timer = activeCutIn.maxDuration;
    activeCutIn.spriteKey = prof.spriteKey;
    activeCutIn.charName = prof.name;
    activeCutIn.skillLine = prof.skillDesc;
    activeCutIn.accentColor = prof.accentColor;
    hitStopTimer = 0.05f;
    audio.playSfx("ult");
    recordNetSfx(NET_SFX_ULT);
    recordNetEffect(1, attacker.hero.getCurrentElement(), pPos.x, pPos.y, 165.0f, 0.0f);

    const float radius = 175.0f * attacker.hero.getReactionRadiusMult();
    const float dmg = 34.0f * attacker.hero.getDamageMult();

    if (prof.id == CharacterId::CHIIKAWA) {
        attacker.hero.heal(18.0f);
        friendlyTower.hp = std::min(friendlyTower.maxHp, friendlyTower.hp + 15.0f);
        particles.spawnShockwave(pPos, radius, prof.accentColor, Constants::COLOR_FIRE, 0.36f);
        particles.spawnBurst(pPos, 18, prof.accentColor, 90.0f, 260.0f, 0.22f, 0.48f, 4.2f);
        for (auto& m : minions) {
            if (m.alive && m.team != attacker.team && Vec2::distSq(pPos, m.pos) <= radius * radius) {
                Vec2 d = (m.pos - pPos).normalized();
                m.knockbackVel += d * 260.0f;
                resolveElementOnMinion(m, attacker, ElementType::FIRE, dmg, d, audio);
            }
        }
        if (enemyHero.respawnTimer <= 0.0f && Vec2::distSq(pPos, enemyHero.hero.getPos()) <= radius * radius) {
            Vec2 d = (enemyHero.hero.getPos() - pPos).normalized();
            enemyHero.hero.teleportClamped(enemyHero.hero.getPos() + d * 48.0f);
            resolveElementOnHero(enemyHero, attacker, ElementType::FIRE, dmg, d, audio);
        }
    } else if (prof.id == CharacterId::HACHIWARE) {
        particles.spawnSteamCloud(pPos, radius, 3.5f);
        particles.spawnShockwave(pPos, radius, prof.accentColor, Constants::COLOR_WATER, 0.36f);
        for (auto& m : minions) {
            if (m.alive && m.team != attacker.team && Vec2::distSq(pPos, m.pos) <= radius * radius) {
                m.slowTimer = 2.5f;
                resolveElementOnMinion(m, attacker, ElementType::WATER, dmg, {1.0f, 0.0f}, audio);
            }
        }
        if (enemyHero.respawnTimer <= 0.0f && Vec2::distSq(pPos, enemyHero.hero.getPos()) <= radius * radius) {
            enemyHero.slowTimer = 2.5f;
            resolveElementOnHero(enemyHero, attacker, ElementType::WATER, dmg, {1.0f, 0.0f}, audio);
        }
    } else if (prof.id == CharacterId::USAGI) {
        float usagiRad = 205.0f * attacker.hero.getReactionRadiusMult();
        particles.spawnShockwave(pPos, usagiRad, Constants::COLOR_ELECTRIC, Constants::COLOR_FIRE, 0.40f);
        recordNetEffect(1, ElementType::ELECTRIC, pPos.x, pPos.y, usagiRad, 0.0f);
        for (int k = 0; k < 6; ++k) {
            float a = static_cast<float>(k) * (6.2831853f / 6.0f);
            particles.spawnLightning(pPos, {pPos.x + std::cos(a) * usagiRad * 0.9f, pPos.y + std::sin(a) * usagiRad * 0.9f},
                                     Constants::COLOR_ELECTRIC, 0.26f);
        }
        particles.spawnFloatingText(pPos + Vec2{0.0f, -28.0f}, "呀哈！天雷轟擊！", Constants::COLOR_ELECTRIC, 2, 0.95f);

        for (auto& m : minions) {
            if (m.alive && m.team != attacker.team && Vec2::distSq(pPos, m.pos) <= usagiRad * usagiRad) {
                resolveElementOnMinion(m, attacker, ElementType::ELECTRIC, dmg * 1.35f, (m.pos - pPos).normalized(), audio);
            }
        }
        if (enemyHero.respawnTimer <= 0.0f && Vec2::distSq(pPos, enemyHero.hero.getPos()) <= usagiRad * usagiRad) {
            resolveElementOnHero(enemyHero, attacker, ElementType::ELECTRIC, dmg * 1.35f, (enemyHero.hero.getPos() - pPos).normalized(), audio);
        }
    } else if (prof.id == CharacterId::RAKKO) {
        Vec2 aim = attacker.hero.getAimDir();
        Vec2 endPos = pPos + aim * 280.0f;
        particles.spawnLaserBeam(pPos, endPos, {255, 215, 95, 255}, 0.32f);
        Vec2 seg = endPos - pPos;
        float segLenSq = std::max(1.0f, seg.lengthSq());
        for (auto& m : minions) {
            if (!m.alive || m.team == attacker.team) continue;
            float t = std::clamp(Vec2::dot(m.pos - pPos, seg) / segLenSq, 0.0f, 1.0f);
            if (Vec2::distSq(m.pos, pPos + seg * t) <= 68.0f * 68.0f) {
                resolveElementOnMinion(m, attacker, ElementType::ELECTRIC, dmg * 1.45f, aim, audio);
            }
        }
        if (enemyHero.respawnTimer <= 0.0f) {
            float t = std::clamp(Vec2::dot(enemyHero.hero.getPos() - pPos, seg) / segLenSq, 0.0f, 1.0f);
            if (Vec2::distSq(enemyHero.hero.getPos(), pPos + seg * t) <= 68.0f * 68.0f) {
                resolveElementOnHero(enemyHero, attacker, ElementType::ELECTRIC, dmg * 1.45f, aim, audio);
            }
        }
    } else if (prof.id == CharacterId::KURIMANJU) {
        attacker.hero.heal(30.0f);
        if (!friendlyTower.isDestroyed()) friendlyTower.hp = std::min(friendlyTower.maxHp, friendlyTower.hp + 20.0f);
        particles.spawnShockwave(pPos, radius, Constants::COLOR_ACID, {220, 170, 95, 255}, 0.40f);
        for (auto& m : minions) {
            if (m.alive && m.team != attacker.team && Vec2::distSq(pPos, m.pos) <= radius * radius) {
                m.slowTimer = 2.8f;
                resolveElementOnMinion(m, attacker, ElementType::ACID, dmg * 0.85f, {1.0f, 0.0f}, audio);
            }
        }
        if (enemyHero.respawnTimer <= 0.0f && Vec2::distSq(pPos, enemyHero.hero.getPos()) <= radius * radius) {
            enemyHero.slowTimer = 2.8f;
            resolveElementOnHero(enemyHero, attacker, ElementType::ACID, dmg * 0.85f, {1.0f, 0.0f}, audio);
        }
    } else if (prof.id == CharacterId::SHISA) {
        float shisaRad = 205.0f * attacker.hero.getReactionRadiusMult();
        particles.spawnShockwave(pPos, shisaRad, Constants::COLOR_FIRE, Constants::COLOR_ELECTRIC, 0.38f);
        for (auto& m : minions) {
            if (m.alive && m.team != attacker.team && Vec2::distSq(pPos, m.pos) <= shisaRad * shisaRad) {
                resolveElementOnMinion(m, attacker, ElementType::FIRE, dmg * 1.25f, (m.pos - pPos).normalized(), audio);
            }
        }
        if (enemyHero.respawnTimer <= 0.0f && Vec2::distSq(pPos, enemyHero.hero.getPos()) <= shisaRad * shisaRad) {
            resolveElementOnHero(enemyHero, attacker, ElementType::FIRE, dmg * 1.25f, (enemyHero.hero.getPos() - pPos).normalized(), audio);
        }
    } else {
        // Momonga: Self protective invuln + enemy vulnerability
        attacker.hero.heal(22.0f);
        particles.spawnShockwave(pPos, radius, prof.accentColor, prof.secondaryColor, 0.38f);
        for (auto& m : minions) {
            if (m.alive && m.team != attacker.team && Vec2::distSq(pPos, m.pos) <= radius * radius) {
                m.vulnerableTimer = 4.0f;
                m.slowTimer = 2.0f;
            }
        }
        if (enemyHero.respawnTimer <= 0.0f && Vec2::distSq(pPos, enemyHero.hero.getPos()) <= radius * radius) {
            enemyHero.vulnerableTimer = 4.0f;
            enemyHero.slowTimer = 2.0f;
            applyDamageToFighter(enemyHero, attacker, dmg * 0.75f, true, audio);
        }
    }
}

void DuelManager::applyDamageToFighter(DuelFighterState& victim,
                                       DuelFighterState& attacker,
                                       float dmg,
                                       bool allowClutch,
                                       AudioManager& audio) {
    if (victim.respawnTimer > 0.0f || dmg <= 0.0f) return;
    float finalDmg = dmg * ((victim.vulnerableTimer > 0.0f) ? 1.30f : 1.0f);

    ClutchGearId readyGear = allowClutch ? victim.shop.getReadyClutchGear() : ClutchGearId::NONE;
    bool triggered = false;
    DamageOutcome out = victim.hero.takeDamage(finalDmg, readyGear, triggered);

    if (out == DamageOutcome::IGNORED) return;

    if (out == DamageOutcome::DAMAGED) {
        audio.playSfx("hit");
        particles.spawnFloatingText(victim.hero.getPos() + Vec2{0.0f, -20.0f},
                                    "-" + std::to_string(static_cast<int>(std::round(finalDmg))),
                                    Constants::COLOR_DANGER, 1, 0.60f);
    } else if (out == DamageOutcome::TRIGGERED_REVIVE) {
        victim.shop.triggerClutchCooldown(ClutchGearId::REVIVE_ARMOR);
        audio.playSfx("ult");
        particles.spawnShockwave(victim.hero.getPos(), 135.0f, {255, 215, 75, 255}, Constants::COLOR_ACID, 0.45f);
        particles.spawnFloatingText(victim.hero.getPos() + Vec2{0.0f, -30.0f}, "賢者護符復活中！可秒換裝！", {255, 225, 85, 255}, 2, 1.3f);
    } else if (out == DamageOutcome::TRIGGERED_UNDYING) {
        victim.shop.triggerClutchCooldown(ClutchGearId::DEATH_DEFIANCE);
        audio.playSfx("ult");
        particles.spawnShockwave(victim.hero.getPos(), 125.0f, {255, 110, 135, 255}, Constants::COLOR_ELECTRIC, 0.40f);
        particles.spawnFloatingText(victim.hero.getPos() + Vec2{0.0f, -30.0f}, "免死結晶！保留原血無敵！", {255, 125, 145, 255}, 2, 1.2f);
    } else if (out == DamageOutcome::DIED) {
        // Scaling Respawn Timer: 4s early -> up to 15s late game!
        victim.maxRespawnTime = 4.0f + std::min(11.0f, matchTime / 18.0f);
        victim.respawnTimer = victim.maxRespawnTime;
        victim.attachedElement = ElementType::NONE;
        ++victim.deaths;
        ++attacker.kills;
        attacker.shop.addGold(40);
        audio.playSfx("combust");
        recordNetSfx(NET_SFX_COMBUST);
        recordNetEffect(1, ElementType::FIRE, victim.hero.getPos().x, victim.hero.getPos().y, 120.0f, 0.0f);
        shakeIntensity = 7.0f;
        shakeTimer = 0.22f;
        particles.spawnBurst(victim.hero.getPos(), 20, Constants::COLOR_ELECTRIC, 80.0f, 260.0f, 0.25f, 0.55f, 4.5f);
        particles.spawnFloatingText(victim.hero.getPos(), "擊殺英雄！+40G", {255, 225, 75, 255}, 2, 1.3f);
    }
}

void DuelManager::resolveElementOnMinion(LaneMinion& victim,
                                         DuelFighterState& attacker,
                                         ElementType incoming,
                                         float baseDmg,
                                         Vec2 hitDir,
                                         AudioManager& audio) {
    if (!victim.alive) return;
    DuelFighterState& enemyHero = (attacker.team == TeamSide::BLUE) ? p2 : p1;
    ElementType cur = victim.attachedElement;

    auto rewardMinionKill = [&](LaneMinion& m, bool isReact) {
        int g = isReact ? static_cast<int>(std::round(m.goldValue * 1.3f)) : m.goldValue;
        attacker.shop.addGold(g);
        ++attacker.minionKills;
        audio.playSfx("coin");
        particles.spawnFloatingText(m.pos + Vec2{0.0f, -12.0f}, "+" + std::to_string(g) + "G", {255, 220, 75, 255}, 1, 0.75f);
    };

    if (cur == ElementType::NONE || cur == incoming) {
        victim.applyElement(incoming);
        if (victim.takeDamage(baseDmg)) rewardMinionKill(victim, false);
        return;
    }

    ReactionType rx = lookupPairReaction(cur, incoming);
    victim.clearElement();
    float dMult = attacker.hero.getDamageMult();
    float rMult = attacker.hero.getReactionRadiusMult();

    if (rx == ReactionType::ELECTRO_CHARGE) {
        audio.playSfx("electro");
        recordNetSfx(NET_SFX_ELECTRO);
        particles.spawnFloatingText(victim.pos + Vec2{0.0f, -18.0f}, "感電連鎖!", Constants::COLOR_ELECTRIC, 1, 0.8f);
        if (victim.takeDamage(baseDmg * 1.4f)) rewardMinionKill(victim, true);

        int maxJumps = 3 + attacker.hero.getExtraChainJumps();
        Vec2 prev = victim.pos;
        float chainR = 175.0f * rMult;
        int jumped = 0;
        // Can chain onto enemy Hero too!
        if (enemyHero.respawnTimer <= 0.0f && Vec2::dist(prev, enemyHero.hero.getPos()) <= chainR) {
            particles.spawnLightning(prev, enemyHero.hero.getPos(), Constants::COLOR_ELECTRIC, 0.25f);
            prev = enemyHero.hero.getPos();
            applyDamageToFighter(enemyHero, attacker, 22.0f * dMult, true, audio);
            ++jumped;
        }
        for (auto& m : minions) {
            if (jumped >= maxJumps) break;
            if (!m.alive || m.team == attacker.team || &m == &victim) continue;
            if (Vec2::dist(prev, m.pos) <= chainR) {
                particles.spawnLightning(prev, m.pos, Constants::COLOR_ELECTRIC, 0.25f);
                prev = m.pos;
                if (m.takeDamage(24.0f * dMult)) rewardMinionKill(m, true);
                ++jumped;
            }
        }
    } else if (rx == ReactionType::COMBUSTION) {
        audio.playSfx("combust");
        recordNetSfx(NET_SFX_COMBUST);
        float rad = 115.0f * rMult;
        recordNetEffect(1, ElementType::FIRE, victim.pos.x, victim.pos.y, rad, 0.0f);
        particles.spawnShockwave(victim.pos, rad, Constants::COLOR_FIRE, Constants::COLOR_ACID, 0.32f);
        particles.spawnFloatingText(victim.pos + Vec2{0.0f, -18.0f}, "劇烈爆燃!", Constants::COLOR_FIRE, 1, 0.8f);
        for (auto& m : minions) {
            if (!m.alive || m.team == attacker.team) continue;
            if (Vec2::dist(victim.pos, m.pos) <= rad + m.radius) {
                m.knockbackVel += (m.pos - victim.pos).normalized() * 240.0f;
                if (m.takeDamage(42.0f * dMult)) rewardMinionKill(m, true);
            }
        }
        if (enemyHero.respawnTimer <= 0.0f && Vec2::dist(victim.pos, enemyHero.hero.getPos()) <= rad + enemyHero.hero.getRadius()) {
            applyDamageToFighter(enemyHero, attacker, 32.0f * dMult, true, audio);
        }
    } else if (rx == ReactionType::STEAM_BLAST) {
        audio.playSfx("steam");
        recordNetSfx(NET_SFX_STEAM);
        float rad = 130.0f * rMult;
        particles.spawnSteamCloud(victim.pos, rad, 3.2f);
        recordNetEffect(4, ElementType::WATER, victim.pos.x, victim.pos.y, rad, 0.0f);
        if (victim.takeDamage(24.0f * dMult)) rewardMinionKill(victim, true);
    } else if (rx == ReactionType::OVERLOAD) {
        audio.playSfx("electro");
        Vec2 d = hitDir.lengthSq() > 1e-4f ? hitDir.normalized() : Vec2{1.0f, 0.0f};
        Vec2 end = victim.pos + d * (260.0f * rMult);
        particles.spawnLaserBeam(victim.pos - d * 25.0f, end, {255, 135, 40, 255}, 0.26f);
        if (victim.takeDamage(42.0f * dMult)) rewardMinionKill(victim, true);
        if (enemyHero.respawnTimer <= 0.0f && Vec2::dist(end, enemyHero.hero.getPos()) <= 95.0f) {
            applyDamageToFighter(enemyHero, attacker, 28.0f * dMult, true, audio);
        }
    } else {
        // Corrosion / Electrolysis
        audio.playSfx("steam");
        victim.corrosionTimer = 3.5f;
        victim.vulnerableTimer = 3.5f;
        if (victim.takeDamage(30.0f * dMult)) rewardMinionKill(victim, true);
    }
}

void DuelManager::resolveElementOnHero(DuelFighterState& victim,
                                       DuelFighterState& attacker,
                                       ElementType incoming,
                                       float baseDmg,
                                       Vec2 hitDir,
                                       AudioManager& audio) {
    if (victim.respawnTimer > 0.0f) return;

    if (victim.elemStatusTimer <= 0.0f || victim.attachedElement == ElementType::NONE || victim.attachedElement == incoming) {
        victim.attachedElement = incoming;
        victim.elemStatusTimer = 4.0f;
        applyDamageToFighter(victim, attacker, baseDmg, true, audio);
        return;
    }

    ReactionType rx = lookupPairReaction(victim.attachedElement, incoming);
    victim.attachedElement = ElementType::NONE;
    victim.elemStatusTimer = 0.0f;
    float dMult = attacker.hero.getDamageMult();
    Vec2 vPos = victim.hero.getPos();

    if (rx == ReactionType::ELECTRO_CHARGE) {
        audio.playSfx("electro");
        particles.spawnFloatingText(vPos + Vec2{0.0f, -24.0f}, "感電連鎖!", Constants::COLOR_ELECTRIC, 2, 0.85f);
        applyDamageToFighter(victim, attacker, baseDmg * 1.45f, true, audio);
    } else if (rx == ReactionType::COMBUSTION) {
        audio.playSfx("combust");
        recordNetSfx(NET_SFX_COMBUST);
        recordNetEffect(1, ElementType::FIRE, victim.hero.getPos().x, victim.hero.getPos().y, 120.0f, 0.0f);
        particles.spawnShockwave(vPos, 115.0f, Constants::COLOR_FIRE, Constants::COLOR_ACID, 0.34f);
        particles.spawnFloatingText(vPos + Vec2{0.0f, -24.0f}, "劇烈爆燃!", Constants::COLOR_FIRE, 2, 0.85f);
        Vec2 kb = hitDir.lengthSq() > 1e-4f ? hitDir.normalized() : Vec2{1.0f, 0.0f};
        victim.hero.teleportClamped(vPos + kb * 42.0f);
        applyDamageToFighter(victim, attacker, 38.0f * dMult, true, audio);
    } else if (rx == ReactionType::STEAM_BLAST) {
        audio.playSfx("steam");
        particles.spawnSteamCloud(vPos, 125.0f, 3.2f);
        victim.slowTimer = 2.2f;
        particles.spawnFloatingText(vPos + Vec2{0.0f, -24.0f}, "高壓蒸氣!", Constants::COLOR_WATER, 2, 0.85f);
        applyDamageToFighter(victim, attacker, 24.0f * dMult, true, audio);
    } else if (rx == ReactionType::OVERLOAD) {
        audio.playSfx("electro");
        Vec2 d = hitDir.lengthSq() > 1e-4f ? hitDir.normalized() : Vec2{1.0f, 0.0f};
        particles.spawnLaserBeam(vPos - d * 35.0f, vPos + d * 220.0f, {255, 135, 40, 255}, 0.26f);
        particles.spawnFloatingText(vPos + Vec2{0.0f, -24.0f}, "超載雷射!", {255, 165, 55, 255}, 2, 0.85f);
        applyDamageToFighter(victim, attacker, 36.0f * dMult, true, audio);
    } else if (rx == ReactionType::CORROSION) {
        audio.playSfx("steam");
        victim.corrosionTimer = 3.5f;
        victim.vulnerableTimer = 3.5f;
        particles.spawnFloatingText(vPos + Vec2{0.0f, -24.0f}, "強酸腐蝕!", Constants::COLOR_ACID, 2, 0.85f);
        applyDamageToFighter(victim, attacker, 22.0f * dMult, true, audio);
    } else {
        audio.playSfx("combust");
        recordNetSfx(NET_SFX_COMBUST);
        recordNetEffect(1, ElementType::FIRE, victim.hero.getPos().x, victim.hero.getPos().y, 120.0f, 0.0f);
        victim.vulnerableTimer = 3.5f;
        victim.slowTimer = 2.0f;
        particles.spawnFloatingText(vPos + Vec2{0.0f, -24.0f}, "電解易傷!", {175, 255, 95, 255}, 2, 0.85f);
        applyDamageToFighter(victim, attacker, 30.0f * dMult, true, audio);
    }
}

void DuelManager::executeShopCursorAction(DuelFighterState& f, AudioManager& audio) {
    ReactorCore dummyCore;
    std::string msg;
    if (f.shopCursor < 8) {
        bool ok = f.shopSellMode
            ? f.shop.trySellStandard(f.shopCursor, f.hero, msg)
            : f.shop.tryPurchase(f.shopCursor, f.hero, dummyCore, msg);
        if (ok && !f.shopSellMode && f.shopCursor == static_cast<int>(EquipmentId::CORE_REPAIR)) {
            DefenseTower& friendlyTower = (f.team == TeamSide::BLUE) ? blueTower : redTower;
            if (!friendlyTower.isDestroyed()) {
                friendlyTower.hp = std::min(friendlyTower.maxHp, friendlyTower.hp + 35.0f);
                particles.spawnFloatingText(friendlyTower.pos + Vec2{0.0f, -34.0f}, "塔修復 +35 HP!", Constants::COLOR_ACID, 1, 1.0f);
            }
            msg += "（自家塔 +35 HP）";
        }
        audio.playSfx(ok ? (f.shopSellMode ? "coin" : "buy") : "hit");
    } else {
        bool ok = f.shop.tryBuyClutchGear(f.shopCursor - 8, msg);
        audio.playSfx(ok ? "buy" : "hit");
    }
    f.shopMsg = msg;
}

void DuelManager::handleKeyDown(SDL_Keycode key, AudioManager& audio) {
    if (matchOver) return;

    // P1 Controls (Left side)
    switch (key) {
        case SDLK_SPACE:
        case SDLK_g:
            fireFighterProjectiles(p1, audio);
            break;
        case SDLK_q:
            p1.hero.cycleElement(1);
            break;
        case SDLK_e:
            triggerFighterSkill(p1, p2, blueTower, audio);
            break;
        case SDLK_LSHIFT:
            if (p1.respawnTimer <= 0.0f && p1.hero.tryDash()) {
                audio.playSfx("dash");
                particles.spawnAfterimage(p1.hero.getPos(), p1.hero.getRadius(), p1.hero.getProfile().accentColor, 0.24f);
            }
            break;
        case SDLK_f:
            triggerFighterStasis(p1, audio);
            break;
        case SDLK_TAB:
        case SDLK_b:
            p1.shopOpen = !p1.shopOpen;
            p1.shopSellMode = false;
            break;
        default: break;
    }

    if (p1.shopOpen) {
        std::string msg;
        int slotKey = (key >= SDLK_1 && key <= SDLK_9) ? static_cast<int>(key - SDLK_1)
                    : (key == SDLK_0 ? 9 : (key == SDLK_MINUS ? 10 : -1));
        if (slotKey >= 0) {
            p1.shopCursor = slotKey;
            executeShopCursorAction(p1, audio);
        } else if (key == SDLK_x) {
            audio.playSfx(p1.shop.sellClutchGear(msg) ? "coin" : "hit");
            p1.shopMsg = msg;
        } else if (key == SDLK_c) {
            p1.shopSellMode = !p1.shopSellMode;
            p1.shopMsg = p1.shopSellMode ? "賣裝模式：按1~7賣舊裝" : "購買模式";
        }
    }

    // P2 Controls (Right side — active when P2 is human!)
    if (!p2IsAi) {
        switch (key) {
            case SDLK_RETURN:
            case SDLK_KP_ENTER:
                fireFighterProjectiles(p2, audio);
                break;
            case SDLK_SLASH:
                p2.hero.cycleElement(1);
                break;
            case SDLK_PERIOD:
                triggerFighterSkill(p2, p1, redTower, audio);
                break;
            case SDLK_RSHIFT:
                if (p2.respawnTimer <= 0.0f && p2.hero.tryDash()) {
                    audio.playSfx("dash");
                    particles.spawnAfterimage(p2.hero.getPos(), p2.hero.getRadius(), p2.hero.getProfile().accentColor, 0.24f);
                }
                break;
            case SDLK_COMMA:
                triggerFighterStasis(p2, audio);
                break;
            case SDLK_p:
                p2.shopOpen = !p2.shopOpen;
                p2.shopSellMode = false;
                break;
            default: break;
        }

        if (p2.shopOpen) {
            std::string msg;
            if (key == SDLK_LEFTBRACKET) {
                p2.shopCursor = (p2.shopCursor + 10) % 11;
            } else if (key == SDLK_RIGHTBRACKET) {
                p2.shopCursor = (p2.shopCursor + 1) % 11;
            } else if (key == SDLK_o || key == SDLK_BACKSLASH) {
                executeShopCursorAction(p2, audio);
            } else if (key == SDLK_BACKSPACE) {
                audio.playSfx(p2.shop.sellClutchGear(msg) ? "coin" : "hit");
                p2.shopMsg = msg;
            } else if (key == SDLK_l) {
                p2.shopSellMode = !p2.shopSellMode;
                p2.shopMsg = p2.shopSellMode ? "賣裝模式：按O賣選中裝" : "購買模式";
            }
        }
    }
}

void DuelManager::handleMouseClick(Vec2 mousePos, AudioManager& audio) {
    // Allow mouse clicking items in either open side-shop as a convenient bonus
    auto checkShopClick = [&](DuelFighterState& f, int baseX) {
        if (!f.shopOpen) return;
        for (int i = 0; i < 11; ++i) {
            SDL_Rect row{baseX + 10, 114 + i * 28, 222, 26};
            if (pointIn(mousePos, row)) {
                f.shopCursor = i;
                executeShopCursorAction(f, audio);
                return;
            }
        }
        SDL_Rect sellClutchBtn{baseX + 10, 430, 108, 30};
        SDL_Rect sellModeBtn{baseX + 124, 430, 108, 30};
        std::string msg;
        if (pointIn(mousePos, sellClutchBtn)) {
            audio.playSfx(f.shop.sellClutchGear(msg) ? "coin" : "hit");
            f.shopMsg = msg;
        } else if (pointIn(mousePos, sellModeBtn)) {
            f.shopSellMode = !f.shopSellMode;
        }
    };
    checkShopClick(p1, 12);
    checkShopClick(p2, Constants::SCREEN_WIDTH - 254);
}

void DuelManager::updateAiController(float dt, AudioManager& audio) {
    if (p2.respawnTimer > 0.0f) return;

    Vec2 pos = p2.hero.getPos();
    float hpRatio = p2.hero.getHp() / p2.hero.getMaxHp();

    // Pop Stasis if low HP and enemy projectiles are nearby
    if (hpRatio < 0.32f && p2.shop.getReadyClutchGear() == ClutchGearId::STASIS_SHIELD) {
        triggerFighterStasis(p2, audio);
    }

    // Decide desired lane X position: push behind friendly minions, retreat to Red Tower when low HP or inside Blue Tower range!
    float frontRedMinionX = RED_TOWER_POS.x - 110.0f;
    for (const auto& m : minions) {
        if (m.alive && m.team == TeamSide::RED) {
            frontRedMinionX = std::min(frontRedMinionX, m.pos.x);
        }
    }

    float desiredX = std::max(BLUE_TOWER_POS.x + 215.0f, frontRedMinionX + 55.0f);
    if (hpRatio < 0.35f) {
        desiredX = RED_TOWER_POS.x - 75.0f;
    }
    float desiredY = 360.0f + std::sin(matchTime * 2.1f) * 135.0f;

    Vec2 moveDir = (Vec2{desiredX, desiredY} - pos);
    if (moveDir.lengthSq() > 140.0f) {
        p2.hero.setMoveInput(moveDir.normalized());
    } else {
        p2.hero.setMoveInput({0.0f, std::cos(matchTime * 2.5f)});
    }

    if (hpRatio < 0.45f && p2.hero.tryDash()) {
        audio.playSfx("dash");
    }

    // Switch elements regularly to trigger real 6-element reactions!
    aiSwitchTimer -= dt;
    if (aiSwitchTimer <= 0.0f) {
        aiSwitchTimer = 1.6f;
        p2.hero.cycleElement(1);
    }

    aiShootTimer -= dt;
    if (aiShootTimer <= 0.0f) {
        aiShootTimer = 0.34f / p2.hero.getFireRateMult();
        fireFighterProjectiles(p2, audio);
    }

    if (p1.respawnTimer <= 0.0f && Vec2::dist(pos, p1.hero.getPos()) < 175.0f && p2.hero.canUseSkill()) {
        triggerFighterSkill(p2, p1, redTower, audio);
    }

    // AI Smart Shopping (buys clutch gear & upgrades automatically!)
    aiShopTimer -= dt;
    if (aiShopTimer <= 0.0f) {
        aiShopTimer = 2.5f;
        std::string msg;
        ReactorCore dummy;
        // If AI's clutch gear is on cooldown, sell it and swap to another clutch gear!
        ClutchGearId eq = p2.shop.getEquippedClutchGear();
        if (eq != ClutchGearId::NONE && p2.shop.getClutchCooldownRemaining(eq) > 5.0f) {
            p2.shop.sellClutchGear(msg);
        }
        if (p2.shop.getEquippedClutchGear() == ClutchGearId::NONE && p2.shop.getGold() >= 125) {
            if (!p2.shop.tryBuyClutchGear(0, msg)) {
                if (!p2.shop.tryBuyClutchGear(1, msg)) {
                    p2.shop.tryBuyClutchGear(2, msg);
                }
            }
        } else if ((hpRatio < 0.55f || redTower.hp < redTower.maxHp * 0.65f) &&
                   p2.shop.tryPurchase(static_cast<int>(EquipmentId::CORE_REPAIR), p2.hero, dummy, msg)) {
            redTower.hp = std::min(redTower.maxHp, redTower.hp + 35.0f);
        } else {
            for (int slot : {1, 0, 3, 2, 4}) {
                if (p2.shop.tryPurchase(slot, p2.hero, dummy, msg)) break;
            }
        }
    }
}

void DuelManager::update(float dt, const Uint8* keyState, AudioManager& audio) {
    if (matchOver) return;

    matchTime += dt;
    p1.shop.updateCooldowns(dt);
    p2.shop.updateCooldowns(dt);

    if (activeCutIn.active) {
        activeCutIn.timer -= dt;
        if (activeCutIn.timer <= 0.0f) activeCutIn.active = false;
    }
    if (hitStopTimer > 0.0f) {
        hitStopTimer = std::max(0.0f, hitStopTimer - dt);
        return;
    }
    if (shakeTimer > 0.0f) {
        shakeTimer = std::max(0.0f, shakeTimer - dt);
    }

    // Passive +1G / sec trickle gold for both sides
    goldTickTimer -= dt;
    if (goldTickTimer <= 0.0f) {
        goldTickTimer = 1.0f;
        p1.shop.addGold(1);
        p2.shop.addGold(1);
    }

    // Spawn symmetric minion waves every 7.0s
    waveTimer -= dt;
    if (waveTimer <= 0.0f) {
        waveTimer = 7.0f;
        spawnMinionWave();
    }

    // Hero movement inputs & status updates
    if (keyState) {
        Vec2 m1{0.0f, 0.0f};
        if (keyState[SDL_SCANCODE_W]) m1.y -= 1.0f;
        if (keyState[SDL_SCANCODE_S]) m1.y += 1.0f;
        if (keyState[SDL_SCANCODE_A]) m1.x -= 1.0f;
        if (keyState[SDL_SCANCODE_D]) m1.x += 1.0f;
        p1.hero.setMoveInput(m1);

        if (!p2IsAi && duelMode != DuelMode::NET_HOST) {
            Vec2 m2{0.0f, 0.0f};
            if (keyState[SDL_SCANCODE_UP])    m2.y -= 1.0f;
            if (keyState[SDL_SCANCODE_DOWN])  m2.y += 1.0f;
            if (keyState[SDL_SCANCODE_LEFT])  m2.x -= 1.0f;
            if (keyState[SDL_SCANCODE_RIGHT]) m2.x += 1.0f;
            p2.hero.setMoveInput(m2);
        }
    }

    if (duelMode == DuelMode::NET_HOST) {
        p2.hero.setMoveInput(remoteP2Move);
        p2.autoAimTarget = remoteP2Aim;
    }

    if (p2IsAi) {
        updateAiController(dt, audio);
    }

    auto updateFighter = [&](DuelFighterState& f, DuelFighterState& foe, Vec2 spawnPos) {
        if (f.respawnTimer > 0.0f) {
            f.respawnTimer -= dt;
            if (f.respawnTimer <= 0.0f) {
                f.respawnTimer = 0.0f;
                f.hero.respawnAt(spawnPos, 2.0f);
                particles.spawnShockwave(spawnPos, 85.0f, Constants::COLOR_REACTOR, Constants::COLOR_WHITE, 0.35f);
            }
            return;
        }
        if (f.elemStatusTimer > 0.0f) {
            f.elemStatusTimer = std::max(0.0f, f.elemStatusTimer - dt);
            if (f.elemStatusTimer <= 0.0f) f.attachedElement = ElementType::NONE;
        }
        if (f.slowTimer > 0.0f) f.slowTimer = std::max(0.0f, f.slowTimer - dt);
        if (f.vulnerableTimer > 0.0f) f.vulnerableTimer = std::max(0.0f, f.vulnerableTimer - dt);
        if (f.corrosionTimer > 0.0f) {
            f.corrosionTimer = std::max(0.0f, f.corrosionTimer - dt);
            applyDamageToFighter(f, foe, 10.0f * dt, true, audio);
        }

        float effDt = (f.slowTimer > 0.0f) ? (dt * 0.55f) : dt;
        f.hero.update(effDt);
        if (duelMode != DuelMode::NET_HOST) {
            f.autoAimTarget = computeSmartAimTarget(f);
            f.hero.setAimTarget(f.autoAimTarget);
        } else {
            f.hero.setAimTarget(f.autoAimTarget);
        }

        if (f.hero.consumeJustFinishedRevive()) {
            audio.playSfx("wave");
            particles.spawnShockwave(f.hero.getPos(), 165.0f, {255, 220, 75, 255}, Constants::COLOR_ACID, 0.40f);
        }
    };

    updateFighter(p1, p2, BLUE_SPAWN_POS);
    updateFighter(p2, p1, RED_SPAWN_POS);

    // Towers update & auto-fire (prioritize enemy minions in range, then enemy hero!)
    auto updateTower = [&](DefenseTower& tower, DuelFighterState& enemyHero) {
        tower.update(dt);
        if (tower.isDestroyed() || tower.fireCooldown > 0.0f) return;

        Vec2 targetPos{};
        bool hasTarget = false;
        float bestD = tower.attackRange;
        for (const auto& m : minions) {
            if (!m.alive || m.team == tower.team) continue;
            float d = Vec2::dist(tower.pos, m.pos);
            if (d <= bestD) {
                bestD = d;
                targetPos = m.pos;
                hasTarget = true;
            }
        }
        if (!hasTarget && enemyHero.respawnTimer <= 0.0f &&
            Vec2::dist(tower.pos, enemyHero.hero.getPos()) <= tower.attackRange) {
            targetPos = enemyHero.hero.getPos();
            hasTarget = true;
        }

        if (hasTarget) {
            tower.fireCooldown = 0.95f;
            DuelProjectile tp;
            tp.team = tower.team;
            tp.fromTower = true;
            tp.pos = tower.pos;
            tp.vel = (targetPos - tower.pos).normalized() * 460.0f;
            tp.radius = 9.0f;
            tp.damage = 28.0f;
            tp.lifetime = 0.8f;
            projectiles.push_back(tp);
        }
    };

    updateTower(blueTower, p2);
    updateTower(redTower, p1);

    // Update Lane Minions
    for (size_t i = 0; i < minions.size(); ++i) {
        LaneMinion& m = minions[i];
        if (!m.alive) continue;
        m.animTimer += dt;
        if (m.statusTimer > 0.0f) {
            m.statusTimer -= dt;
            if (m.statusTimer <= 0.0f) m.attachedElement = ElementType::NONE;
        }
        if (m.slowTimer > 0.0f) m.slowTimer = std::max(0.0f, m.slowTimer - dt);
        if (m.vulnerableTimer > 0.0f) m.vulnerableTimer = std::max(0.0f, m.vulnerableTimer - dt);
        if (m.hitFlashTimer > 0.0f) m.hitFlashTimer = std::max(0.0f, m.hitFlashTimer - dt);
        if (m.attackCooldown > 0.0f) m.attackCooldown = std::max(0.0f, m.attackCooldown - dt);
        if (m.corrosionTimer > 0.0f) {
            m.corrosionTimer = std::max(0.0f, m.corrosionTimer - dt);
            m.takeDamage(12.0f * dt);
            if (!m.alive) continue;
        }
        if (m.knockbackVel.lengthSq() > 1.0f) m.knockbackVel *= std::exp(-6.5f * dt);
        else m.knockbackVel = {0.0f, 0.0f};

        // Check SteamCloud slow
        for (const auto& c : particles.getSteamClouds()) {
            if (Vec2::dist(m.pos, c.center) <= c.radius + m.radius) {
                m.slowTimer = std::max(m.slowTimer, 0.3f);
            }
        }

        DefenseTower& enemyTower = (m.team == TeamSide::BLUE) ? redTower : blueTower;
        DuelFighterState& enemyHero = (m.team == TeamSide::BLUE) ? p2 : p1;
        DuelFighterState& friendlyHero = (m.team == TeamSide::BLUE) ? p1 : p2;

        float attackRange = m.ranged ? 155.0f : 32.0f;
        Vec2 targetPos = enemyTower.pos;
        int targetKind = 2; // 0 = minion, 1 = hero, 2 = tower
        size_t targetMinionIdx = 0;
        float bestDist = Vec2::dist(m.pos, enemyTower.pos) - enemyTower.radius;

        for (size_t j = 0; j < minions.size(); ++j) {
            if (i == j || !minions[j].alive || minions[j].team == m.team) continue;
            float d = Vec2::dist(m.pos, minions[j].pos);
            if (d < 210.0f && d < bestDist) {
                bestDist = d;
                targetPos = minions[j].pos;
                targetKind = 0;
                targetMinionIdx = j;
            }
        }
        if (targetKind == 2 && enemyHero.respawnTimer <= 0.0f) {
            float dh = Vec2::dist(m.pos, enemyHero.hero.getPos());
            if (dh < 145.0f && dh < bestDist) {
                bestDist = dh;
                targetPos = enemyHero.hero.getPos();
                targetKind = 1;
            }
        }

        if (bestDist <= attackRange) {
            m.pos += m.knockbackVel * dt;
            if (m.attackCooldown <= 0.0f) {
                m.attackCooldown = 1.15f;
                float dmgScale = 1.0f + matchTime / 180.0f;
                if (m.ranged) {
                    DuelProjectile mp;
                    mp.team = m.team;
                    mp.fromMinion = true;
                    mp.pos = m.pos;
                    mp.vel = (targetPos - m.pos).normalized() * 300.0f;
                    mp.radius = 5.5f;
                    mp.damage = 9.0f * dmgScale;
                    mp.lifetime = 0.8f;
                    projectiles.push_back(mp);
                } else {
                    if (targetKind == 0) minions[targetMinionIdx].takeDamage(11.0f * dmgScale);
                    else if (targetKind == 1) applyDamageToFighter(enemyHero, friendlyHero, 9.0f * dmgScale, true, audio);
                    else enemyTower.takeDamage(10.0f * dmgScale);
                }
            }
        } else {
            float spd = (m.slowTimer > 0.0f) ? (m.speed * 0.45f) : m.speed;
            m.vel = (targetPos - m.pos).normalized() * spd + m.knockbackVel;
            m.pos += m.vel * dt;
        }
    }

    // Update DuelProjectiles & Collisions
    for (auto& pr : projectiles) {
        if (!pr.alive) continue;
        pr.update(dt);
        if (!pr.alive) continue;

        DuelFighterState& attacker = (pr.team == TeamSide::BLUE) ? p1 : p2;
        DuelFighterState& enemyHero = (pr.team == TeamSide::BLUE) ? p2 : p1;
        DefenseTower& enemyTower = (pr.team == TeamSide::BLUE) ? redTower : blueTower;

        // 1) Hit enemy Hero
        if (enemyHero.respawnTimer <= 0.0f && enemyHero.hero.isAlive()) {
            float hr = pr.radius + enemyHero.hero.getRadius();
            if (Vec2::distSq(pr.pos, enemyHero.hero.getPos()) <= hr * hr) {
                pr.alive = false;
                if (pr.element != ElementType::NONE) {
                    resolveElementOnHero(enemyHero, attacker, pr.element, pr.damage, pr.vel.normalized(), audio);
                } else {
                    applyDamageToFighter(enemyHero, attacker, pr.damage, true, audio);
                }
                continue;
            }
        }

        // 2) Hit enemy Minion
        bool hitMinion = false;
        for (auto& m : minions) {
            if (!m.alive || m.team == pr.team) continue;
            float mr = pr.radius + m.radius;
            if (Vec2::distSq(pr.pos, m.pos) <= mr * mr) {
                pr.alive = false;
                hitMinion = true;
                if (pr.element != ElementType::NONE) {
                    resolveElementOnMinion(m, attacker, pr.element, pr.damage * 1.15f, pr.vel.normalized(), audio);
                } else {
                    if (m.takeDamage(pr.damage) && pr.fromTower) {
                        // Tower kill gives partial assist gold if hero is nearby
                        if (Vec2::dist(attacker.hero.getPos(), m.pos) < 320.0f) attacker.shop.addGold(3);
                    }
                }
                break;
            }
        }
        if (hitMinion) continue;

        // 3) Hit enemy Tower (Note: Clutch Gear does NOT protect Towers!)
        if (!enemyTower.isDestroyed() && !pr.fromTower) {
            float tr = pr.radius + enemyTower.radius;
            if (Vec2::distSq(pr.pos, enemyTower.pos) <= tr * tr) {
                pr.alive = false;
                enemyTower.takeDamage(pr.damage * 0.75f);
                particles.spawnBurst(pr.pos, 6, Constants::COLOR_ELECTRIC, 40.0f, 130.0f, 0.15f, 0.30f, 3.2f);
                audio.playSfx("hit");
            }
        }
    }

    particles.update(dt);

    minions.erase(std::remove_if(minions.begin(), minions.end(), [](const LaneMinion& m) { return !m.alive; }), minions.end());
    projectiles.erase(std::remove_if(projectiles.begin(), projectiles.end(), [](const DuelProjectile& p) { return !p.alive; }), projectiles.end());

    if (blueTower.isDestroyed()) {
        matchOver = true;
        winner = TeamSide::RED;
        audio.playSfx("victory");
        recordNetSfx(NET_SFX_VICTORY);
    } else if (redTower.isDestroyed()) {
        matchOver = true;
        winner = TeamSide::BLUE;
        audio.playSfx("victory");
        recordNetSfx(NET_SFX_VICTORY);
    }
}

// ============================================================================
// Network Multiplayer Host & Client Methods (Full Story-Mode Mouse+Keyboard!)
// ============================================================================

void DuelManager::handleHostKeyDown(SDL_Keycode key, AudioManager& audio) {
    if (matchOver) return;
    if (key == SDLK_b || key == SDLK_TAB) {
        p1.shopOpen = !p1.shopOpen;
        p1.shopSellMode = false;
        return;
    }
    if (p1.shopOpen) {
        std::string msg;
        int slotKey = (key >= SDLK_1 && key <= SDLK_9) ? static_cast<int>(key - SDLK_1)
                    : (key == SDLK_0 ? 9 : (key == SDLK_MINUS ? 10 : -1));
        if (slotKey >= 0) {
            p1.shopCursor = slotKey;
            executeShopCursorAction(p1, audio);
            return;
        } else if (key == SDLK_x) {
            audio.playSfx(p1.shop.sellClutchGear(msg) ? "coin" : "hit");
            p1.shopMsg = msg;
            return;
        } else if (key == SDLK_c || key == SDLK_s) {
            p1.shopSellMode = !p1.shopSellMode;
            p1.shopMsg = p1.shopSellMode ? "賣裝模式：按1~7賣舊裝" : "購買模式";
            return;
        }
    }

    switch (key) {
        case SDLK_1: p1.hero.setElement(ElementType::FIRE); break;
        case SDLK_2: p1.hero.setElement(ElementType::WATER); break;
        case SDLK_3: p1.hero.setElement(ElementType::ELECTRIC); break;
        case SDLK_4: p1.hero.setElement(ElementType::ACID); break;
        case SDLK_SPACE:
        case SDLK_LSHIFT:
            if (p1.respawnTimer <= 0.0f && p1.hero.tryDash()) {
                audio.playSfx("dash");
                recordNetSfx(NET_SFX_DASH);
                particles.spawnAfterimage(p1.hero.getPos(), p1.hero.getRadius(), p1.hero.getProfile().accentColor, 0.24f);
            }
            break;
        case SDLK_e:
            triggerFighterSkill(p1, p2, blueTower, audio);
            break;
        case SDLK_q:
            triggerFighterStasis(p1, audio);
            break;
        default: break;
    }
}

void DuelManager::handleHostMouseDown(int button, Vec2 mousePos, AudioManager& audio) {
    if (matchOver) return;
    p1.autoAimTarget = mousePos;
    p1.hero.setAimTarget(mousePos);

    if (button == SDL_BUTTON_LEFT) {
        if (p1.shopOpen) {
            SDL_Rect panel{12, 82, 242, 412};
            if (pointIn(mousePos, panel)) {
                handleMouseClick(mousePos, audio);
                return;
            }
        }
        fireFighterProjectiles(p1, audio);
    } else if (button == SDL_BUTTON_RIGHT) {
        triggerFighterSkill(p1, p2, blueTower, audio);
    }
}

void DuelManager::handleHostMouseWheel(int wheelY) {
    if (wheelY > 0) p1.hero.cycleElement(1);
    else if (wheelY < 0) p1.hero.cycleElement(-1);
}

void DuelManager::applyRemoteP2Input(const NetInputPacket& in, AudioManager& audio) {
    if (matchOver) return;
    remoteP2Move = {in.moveX, in.moveY};
    remoteP2Aim = {in.aimX, in.aimY};
    p2.autoAimTarget = remoteP2Aim;
    p2.hero.setAimTarget(remoteP2Aim);

    if (in.setElement >= 1 && in.setElement <= 4) {
        p2.hero.setElement(static_cast<ElementType>(in.setElement));
    }
    if (in.actionMask & NET_ACT_CYCLE_NEXT) p2.hero.cycleElement(1);
    if (in.actionMask & NET_ACT_CYCLE_PREV) p2.hero.cycleElement(-1);
    if (in.skinId < Cosmetics::MAX_SKINS_PER_CHAR) p2.hero.setSkin(in.skinId);
    if (in.emoteId >= 1 && in.emoteId <= Cosmetics::TOTAL_EMOTES) {
        p2.hero.triggerEmote(static_cast<int>(in.emoteId) - 1);
    }
    if (in.actionMask & NET_ACT_SHOOT) fireFighterProjectiles(p2, audio);
    if (in.actionMask & NET_ACT_ULT) triggerFighterSkill(p2, p1, redTower, audio);
    if (in.actionMask & NET_ACT_STASIS) triggerFighterStasis(p2, audio);
    if (in.actionMask & NET_ACT_DASH) {
        if (p2.respawnTimer <= 0.0f && p2.hero.tryDash()) {
            audio.playSfx("dash");
            recordNetSfx(NET_SFX_DASH);
            particles.spawnAfterimage(p2.hero.getPos(), p2.hero.getRadius(), p2.hero.getProfile().accentColor, 0.24f);
        }
    }

    auto shopAct = static_cast<NetShopAction>(in.shopAction);
    if (shopAct != NetShopAction::NONE) {
        std::string msg;
        if (shopAct == NetShopAction::BUY_STD && in.shopSlot < 8) {
            p2.shopCursor = in.shopSlot;
            p2.shopSellMode = false;
            executeShopCursorAction(p2, audio);
            recordNetSfx(NET_SFX_BUY);
        } else if (shopAct == NetShopAction::SELL_STD && in.shopSlot < 8) {
            p2.shopCursor = in.shopSlot;
            p2.shopSellMode = true;
            executeShopCursorAction(p2, audio);
            p2.shopSellMode = false;
            recordNetSfx(NET_SFX_COIN);
        } else if (shopAct == NetShopAction::BUY_CLUTCH && in.shopSlot < 3) {
            p2.shopCursor = 8 + in.shopSlot;
            executeShopCursorAction(p2, audio);
            recordNetSfx(NET_SFX_BUY);
        } else if (shopAct == NetShopAction::SELL_CLUTCH) {
            p2.shop.sellClutchGear(msg);
            p2.shopMsg = msg;
            recordNetSfx(NET_SFX_COIN);
        }
    }
}

void DuelManager::updateHost(float dt, const Uint8* keyState, Vec2 p1MousePos, bool p1HoldFire, AudioManager& audio) {
    p1.autoAimTarget = p1MousePos;
    p1.hero.setAimTarget(p1MousePos);
    if (p1HoldFire && !matchOver) {
        fireFighterProjectiles(p1, audio);
    }
    update(dt, keyState, audio);
}

void DuelManager::buildSnapshot(NetDuelSnapshot& out) {
    out = NetDuelSnapshot{};
    out.tick = ++netSnapshotTick;
    out.matchTime = matchTime;
    out.matchOver = matchOver ? 1 : 0;
    out.winnerTeam = static_cast<uint8_t>(winner);
    out.cutInActive = activeCutIn.active ? 1 : 0;
    out.cutInTimer = activeCutIn.timer;
    out.cutInCharId = static_cast<uint8_t>(
        (activeCutIn.charName == getCharacterProfile(CharacterId::HACHIWARE).name) ? CharacterId::HACHIWARE :
        (activeCutIn.charName == getCharacterProfile(CharacterId::USAGI).name)     ? CharacterId::USAGI :
        (activeCutIn.charName == getCharacterProfile(CharacterId::MOMONGA).name)   ? CharacterId::MOMONGA :
                                                                                     CharacterId::CHIIKAWA);
    out.blueTowerHp = blueTower.hp;
    out.blueTowerMaxHp = blueTower.maxHp;
    out.redTowerHp = redTower.hp;
    out.redTowerMaxHp = redTower.maxHp;
    out.sfxMask = pendingNetSfxMask;
    pendingNetSfxMask = 0;

    auto packFighter = [](const DuelFighterState& f, NetFighterSnap& dst) {
        dst.charId = static_cast<uint8_t>(f.hero.getProfile().id);
        dst.skinId = static_cast<uint8_t>(f.hero.getSkinId());
        dst.activeEmote = f.hero.getEmoteBubble().active()
                        ? static_cast<uint8_t>(f.hero.getEmoteBubble().emoteId + 1) : 0u;
        dst.currentElement = static_cast<uint8_t>(f.hero.getCurrentElement());
        dst.attachedElement = static_cast<uint8_t>(f.attachedElement);
        uint8_t flags = 0;
        if (f.hero.isAlive()) flags |= (1u << 0);
        if (f.hero.isInvulnerable()) flags |= (1u << 1);
        if (f.hero.isInStasis()) flags |= (1u << 2);
        if (f.hero.isReviving()) flags |= (1u << 3);
        if (f.hero.isDashing()) flags |= (1u << 4);
        dst.statusFlags = flags;
        dst.x = f.hero.getPos().x;
        dst.y = f.hero.getPos().y;
        dst.aimX = f.autoAimTarget.x;
        dst.aimY = f.autoAimTarget.y;
        dst.hp = f.hero.getHp();
        dst.maxHp = f.hero.getMaxHp();
        dst.respawnTimer = f.respawnTimer;
        dst.skillCd = f.hero.getSkillCooldownTimer();
        dst.dashCd = f.hero.getDashCooldownTimer();
        dst.gold = f.shop.getGold();
        dst.kills = static_cast<int16_t>(f.kills);
        dst.deaths = static_cast<int16_t>(f.deaths);
        dst.minionKills = static_cast<int16_t>(f.minionKills);
        const auto& items = f.shop.getItems();
        for (size_t i = 0; i < items.size() && i < 8; ++i) {
            dst.itemLevels[i] = static_cast<uint8_t>(items[i].level);
        }
        dst.clutchGearId = static_cast<uint8_t>(f.shop.getEquippedClutchGear());
        dst.clutchCdSec[0] = static_cast<uint8_t>(std::ceil(f.shop.getClutchCooldownRemaining(ClutchGearId::REVIVE_ARMOR)));
        dst.clutchCdSec[1] = static_cast<uint8_t>(std::ceil(f.shop.getClutchCooldownRemaining(ClutchGearId::DEATH_DEFIANCE)));
        dst.clutchCdSec[2] = static_cast<uint8_t>(std::ceil(f.shop.getClutchCooldownRemaining(ClutchGearId::STASIS_SHIELD)));
    };
    packFighter(p1, out.p1);
    packFighter(p2, out.p2);

    out.minionCount = static_cast<uint8_t>(std::min<size_t>(minions.size(), NetDuelSnapshot::MAX_MINIONS));
    for (uint8_t i = 0; i < out.minionCount; ++i) {
        const auto& m = minions[i];
        out.minions[i] = {
            static_cast<uint8_t>(m.team), static_cast<uint8_t>(m.ranged ? 1 : 0),
            static_cast<uint8_t>(m.attachedElement), static_cast<uint8_t>(m.hitFlashTimer > 0.0f ? 1 : 0),
            m.pos.x, m.pos.y, m.hp, m.maxHp
        };
    }

    out.projCount = static_cast<uint8_t>(std::min<size_t>(projectiles.size(), NetDuelSnapshot::MAX_PROJS));
    for (uint8_t i = 0; i < out.projCount; ++i) {
        const auto& pr = projectiles[i];
        out.projs[i] = {
            static_cast<uint8_t>(pr.team), static_cast<uint8_t>(pr.fromTower ? 1 : 0),
            static_cast<uint8_t>(pr.element), static_cast<uint8_t>(std::round(pr.radius)),
            pr.pos.x, pr.pos.y
        };
    }

    out.effectCount = static_cast<uint8_t>(std::min<size_t>(pendingNetEffects.size(), NetDuelSnapshot::MAX_EFFECTS));
    for (uint8_t i = 0; i < out.effectCount; ++i) {
        out.effects[i] = pendingNetEffects[i];
    }
    pendingNetEffects.clear();
}

bool DuelManager::handleClientShopClick(Vec2 mousePos, NetShopAction& outAct, uint8_t& outSlot) {
    outAct = NetShopAction::NONE;
    outSlot = 0;
    if (!p2.shopOpen) return false;
    const int baseX = Constants::SCREEN_WIDTH - 254;
    SDL_Rect panel{baseX, 82, 242, 412};
    if (!pointIn(mousePos, panel)) return false;

    for (int i = 0; i < 11; ++i) {
        SDL_Rect row{baseX + 10, 114 + i * 28, 222, 26};
        if (pointIn(mousePos, row)) {
            p2.shopCursor = i;
            if (i < 8) {
                outAct = p2.shopSellMode ? NetShopAction::SELL_STD : NetShopAction::BUY_STD;
                outSlot = static_cast<uint8_t>(i);
            } else {
                outAct = NetShopAction::BUY_CLUTCH;
                outSlot = static_cast<uint8_t>(i - 8);
            }
            return true;
        }
    }
    SDL_Rect sellClutchBtn{baseX + 10, 430, 108, 30};
    SDL_Rect sellModeBtn{baseX + 124, 430, 108, 30};
    if (pointIn(mousePos, sellClutchBtn)) {
        outAct = NetShopAction::SELL_CLUTCH;
        return true;
    }
    if (pointIn(mousePos, sellModeBtn)) {
        p2.shopSellMode = !p2.shopSellMode;
        return true;
    }
    return true;
}

void DuelManager::applySnapshot(const NetDuelSnapshot& snap, AudioManager& audio) {
    matchTime = snap.matchTime;
    matchOver = (snap.matchOver != 0);
    winner = static_cast<TeamSide>(snap.winnerTeam);

    if (snap.blueTowerHp < blueTower.hp - 0.5f) blueTower.damageFlash = 0.14f;
    if (snap.redTowerHp < redTower.hp - 0.5f) redTower.damageFlash = 0.14f;
    blueTower.hp = snap.blueTowerHp;
    blueTower.maxHp = snap.blueTowerMaxHp;
    redTower.hp = snap.redTowerHp;
    redTower.maxHp = snap.redTowerMaxHp;

    if (snap.cutInActive) {
        const CharacterProfile& cp = getCharacterProfile(static_cast<CharacterId>(std::min<uint8_t>(snap.cutInCharId, CHARACTER_COUNT - 1)));
        activeCutIn.active = true;
        activeCutIn.maxDuration = 0.65f;
        activeCutIn.timer = snap.cutInTimer;
        activeCutIn.spriteKey = cp.spriteKey;
        activeCutIn.charName = cp.name;
        activeCutIn.skillLine = cp.skillDesc;
        activeCutIn.accentColor = cp.accentColor;
    } else {
        activeCutIn.active = false;
    }

    auto unpackFighter = [](const NetFighterSnap& src, DuelFighterState& dst) {
        CharacterId cid = static_cast<CharacterId>(std::min<uint8_t>(src.charId, CHARACTER_COUNT - 1));
        if (dst.hero.getProfile().id != cid) {
            dst.hero.setCharacter(cid);
        }
        dst.hero.setSkin(src.skinId);
        if (src.activeEmote >= 1 && src.activeEmote <= Cosmetics::TOTAL_EMOTES) {
            int emId = static_cast<int>(src.activeEmote) - 1;
            if (!dst.hero.getEmoteBubble().active() || dst.hero.getEmoteBubble().emoteId != emId) {
                dst.hero.triggerEmote(emId);
            }
        } else {
            dst.hero.clearEmote();
        }
        dst.hero.syncFromNetwork(
            {src.x, src.y}, {src.aimX, src.aimY}, src.hp, src.maxHp,
            static_cast<ElementType>(src.currentElement),
            (src.statusFlags & (1u << 0)) != 0,
            (src.statusFlags & (1u << 1)) != 0,
            (src.statusFlags & (1u << 2)) != 0,
            (src.statusFlags & (1u << 3)) != 0,
            (src.statusFlags & (1u << 4)) != 0,
            src.skillCd, src.dashCd);
        dst.autoAimTarget = {src.aimX, src.aimY};
        dst.attachedElement = static_cast<ElementType>(src.attachedElement);
        dst.respawnTimer = src.respawnTimer;
        dst.kills = src.kills;
        dst.deaths = src.deaths;
        dst.minionKills = src.minionKills;
        dst.shop.syncFromNetwork(src.gold, src.itemLevels, static_cast<ClutchGearId>(src.clutchGearId), src.clutchCdSec);
    };
    unpackFighter(snap.p1, p1);
    unpackFighter(snap.p2, p2);

    minions.clear();
    minions.reserve(snap.minionCount);
    for (uint8_t i = 0; i < snap.minionCount; ++i) {
        const auto& sm = snap.minions[i];
        LaneMinion m;
        m.team = static_cast<TeamSide>(sm.team);
        m.ranged = (sm.ranged != 0);
        m.radius = m.ranged ? 12.0f : 14.0f;
        m.pos = {sm.x, sm.y};
        m.hp = sm.hp;
        m.maxHp = sm.maxHp;
        m.attachedElement = static_cast<ElementType>(sm.attachedElement);
        m.hitFlashTimer = sm.hitFlash ? 0.08f : 0.0f;
        m.alive = true;
        minions.push_back(m);
    }

    projectiles.clear();
    projectiles.reserve(snap.projCount);
    for (uint8_t i = 0; i < snap.projCount; ++i) {
        const auto& sp = snap.projs[i];
        DuelProjectile pr;
        pr.team = static_cast<TeamSide>(sp.team);
        pr.fromTower = (sp.fromTower != 0);
        pr.element = static_cast<ElementType>(sp.element);
        pr.radius = static_cast<float>(sp.radius);
        pr.pos = {sp.x, sp.y};
        pr.alive = true;
        projectiles.push_back(pr);
    }

    for (uint8_t i = 0; i < snap.effectCount; ++i) {
        const auto& ef = snap.effects[i];
        SDL_Color col = getElementColor(static_cast<ElementType>(ef.element));
        if (ef.kind == 1) particles.spawnShockwave({ef.x1, ef.y1}, ef.x2, col, Constants::COLOR_ELECTRIC, 0.34f);
        else if (ef.kind == 4) particles.spawnSteamCloud({ef.x1, ef.y1}, ef.x2, 3.0f);
    }

    if (snap.sfxMask & NET_SFX_SHOOT)   audio.playSfx("shoot");
    if (snap.sfxMask & NET_SFX_HIT)     audio.playSfx("hit");
    if (snap.sfxMask & NET_SFX_COIN)    audio.playSfx("coin");
    if (snap.sfxMask & NET_SFX_BUY)     audio.playSfx("buy");
    if (snap.sfxMask & NET_SFX_DASH)    audio.playSfx("dash");
    if (snap.sfxMask & NET_SFX_ULT)     audio.playSfx("ult");
    if (snap.sfxMask & NET_SFX_ELECTRO) audio.playSfx("electro");
    if (snap.sfxMask & NET_SFX_COMBUST) audio.playSfx("combust");
    if (snap.sfxMask & NET_SFX_STEAM)   audio.playSfx("steam");
    if (snap.sfxMask & NET_SFX_VICTORY) audio.playSfx("victory");
}

void DuelManager::updateClientVisuals(float dt, Vec2 localP2MousePos) {
    p2.autoAimTarget = localP2MousePos;
    p2.hero.setAimTarget(localP2MousePos);
    blueTower.update(dt);
    redTower.update(dt);
    particles.update(dt);
    if (activeCutIn.active) {
        activeCutIn.timer = std::max(0.0f, activeCutIn.timer - dt);
        if (activeCutIn.timer <= 0.0f) activeCutIn.active = false;
    }
}

void DuelManager::renderFighterSideShop(SDL_Renderer* renderer,
                                        const DuelFighterState& f,
                                        const TextureManager& /*textures*/,
                                        const UIManager& ui,
                                        Vec2 mousePos) const {
    if (!f.shopOpen) return;
    const bool isLeft = (f.team == TeamSide::BLUE);
    const int baseX = isLeft ? 12 : (Constants::SCREEN_WIDTH - 254);
    SDL_Color teamCol = isLeft ? Constants::COLOR_REACTOR : SDL_Color{255, 110, 140, 255};

    SDL_Rect panel{baseX, 82, 242, 412};
    ui.drawPublicPanel(renderer, panel, f.shopSellMode ? Constants::COLOR_DANGER : teamCol, false, 188);

    std::string hdr = isNetworkMatch()
        ? (isLeft ? "藍方商店 (點選或1~0,-/X賣)" : "紅方商店 (點選或1~0,-/X賣)")
        : (isLeft ? "P1 商店 (1~0,-買/X賣)" : "P2 商店 ([]選/O買/Del賣)");
    ui.drawPublicText(renderer, hdr, baseX + 10, 90, teamCol, 1, false);

    const auto& stdItems = f.shop.getItems();
    const auto& clItems = f.shop.getClutchItems();

    for (int i = 0; i < 11; ++i) {
        SDL_Rect row{baseX + 10, 114 + i * 28, 222, 26};
        bool selected = (f.shopCursor == i);
        ui.drawPublicPanel(renderer, row, selected ? Constants::COLOR_ELECTRIC : Constants::COLOR_TEXT_DIM, selected, 205);

        if (i < 8) {
            const auto& it = stdItems[static_cast<size_t>(i)];
            std::ostringstream lbl, right;
            lbl << "[" << (i + 1) << "] " << it.name << " Lv" << it.level;
            if (f.shopSellMode) {
                right << (f.shop.canSellStandard(i) ? ("+" + std::to_string(f.shop.getStandardSellRefund(i)) + "G") : "-");
            } else {
                right << (it.isMaxed() ? "滿" : (std::to_string(it.getCurrentCost()) + "G"));
            }
            ui.drawPublicText(renderer, lbl.str(), row.x + 6, row.y + 4, Constants::COLOR_WHITE, 1, false);
            ui.drawPublicText(renderer, right.str(), row.x + 168, row.y + 4, {255, 220, 75, 255}, 1, false);
        } else {
            const auto& ci = clItems[static_cast<size_t>(i - 8)];
            bool eq = (f.shop.getEquippedClutchGear() == ci.id);
            float cd = f.shop.getClutchCooldownRemaining(ci.id);
            std::ostringstream lbl, right;
            lbl << "★ " << ci.name;
            if (eq) right << "裝備中";
            else if (cd > 0.0f) right << static_cast<int>(std::ceil(cd)) << "s";
            else right << ci.cost << "G";
            ui.drawPublicText(renderer, lbl.str(), row.x + 6, row.y + 4, ci.accentColor, 1, false);
            ui.drawPublicText(renderer, right.str(), row.x + 164, row.y + 4, eq ? Constants::COLOR_ACID : SDL_Color{255, 220, 75, 255}, 1, false);
        }
    }

    SDL_Rect sellClutchBtn{baseX + 10, 430, 108, 30};
    SDL_Rect sellModeBtn{baseX + 124, 430, 108, 30};
    ui.drawPublicButton(renderer, sellClutchBtn, isLeft ? "[X]秒賣" : "[Del]秒賣", Constants::COLOR_DANGER, pointIn(mousePos, sellClutchBtn), 1);
    ui.drawPublicButton(renderer, sellModeBtn, f.shopSellMode ? "回購買" : (isLeft ? "[C]賣裝" : "[L]賣裝"), Constants::COLOR_ELECTRIC, pointIn(mousePos, sellModeBtn), 1);

    if (!f.shopMsg.empty()) {
        ui.drawPublicText(renderer, f.shopMsg, baseX + 121, 466, Constants::COLOR_ELECTRIC, 1, true);
    }
}

void DuelManager::renderDuelHUD(SDL_Renderer* renderer,
                                const TextureManager& textures,
                                const UIManager& ui,
                                bool /*audioMuted*/) const {
    // Top Scoreboard Banner: Blue Tower HP | Match Clock & Score | Red Tower HP
    SDL_Rect topBar{Constants::SCREEN_WIDTH / 2 - 360, 10, 720, 58};
    ui.drawPublicPanel(renderer, topBar, {255, 130, 175, 255}, false, 215);

    // Blue Tower Bar
    float bRatio = std::clamp(blueTower.hp / blueTower.maxHp, 0.0f, 1.0f);
    ui.drawPublicText(renderer, "P1 藍塔 " + std::to_string(static_cast<int>(std::ceil(blueTower.hp))), topBar.x + 18, 16, Constants::COLOR_REACTOR, 1, false);
    SDL_Rect bBg{topBar.x + 18, 40, 210, 14};
    SDL_Rect bFg{bBg.x + 1, bBg.y + 1, static_cast<int>(208 * bRatio), 12};
    SDL_SetRenderDrawColor(renderer, 16, 22, 34, 235); SDL_RenderFillRect(renderer, &bBg);
    SDL_SetRenderDrawColor(renderer, 0, 229, 255, 240); SDL_RenderFillRect(renderer, &bFg);

    // Center Clock & K/D Score
    int mins = static_cast<int>(matchTime) / 60;
    int secs = static_cast<int>(matchTime) % 60;
    std::ostringstream centerScore;
    centerScore << p1.kills << "  :  " << p2.kills << "   (" << mins << ":" << (secs < 10 ? "0" : "") << secs << ")";
    ui.drawPublicText(renderer, centerScore.str(), Constants::SCREEN_WIDTH / 2, 22, Constants::COLOR_WHITE, 2, true);

    // Red Tower Bar
    float rRatio = std::clamp(redTower.hp / redTower.maxHp, 0.0f, 1.0f);
    ui.drawPublicText(renderer, (p2IsAi ? "AI 紅塔 " : "P2 紅塔 ") + std::to_string(static_cast<int>(std::ceil(redTower.hp))),
                      topBar.x + topBar.w - 228, 16, {255, 110, 140, 255}, 1, false);
    SDL_Rect rBg{topBar.x + topBar.w - 228, 40, 210, 14};
    SDL_Rect rFg{rBg.x + 1, rBg.y + 1, static_cast<int>(208 * rRatio), 12};
    SDL_SetRenderDrawColor(renderer, 16, 22, 34, 235); SDL_RenderFillRect(renderer, &rBg);
    SDL_SetRenderDrawColor(renderer, 255, 95, 125, 240); SDL_RenderFillRect(renderer, &rFg);

    // Bottom Fighter Corner HUDs (P1 Bottom-Left, P2 Bottom-Right)
    auto drawCornerHud = [&](const DuelFighterState& f, int x, bool isLeft) {
        SDL_Color tc = isLeft ? Constants::COLOR_REACTOR : SDL_Color{255, 110, 140, 255};
        SDL_Rect card{x, Constants::SCREEN_HEIGHT - 104, 380, 92};
        ui.drawPublicPanel(renderer, card, tc, false, 210);

        const CharacterProfile& cp = f.hero.getProfile();
        textures.drawCharacterSprite(renderer, cp.id, f.hero.getSkinId(), {static_cast<float>(x + 38), static_cast<float>(card.y + 46)}, 56.0f, 56.0f, 0.0, !isLeft);

        std::ostringstream line1;
        line1 << (isLeft ? "P1 " : (p2IsAi ? "AI " : "P2 ")) << cp.name
              << "｜金幣 " << f.shop.getGold() << "G"
              << "｜[" << getElementName(f.hero.getCurrentElement()) << "]";
        ui.drawPublicText(renderer, line1.str(), x + 76, card.y + 10, Constants::COLOR_WHITE, 1, false);

        if (f.respawnTimer > 0.0f) {
            std::ostringstream rs;
            rs << "陣亡復活倒數：" << static_cast<int>(std::ceil(f.respawnTimer)) << " 秒（隨時間延長）";
            ui.drawPublicText(renderer, rs.str(), x + 76, card.y + 36, Constants::COLOR_DANGER, 1, false);
        } else {
            float hr = std::clamp(f.hero.getHp() / f.hero.getMaxHp(), 0.0f, 1.0f);
            SDL_Rect hBg{x + 76, card.y + 36, 286, 13};
            SDL_Rect hFg{hBg.x + 1, hBg.y + 1, static_cast<int>(284 * hr), 11};
            SDL_SetRenderDrawColor(renderer, 16, 22, 34, 235); SDL_RenderFillRect(renderer, &hBg);
            SDL_SetRenderDrawColor(renderer, 46, 204, 113, 240); SDL_RenderFillRect(renderer, &hFg);
        }

        const ClutchGearItem* ci = f.shop.getClutchItemInfo(f.shop.getEquippedClutchGear());
        std::ostringstream line3;
        if (ci) {
            float cd = f.shop.getClutchCooldownRemaining(ci->id);
            line3 << "保命裝：" << ci->name << (cd > 0.0f ? (" (" + std::to_string(static_cast<int>(std::ceil(cd))) + "s)") : " (就緒)");
        } else {
            line3 << "保命裝：空";
        }
        if (isNetworkMatch()) {
            bool isMe = (isLeft && duelMode == DuelMode::NET_HOST) || (!isLeft && duelMode == DuelMode::NET_CLIENT);
            line3 << (isMe ? "｜[B]商店 [1-4]元素 [右鍵/E]大招 [Q]金身" : "｜遠端連線對手中");
        } else {
            line3 << (isLeft ? "｜[Tab]商店 [Q]元素 [E]大招" : "｜[P]商店 [/]元素 [.]大招");
        }
        ui.drawPublicText(renderer, line3.str(), x + 76, card.y + 60, Constants::COLOR_ELECTRIC, 1, false);
    };

    drawCornerHud(p1, 18, true);
    drawCornerHud(p2, Constants::SCREEN_WIDTH - 398, false);
}

void DuelManager::render(SDL_Renderer* renderer,
                         const TextureManager& textures,
                         const UIManager& ui,
                         Vec2 mousePos,
                         bool audioMuted) const {
    if (shakeTimer > 0.0f) {
        int ox = static_cast<int>(std::sin(matchTime * 73.0f) * shakeIntensity);
        int oy = static_cast<int>(std::cos(matchTime * 89.0f) * shakeIntensity);
        SDL_Rect vp{ox, oy, Constants::SCREEN_WIDTH, Constants::SCREEN_HEIGHT};
        SDL_RenderSetViewport(renderer, &vp);
    }

    // Center lane bridge highlight
    SDL_Rect laneBand{140, 270, 1000, 180};
    SDL_SetRenderDrawColor(renderer, 25, 42, 62, 55);
    SDL_RenderFillRect(renderer, &laneBand);
    RenderUtils::drawLineThick(renderer, {640.0f, 80.0f}, {640.0f, 640.0f}, 2.0f, {120, 180, 220, 255}, 55);

    particles.renderGroundEffects(renderer);
    blueTower.render(renderer);
    redTower.render(renderer);

    for (const auto& m : minions) m.render(renderer);
    for (const auto& pr : projectiles) pr.render(renderer);

    if (p1.respawnTimer <= 0.0f) {
        p1.hero.renderWithSprite(renderer, textures, p1.autoAimTarget);
        if (p1.attachedElement != ElementType::NONE) {
            RenderUtils::drawCircleOutline(renderer, p1.hero.getPos(), 26.0f, getElementColor(p1.attachedElement), 230, 24);
        }
        ui.renderEmoteBubble(renderer, textures, p1.hero.getPos(), p1.hero.getEmoteBubble());
    }
    if (p2.respawnTimer <= 0.0f) {
        p2.hero.renderWithSprite(renderer, textures, p2.autoAimTarget);
        if (p2.attachedElement != ElementType::NONE) {
            RenderUtils::drawCircleOutline(renderer, p2.hero.getPos(), 26.0f, getElementColor(p2.attachedElement), 230, 24);
        }
        ui.renderEmoteBubble(renderer, textures, p2.hero.getPos(), p2.hero.getEmoteBubble());
    }

    particles.renderOverlayEffects(renderer);
    ui.renderFloatingTexts(renderer, particles);

    SDL_RenderSetViewport(renderer, nullptr);

    renderDuelHUD(renderer, textures, ui, audioMuted);
    renderFighterSideShop(renderer, p1, textures, ui, mousePos);
    renderFighterSideShop(renderer, p2, textures, ui, mousePos);

    if (activeCutIn.active) {
        ui.renderUltCutIn(renderer, activeCutIn, textures);
    }
}

bool DuelManager::runSelfTest(AudioManager& audio) {
    startMatch(CharacterId::CHIIKAWA, CharacterId::USAGI, true);
    spawnMinionWave();
    bool hasMinions = (minions.size() == 6 && minions[0].goldValue == 6 && minions[2].goldValue == 8);

    // Simulate 30 ticks + P1 shooting + P1 Ult
    fireFighterProjectiles(p1, audio);
    triggerFighterSkill(p1, p2, blueTower, audio);
    for (int i = 0; i < 30; ++i) {
        update(Constants::FIXED_DT, nullptr, audio);
    }

    // Verify slot 6 (CORE_REPAIR) heals friendly tower +35 HP
    blueTower.takeDamage(100.0f);
    float towerBefore = blueTower.hp;
    p1.shop.addGold(200);
    p1.shopCursor = static_cast<int>(EquipmentId::CORE_REPAIR);
    p1.shopSellMode = false;
    executeShopCursorAction(p1, audio);
    bool towerRepaired = (blueTower.hp > towerBefore + 30.0f);

    // Verify Hero Clutch Gear protects Hero, and scaling respawn + 40G bounty works when unequipped
    std::string msg;
    p2.shop.addGold(200);
    p2.shop.tryBuyClutchGear(1, msg); // DEATH_DEFIANCE
    applyDamageToFighter(p2, p1, 500.0f, true, audio);
    bool clutchSavedHero = (p2.respawnTimer <= 0.0f && p2.hero.isAlive());

    int p1GoldBefore = p1.shop.getGold();
    applyDamageToFighter(p2, p1, 500.0f, false, audio); // Bypass invuln? Wait: p2 has 1.5s invuln from Undying!
    p2.hero.respawnAt(RED_SPAWN_POS, 0.0f);
    applyDamageToFighter(p2, p1, 500.0f, false, audio);
    bool respawnTriggered = (p2.respawnTimer >= 4.0f && p1.kills == 1 && (p1.shop.getGold() - p1GoldBefore) == 40);

    // Verify destroying enemy tower wins the match (even if P2 owns clutch gear!)
    p2.shop.sellClutchGear(msg);
    p2.shop.tryBuyClutchGear(0, msg); // REVIVE_ARMOR on hero does NOT save tower
    redTower.takeDamage(9999.0f);
    update(Constants::FIXED_DT, nullptr, audio);
    bool winTriggered = (matchOver && winner == TeamSide::BLUE);

    startMatch(CharacterId::CHIIKAWA, CharacterId::USAGI, false);
    return hasMinions && towerRepaired && clutchSavedHero && respawnTriggered && winTriggered;
}
