#pragma once

#include "CharacterProfile.h"
#include "ElementType.h"
#include "Enemy.h"
#include "NetworkManager.h"
#include "Particle.h"
#include "Player.h"
#include "ReactionSystem.h"
#include "ReactorCore.h"
#include "SaveManager.h"
#include "ShopManager.h"
#include "TextureManager.h"
#include "Vec2.h"
#include "WaveManager.h"

#include <SDL.h>
#include <SDL_ttf.h>
#include <array>
#include <map>
#include <memory>
#include <string>
#include <vector>

struct UltCutIn {
    bool active = false;
    float timer = 0.0f;
    float maxDuration = 0.72f;
    std::string spriteKey;
    std::string charName;
    std::string skillLine;
    SDL_Color accentColor{0, 229, 255, 255};
};

class UIManager {
public:
    UIManager() = default;
    ~UIManager();

    UIManager(const UIManager&) = delete;
    UIManager& operator=(const UIManager&) = delete;

    bool init(bool headless);
    void shutdown();

    void renderFloatingTexts(SDL_Renderer* renderer, const ParticleSystem& particles) const;
    void renderEdgeWarnings(SDL_Renderer* renderer, const std::vector<std::unique_ptr<Enemy>>& enemies, float time) const;
    void renderUltCutIn(SDL_Renderer* renderer, const UltCutIn& cutIn, const TextureManager& textures) const;

    void renderHUD(SDL_Renderer* renderer,
                   const ReactorCore& reactor,
                   const Player& player,
                   const WaveManager& waveManager,
                   const ReactionSystem& reactionSystem,
                   const ShopManager& shop,
                   const std::vector<std::unique_ptr<Enemy>>& enemies,
                   const TextureManager& textures,
                   int score,
                   int highScore,
                   bool muted,
                   bool hardMode) const;

    void renderEmoteBubble(SDL_Renderer* renderer,
                           const TextureManager& textures,
                           Vec2 anchorPos,
                           const ActiveEmoteBubble& bubble) const;

    void renderMenu(SDL_Renderer* renderer,
                    const TextureManager& textures,
                    const SaveManager& save,
                    Vec2 mousePos,
                    int highScore,
                    bool hardMode,
                    bool autoFireMode,
                    bool audioMuted,
                    float menuTime) const;

    void renderHowToPlay(SDL_Renderer* renderer,
                         const TextureManager& textures,
                         Vec2 mousePos,
                         float menuTime) const;

    void renderCharacterSelect(SDL_Renderer* renderer,
                               const TextureManager& textures,
                               const SaveManager& save,
                               Vec2 mousePos,
                               float menuTime) const;

    void renderCosmeticShop(SDL_Renderer* renderer,
                            const TextureManager& textures,
                            const SaveManager& save,
                            int activeTab,          // 0 = Skins, 1 = Emotes
                            CharacterId skinChar,   // Filter character on Skins tab
                            int selectedEmoteSlot,  // 0..3 -> hotkeys 5..8 on Emotes tab
                            const std::string& statusMsg,
                            Vec2 mousePos,
                            float menuTime) const;

    void renderShopScreen(SDL_Renderer* renderer,
                          const ShopManager& shop,
                          const Player& player,
                          const ReactorCore& reactor,
                          const TextureManager& textures,
                          int currentWave,
                          bool betweenWaves,
                          bool sellMode,
                          const std::string& statusMsg,
                          Vec2 mousePos) const;

    void renderWorldMap(SDL_Renderer* renderer,
                        const TextureManager& textures,
                        const SaveManager& save,
                        CharacterId selectedChar,
                        int selectedChapter,
                        bool hardMode,
                        Vec2 mousePos,
                        float menuTime) const;

    void renderChapterClearScreen(SDL_Renderer* renderer,
                                  const TextureManager& textures,
                                  const Player& player,
                                  int clearedChapter,
                                  const ChapterClearReward& reward,
                                  int score,
                                  int totalStarCoins,
                                  Vec2 mousePos) const;

