#include "ReactionSystem.h"
#include "Constants.h"

#include <algorithm>
#include <cmath>
#include <string>

ReactionSystem::ReactionSystem() {
    reactionTable[makeCanonicalKey(ElementType::WATER,    ElementType::ELECTRIC)] = ReactionType::ELECTRO_CHARGE;
    reactionTable[makeCanonicalKey(ElementType::FIRE,     ElementType::ACID)]     = ReactionType::COMBUSTION;
    reactionTable[makeCanonicalKey(ElementType::WATER,    ElementType::FIRE)]     = ReactionType::STEAM_BLAST;
    reactionTable[makeCanonicalKey(ElementType::ELECTRIC, ElementType::FIRE)]     = ReactionType::OVERLOAD;
    reactionTable[makeCanonicalKey(ElementType::WATER,    ElementType::ACID)]     = ReactionType::CORROSION;
    reactionTable[makeCanonicalKey(ElementType::ELECTRIC, ElementType::ACID)]     = ReactionType::ELECTROLYSIS;
}

std::pair<ElementType, ElementType> ReactionSystem::makeCanonicalKey(ElementType a, ElementType b) {
    if (static_cast<int>(a) <= static_cast<int>(b)) {
        return {a, b};
    }
    return {b, a};
}

void ReactionSystem::reset() {
    reactionCombo = 0;
    maxCombo = 0;
    comboDecayTimer = 0.0f;
    stats = {};
}

ReactionType ReactionSystem::lookupReaction(ElementType a, ElementType b) const {
    if (a == ElementType::NONE || b == ElementType::NONE || a == b) {
        return ReactionType::NONE;
    }
    auto it = reactionTable.find(makeCanonicalKey(a, b));
    if (it != reactionTable.end()) {
        return it->second;
    }
    return ReactionType::NONE;
}

void ReactionSystem::update(float dt,
                            std::vector<std::unique_ptr<Enemy>>& enemies,
                            const ParticleSystem& particleSystem) {
    if (comboDecayTimer > 0.0f) {
        comboDecayTimer -= dt;
        if (comboDecayTimer <= 0.0f) {
            comboDecayTimer = 0.0f;
            reactionCombo = 0;
        }
    }

    const auto& clouds = particleSystem.getSteamClouds();
    if (clouds.empty()) return;

    for (auto& enemy : enemies) {
        if (!enemy || !enemy->isAlive()) continue;
        for (const auto& cloud : clouds) {
            float rSum = cloud.radius + enemy->getRadius();
            if (Vec2::distSq(enemy->getPos(), cloud.center) <= rSum * rSum) {
                enemy->applySlow(0.5f);
                break;
            }
        }
    }
}

void ReactionSystem::awardKillRewards(const Enemy& enemy, bool reactionKill, int& score,
                                      ParticleSystem& particles, const GoldAwardCallback& onGold) const {
    bool isReact = reactionKill || enemy.wasRecentlyHitByReaction();
    if (isReact) {
        score += enemy.getScoreValue() * 2 + reactionCombo * 10;
    } else {
        score += enemy.getScoreValue();
    }

    int goldEarned = enemy.getGoldValue();
    if (isReact) {
        goldEarned = static_cast<int>(std::round(goldEarned * 1.30f));
    }
    if (onGold) {
        onGold(goldEarned, enemy.getPos());
    }
    particles.spawnFloatingText(enemy.getPos() + Vec2{14.0f, -10.0f},
                                "+" + std::to_string(goldEarned) + "G",
                                {255, 220, 75, 255}, 1, 0.85f);
}

void ReactionSystem::processCollisions(std::vector<std::unique_ptr<Projectile>>& projectiles,
                                       std::vector<std::unique_ptr<Enemy>>& enemies,
                                       ParticleSystem& particles,
                                       float damageMult,
                                       float reactionRadiusMult,
                                       int extraChainJumps,
                                       int& score,
                                       const ReactionCallback& onReaction,
                                       const GoldAwardCallback& onGold) {
    for (auto& proj : projectiles) {
        if (!proj || !proj->isAlive() || proj->isEnemyProjectile()) continue;

        for (auto& enemy : enemies) {
            if (!enemy || !enemy->isAlive()) continue;

            float hitDist = proj->getRadius() + enemy->getRadius();
            if (Vec2::distSq(proj->getPos(), enemy->getPos()) <= hitDist * hitDist) {
                currentHitOwner = proj->getOwnerIndex();
                bool wasCrit = proj->isCrit();
                proj->kill();
                Vec2 hitDir = proj->getVel().normalized();
                if (wasCrit) {
                    particles.spawnShockwave(enemy->getPos(), 34.0f, {255, 215, 65, 255}, {255, 130, 185, 255}, 0.18f);
                    particles.spawnBurst(enemy->getPos(), 10, {255, 220, 75, 255}, 90.0f, 230.0f, 0.14f, 0.30f, 3.8f);
                    particles.spawnFloatingText(enemy->getPos() + Vec2{0.0f, -24.0f}, "暴擊！", {255, 225, 65, 255}, 2, 0.65f);
                }
                resolveHit(*enemy, proj->getElement(), proj->getDamage(), hitDir,
                           enemies, particles, damageMult, reactionRadiusMult, extraChainJumps,
                           score, onReaction, onGold);
                break;
            }
        }
    }
}

