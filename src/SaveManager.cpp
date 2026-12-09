#include "SaveManager.h"

#include <algorithm>
#include <fstream>
#include <sstream>

SaveManager::SaveManager() {
    chapterStars.fill(0);
    chapterBestScore.fill(0);
}

void SaveManager::load(const std::string& path) {
    std::ifstream in(path);
    if (!in.is_open()) return;

    std::string key;
    while (in >> key) {
        if (key == "maxUnlockedChapter") {
            int v = 1;
            if (in >> v) maxUnlockedChapter = std::clamp(v, 1, TOTAL_CHAPTERS);
        } else if (key == "starCoins") {
            int v = 0;
            if (in >> v) starCoins = std::max(0, v);
        } else if (key == "stars") {
            for (int i = 0; i < TOTAL_CHAPTERS; ++i) {
                int v = 0;
                if (in >> v) chapterStars[static_cast<size_t>(i)] = std::clamp(v, 0, 3);
            }
        } else if (key == "bestScores") {
            for (int i = 0; i < TOTAL_CHAPTERS; ++i) {
                int v = 0;
                if (in >> v) chapterBestScore[static_cast<size_t>(i)] = std::max(0, v);
            }
        }
    }
}

void SaveManager::save(const std::string& path) const {
    std::ofstream out(path);
    if (!out.is_open()) return;
    out << "maxUnlockedChapter " << maxUnlockedChapter << "\n";
    out << "starCoins " << starCoins << "\n";
    out << "stars";
    for (int s : chapterStars) out << " " << s;
    out << "\n";
    out << "bestScores";
    for (int sc : chapterBestScore) out << " " << sc;
    out << "\n";
}

ChapterClearReward SaveManager::recordChapterClear(int chapterNum, float reactorHpRatio, int score) {
    ChapterClearReward rew{};
    int idx = std::clamp(chapterNum, 1, TOTAL_CHAPTERS) - 1;

    rew.starsEarned = (reactorHpRatio >= 0.80f) ? 3 : ((reactorHpRatio >= 0.40f) ? 2 : 1);
    rew.firstTimeClear = (chapterStars[static_cast<size_t>(idx)] == 0);

    // Permanent Star Coins reward (ready for Phase 2 Cosmetic & Emote Shop!)
    int baseCoins = 40 + chapterNum * 25;
    int starBonus = rew.starsEarned * 15;
    int firstBonus = rew.firstTimeClear ? 50 : 0;
    rew.starCoinsEarned = baseCoins + starBonus + firstBonus;
    starCoins += rew.starCoinsEarned;

    if (rew.starsEarned > chapterStars[static_cast<size_t>(idx)]) {
        chapterStars[static_cast<size_t>(idx)] = rew.starsEarned;
    }
    if (score > chapterBestScore[static_cast<size_t>(idx)]) {
        chapterBestScore[static_cast<size_t>(idx)] = score;
    }
    if (chapterNum >= maxUnlockedChapter && maxUnlockedChapter < TOTAL_CHAPTERS) {
        maxUnlockedChapter = chapterNum + 1;
        rew.newlyUnlockedNext = true;
    }
    return rew;
}

int SaveManager::getChapterStars(int chapterNum) const {
    if (chapterNum < 1 || chapterNum > TOTAL_CHAPTERS) return 0;
    return chapterStars[static_cast<size_t>(chapterNum - 1)];
}

int SaveManager::getChapterBestScore(int chapterNum) const {
    if (chapterNum < 1 || chapterNum > TOTAL_CHAPTERS) return 0;
    return chapterBestScore[static_cast<size_t>(chapterNum - 1)];
}

int SaveManager::getTotalStars() const {
    int sum = 0;
    for (int s : chapterStars) sum += s;
    return sum;
}

bool SaveManager::spendStarCoins(int amount) {
    if (amount <= 0 || starCoins < amount) return false;
    starCoins -= amount;
    return true;
}

bool SaveManager::runSelfTest() {
    SaveManager sm;
    auto r1 = sm.recordChapterClear(1, 0.90f, 15000);
    bool ok1 = (r1.starsEarned == 3 && r1.firstTimeClear && r1.newlyUnlockedNext &&
                sm.getMaxUnlockedChapter() == 2 && sm.getStarCoins() == (65 + 45 + 50));
    auto r2 = sm.recordChapterClear(1, 0.50f, 12000);
    bool ok2 = (!r2.firstTimeClear && !r2.newlyUnlockedNext && sm.getChapterStars(1) == 3 &&
                sm.getChapterBestScore(1) == 15000);
    return ok1 && ok2;
}
