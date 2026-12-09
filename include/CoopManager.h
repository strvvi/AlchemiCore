#pragma once

#include "AudioManager.h"
#include "CharacterProfile.h"
#include "ElementType.h"
#include "Enemy.h"
#include "NetworkManager.h"
#include "Particle.h"
#include "Player.h"
#include "PowerUp.h"
#include "Projectile.h"
#include "ReactionSystem.h"
#include "ReactorCore.h"
#include "ShopManager.h"
#include "TextureManager.h"
#include "UIManager.h"
#include "WaveManager.h"

#include <SDL.h>
#include <memory>
#include <string>
#include <vector>

enum class CoopPhase : uint8_t {
    COMBAT = 0,
    WAVE_REST = 1,
    CHAPTER_CLEAR = 2,
    VICTORY = 3,
    GAME_OVER = 4
};

struct CoopFighterState {
    int index = 0; // 0 = P1 (Host), 1 = P2 (Client)
    Player hero;
    ShopManager shop;
    Vec2 aimTarget{640.0f, 260.0f};
    float downTimer = 0.0f;       // > 0 when knocked down (10s base, 4x faster when rescued!)
    bool beingRescued = false;
    bool shopOpen = false;
    bool shopSellMode = false;
    int shopCursor = 0;
    std::string shopMsg;
    int kills = 0;
};

class CoopManager {
public:
    CoopManager();

    void startCoopRun(CharacterId p1Char, CharacterId p2Char, bool hostAuthority, bool hardModeEnabled);
    void setPlayerSkins(int p1Skin, int p2Skin) { p1.hero.setSkin(p1Skin); p2.hero.setSkin(p2Skin); }
    void triggerPlayerEmote(int playerIndex, int emoteId, AudioManager& audio);

    // Host input handlers (P1 local mouse+keyboard + P2 remote packets)
    void handleHostKeyDown(SDL_Keycode key, AudioManager& audio);
    void handleHostMouseDown(int button, Vec2 mousePos, AudioManager& audio);
    void handleHostMouseWheel(int wheelY);
    void applyRemoteP2Input(const NetInputPacket& in, AudioManager& audio);
    void updateHost(float dt, const Uint8* keyState, Vec2 p1MousePos, bool p1HoldFire, AudioManager& audio);
    void buildSnapshot(NetCoopSnapshot& out);

    // Client input helpers & snapshot mirroring
    bool handleClientShopClick(Vec2 mousePos, NetShopAction& outAct, uint8_t& outSlot);
    void toggleClientShop() { p2.shopOpen = !p2.shopOpen; p2.shopSellMode = false; }
    void toggleClientShopSellMode() { p2.shopSellMode = !p2.shopSellMode; }
    bool isClientShopOpen() const { return p2.shopOpen; }
    bool isClientShopSellMode() const { return p2.shopSellMode; }
    void applySnapshot(const NetCoopSnapshot& snap, AudioManager& audio);
    void updateClientVisuals(float dt, Vec2 localP2MousePos);

    void render(SDL_Renderer* renderer, const TextureManager& textures, const UIManager& ui, Vec2 mousePos, bool audioMuted) const;

    CoopPhase getPhase() const { return phase; }
    bool isBossWaveActive() const { return currentWave == WaveManager::MAX_WAVES && phase == CoopPhase::COMBAT; }
    bool isRunEnded() const { return phase == CoopPhase::VICTORY || phase == CoopPhase::GAME_OVER; }
    int getScore() const { return score; }

    // Automated headless verification
    bool runSelfTest(AudioManager& audio);

private:
    void firePlayerShot(CoopFighterState& f, AudioManager& audio);
    void triggerPlayerSkill(CoopFighterState& f, AudioManager& audio);
    void triggerPlayerStasis(CoopFighterState& f, AudioManager& audio);
    void applyPlayerHit(CoopFighterState& f, float dmg, AudioManager& audio);
    void applySharedReactorHit(float dmg, AudioManager& audio);
    void awardSplitKillGold(int rawGoldWithReactionBonus, int killerIndex, Vec2 pos, AudioManager& audio);
    void executeShopSlotAction(CoopFighterState& f, AudioManager& audio);
    void advanceWaveOrChapter(AudioManager& audio);
    void flushPendingEntities();
    void recordNetSfx(uint16_t bit) { pendingNetSfxMask |= bit; }
    void recordNetEffect(uint8_t kind, ElementType elem, float x1, float y1, float x2, float y2);

    void renderSideShop(SDL_Renderer* renderer, const CoopFighterState& f, const UIManager& ui, Vec2 mousePos) const;
    void renderClientEnemy(SDL_Renderer* renderer, const NetCoopEnemySnap& es) const;
    void renderCoopHUD(SDL_Renderer* renderer, const TextureManager& textures, const UIManager& ui) const;
    void renderPhaseOverlay(SDL_Renderer* renderer, const TextureManager& textures, const UIManager& ui) const;

    bool isHost = true;
    bool hardMode = false;
    CoopPhase phase = CoopPhase::COMBAT;

    CoopFighterState p1;
    CoopFighterState p2;
    ReactorCore reactor;
    WaveManager waveManager;
    ReactionSystem reactionSystem;
    ParticleSystem particles;
    UltCutIn activeCutIn;

    std::vector<std::unique_ptr<Projectile>> projectiles;
    std::vector<std::unique_ptr<Projectile>> pendingProjectiles;
    std::vector<std::unique_ptr<Enemy>> enemies;
    std::vector<std::unique_ptr<Enemy>> pendingEnemies;
    std::vector<std::unique_ptr<PowerUp>> powerUps;
    std::vector<std::unique_ptr<PowerUp>> pendingPowerUps;
    int powerUpDropCounter = 0;
    int coopExtraSpawnCounter = 0;

    int currentChapter = 1;
    int currentWave = 1;
    float displayWaveTimer = 25.0f;
    bool displaySpawningDone = false;
    int displayBossesSpawned = 0;
    int displayBossesTarget = 2;
    int score = 0;
    int displayCombo = 0;
    int displayMaxCombo = 0;
    int displayTotalReactions = 0;
    int lastBonusGold = 0;

    float animClock = 0.0f;
    float hazardTimer = 3.8f;
    float hitStopTimer = 0.0f;
    float shakeTimer = 0.0f;
    float shakeIntensity = 0.0f;

    uint32_t netSnapshotTick = 0;
    uint16_t pendingNetSfxMask = 0;
    std::vector<NetEffectSnap> pendingNetEffects;
    Vec2 remoteP2Move{0.0f, 0.0f};
    Vec2 remoteP2Aim{640.0f, 260.0f};

    // Client-side mirrored snapshots for crisp 60FPS rendering
    std::vector<NetCoopEnemySnap> clientEnemies;
    std::vector<NetProjSnap> clientProjs;
    std::vector<NetCoopHazardSnap> clientHazards;
    std::vector<NetCoopPowerUpSnap> clientPowerUps;
};
