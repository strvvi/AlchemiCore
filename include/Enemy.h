#pragma once

#include "ElementType.h"
#include "GameObject.h"
#include "Projectile.h"
#include <cmath>
#include <cstdint>
#include <functional>
#include <memory>

class TextureManager;
class ReactionSystem;

class Enemy : public GameObject {
    friend class ReactionSystem; // Grants ReactionSystem privileged access to protected elemental state

public:
    using MinionSpawnCallback = std::function<void(std::unique_ptr<Enemy>)>;
    using ProjectileSpawnCallback = std::function<void(std::unique_ptr<Projectile>)>;
    using HazardSpawnCallback = std::function<void(Vec2 center, float radius, float chargeTime, float damage)>;
    using AreaHealCallback = std::function<void(Vec2 center, float radius, float healAmount)>;
    using AreaBuffCallback = std::function<void(Vec2 center, float radius, float duration)>;
    using GravityPullCallback = std::function<void(Vec2 center, float radius, float pullForce)>;
    using LaserStrikeCallback = std::function<void(Vec2 p1, Vec2 p2, float damage)>;
    using TargetQueryCallback = std::function<Vec2()>;

    Enemy(Vec2 startPos, float r, float maxHpVal, float spd, float contactDmg, int scoreVal, int goldVal = 6);
    ~Enemy() override = default;

    void update(float dt) override;
    void render(SDL_Renderer* renderer) const override;
    bool renderMonsterSkinOverride(SDL_Renderer* renderer) const;
    static void setMonsterSkinConfig(const TextureManager* texMgr, uint32_t enabledMask);

    // Returns true if this damage killed the enemy
    virtual bool takeDamage(float amount, bool isReactionDamage);
    virtual bool takeElementalDamage(float amount, ElementType incomingElem, bool isReactionDamage) {
        (void)incomingElem;
        return takeDamage(amount, isReactionDamage);
    }
    virtual bool canBeKnockedBackBy(ElementType incomingElem, bool isReactionDamage) const {
        (void)incomingElem;
        (void)isReactionDamage;
        return true;
    }
    virtual bool isBoss() const { return false; }
    virtual bool isRift() const { return false; }
    virtual bool isEnraged() const { return false; }
    virtual const char* getTypeName() const { return "Enemy"; }

    void heal(float amount);
    void applyElement(ElementType elem);
    void clearElement();
    void applySlow(float duration);
    void applyCorrosion(float duration);
    void applyVulnerable(float duration);
    void applyFrenzyBuff(float duration) { frenzyBuffTimer = std::max(frenzyBuffTimer, duration); }
    bool hasFrenzyBuff() const { return frenzyBuffTimer > 0.0f; }
    void applyKnockback(Vec2 impulse);
    void markReactionHit();
    void scaleSpeed(float mult) { speed *= mult; }

    float getHp() const { return hp; }
    float getMaxHp() const { return maxHp; }
    float getContactDamage() const { return contactDamage; }
    float getDamageScale() const { return damageScale; }
    int getScoreValue() const { return scoreValue; }
    int getGoldValue() const { return std::max(1, static_cast<int>(std::round(goldValue * goldScale))); }
    ElementType getAttachedElement() const { return attachedElement; }
    bool wasRecentlyHitByReaction() const { return recentReactionTimer > 0.0f; }

    void scaleStats(float hpMult, float dmgMult, float speedMult, float goldMult = 1.0f) {
        maxHp *= hpMult;
        hp = maxHp;
        contactDamage *= dmgMult;
        damageScale *= dmgMult;
        speed *= speedMult;
        goldScale *= goldMult;
    }

protected:
    void updateCommonTimers(float dt);
    void renderStatusOverlays(SDL_Renderer* renderer) const;
    float getEffectiveSpeed() const;

    float hp;
    float maxHp;
    float speed;
    float contactDamage;
    float damageScale = 1.0f;
    int scoreValue;
    int goldValue = 6;
    float goldScale = 1.0f;

    ElementType attachedElement = ElementType::NONE;
    float statusTimer = 0.0f;
    float slowTimer = 0.0f;
    float corrosionTimer = 0.0f;
    float vulnerableTimer = 0.0f;
    float frenzyBuffTimer = 0.0f;
    float hitFlashTimer = 0.0f;
    float recentReactionTimer = 0.0f;
    float animTimer = 0.0f;
    Vec2 knockbackVel{0.0f, 0.0f};
};

class FastSlime : public Enemy {
public:
    explicit FastSlime(Vec2 startPos);

    void update(float dt) override;
    void render(SDL_Renderer* renderer) const override;
    const char* getTypeName() const override { return "FastSlime"; }

private:
    float weavePhase = 0.0f;
};

class TankSlime : public Enemy {
public:
    explicit TankSlime(Vec2 startPos);

    void update(float dt) override;
    void render(SDL_Renderer* renderer) const override;
    bool takeDamage(float amount, bool isReactionDamage) override;
    const char* getTypeName() const override { return "TankSlime"; }
};