    void renderPauseOverlay(SDL_Renderer* renderer) const;

    void renderEndScreen(SDL_Renderer* renderer,
                         bool victory,
                         int score,
                         int highScore,
                         bool isNewRecord,
                         int chapterReached,
                         int waveReached,
                         int maxCombo,
                         const ReactionStats& stats) const;

    // 2-Player LAN Co-op Story Mode Lobby Screen
    void renderCoopSelectScreen(SDL_Renderer* renderer,
                                const TextureManager& textures,
                                CharacterId p1Char,
                                CharacterId p2Char,
                                bool isHostTab,
                                bool hardMode,
                                const std::string& netIpInput,
                                bool netConnected,
                                const std::string& netStatus,
                                const std::vector<DiscoveredRoom>& discoveredRooms,
                                Vec2 mousePos,
                                float menuTime) const;

    // 1v1 Duel Mode Select & End Screens (supports AI, Local 2P, LAN Host, LAN Client)
    void renderDuelSelectScreen(SDL_Renderer* renderer,
                                const TextureManager& textures,
                                CharacterId p1Char,
                                CharacterId p2Char,
                                DuelMode duelMode,
                                const std::string& netIpInput,
                                bool netConnected,
                                const std::string& netStatus,
                                const std::vector<DiscoveredRoom>& discoveredRooms,
                                Vec2 mousePos,
                                float menuTime) const;

    void renderDuelEndScreen(SDL_Renderer* renderer,
                             const TextureManager& textures,
                             bool blueWon,
                             bool p2WasAi,
                             CharacterId p1Char,
                             CharacterId p2Char,
                             int p1Kills,
                             int p2Kills,
                             int p1Minions,
                             int p2Minions,
                             float matchSeconds) const;

    // Public drawing helpers shared with DuelManager HUD/Shop
    void drawPublicText(SDL_Renderer* renderer, const std::string& text, int x, int y,
                        SDL_Color color, int sizeTier = 1, bool centered = false) const {
        drawText(renderer, text, x, y, color, sizeTier, centered, true);
    }
    void drawPublicPanel(SDL_Renderer* renderer, const SDL_Rect& rect, SDL_Color accent,
                         bool hovered = false, Uint8 bgAlpha = 225) const {
        drawPanel(renderer, rect, accent, hovered, bgAlpha);
    }
    void drawPublicButton(SDL_Renderer* renderer, const SDL_Rect& rect, const std::string& label,
                          SDL_Color accent, bool hovered, int textTier = 1) const {
        drawButton(renderer, rect, label, accent, hovered, textTier);
    }

    bool hitTestStartButton(Vec2 mousePos) const;
    bool hitTestCoopModeButton(Vec2 mousePos) const;
    bool hitTestDuelModeButton(Vec2 mousePos) const;
    bool hitTestHelpButton(Vec2 mousePos) const;
    bool hitTestDifficultyButton(Vec2 mousePos) const;
    bool hitTestAutoFireButton(Vec2 mousePos) const;
    bool hitTestAudioButton(Vec2 mousePos) const;
    int hitTestCoopNetTab(Vec2 mousePos) const; // 0=Host, 1=Client, -1=none
    int hitTestDuelModeTab(Vec2 mousePos) const; // 0..3 or -1
    bool hitTestDuelConnectButton(Vec2 mousePos) const;
    int hitTestDuelRoomCard(Vec2 mousePos) const; // 0..1 or -1
    bool hitTestDuelStartButton(Vec2 mousePos) const;
    int hitTestDuelP1CharAvatar(Vec2 mousePos) const; // 0..3 or -1
    int hitTestDuelP2CharAvatar(Vec2 mousePos) const; // 0..3 or -1
    bool hitTestHelpBackButton(Vec2 mousePos) const;
    bool hitTestHelpStartButton(Vec2 mousePos) const;
    int hitTestWorldMapNode(Vec2 mousePos) const; // 1..10 or -1
    bool hitTestWorldMapStartButton(Vec2 mousePos) const;
    bool hitTestWorldMapCharButton(Vec2 mousePos) const;
    bool hitTestMenuCosmeticButton(Vec2 mousePos) const;
    bool hitTestWorldMapCosmeticButton(Vec2 mousePos) const;
    bool hitTestCharSelectCosmeticButton(Vec2 mousePos) const;
    int hitTestCharacterSkinArrow(Vec2 mousePos, int& outDelta) const; // returns charIdx 0..3 (outDelta -1/+1) or -1
    int hitTestCharacterCard(Vec2 mousePos) const;   // 0..3 or -1

