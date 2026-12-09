#pragma once

#include <array>
#include <string>

struct ChapterClearReward {
    int starsEarned = 1;
    int starCoinsEarned = 0;
    bool newlyUnlockedNext = false;
    bool firstTimeClear = false;
};

// Persists 10-chapter World Map unlock progress, 1-3 star ratings, best scores,
// and permanent Meta-Currency ("星光幣 ★G") for the upcoming Cosmetic & Emote Shop!
class SaveManager {
public:
    static constexpr int TOTAL_CHAPTERS = 10;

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

    static bool runSelfTest();

private:
    int maxUnlockedChapter = 1;
    int starCoins = 0;
    std::array<int, TOTAL_CHAPTERS> chapterStars{};
    std::array<int, TOTAL_CHAPTERS> chapterBestScore{};
};