ReactionType ReactionSystem::resolveHit(Enemy& target,
                                        ElementType incomingElem,
                                        float baseDamage,
                                        Vec2 hitDir,
                                        std::vector<std::unique_ptr<Enemy>>& allEnemies,
                                        ParticleSystem& particles,
                                        float damageMult,
                                        float reactionRadiusMult,
                                        int extraChainJumps,
                                        int& score,
                                        const ReactionCallback& onReaction,
                                        const GoldAwardCallback& onGold) {
    ElementType currentElem = target.getAttachedElement();

    if (currentElem == ElementType::NONE || currentElem == incomingElem) {
        float hpBefore = target.getHp();
        bool killed = target.takeElementalDamage(baseDamage, incomingElem, false);
        float actualDmg = std::max(1.0f, hpBefore - target.getHp());
        bool canKb = target.canBeKnockedBackBy(incomingElem, false);
        if (canKb && !killed && hitDir.lengthSq() > 1e-4f) {
            target.applyKnockback(hitDir.normalized() * 85.0f);
        }
        target.applyElement(incomingElem);
        particles.spawnBurst(target.getPos(), 5, getElementColor(incomingElem), 45.0f, 130.0f, 0.15f, 0.30f, 3.0f);
        std::string dmgLabel = std::to_string(static_cast<int>(std::round(actualDmg))) + (canKb ? "" : " (抗性)");
        particles.spawnFloatingText(target.getPos() + Vec2{0.0f, -14.0f},
                                    dmgLabel,
                                    canKb ? getElementColor(incomingElem) : Constants::COLOR_TEXT_DIM, 1, 0.55f);
        if (killed) {
            awardKillRewards(target, false, score, particles, onGold);
            particles.spawnBurst(target.getPos(), 10, getElementColor(incomingElem), 60.0f, 180.0f, 0.25f, 0.45f, 4.0f);
        }
        return ReactionType::NONE;
    }

    ReactionType reaction = lookupReaction(currentElem, incomingElem);
    if (reaction != ReactionType::NONE) {
        target.clearElement();
        ++reactionCombo;
        maxCombo = std::max(maxCombo, reactionCombo);
        comboDecayTimer = 5.0f;
        ++stats.totalReactions;

        switch (reaction) {
            case ReactionType::ELECTRO_CHARGE:
                ++stats.electroCount;
                triggerElectroCharge(target, baseDamage, allEnemies, particles, damageMult, reactionRadiusMult, extraChainJumps, score, onGold);
                break;
            case ReactionType::COMBUSTION:
                ++stats.combustionCount;
                triggerCombustion(target, allEnemies, particles, damageMult, reactionRadiusMult, score, onGold);
                break;
            case ReactionType::STEAM_BLAST:
                ++stats.steamCount;
                triggerSteamBlast(target, allEnemies, particles, damageMult, reactionRadiusMult, score, onGold);
                break;
            case ReactionType::OVERLOAD:
                ++stats.overloadCount;
                triggerOverload(target, hitDir, allEnemies, particles, damageMult, reactionRadiusMult, score, onGold);
                break;
            case ReactionType::CORROSION:
                ++stats.corrosionCount;
                triggerCorrosion(target, allEnemies, particles, damageMult, reactionRadiusMult, score, onGold);
                break;
            case ReactionType::ELECTROLYSIS:
                ++stats.electrolysisCount;
                triggerElectrolysis(target, allEnemies, particles, damageMult, reactionRadiusMult, score, onGold);
                break;
            case ReactionType::NONE:
            default:
                break;
        }

        if (onReaction) onReaction(reaction);
        return reaction;
    }

    return ReactionType::NONE;
}

