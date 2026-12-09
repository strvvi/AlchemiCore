#pragma once

#include "AudioManager.h"
#include "CharacterProfile.h"
#include "ElementType.h"
#include "NetworkManager.h"
#include "Particle.h"
#include "Player.h"
#include "Projectile.h"
#include "ShopManager.h"
#include "TextureManager.h"
#include "UIManager.h"
#include "Vec2.h"

#include <SDL.h>
#include <memory>
#include <string>
#include <vector>

enum class TeamSide {
    BLUE = 0, // P1 (Left)
    RED  = 1  // P2 / AI (Right)
};

struct DefenseTower {
    TeamSide team = TeamSide::BLUE;
    Vec2 pos{150.0f, 360.0f};
    float radius = 38.0f;
    float hp = 650.0f;
    float maxHp = 650.0f;
    float attackRange = 215.0f;
    float fireCooldown = 0.0f;
    float damageFlash = 0.0f;
    float pulseTimer = 0.0f;

    bool isDestroyed() const { return hp <= 0.0f; }
    void takeDamage(float dmg);
    void update(float dt);
    void render(SDL_Renderer* renderer) const;
};

struct LaneMinion {
    TeamSide team = TeamSide::BLUE;
    bool ranged = false;
    Vec2 pos;
    Vec2 vel{0.0f, 0.0f};
    Vec2 knockbackVel{0.0f, 0.0f};
    float radius = 14.0f;
    float hp = 48.0f;
    float maxHp = 48.0f;
    float speed = 64.0f;
    float attackCooldown = 0.0f;
    int goldValue = 6;
    bool alive = true;

    ElementType attachedElement = ElementType::NONE;
    float statusTimer = 0.0f;
    float slowTimer = 0.0f;
    float corrosionTimer = 0.0f;
    float vulnerableTimer = 0.0f;
    float hitFlashTimer = 0.0f;
    float animTimer = 0.0f;

    void applyElement(ElementType elem);
    void clearElement();
    bool takeDamage(float amount);
    void render(SDL_Renderer* renderer) const;
};

struct DuelProjectile {
    TeamSide team = TeamSide::BLUE;
    bool fromTower = false;
    bool fromMinion = false;
    Vec2 pos;
    Vec2 vel;
    float radius = 7.0f;
    float damage = 18.0f;
    float lifetime = 1.8f;
    ElementType element = ElementType::NONE;
    bool alive = true;

    void update(float dt);
    void render(SDL_Renderer* renderer) const;
};

struct DuelFighterState {
    TeamSide team = TeamSide::BLUE;
    Player hero;
    ShopManager shop;
    ElementType attachedElement = ElementType::NONE;
    float elemStatusTimer = 0.0f;
    float slowTimer = 0.0f;
    float corrosionTimer = 0.0f;
    float vulnerableTimer = 0.0f;

    float respawnTimer = 0.0f;
    float maxRespawnTime = 4.0f;
    bool shopOpen = false;
    bool shopSellMode = false;
    int shopCursor = 0; // 0..8 (0..5 standard gear, 6..8 clutch gear)
    std::string shopMsg;

    int kills = 0;
    int deaths = 0;
    int minionKills = 0;
    Vec2 autoAimTarget{640.0f, 360.0f};
};

class DuelManager {
public:
    DuelManager();

    void startMatch(CharacterId p1Char, CharacterId p2Char, DuelMode mode);
    void startMatch(CharacterId p1Char, CharacterId p2Char, bool p2ControlledByAi) {
        startMatch(p1Char, p2Char, p2ControlledByAi ? DuelMode::VS_AI : DuelMode::LOCAL_2P);
    }
    void setPlayerSkins(int p1Skin, int p2Skin) { p1.hero.setSkin(p1Skin); p2.hero.setSkin(p2Skin); }
    void triggerPlayerEmote(int playerIndex, int emoteId) {
        if (playerIndex == 0) p1.hero.triggerEmote(emoteId);
        else p2.hero.triggerEmote(emoteId);
    }

    // Local (AI / Local 2P) controls
    void handleKeyDown(SDL_Keycode key, AudioManager& audio);
    void handleMouseClick(Vec2 mousePos, AudioManager& audio);
    void update(float dt, const Uint8* keyState, AudioManager& audio);

    // Network Host (P1 Blue uses full mouse+keyboard; P2 Red driven by remote packets)
    void handleHostKeyDown(SDL_Keycode key, AudioManager& audio);
    void handleHostMouseDown(int button, Vec2 mousePos, AudioManager& audio);
    void handleHostMouseWheel(int wheelY);
    void applyRemoteP2Input(const NetInputPacket& in, AudioManager& audio);
    void updateHost(float dt, const Uint8* keyState, Vec2 p1MousePos, bool p1HoldFire, AudioManager& audio);
    void buildSnapshot(NetDuelSnapshot& out);