    // Cosmetic & Emote Shop hit tests
    bool hitTestCosmeticBackButton(Vec2 mousePos) const;
    int hitTestCosmeticTab(Vec2 mousePos) const;        // 0=Skins, 1=Emotes, 2=Bullets, -1=none
    int hitTestCosmeticCharTab(Vec2 mousePos) const;    // 0..6 or -1
    int hitTestCosmeticSkinCard(Vec2 mousePos, int count) const; // 0..count-1 or -1
    int hitTestCosmeticEmoteSlot(Vec2 mousePos) const;  // 0..3 or -1
    int hitTestCosmeticEmoteCard(Vec2 mousePos) const;  // 0..7 or -1
    int hitTestCosmeticBulletCard(Vec2 mousePos) const;
    int hitTestCosmeticMonsterCard(Vec2 mousePos) const; // 0..4 or -1
    int hitTestShopItemCard(Vec2 mousePos) const;    // 0..5 or -1
    int hitTestClutchItemCard(Vec2 mousePos) const;  // 0..2 or -1
    bool hitTestSellClutchButton(Vec2 mousePos) const;
    bool hitTestSellModeButton(Vec2 mousePos) const;
    bool hitTestShopContinueButton(Vec2 mousePos) const;
    bool hitTestNextChapterButton(Vec2 mousePos) const;

private:
    struct CachedText {
        SDL_Texture* tex = nullptr;
        int w = 0;
        int h = 0;
    };

    void clearTextCache() const;
    void drawText(SDL_Renderer* renderer, const std::string& text, int x, int y,
                  SDL_Color color, int sizeTier = 1, bool centered = false, bool shadow = true) const;
    void drawBitmapText(SDL_Renderer* renderer, const std::string& text, int x, int y,
                        SDL_Color color, int scale, bool centered) const;

    void drawPanel(SDL_Renderer* renderer, const SDL_Rect& rect, SDL_Color accent,
                   bool hovered = false, Uint8 bgAlpha = 225) const;
    void drawButton(SDL_Renderer* renderer, const SDL_Rect& rect, const std::string& label,
                    SDL_Color accent, bool hovered, int textTier = 2) const;

    SDL_Rect getStartButtonRect() const;
    SDL_Rect getCoopModeButtonRect() const;
    SDL_Rect getDuelModeButtonRect() const;
    SDL_Rect getHelpButtonRect() const;
    SDL_Rect getDifficultyButtonRect() const;
    SDL_Rect getAutoFireButtonRect() const;
    SDL_Rect getAudioButtonRect() const;
    SDL_Rect getHelpBackButtonRect() const;
    SDL_Rect getHelpStartButtonRect() const;
    SDL_Rect getCharacterCardRect(int index) const;
    SDL_Rect getShopItemRect(int index) const;
    SDL_Rect getClutchItemRect(int index) const;
    SDL_Rect getSellClutchButtonRect() const;
    SDL_Rect getSellModeButtonRect() const;
    SDL_Rect getShopContinueButtonRect() const;
    SDL_Rect getNextChapterButtonRect() const;

    TTF_Font* fontSmall = nullptr;
    TTF_Font* fontMedium = nullptr;
    TTF_Font* fontLarge = nullptr;
    bool ttfInitialized = false;
    bool useBitmapFallback = true;
    mutable bool cozyTheme = false;
    mutable std::map<std::string, CachedText> textCache;
};
