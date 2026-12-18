#pragma once

#include "CharacterProfile.h"
#include "CosmeticCatalog.h"
#include "ElementType.h"
#include "GameObject.h"
#include "Projectile.h"
#include "TextureManager.h"
#include <memory>
#include <vector>

enum class DamageOutcome {
    IGNORED = 0,
    DAMAGED,
    TRIGGERED_REVIVE,
    TRIGGERED_UNDYING,
    DIED
};

class Player : public GameObject {
public:
    Player();

    void update(float dt) override;
    void render(SDL_Renderer* renderer) const override;
    void renderWithSprite(SDL_Renderer* renderer, const TextureManager& textures, Vec2 aimTarget) const;

    void setCharacter(CharacterId id);
    void setSkin(int id);
    int getSkinId() const { return skinId; }
    void setBulletSkin(int id) { bulletSkinId = id; }
    int getBulletSkinId() const { return bulletSkinId; }
    std::string getSkinSpriteKey() const { return Cosmetics::getSkinSpriteKey(profile.id, skinId); }

    void triggerEmote(int emoteId, float duration = 2.6f) { emoteBubble.trigger(emoteId, duration); }
    const ActiveEmoteBubble& getEmoteBubble() const { return emoteBubble; }
    void clearEmote() { emoteBubble.clear(); }
    void setMoveInput(Vec2 inputDir);
    void setAimTarget(Vec2 worldTarget);
    void setElement(ElementType elem);
    void cycleElement(int delta);

    // Semi-auto single-click fire (no hold-to-auto-fire)
    bool canFire() const { return fireTimer <= 0.0f && !isIncapacitated(); }
    bool tryFire(std::vector<std::unique_ptr<Projectile>>& outProjectiles);

    bool tryDash();
    bool isDashing() const { return dashActiveTimer > 0.0f; }
    float getDashCooldownRatio() const;

    bool canUseSkill() const { return skillCooldownTimer <= 0.0f && !isIncapacitated(); }
    void consumeSkillCooldown();
    float getSkillCooldownRatio() const;

    // Player HP & Clutch Survival Gear interactions
    DamageOutcome takeDamage(float amount,
                             ClutchGearId equippedGear,
                             bool& outGearTriggered);
    void heal(float amount);
    bool activateStasis(float duration = 2.0f);
    bool isInvulnerable() const { return invulnTimer > 0.0f || stasisTimer > 0.0f || revivingTimer > 0.0f; }
    bool isIncapacitated() const { return stasisTimer > 0.0f || revivingTimer > 0.0f; }
    bool isReviving() const { return revivingTimer > 0.0f; }
    bool isInStasis() const { return stasisTimer > 0.0f; }
    bool consumeJustFinishedRevive();

    float getHp() const { return hp; }
    float getMaxHp() const { return maxHp; }
    float getReviveTimer() const { return revivingTimer; }
    float getStasisTimer() const { return stasisTimer; }
    float getSkillCooldownTimer() const { return skillCooldownTimer; }
    float getDashCooldownTimer() const { return dashCooldownTimer; }

    void syncFromNetwork(Vec2 p, Vec2 aimTgt, float hpVal, float maxHpVal, ElementType elem,
                         bool isAliveFlag, bool invuln, bool stasis, bool reviving, bool dashing,
                         float skillCdVal, float dashCdVal) {
        pos = p;
        setAimTarget(aimTgt);
        hp = hpVal;
        maxHp = maxHpVal;
        currentElement = elem;
        alive = isAliveFlag;
        invulnTimer = invuln ? 0.25f : 0.0f;
        stasisTimer = stasis ? 0.5f : 0.0f;
        revivingTimer = reviving ? 0.5f : 0.0f;
        dashActiveTimer = dashing ? 0.1f : 0.0f;
        skillCooldownTimer = skillCdVal;
        dashCooldownTimer = dashCdVal;
    }

    void teleportClamped(Vec2 targetPos);
    void respawnAt(Vec2 spawnPos, float spawnInvuln = 2.0f);
    void applyEquipment(EquipmentId id);
    void removeEquipment(EquipmentId id);
    void reset();

    const CharacterProfile& getProfile() const { return profile; }
    ElementType getCurrentElement() const { return currentElement; }
    Vec2 getAimDir() const { return aimDir; }
    float getFireRateMult() const { return fireRateMult; }
    float getMoveSpeedMult() const { return moveSpeedMult; }
    float getReactionRadiusMult() const { return reactionRadiusMult; }
    float getDamageMult() const { return damageMult; }
    float getCritChance() const { return critChance; }
    float getCooldownMult() const { return cooldownMult; }
    int getExtraChainJumps() const { return extraChainJumps; }
    int getProjectileCount() const { return 1 + multishotLevel; }

private:
    void renderAimAssist(SDL_Renderer* renderer, Vec2 aimTarget) const;

    CharacterProfile profile;
    int skinId = 0;
    int bulletSkinId = 0;
    ActiveEmoteBubble emoteBubble;
    ElementType currentElement = ElementType::FIRE;
    Vec2 moveInput{0.0f, 0.0f};
    Vec2 aimDir{0.0f, -1.0f};
    Vec2 dashDir{0.0f, -1.0f};
    bool facingRight = false;
    float walkAnimTimer = 0.0f;

    // Player survivability & clutch gear state
    float hp = 100.0f;
    float maxHp = 100.0f;
    float invulnTimer = 0.0f;
    float speedBoostTimer = 0.0f;
    float stasisTimer = 0.0f;
    float revivingTimer = 0.0f;
    bool justFinishedRevive = false;

    float fireTimer = 0.0f;
    float dashActiveTimer = 0.0f;
    float dashCooldownTimer = 0.0f;
    float skillCooldownTimer = 0.0f;

    float fireRateMult = 1.0f;
    float moveSpeedMult = 1.0f;
    float reactionRadiusMult = 1.0f;
    float damageMult = 1.0f;
    float critChance = 0.0f;
    float cooldownMult = 1.0f;
    uint32_t critRngState = 0x13579BDFu;
    int extraChainJumps = 0;
    int multishotLevel = 0;
};