void ReactionSystem::triggerElectroCharge(Enemy& primary, float baseDamage,
                                          std::vector<std::unique_ptr<Enemy>>& allEnemies,
                                          ParticleSystem& particles, float damageMult,
                                          float reactionRadiusMult, int extraChainJumps,
                                          int& score, const GoldAwardCallback& onGold) {
    const Vec2 origin = primary.getPos();
    if (primary.takeDamage(baseDamage * 1.5f, true)) {
        awardKillRewards(primary, true, score, particles, onGold);
    }
    particles.spawnFloatingText(origin + Vec2{0.0f, -22.0f}, "感電連鎖!", Constants::COLOR_ELECTRIC, 2, 0.90f);
    particles.spawnBurst(origin, 10, Constants::COLOR_ELECTRIC, 70.0f, 200.0f, 0.18f, 0.35f, 3.5f);

    const float chainRadius = Constants::ELECTRO_CHAIN_RADIUS * reactionRadiusMult;
    const float chainRadiusSq = chainRadius * chainRadius;

    std::vector<std::pair<float, Enemy*>> candidates;
    for (auto& e : allEnemies) {
        if (!e || !e->isAlive() || e.get() == &primary) continue;
        float dSq = Vec2::distSq(origin, e->getPos());
        if (dSq <= chainRadiusSq) candidates.emplace_back(dSq, e.get());
    }

    std::sort(candidates.begin(), candidates.end(),
              [](const auto& a, const auto& b) { return a.first < b.first; });

    int jumps = std::min(static_cast<int>(candidates.size()), Constants::ELECTRO_MAX_JUMPS + extraChainJumps);
    Vec2 prevPos = origin;
    const float chainDmg = Constants::ELECTRO_CHAIN_DAMAGE * damageMult;

    for (int i = 0; i < jumps; ++i) {
        Enemy* target = candidates[static_cast<size_t>(i)].second;
        if (!target || !target->isAlive()) continue;
        particles.spawnLightning(prevPos, target->getPos(), Constants::COLOR_ELECTRIC, 0.25f);
        particles.spawnBurst(target->getPos(), 6, Constants::COLOR_ELECTRIC, 50.0f, 150.0f, 0.15f, 0.30f, 3.0f);
        prevPos = target->getPos();
        if (target->takeDamage(chainDmg, true)) {
            awardKillRewards(*target, true, score, particles, onGold);
        }
    }
}

void ReactionSystem::triggerCombustion(Enemy& primary,
                                       std::vector<std::unique_ptr<Enemy>>& allEnemies,
                                       ParticleSystem& particles, float damageMult,
                                       float reactionRadiusMult, int& score, const GoldAwardCallback& onGold) {
    const Vec2 center = primary.getPos();
    const float aoeRadius = Constants::COMBUSTION_RADIUS * reactionRadiusMult;
    const float dmg = Constants::COMBUSTION_DAMAGE * damageMult;

    particles.spawnFloatingText(center + Vec2{0.0f, -24.0f}, "劇烈爆燃!", Constants::COLOR_FIRE, 2, 0.95f);
    particles.spawnShockwave(center, aoeRadius, Constants::COLOR_FIRE, Constants::COLOR_ACID, 0.35f);
    particles.spawnBurst(center, 14, Constants::COLOR_FIRE, 100.0f, 280.0f, 0.25f, 0.55f, 4.5f);
    particles.spawnBurst(center, 6, Constants::COLOR_ACID, 80.0f, 220.0f, 0.25f, 0.50f, 4.0f);

    for (auto& e : allEnemies) {
        if (!e || !e->isAlive()) continue;
        float rSum = aoeRadius + e->getRadius();
        if (Vec2::distSq(center, e->getPos()) <= rSum * rSum) {
            Vec2 dir = (e->getPos() - center).normalized();
            if (dir.lengthSq() < 1e-4f) {
                dir = (e->getPos() - Vec2{Constants::CENTER_X, Constants::CENTER_Y}).normalized();
            }
            e->applyKnockback(dir * Constants::COMBUSTION_KNOCKBACK);
            if (e->takeDamage(dmg, true)) {
                awardKillRewards(*e, true, score, particles, onGold);
            }
        }
    }
}

void ReactionSystem::triggerSteamBlast(Enemy& primary,
                                       std::vector<std::unique_ptr<Enemy>>& allEnemies,
                                       ParticleSystem& particles, float damageMult,
                                       float reactionRadiusMult, int& score, const GoldAwardCallback& onGold) {
    const Vec2 center = primary.getPos();
    const float aoeRadius = Constants::STEAM_RADIUS * reactionRadiusMult;
    const float dmg = Constants::STEAM_DAMAGE * damageMult;

    particles.spawnFloatingText(center + Vec2{0.0f, -22.0f}, "高壓蒸氣!", Constants::COLOR_WATER, 2, 0.90f);
    particles.spawnSteamCloud(center, aoeRadius, Constants::STEAM_DURATION);
    particles.spawnBurst(center, 12, {210, 235, 250, 255}, 50.0f, 160.0f, 0.30f, 0.65f, 5.0f);

    for (auto& e : allEnemies) {
        if (!e || !e->isAlive()) continue;
        float rSum = aoeRadius + e->getRadius();
        if (Vec2::distSq(center, e->getPos()) <= rSum * rSum) {
            e->applySlow(0.5f);
            if (e->takeDamage(dmg, true)) {
                awardKillRewards(*e, true, score, particles, onGold);
            }
        }
    }
}