    // Network Client (P2 Red mirrors Host snapshot + sends mouse+keyboard input)
    bool handleClientShopClick(Vec2 mousePos, NetShopAction& outAct, uint8_t& outSlot);
    void toggleClientShop() { p2.shopOpen = !p2.shopOpen; p2.shopSellMode = false; }
    void toggleClientShopSellMode() { p2.shopSellMode = !p2.shopSellMode; }
    bool isClientShopOpen() const { return p2.shopOpen; }
    bool isClientShopSellMode() const { return p2.shopSellMode; }
    void applySnapshot(const NetDuelSnapshot& snap, AudioManager& audio);
    void updateClientVisuals(float dt, Vec2 localP2MousePos);

    void render(SDL_Renderer* renderer, const TextureManager& textures, const UIManager& ui, Vec2 mousePos, bool audioMuted) const;

    bool isMatchOver() const { return matchOver; }
    TeamSide getWinner() const { return winner; }
    DuelMode getDuelMode() const { return duelMode; }
    bool isP2Ai() const { return duelMode == DuelMode::VS_AI; }
    bool isNetworkMatch() const { return duelMode == DuelMode::NET_HOST || duelMode == DuelMode::NET_CLIENT; }
    float getMatchTime() const { return matchTime; }
    const DuelFighterState& getP1() const { return p1; }
    const DuelFighterState& getP2() const { return p2; }
    const DefenseTower& getBlueTower() const { return blueTower; }
    const DefenseTower& getRedTower() const { return redTower; }

    // Automated smoke-test verification
    bool runSelfTest(AudioManager& audio);

private:
    void spawnMinionWave();
    Vec2 computeSmartAimTarget(const DuelFighterState& attacker) const;
    void fireFighterProjectiles(DuelFighterState& attacker, AudioManager& audio);
    void triggerFighterSkill(DuelFighterState& attacker, DuelFighterState& enemyHero, DefenseTower& friendlyTower, AudioManager& audio);
    void triggerFighterStasis(DuelFighterState& fighter, AudioManager& audio);
    void applyDamageToFighter(DuelFighterState& victim, DuelFighterState& attacker, float dmg, bool allowClutch, AudioManager& audio);
    void resolveElementOnHero(DuelFighterState& victim, DuelFighterState& attacker, ElementType incoming, float baseDmg, Vec2 hitDir, AudioManager& audio);
    void resolveElementOnMinion(LaneMinion& victim, DuelFighterState& attacker, ElementType incoming, float baseDmg, Vec2 hitDir, AudioManager& audio);
    ReactionType lookupPairReaction(ElementType a, ElementType b) const;

    void updateAiController(float dt, AudioManager& audio);
    void executeShopCursorAction(DuelFighterState& f, AudioManager& audio);

    void renderFighterSideShop(SDL_Renderer* renderer, const DuelFighterState& f, const TextureManager& textures, const UIManager& ui, Vec2 mousePos) const;
    void renderDuelHUD(SDL_Renderer* renderer, const TextureManager& textures, const UIManager& ui, bool audioMuted) const;
    void recordNetSfx(uint16_t bit) { pendingNetSfxMask |= bit; }
    void recordNetEffect(uint8_t kind, ElementType elem, float x1, float y1, float x2, float y2);

    DuelFighterState p1;
    DuelFighterState p2;
    DefenseTower blueTower;
    DefenseTower redTower;

    std::vector<LaneMinion> minions;
    std::vector<DuelProjectile> projectiles;
    ParticleSystem particles;
    UltCutIn activeCutIn;

    DuelMode duelMode = DuelMode::VS_AI;
    bool p2IsAi = false;
    bool matchOver = false;
    TeamSide winner = TeamSide::BLUE;

    uint32_t netSnapshotTick = 0;
    uint16_t pendingNetSfxMask = 0;
    std::vector<NetEffectSnap> pendingNetEffects;
    Vec2 remoteP2Move{0.0f, 0.0f};
    Vec2 remoteP2Aim{640.0f, 360.0f};

    float matchTime = 0.0f;
    float waveTimer = 1.5f;
    float goldTickTimer = 1.0f;
    float hitStopTimer = 0.0f;
    float shakeTimer = 0.0f;
    float shakeIntensity = 0.0f;

    // AI timers
    float aiShootTimer = 0.0f;
    float aiSwitchTimer = 2.2f;
    float aiShopTimer = 3.0f;
};
