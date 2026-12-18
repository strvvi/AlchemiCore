#pragma once

#include "CosmeticCatalog.h"
#include "ElementType.h"
#include <array>
#include <cstdint>
#include <string>

struct ChapterClearReward {
    int starsEarned = 1;
    int starCoinsEarned = 0;
    bool newlyUnlockedNext = false;
    bool firstTimeClear = false;
};

// Persists 10-chapter World Map unlock progress, 1-3 star ratings, best scores,
// permanent Meta-Currency ("星光幣 ★G"), unlocked/equipped character skins, and emotes!
class SaveManager {
public:
    static constexpr int TOTAL_CHAPTERS = 10;
    static constexpr int TOTAL_CHARS = CHARACTER_COUNT;

    SaveManager();

    void load(const std::string& path = "save_progress.txt");
    void save(const std::string& path = "save_progress.txt") const;

    ChapterClearReward recordChapterClear(int chapterNum, float reactorHpRatio, int score);

    int getMaxUnlockedChapter() const { return maxUnlockedChapter; }
    int getStarCoins() const { return starCoins; }
    int getChapterStars(int chapterNum) const;
    int getChapterBestScore(int chapterNum) const;
    int getTotalStars() const;
    bool isChapterUnlocked(int chapterNum) const { return chapterNum >= 1 && chapterNum <= maxUnlockedChapter; }

    bool spendStarCoins(int amount);
    void addStarCoins(int amount) { if (amount > 0) starCoins += amount; }

    // Character Skin Ownership & Equipping
    bool isSkinUnlocked(CharacterId charId, int skinId) const;
    int getEquippedSkin(CharacterId charId) const;
    bool equipSkin(CharacterId charId, int skinId);
    bool buySkin(CharacterId charId, int skinId, std::string& outMsg);
    int cycleOwnedSkin(CharacterId charId, int delta);

    // Emote Ownership & 4-Slot Hotkey Equipping (Keys 5 / 6 / 7 / 8)
    bool isEmoteUnlocked(int emoteId) const;
    int getEquippedEmote(int slotIndex) const; // slotIndex 0..3 -> keys 5..8
    bool equipEmoteToSlot(int slotIndex, int emoteId);
    bool buyEmote(int emoteId, std::string& outMsg);

    // Custom Bullet Skin Ownership & Equipping
    bool isBulletUnlocked(int bulletId) const;
    int getEquippedBullet() const { return equippedBullet; }
    bool equipBullet(int bulletId);
    bool buyBullet(int bulletId, std::string& outMsg);

    // Monster Skin Ownership & Per-Skin Enable/Disable Toggle
    bool isMonsterSkinUnlocked(int monsterSkinId) const;
    bool isMonsterSkinEnabled(int monsterSkinId) const;
    uint32_t getEnabledMonsterSkinsMask() const { return enabledMonsterSkinsMask; }
    bool toggleMonsterSkin(int monsterSkinId, std::string& outMsg);
    bool buyMonsterSkin(int monsterSkinId, std::string& outMsg);

    static bool runSelfTest();

private:
    int maxUnlockedChapter = 1;
    int starCoins = 0;
    std::array<int, TOTAL_CHAPTERS> chapterStars{};
    std::array<int, TOTAL_CHAPTERS> chapterBestScore{};

    // Cosmetics persistence
    std::array<uint32_t, TOTAL_CHARS> unlockedSkinsMask{1u, 1u, 1u, 1u, 1u, 1u, 1u};
    std::array<int, TOTAL_CHARS> equippedSkin{0, 0, 0, 0, 0, 0, 0};
    uint32_t unlockedEmotesMask = 0x0Fu; // Emotes 0..3 unlocked by default
    std::array<int, Cosmetics::EMOTE_SLOTS> equippedEmotes{0, 1, 2, 3};
    uint32_t unlockedBulletsMask = 1u;   // Bullet 0 (Classic orb) unlocked by default
    int equippedBullet = 0;
    uint32_t unlockedMonsterSkinsMask = 0u; // All 8 monster skins purchasable
    uint32_t enabledMonsterSkinsMask = 0u;  // Per-skin active toggle mask
};