void ReactionSystem::triggerOverload(Enemy& primary, Vec2 hitDir,
                                     std::vector<std::unique_ptr<Enemy>>& allEnemies,
                                     ParticleSystem& particles, float damageMult,
                                     float reactionRadiusMult, int& score, const GoldAwardCallback& onGold) {
    const Vec2 center = primary.getPos();
    Vec2 dir = hitDir.normalized();
    if (dir.lengthSq() < 1e-4f) {
        dir = (center - Vec2{Constants::CENTER_X, Constants::CENTER_Y}).normalized();
        if (dir.lengthSq() < 1e-4f) dir = {1.0f, 0.0f};
    }

    const float beamLen = 300.0f * reactionRadiusMult;
    const Vec2 start = center - dir * 40.0f;
    const Vec2 end = center + dir * beamLen;
    const float beamWidth = 26.0f * reactionRadiusMult;
    const float dmg = 50.0f * damageMult;

    particles.spawnFloatingText(center + Vec2{0.0f, -24.0f}, "超載雷射!", {255, 165, 45, 255}, 2, 0.90f);
    particles.spawnLaserBeam(start, end, {255, 130, 35, 255}, 0.28f);
    particles.spawnBurst(center, 12, Constants::COLOR_ELECTRIC, 80.0f, 220.0f, 0.20f, 0.40f, 3.8f);

    Vec2 seg = end - start;
    float segLenSq = std::max(1.0f, seg.lengthSq());
    for (auto& e : allEnemies) {
        if (!e || !e->isAlive()) continue;
        float t = std::clamp(Vec2::dot(e->getPos() - start, seg) / segLenSq, 0.0f, 1.0f);
        Vec2 closest = start + seg * t;
        float rSum = beamWidth + e->getRadius();
        if (Vec2::distSq(e->getPos(), closest) <= rSum * rSum) {
            if (e->takeDamage(dmg, true)) {
                awardKillRewards(*e, true, score, particles, onGold);
            }
        }
    }
}

void ReactionSystem::triggerCorrosion(Enemy& primary,
                                      std::vector<std::unique_ptr<Enemy>>& allEnemies,
                                      ParticleSystem& particles, float damageMult,
                                      float reactionRadiusMult, int& score, const GoldAwardCallback& onGold) {
    const Vec2 center = primary.getPos();
    const float aoeRadius = 110.0f * reactionRadiusMult;
    const float dmg = 22.0f * damageMult;

    particles.spawnFloatingText(center + Vec2{0.0f, -22.0f}, "強酸腐蝕!", Constants::COLOR_ACID, 2, 0.90f);
    particles.spawnShockwave(center, aoeRadius, Constants::COLOR_ACID, Constants::COLOR_WATER, 0.32f);
    particles.spawnBurst(center, 12, Constants::COLOR_ACID, 55.0f, 175.0f, 0.25f, 0.55f, 4.2f);

    for (auto& e : allEnemies) {
        if (!e || !e->isAlive()) continue;
        float rSum = aoeRadius + e->getRadius();
        if (Vec2::distSq(center, e->getPos()) <= rSum * rSum) {
            e->applyCorrosion(4.0f);
            e->applyVulnerable(4.0f);
            if (e->takeDamage(dmg, true)) {
                awardKillRewards(*e, true, score, particles, onGold);
            }
        }
    }
}

void ReactionSystem::triggerElectrolysis(Enemy& primary,
                                         std::vector<std::unique_ptr<Enemy>>& allEnemies,
                                         ParticleSystem& particles, float damageMult,
                                         float reactionRadiusMult, int& score, const GoldAwardCallback& onGold) {
    const Vec2 center = primary.getPos();
    const float aoeRadius = 115.0f * reactionRadiusMult;
    const float dmg = 42.0f * damageMult;

    particles.spawnFloatingText(center + Vec2{0.0f, -22.0f}, "電解裂變!", {170, 255, 85, 255}, 2, 0.90f);
    particles.spawnShockwave(center, aoeRadius, Constants::COLOR_ELECTRIC, Constants::COLOR_ACID, 0.30f);
    particles.spawnBurst(center, 14, {170, 255, 85, 255}, 75.0f, 220.0f, 0.20f, 0.45f, 3.8f);

    for (auto& e : allEnemies) {
        if (!e || !e->isAlive()) continue;
        float rSum = aoeRadius + e->getRadius();
        if (Vec2::distSq(center, e->getPos()) <= rSum * rSum) {
            e->applyVulnerable(3.5f);
            e->applySlow(2.0f);
            if (e->takeDamage(dmg, true)) {
                awardKillRewards(*e, true, score, particles, onGold);
            }
        }
    }
}
