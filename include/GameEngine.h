#pragma once

#include "AudioManager.h"
#include "BotBridge.h"
#include "CharacterProfile.h"
#include "CoopManager.h"
#include "DuelManager.h"
#include "ElementType.h"
#include "Enemy.h"
#include "NetworkManager.h"
#include "Particle.h"
#include "Player.h"
#include "PowerUp.h"
#include "Projectile.h"
#include "ReactionSystem.h"
#include "ReactorCore.h"
#include "SaveManager.h"
#include "ShopManager.h"
#include "TextureManager.h"
#include "UIManager.h"
#include "WaveManager.h"

#include <SDL.h>
#include <array>
#include <memory>
#include <random>
#include <string>
#include <vector>

struct EngineConfig {
    bool smokeTest = false;
    bool headless = false;
    int smokeTestFrames = 180;
    std::string captureDir;
};

class GameEngine {
public:
    explicit GameEngine(const EngineConfig& cfg);
    ~GameEngine();

    GameEngine(const GameEngine&) = delete;
    GameEngine& operator=(const GameEngine&) = delete;

    bool init();
    int run();
    void shutdown();

private:
    void handleEvents();
    void updateBotBridge(float dt);
    std::string buildBotStateJson() const;
    void update(float dt);
    void render();
    void flushPendingAndCleanup();

    void startNewRun(CharacterId charId, int chapterNum = 1);
    void setDuelMode(DuelMode mode);
    void startDuelMatch();
    void enterCoopSelect(bool hostTab);
    void startCoopMatch();
    void resetGame();
    void openShop(bool isBetweenWaves);
    void openCosmeticShop(GameState returnTo);
    void closeShop();
    void buyOrSellShopItem(int slotIndex);
    void buyClutchItem(int clutchIndex);
    void sellClutchItem();
    void fireSingleShot();
    void tryActivateStasis();
    void applyPlayerDamage(float dmg);
    void applyReactorDamage(float dmg);
    void advanceToNextChapter();
    void syncBgm();
    void triggerCharacterSkill();
    void addScreenShake(float intensity, float duration);
    void trySpawnPowerUp(Vec2 pos);
    void collectPowerUp(PowerUp& pu);

    void loadHighScore();
    void saveHighScore();
    void checkAndRecordHighScore();
    void saveScreenshotIfRequested(const std::string& filename);

    bool runReactionSelfTest();
    bool runStateTransitionSelfTest();
    bool runPowerUpSelfTest();
    bool runV2FeaturesSelfTest();
    bool runShopSelfTest();

    EngineConfig config;
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    bool running = false;
    bool initialized = false;
    GameState state = GameState::MENU;
    CharacterId selectedCharacter = CharacterId::CHIIKAWA;
    int selectedWorldChapter = 1;
    ChapterClearReward lastChapterReward{};
    CharacterId duelP1Char = CharacterId::CHIIKAWA;
    CharacterId duelP2Char = CharacterId::USAGI;
    DuelMode duelMode = DuelMode::LOCAL_2P;
    bool pausedFromDuel = false;

    CharacterId coopP1Char = CharacterId::CHIIKAWA;
    CharacterId coopP2Char = CharacterId::HACHIWARE;
    bool coopIsHost = true;
    bool pausedFromCoop = false;

    std::string netIpInput = "127.0.0.1";
    uint32_t netMatchSeq = 0;
    uint32_t clientInputSeq = 0;
    NetInputPacket clientQueuedInput{};
    int frameCount = 0;
    int score = 0;
    int highScore = 0;
    bool isNewRecord = false;
    bool hardMode = false;     // Ground hazard zones only spawn in Hard Mode
    bool autoFireMode = true;  // Hold-LMB continuous shooting enabled by default
    float elapsedTime = 0.0f;

    float shakeTimer = 0.0f;
    float shakeIntensity = 0.0f;
    float hitStopTimer = 0.0f;
    float afterimageSpawnTimer = 0.0f;
    float hazardSpawnTimer = 3.5f;
    UltCutIn ultCutIn;
    int lastChapterBonusGold = 0;

    Vec2 mouseLogicalPos{Constants::CENTER_X, Constants::CENTER_Y - 100.0f};
    bool mouseLeftDown = false;

    // Shop state
    bool shopBetweenWaves = false;
    GameState cosmeticReturnState = GameState::MENU;
    int cosmeticTab = 0; // 0 = Skins, 1 = Emotes
    CharacterId cosmeticSkinChar = CharacterId::USAGI;
    int cosmeticEmoteSlot = 0; // 0..3 -> keys 5..8
    std::string cosmeticStatusMsg;
    bool shopSellMode = false;
    std::string shopStatusMsg;

    ReactorCore reactor;
    Player player;
    WaveManager waveManager;
    ParticleSystem particles;
    ReactionSystem reactionSystem;
    ShopManager shopManager;
    SaveManager saveManager;
    TextureManager textureManager;
    UIManager uiManager;
    AudioManager audioManager;
    DuelManager duelManager;
    CoopManager coopManager;
    NetworkManager networkManager;
    BotBridge botBridge;

    std::vector<std::unique_ptr<Projectile>> projectiles;
    std::vector<std::unique_ptr<Projectile>> pendingProjectiles;
    std::vector<std::unique_ptr<Enemy>> enemies;
    std::vector<std::unique_ptr<Enemy>> pendingEnemies;
    std::vector<std::unique_ptr<PowerUp>> powerUps;
    std::vector<std::unique_ptr<PowerUp>> pendingPowerUps;
    int powerUpDropCounter = 0;

    int projectilesSpawned = 0;
    int enemiesSpawned = 0;
    int powerUpsCollected = 0;
};