// Splits into 2 FastSlimes upon death
class SplitSlime : public Enemy {
public:
    SplitSlime(Vec2 startPos, MinionSpawnCallback spawnCb);

    void update(float dt) override;
    void render(SDL_Renderer* renderer) const override;
    bool takeDamage(float amount, bool isReactionDamage) override;
    const char* getTypeName() const override { return "SplitSlime"; }

private:
    MinionSpawnCallback splitCallback;
    bool hasSplit = false;
};

// Keeps mid-range distance and fires acidic projectiles at the ReactorCore
class SpitterSlime : public Enemy {
public:
    SpitterSlime(Vec2 startPos, ProjectileSpawnCallback projCb);

    void update(float dt) override;
    void render(SDL_Renderer* renderer) const override;
    const char* getTypeName() const override { return "SpitterSlime"; }

private:
    ProjectileSpawnCallback projectileCallback;
    float fireTimer = 2.0f;
    float orbitSign = 1.0f;
};

// Protected by a 70% damage-reduction barrier that shatters instantly upon ANY Elemental Reaction!
class ShieldSlime : public Enemy {
public:
    explicit ShieldSlime(Vec2 startPos);

    void update(float dt) override;
    void render(SDL_Renderer* renderer) const override;
    bool takeDamage(float amount, bool isReactionDamage) override;
    bool hasShield() const { return shieldActive; }
    const char* getTypeName() const override { return "ShieldSlime"; }

private:
    bool shieldActive = true;
};

// Mid-range support priest that periodically heals nearby allies (including Boss!)
class HealerSlime : public Enemy {
public:
    HealerSlime(Vec2 startPos, AreaHealCallback healCb);

    void update(float dt) override;
    void render(SDL_Renderer* renderer) const override;
    const char* getTypeName() const override { return "HealerSlime"; }

private:
    AreaHealCallback healCallback;
    float healTimer = 2.4f;
    float orbitSign = 1.0f;
};

// Telegraphs a yellow lightning charge, then dashes rapidly toward the core/player!
class DasherSlime : public Enemy {
public:
    DasherSlime(Vec2 startPos, TargetQueryCallback targetCb = nullptr);

    void update(float dt) override;
    void render(SDL_Renderer* renderer) const override;
    const char* getTypeName() const override { return "DasherSlime"; }

private:
    TargetQueryCallback targetCallback;
    float dashCooldown = 2.4f;
    float windupTimer = 0.0f;
    float dashTimer = 0.0f;
    Vec2 dashDir{0.0f, 1.0f};
};

// Elemental-warded slime: only its counter element (Fire<Water<Elec<Acid<Fire) or Elemental Reactions
// deal full damage and knock it back; other attacks deal 25% damage and cannot knock it back!
class ElementalWardSlime : public Enemy {
public:
    ElementalWardSlime(Vec2 startPos, ElementType wardElem);

    void update(float dt) override;
    void render(SDL_Renderer* renderer) const override;
    bool takeElementalDamage(float amount, ElementType incomingElem, bool isReactionDamage) override;
    bool canBeKnockedBackBy(ElementType incomingElem, bool isReactionDamage) const override;
    ElementType getWardElement() const { return wardElement; }
    ElementType getWeaknessElement() const { return weaknessElement; }
    const char* getTypeName() const override { return "ElementalWardSlime"; }

private:
    static ElementType counterFor(ElementType ward);
    ElementType wardElement = ElementType::FIRE;
    ElementType weaknessElement = ElementType::WATER;
};

// Emerging purple-black Void Rift portal: takes 2.2s to emerge, then spawns 2 minions every 6s
// until destroyed by the player (+15G + shockwave knockback on destruction!).
class VoidRift : public Enemy {
public:
    VoidRift(Vec2 startPos, MinionSpawnCallback spawnCb);

    void update(float dt) override;
    void render(SDL_Renderer* renderer) const override;
    bool canBeKnockedBackBy(ElementType, bool) const override { return false; }
    bool isRift() const override { return true; }
    bool isEmerged() const { return emergeTimer <= 0.0f; }
    const char* getTypeName() const override { return "VoidRift"; }

private:
    void spawnPortalWave();
    MinionSpawnCallback minionCallback;
    float emergeTimer = 2.0f;
    float spawnTimer = 6.0f;
    bool initialWaveSpawned = false;
    int waveCount = 0;
};

// 1) BomberSlime (Ch.3+): Drops a detonating red blast zone upon getting close or dying!
class BomberSlime : public Enemy {
public:
    BomberSlime(Vec2 startPos, HazardSpawnCallback hazardCb);

    void update(float dt) override;
    void render(SDL_Renderer* renderer) const override;
    bool takeDamage(float amount, bool isReactionDamage) override;
    const char* getTypeName() const override { return "BomberSlime"; }

private:
    HazardSpawnCallback hazardCallback;
    bool hasDroppedBomb = false;
};

