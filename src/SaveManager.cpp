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
        } else if (key == "unlockedSkins") {
            std::string rest;
            std::getline(in, rest);
            std::istringstream ls(rest);
            for (int c = 0; c < TOTAL_CHARS; ++c) {
                uint32_t m = 1u;
                if (ls >> m) unlockedSkinsMask[static_cast<size_t>(c)] = (m | 1u);
            }
        } else if (key == "equippedSkins") {
            std::string rest;
            std::getline(in, rest);
            std::istringstream ls(rest);
            for (int c = 0; c < TOTAL_CHARS; ++c) {
                int s = 0;
                if (ls >> s) {
                    CharacterId cid = static_cast<CharacterId>(c);
                    equippedSkin[static_cast<size_t>(c)] = isSkinUnlocked(cid, s) ? s : 0;
                }
            }
        } else if (key == "unlockedEmotes") {
            uint32_t m = 0x0Fu;
            if (in >> m) unlockedEmotesMask = (m | 0x0Fu);
        } else if (key == "equippedEmotes") {
            for (int i = 0; i < Cosmetics::EMOTE_SLOTS; ++i) {
                int e = i;
                if (in >> e) {
                    equippedEmotes[static_cast<size_t>(i)] = isEmoteUnlocked(e) ? e : i;
                }
            }
        } else if (key == "unlockedBullets") {
            uint32_t m = 1u;
            if (in >> m) unlockedBulletsMask = (m | 1u);
        } else if (key == "equippedBullet") {
            int b = 0;
            if (in >> b) equippedBullet = isBulletUnlocked(b) ? b : 0;
        } else if (key == "unlockedMonsterSkins") {
            uint32_t m = 0u;
            if (in >> m) unlockedMonsterSkinsMask = m;
        } else if (key == "enabledMonsterSkins") {
            uint32_t m = 0u;
            if (in >> m) enabledMonsterSkinsMask = (m & unlockedMonsterSkinsMask);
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
    out << "unlockedSkins";
    for (uint32_t m : unlockedSkinsMask) out << " " << m;
    out << "\n";
    out << "equippedSkins";
    for (int s : equippedSkin) out << " " << s;
    out << "\n";
    out << "unlockedEmotes " << unlockedEmotesMask << "\n";
    out << "equippedEmotes";
    for (int e : equippedEmotes) out << " " << e;
    out << "\n";
    out << "unlockedBullets " << unlockedBulletsMask << "\n";
    out << "equippedBullet " << equippedBullet << "\n";
    out << "unlockedMonsterSkins " << unlockedMonsterSkinsMask << "\n";
    out << "enabledMonsterSkins " << enabledMonsterSkinsMask << "\n";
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

bool SaveManager::isSkinUnlocked(CharacterId charId, int skinId) const {
    const auto& list = Cosmetics::getSkinsForCharacter(charId);
    if (skinId < 0 || skinId >= static_cast<int>(list.size())) return false;
    if (skinId == 0) return true;
    int c = std::clamp(static_cast<int>(charId), 0, TOTAL_CHARS - 1);
    return (unlockedSkinsMask[static_cast<size_t>(c)] & (1u << skinId)) != 0u;
}

int SaveManager::getEquippedSkin(CharacterId charId) const {
    int c = std::clamp(static_cast<int>(charId), 0, TOTAL_CHARS - 1);
    return equippedSkin[static_cast<size_t>(c)];
}

bool SaveManager::equipSkin(CharacterId charId, int skinId) {
    if (!isSkinUnlocked(charId, skinId)) return false;
    int c = std::clamp(static_cast<int>(charId), 0, TOTAL_CHARS - 1);
    equippedSkin[static_cast<size_t>(c)] = skinId;
    return true;
}

bool SaveManager::buySkin(CharacterId charId, int skinId, std::string& outMsg) {
    const auto& list = Cosmetics::getSkinsForCharacter(charId);
    if (skinId < 0 || skinId >= static_cast<int>(list.size())) {
        outMsg = "無效的造型編號";
        return false;
    }
    const auto& info = list[static_cast<size_t>(skinId)];
    if (isSkinUnlocked(charId, skinId)) {
        equipSkin(charId, skinId);
        outMsg = std::string("已切換裝備「") + info.name + "」！";
        return true;
    }
    if (starCoins < info.price) {
        outMsg = "星光幣不足！需要 " + std::to_string(info.price) + " ★G";
        return false;
    }
    starCoins -= info.price;
    int c = std::clamp(static_cast<int>(charId), 0, TOTAL_CHARS - 1);
    unlockedSkinsMask[static_cast<size_t>(c)] |= (1u << skinId);
    equippedSkin[static_cast<size_t>(c)] = skinId;
    outMsg = std::string("已購買並裝備「") + info.name + "」！";
    return true;
}

int SaveManager::cycleOwnedSkin(CharacterId charId, int delta) {
    const auto& list = Cosmetics::getSkinsForCharacter(charId);
    std::vector<int> owned;
    for (const auto& s : list) {
        if (isSkinUnlocked(charId, s.skinId)) owned.push_back(s.skinId);
    }
    if (owned.size() <= 1) return getEquippedSkin(charId);

    int cur = getEquippedSkin(charId);
    int pos = 0;
    for (int i = 0; i < static_cast<int>(owned.size()); ++i) {
        if (owned[static_cast<size_t>(i)] == cur) {
            pos = i;
            break;
        }
    }
    int nextIdx = (pos + delta) % static_cast<int>(owned.size());
    if (nextIdx < 0) nextIdx += static_cast<int>(owned.size());
    int nextSkin = owned[static_cast<size_t>(nextIdx)];
    equipSkin(charId, nextSkin);
    return nextSkin;
}

bool SaveManager::isEmoteUnlocked(int emoteId) const {
    if (emoteId < 0 || emoteId >= Cosmetics::TOTAL_EMOTES) return false;
    return (unlockedEmotesMask & (1u << emoteId)) != 0u;
}

int SaveManager::getEquippedEmote(int slotIndex) const {
    if (slotIndex < 0 || slotIndex >= Cosmetics::EMOTE_SLOTS) return 0;
    return equippedEmotes[static_cast<size_t>(slotIndex)];
}

bool SaveManager::equipEmoteToSlot(int slotIndex, int emoteId) {
    if (slotIndex < 0 || slotIndex >= Cosmetics::EMOTE_SLOTS) return false;
    if (!isEmoteUnlocked(emoteId)) return false;
    equippedEmotes[static_cast<size_t>(slotIndex)] = emoteId;
    return true;
}

bool SaveManager::buyEmote(int emoteId, std::string& outMsg) {
    if (emoteId < 0 || emoteId >= Cosmetics::TOTAL_EMOTES) {
        outMsg = "無效的表情編號";
        return false;
    }
    const auto& info = Cosmetics::getEmoteInfo(emoteId);
    if (isEmoteUnlocked(emoteId)) {
        outMsg = std::string("已擁有表情「") + info.name + "」";
        return true;
    }
    if (starCoins < info.price) {
        outMsg = "星光幣不足！需要 " + std::to_string(info.price) + " ★G";
        return false;
    }
    starCoins -= info.price;
    unlockedEmotesMask |= (1u << emoteId);
    outMsg = std::string("已解鎖表情「") + info.name + "」！可裝備至 5~8 快捷鍵";
    return true;
}

bool SaveManager::isBulletUnlocked(int bulletId) const {
    if (bulletId < 0 || bulletId >= Cosmetics::TOTAL_BULLET_SKINS) return false;
    if (bulletId == 0) return true;
    return (unlockedBulletsMask & (1u << bulletId)) != 0u;
}

bool SaveManager::equipBullet(int bulletId) {
    if (!isBulletUnlocked(bulletId)) return false;
    equippedBullet = bulletId;
    return true;
}

bool SaveManager::buyBullet(int bulletId, std::string& outMsg) {
    if (bulletId < 0 || bulletId >= Cosmetics::TOTAL_BULLET_SKINS) {
        outMsg = "無效的子彈編號";
        return false;
    }
    const auto& info = Cosmetics::getBulletSkinInfo(bulletId);
    if (isBulletUnlocked(bulletId)) {
        equipBullet(bulletId);
        outMsg = std::string("已切換子彈造型「") + info.name + "」！";
        return true;
    }
    if (starCoins < info.price) {
        outMsg = "星光幣不足！需要 " + std::to_string(info.price) + " ★G";
        return false;
    }
    starCoins -= info.price;
    unlockedBulletsMask |= (1u << bulletId);
    equippedBullet = bulletId;
    outMsg = std::string("已購買並裝備「") + info.name + "」！";
    return true;
}

bool SaveManager::isMonsterSkinUnlocked(int monsterSkinId) const {
    if (monsterSkinId < 0 || monsterSkinId >= Cosmetics::TOTAL_MONSTER_SKINS) return false;
    return (unlockedMonsterSkinsMask & (1u << monsterSkinId)) != 0u;
}

bool SaveManager::isMonsterSkinEnabled(int monsterSkinId) const {
    if (!isMonsterSkinUnlocked(monsterSkinId)) return false;
    return (enabledMonsterSkinsMask & (1u << monsterSkinId)) != 0u;
}

bool SaveManager::toggleMonsterSkin(int monsterSkinId, std::string& outMsg) {
    if (!isMonsterSkinUnlocked(monsterSkinId)) {
        outMsg = "尚未解鎖此怪物造型";
        return false;
    }
    const auto& info = Cosmetics::getMonsterSkinInfo(monsterSkinId);
    uint32_t bit = (1u << monsterSkinId);
    if ((enabledMonsterSkinsMask & bit) != 0u) {
        enabledMonsterSkinsMask &= ~bit;
        outMsg = std::string("已關閉「") + info.name + "」（恢復原本史萊姆外觀）";
    } else {
        enabledMonsterSkinsMask |= bit;
        outMsg = std::string("已啟用「") + info.name + "」！";
    }
    return true;
}

bool SaveManager::buyMonsterSkin(int monsterSkinId, std::string& outMsg) {
    if (monsterSkinId < 0 || monsterSkinId >= Cosmetics::TOTAL_MONSTER_SKINS) {
        outMsg = "無效的怪物造型編號";
        return false;
    }
    if (isMonsterSkinUnlocked(monsterSkinId)) {
        return toggleMonsterSkin(monsterSkinId, outMsg);
    }
    const auto& info = Cosmetics::getMonsterSkinInfo(monsterSkinId);
    if (starCoins < info.price) {
        outMsg = "星光幣不足！需要 " + std::to_string(info.price) + " ★G";
        return false;
    }
    starCoins -= info.price;
    unlockedMonsterSkinsMask |= (1u << monsterSkinId);
    enabledMonsterSkinsMask |= (1u << monsterSkinId);
    outMsg = std::string("已購買並啟用「") + info.name + "」！";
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

    // Test Skin & Emote purchase + equipping + cycling
    sm.addStarCoins(500);
    std::string msg;
    bool buySkinOk = sm.buySkin(CharacterId::USAGI, 1, msg) &&
                     sm.isSkinUnlocked(CharacterId::USAGI, 1) &&
                     sm.getEquippedSkin(CharacterId::USAGI) == 1 &&
                     sm.cycleOwnedSkin(CharacterId::USAGI, 1) == 0 &&
                     sm.cycleOwnedSkin(CharacterId::USAGI, 1) == 1;
    bool buyEmoteOk = sm.buyEmote(4, msg) && sm.isEmoteUnlocked(4) &&
                      sm.equipEmoteToSlot(0, 4) && sm.getEquippedEmote(0) == 4;
    return ok1 && ok2 && buySkinOk && buyEmoteOk;
}
