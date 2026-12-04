#pragma once

#include "ElementType.h"
#include "Enemy.h"
#include "Particle.h"
#include "Projectile.h"

#include <functional>
#include <map>
#include <memory>
#include <utility>
#include <vector>

struct ReactionStats {
    int totalReactions = 0;
    int electroCount = 0;
    int combustionCount = 0;
    int steamCount = 0;
    int overloadCount = 0;
    int corrosionCount = 0;
    int electrolysisCount = 0;
};

class ReactionSystem {
public:
    using ReactionCallback = std::function<void(ReactionType)>;
    using GoldAwardCallback = std::function<void(int, Vec2)>;

    ReactionSystem();

    void reset();
    void update(float dt,
                std::vector<std::unique_ptr<Enemy>>& enemies,
                const ParticleSystem& particleSystem);

    void processCollisions(std::vector<std::unique_ptr<Projectile>>& projectiles,
                           std::vector<std::unique_ptr<Enemy>>& enemies,
                           ParticleSystem& particles,
                           float damageMult,
                           float reactionRadiusMult,
                           int extraChainJumps,
                           int& score,
                           const ReactionCallback& onReaction = nullptr,
                           const GoldAwardCallback& onGold = nullptr);

    ReactionType resolveHit(Enemy& target,
                            ElementType incomingElem,
                            float baseDamage,
                            Vec2 hitDir,
                            std::vector<std::unique_ptr<Enemy>>& allEnemies,
                            ParticleSystem& particles,
                            float damageMult,
                            float reactionRadiusMult,
                            int extraChainJumps,
                            int& score,
                            const ReactionCallback& onReaction = nullptr,
                            const GoldAwardCallback& onGold = nullptr);

    ReactionType lookupReaction(ElementType a, ElementType b) const;

    int getCombo() const { return reactionCombo; }
    int getMaxCombo() const { return maxCombo; }
    int getCurrentHitOwner() const { return currentHitOwner; }
    void setCurrentHitOwner(int idx) { currentHitOwner = idx; }
    const ReactionStats& getStats() const { return stats; }

private:
    static std::pair<ElementType, ElementType> makeCanonicalKey(ElementType a, ElementType b);
    void awardKillRewards(const Enemy& enemy, bool reactionKill, int& score,
                          ParticleSystem& particles, const GoldAwardCallback& onGold) const;

    void triggerElectroCharge(Enemy& primary, float baseDamage, std::vector<std::unique_ptr<Enemy>>& allEnemies,
                              ParticleSystem& particles, float damageMult, float reactionRadiusMult,
                              int extraChainJumps, int& score, const GoldAwardCallback& onGold);
    void triggerCombustion(Enemy& primary, std::vector<std::unique_ptr<Enemy>>& allEnemies,
                           ParticleSystem& particles, float damageMult, float reactionRadiusMult,
                           int& score, const GoldAwardCallback& onGold);
    void triggerSteamBlast(Enemy& primary, std::vector<std::unique_ptr<Enemy>>& allEnemies,
                           ParticleSystem& particles, float damageMult, float reactionRadiusMult,
                           int& score, const GoldAwardCallback& onGold);
    void triggerOverload(Enemy& primary, Vec2 hitDir, std::vector<std::unique_ptr<Enemy>>& allEnemies,
                         ParticleSystem& particles, float damageMult, float reactionRadiusMult,
                         int& score, const GoldAwardCallback& onGold);
    void triggerCorrosion(Enemy& primary, std::vector<std::unique_ptr<Enemy>>& allEnemies,
                          ParticleSystem& particles, float damageMult, float reactionRadiusMult,
                          int& score, const GoldAwardCallback& onGold);
    void triggerElectrolysis(Enemy& primary, std::vector<std::unique_ptr<Enemy>>& allEnemies,
                             ParticleSystem& particles, float damageMult, float reactionRadiusMult,
                             int& score, const GoldAwardCallback& onGold);

    std::map<std::pair<ElementType, ElementType>, ReactionType> reactionTable;
    int reactionCombo = 0;
    int maxCombo = 0;
    int currentHitOwner = 0;
    float comboDecayTimer = 0.0f;
    ReactionStats stats;
};