// 2) SniperSlime (Ch.4+): Locks a visible red laser sight onto the player, then fires a fast frost bolt!
class SniperSlime : public Enemy {
public:
    SniperSlime(Vec2 startPos, ProjectileSpawnCallback projCb, TargetQueryCallback playerPosCb);

    void update(float dt) override;
    void render(SDL_Renderer* renderer) const override;
    const char* getTypeName() const override { return "SniperSlime"; }

private:
    ProjectileSpawnCallback projectileCallback;
    TargetQueryCallback playerPosCallback;
    float shotCooldown = 2.6f;
    float aimLockTimer = 0.0f;
    Vec2 lockedDir{0.0f, 1.0f};
};

// 3) GravitySlime (Ch.6+): Emits a purple gravitational vortex pulling the player toward it!
class GravitySlime : public Enemy {
public:
    GravitySlime(Vec2 startPos, GravityPullCallback pullCb);

    void update(float dt) override;
    void render(SDL_Renderer* renderer) const override;
    const char* getTypeName() const override { return "GravitySlime"; }

private:
    GravityPullCallback pullCallback;
    float pulseCycle = 0.0f;
};

// 4) TrailSlime (Ch.6+): Leaves short-lived acid hazard pools behind as it crawls!
class TrailSlime : public Enemy {
public:
    TrailSlime(Vec2 startPos, HazardSpawnCallback hazardCb);

    void update(float dt) override;
    void render(SDL_Renderer* renderer) const override;
    const char* getTypeName() const override { return "TrailSlime"; }

private:
    HazardSpawnCallback hazardCallback;
    float trailTimer = 1.6f;
};

// 5) BufferSlime (Ch.7+): Backline Gunsinger drummer granting nearby allies Frenzy (+35% speed, 25% DR)!
class BufferSlime : public Enemy {
public:
    BufferSlime(Vec2 startPos, AreaBuffCallback buffCb);

    void update(float dt) override;
    void render(SDL_Renderer* renderer) const override;
    const char* getTypeName() const override { return "BufferSlime"; }

private:
    AreaBuffCallback buffCallback;
    float buffTimer = 2.0f;
    float orbitSign = 1.0f;
};

// 6) BlinkSlime (Ch.8+): Teleports to the player's flank every few seconds and fires a 3-way spread!
class BlinkSlime : public Enemy {
public:
    BlinkSlime(Vec2 startPos, ProjectileSpawnCallback projCb, TargetQueryCallback playerPosCb);

    void update(float dt) override;
    void render(SDL_Renderer* renderer) const override;
    const char* getTypeName() const override { return "BlinkSlime"; }

private:
    ProjectileSpawnCallback projectileCallback;
    TargetQueryCallback playerPosCallback;
    float blinkTimer = 3.2f;
    float blinkFlash = 0.0f;
};

class BossSlime : public Enemy {
public:
    BossSlime(Vec2 startPos,
              MinionSpawnCallback spawnCb,
              ProjectileSpawnCallback projCb,
              HazardSpawnCallback hazardCb = nullptr,
              TargetQueryCallback playerPosCb = nullptr,
              LaserStrikeCallback laserCb = nullptr);

    void update(float dt) override;
    void render(SDL_Renderer* renderer) const override;
    bool takeDamage(float amount, bool isReactionDamage) override;
    void setDeathBurstConfig(int count, std::function<void()> onBurstCb = nullptr) {
        deathBurstCount = count;
        onDeathBurst = std::move(onBurstCb);
    }
    bool isBoss() const override { return true; }
    bool isEnraged() const override { return enraged; }
    bool hasEnrageShield() const { return enrageShieldTimer > 0.0f; }
    bool consumeEnrageEvent() {
        bool v = pendingEnrageEvent;
        pendingEnrageEvent = false;
        return v;
    }
    const char* getTypeName() const override { return "BossSlime"; }

private:
    MinionSpawnCallback minionCallback;
    ProjectileSpawnCallback projectileCallback;
    HazardSpawnCallback hazardCallback;
    TargetQueryCallback playerPosCallback;
    LaserStrikeCallback laserCallback;
    std::function<void()> onDeathBurst;

    float sniperTimer = 1.6f;
    float hazardTimer = 3.0f;
    int hazardBurstRemaining = 0;
    float hazardSubTimer = 0.0f;
    float crossLaserCooldown = 6.2f;
    float crossLaserTelegraph = 0.0f;
    float crossLaserAngle = 0.0f;
    float summonTimer = 5.2f;
    float barrageTimer = 2.0f;
    float chargeCooldown = 4.4f;
    float chargeWindupTimer = 0.0f;
    float chargeActiveTimer = 0.0f;
    float enrageShieldTimer = 0.0f;
    int volleyCounter = 0;
    int deathBurstCount = 0;
    bool hasDeathBurst = false;
    Vec2 chargeDir{0.0f, 1.0f};
    bool enraged = false;
    bool pendingEnrageEvent = false;
};
