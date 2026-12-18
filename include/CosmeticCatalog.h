#pragma once

#include "CharacterProfile.h"
#include "ElementType.h"

#include <SDL.h>
#include <string>
#include <vector>

struct SkinInfo {
    CharacterId charId = CharacterId::CHIIKAWA;
    int skinId = 0;                 // 0 = Default free skin, 1..5 = Shop skins
    const char* spriteKey = "";     // TextureManager key (e.g. "usagi_skin1")
    const char* filename = "";      // Relative to assets/sprites/ (e.g. "skins/usagi_skin1.png")
    const char* name = "";          // Display name in Traditional Chinese
    int price = 0;                  // Price in permanent Star Coins (★G)
    SDL_Color badgeColor{255, 215, 75, 255};
    const char* bonusDesc = "無額外屬性加成";
    float bonusDamageMult = 0.0f;      // +0.10f = +10% damage
    float bonusMoveSpeedMult = 0.0f;   // +0.08f = +8% move speed
    float bonusCooldownRed = 0.0f;     // +0.06f = -6% cooldown
    float bonusCritChance = 0.0f;      // +0.08f = +8% crit chance
    float bonusReactionRad = 0.0f;     // +0.10f = +10% reaction radius
    float bonusMaxHp = 0.0f;           // +20.0f = +20 hero max HP
};

struct EmoteInfo {
    int emoteId = 0;                // 0..7
    const char* spriteKey = "";     // TextureManager key (e.g. "emote_0")
    const char* filename = "";      // Relative to assets/sprites/ (e.g. "emotes/emote_0.png")
    const char* name = "";          // Shop name
    const char* bubbleText = "";    // Fallback speech bubble text when PNG art not yet added
    int price = 0;                  // 0 = Free starter emote
    SDL_Color accentColor{255, 215, 75, 255};
};

struct BulletSkinInfo {
    int bulletId = 0;               // 0 = Classic elemental orb, 1..4 = Custom bullet sprites
    const char* spriteKey = "";     // TextureManager key (e.g. "bullet_1")
    const char* filename = "";      // Relative to assets/sprites/ (e.g. "bullets/bullet_1.png")
    const char* name = "";          // Display name in Traditional Chinese
    int price = 0;                  // Price in Star Coins (★G)
    SDL_Color accentColor{90, 185, 234, 255};
};

struct MonsterSkinInfo {
    int monsterSkinId = 0;          // 0..7
    const char* spriteKey = "";     // TextureManager key (e.g. "monster_goblin")
    const char* filename = "";      // Relative to assets/sprites/ (e.g. "monsters/monster_goblin.png")
    const char* name = "";          // Display name in Traditional Chinese
    const char* targetDesc = "";    // Which enemies this skin replaces
    int price = 0;                  // Price in Star Coins (★G)
    SDL_Color accentColor{145, 200, 110, 255};
};

struct ActiveEmoteBubble {
    int emoteId = -1;
    float timer = 0.0f;
    float maxDuration = 2.6f;

    bool active() const { return emoteId >= 0 && timer > 0.0f; }
    void trigger(int id, float duration = 2.6f) {
        emoteId = id;
        timer = duration;
        maxDuration = duration;
    }
    void update(float dt) {
        if (timer > 0.0f) {
            timer -= dt;
            if (timer <= 0.0f) {
                timer = 0.0f;
                emoteId = -1;
            }
        }
    }
    void clear() {
        emoteId = -1;
        timer = 0.0f;
    }
};

namespace Cosmetics {

static constexpr int MAX_SKINS_PER_CHAR = 10; // 0 (default) + up to 9 purchasable skins
static constexpr int TOTAL_EMOTES = 8;
static constexpr int EMOTE_SLOTS = 4;        // Hotkeys 5 / 6 / 7 / 8

inline const std::vector<SkinInfo>& getSkinsForCharacter(CharacterId id) {
    static const std::vector<SkinInfo> chiikawaSkins = {
        {CharacterId::CHIIKAWA, 0, "chiikawa",       "char_chiikawa.png",        "經典吉伊",   0,   {255, 140, 175, 255}, "經典造型（無額外加成）",             0.00f, 0.00f, 0.00f, 0.00f, 0.00f,  0.0f},
        {CharacterId::CHIIKAWA, 1, "chiikawa_skin1", "skins/chiikawa_skin1.png", "聖誕吉伊",   150, {255, 95, 95, 255},   "生命上限 +25｜攻擊力 +5%",           0.05f, 0.00f, 0.00f, 0.00f, 0.00f, 25.0f},
        {CharacterId::CHIIKAWA, 2, "chiikawa_skin2", "skins/chiikawa_skin2.png", "狸貓吉伊",   160, {185, 130, 82, 255},  "攻擊力 +6%｜反應範圍 +8%",           0.06f, 0.00f, 0.00f, 0.00f, 0.08f,  0.0f},
        {CharacterId::CHIIKAWA, 3, "chiikawa_skin3", "skins/chiikawa_skin3.png", "造型欄位 3", 180, {150, 220, 255, 255}, "攻擊力 +8%｜生命上限 +25",           0.08f, 0.00f, 0.00f, 0.00f, 0.00f, 25.0f},
    };
    static const std::vector<SkinInfo> hachiwareSkins = {
        {CharacterId::HACHIWARE, 0, "hachiware",       "char_hachiware.png",        "經典小八",   0,   {95, 185, 255, 255},  "經典造型（無額外加成）",             0.00f, 0.00f, 0.00f, 0.00f, 0.00f,  0.0f},
        {CharacterId::HACHIWARE, 1, "hachiware_skin1", "skins/hachiware_skin1.png", "聖誕小八",   150, {255, 95, 95, 255},   "反應範圍 +10%｜生命上限 +20",        0.00f, 0.00f, 0.00f, 0.00f, 0.10f, 20.0f},
        {CharacterId::HACHIWARE, 2, "hachiware_skin2", "skins/hachiware_skin2.png", "狸貓小八",   160, {185, 130, 82, 255},  "攻擊力 +6%｜冷卻 -6%",               0.06f, 0.00f, 0.06f, 0.00f, 0.00f,  0.0f},
        {CharacterId::HACHIWARE, 3, "hachiware_skin3", "skins/hachiware_skin3.png", "造型欄位 3", 180, {180, 155, 255, 255}, "攻擊力 +8%｜暴擊 +6%｜範圍 +8%",     0.08f, 0.00f, 0.00f, 0.06f, 0.08f,  0.0f},
    };
    static const std::vector<SkinInfo> usagiSkins = {
        {CharacterId::USAGI, 0, "usagi",       "char_usagi.png",        "經典烏薩奇",   0,   {255, 205, 55, 255},  "經典造型（無額外加成）",             0.00f, 0.00f, 0.00f, 0.00f, 0.00f,  0.0f},
        {CharacterId::USAGI, 1, "usagi_skin1", "skins/usagi_skin1.png", "藍帽披風",     100, {145, 195, 255, 255}, "冷卻縮減 -6%",                       0.00f, 0.00f, 0.06f, 0.00f, 0.00f,  0.0f},
        {CharacterId::USAGI, 2, "usagi_skin2", "skins/usagi_skin2.png", "垂耳烏薩奇",   120, {255, 225, 145, 255}, "移動速度 +8%",                       0.00f, 0.08f, 0.00f, 0.00f, 0.00f,  0.0f},
        {CharacterId::USAGI, 3, "usagi_skin3", "skins/usagi_skin3.png", "聖誕烏薩奇",   150, {255, 95, 95, 255},   "攻擊力 +5%｜生命上限 +20",           0.05f, 0.00f, 0.00f, 0.00f, 0.00f, 20.0f},
        {CharacterId::USAGI, 4, "usagi_skin4", "skins/usagi_skin4.png", "大蔥烏薩奇",   180, {110, 235, 130, 255}, "攻擊力 +10%",                        0.10f, 0.00f, 0.00f, 0.00f, 0.00f,  0.0f},
        {CharacterId::USAGI, 5, "usagi_skin5", "skins/usagi_skin5.png", "魔法烏薩奇",   220, {255, 200, 75, 255},  "攻擊 +8%｜暴擊 +8%｜範圍 +10%",      0.08f, 0.00f, 0.00f, 0.08f, 0.10f,  0.0f},
        {CharacterId::USAGI, 6, "usagi_skin6", "skins/usagi_skin6.png", "草帽巫師兔",   200, {125, 205, 105, 255}, "攻擊 +8%｜冷卻 -8%｜範圍 +8%",       0.08f, 0.00f, 0.08f, 0.00f, 0.08f,  0.0f},
        {CharacterId::USAGI, 7, "usagi_skin7", "skins/usagi_skin7.png", "雷射眼睡衣兔", 250, {255, 215, 65, 255},  "攻擊力 +12%｜暴擊率 +10%",           0.12f, 0.00f, 0.00f, 0.10f, 0.00f,  0.0f},
        {CharacterId::USAGI, 8, "usagi_skin8", "skins/usagi_skin8.png", "狸貓烏薩奇",   160, {185, 130, 82, 255},  "攻擊 +8%｜移速 +6%｜冷卻 -6%",       0.08f, 0.06f, 0.06f, 0.00f, 0.00f,  0.0f},
    };
    static const std::vector<SkinInfo> momongaSkins = {
        {CharacterId::MOMONGA, 0, "momonga",       "char_momonga.png",        "經典小桃",     0,   {155, 225, 255, 255}, "經典造型（無額外加成）",             0.00f, 0.00f, 0.00f, 0.00f, 0.00f,  0.0f},
        {CharacterId::MOMONGA, 1, "momonga_skin1", "skins/momonga_skin1.png", "粉桃耳朵",     100, {255, 145, 185, 255}, "冷卻縮減 -6%",                       0.00f, 0.00f, 0.06f, 0.00f, 0.00f,  0.0f},
        {CharacterId::MOMONGA, 2, "momonga_skin2", "skins/momonga_skin2.png", "夏威夷小桃",   140, {120, 215, 145, 255}, "移動速度 +8%｜攻擊 +5%",             0.05f, 0.08f, 0.00f, 0.00f, 0.00f,  0.0f},
        {CharacterId::MOMONGA, 3, "momonga_skin3", "skins/momonga_skin3.png", "暗黑魔法小桃", 180, {165, 145, 215, 255}, "攻擊 +8%｜暴擊 +6%｜冷卻 -6%",       0.08f, 0.00f, 0.06f, 0.06f, 0.00f,  0.0f},
        {CharacterId::MOMONGA, 4, "momonga_skin4", "skins/momonga_skin4.png", "毛球睡袋小桃", 120, {180, 230, 255, 255}, "生命上限 +25｜移速 +5%",             0.00f, 0.05f, 0.00f, 0.00f, 0.00f, 25.0f},
        {CharacterId::MOMONGA, 5, "momonga_skin5", "skins/momonga_skin5.png", "狸貓小桃",     160, {185, 130, 82, 255},  "攻擊 +6%｜移速 +6%｜冷卻 -6%",       0.06f, 0.06f, 0.06f, 0.00f, 0.00f,  0.0f},
    };

    static const std::vector<SkinInfo> rakkoSkins = {
        {CharacterId::RAKKO, 0, "rakko",       "char_rakko.png",        "經典海獺師傅", 0,   {235, 185, 85, 255},  "經典造型（無額外加成）",             0.00f, 0.00f, 0.00f, 0.00f, 0.00f,  0.0f},
        {CharacterId::RAKKO, 1, "rakko_skin1", "skins/rakko_skin1.png", "狸貓海獺師傅", 160, {185, 130, 82, 255},  "暴擊率 +8%｜攻擊力 +6%",             0.06f, 0.00f, 0.00f, 0.08f, 0.00f,  0.0f},
    };
    static const std::vector<SkinInfo> kurimanjuSkins = {
        {CharacterId::KURIMANJU, 0, "kurimanju",       "char_kurimanju.png",        "經典栗子饅頭", 0,   {185, 130, 88, 255},  "經典造型（無額外加成）",             0.00f, 0.00f, 0.00f, 0.00f, 0.00f,  0.0f},
        {CharacterId::KURIMANJU, 1, "kurimanju_skin1", "skins/kurimanju_skin1.png", "狸貓栗子饅頭", 160, {185, 130, 82, 255},  "生命上限 +25｜冷卻 -6%",             0.00f, 0.00f, 0.06f, 0.00f, 0.00f, 25.0f},
    };
    static const std::vector<SkinInfo> shisaSkins = {
        {CharacterId::SHISA, 0, "shisa",       "char_shisa.png",        "經典獅薩",   0,   {245, 145, 78, 255},  "經典造型（無額外加成）",             0.00f, 0.00f, 0.00f, 0.00f, 0.00f,  0.0f},
        {CharacterId::SHISA, 1, "shisa_skin1", "skins/shisa_skin1.png", "鎧甲獅薩",   150, {210, 195, 110, 255}, "生命上限 +25｜攻擊力 +6%",           0.06f, 0.00f, 0.00f, 0.00f, 0.00f, 25.0f},
        {CharacterId::SHISA, 2, "shisa_skin2", "skins/shisa_skin2.png", "狸貓獅薩",   160, {185, 130, 82, 255},  "攻擊 +8%｜反應範圍 +10%",            0.08f, 0.00f, 0.00f, 0.00f, 0.10f,  0.0f},
    };

    switch (id) {
        case CharacterId::CHIIKAWA:  return chiikawaSkins;
        case CharacterId::HACHIWARE: return hachiwareSkins;
        case CharacterId::USAGI:     return usagiSkins;
        case CharacterId::MOMONGA:   return momongaSkins;
        case CharacterId::RAKKO:     return rakkoSkins;
        case CharacterId::KURIMANJU: return kurimanjuSkins;
        case CharacterId::SHISA:
        default:                     return shisaSkins;
    }
}

inline const SkinInfo& getSkinInfo(CharacterId id, int skinId) {
    const auto& list = getSkinsForCharacter(id);
    if (skinId >= 0 && skinId < static_cast<int>(list.size())) {
        return list[static_cast<size_t>(skinId)];
    }
    return list[0];
}

inline std::string getSkinSpriteKey(CharacterId id, int skinId) {
    return getSkinInfo(id, skinId).spriteKey;
}

inline const std::vector<EmoteInfo>& getAllEmotes() {
    static const std::vector<EmoteInfo> emotes = {
        {0, "emote_0", "emotes/emote_0.png", "淡定吃瓜",   "淡定吃瓜",   0,   {118, 185, 132, 255}},
        {1, "emote_1", "emotes/emote_1.png", "花圈好耶",   "花圈好耶",   0,   {90, 185, 234, 255}},
        {2, "emote_2", "emotes/emote_2.png", "裝哭討拍",   "裝哭討拍",   0,   {126, 178, 224, 255}},
        {3, "emote_3", "emotes/emote_3.png", "閃亮可愛",   "閃亮可愛",   0,   {245, 134, 158, 255}},
        {4, "emote_4", "emotes/emote_4.png", "直接躺平",   "直接躺平",   80,  {165, 148, 138, 255}},
        {5, "emote_5", "emotes/emote_5.png", "可愛罪！",   "可愛罪！",   110, {222, 158, 72, 255}},
        {6, "emote_6", "emotes/emote_6.png", "略略略～",   "略略略～",   140, {146, 204, 72, 255}},
        {7, "emote_7", "emotes/emote_7.png", "搖屁屁嘲諷", "搖屁屁嘲諷", 180, {242, 118, 128, 255}},
    };
    return emotes;
}

inline const EmoteInfo& getEmoteInfo(int emoteId) {
    const auto& list = getAllEmotes();
    if (emoteId >= 0 && emoteId < static_cast<int>(list.size())) {
        return list[static_cast<size_t>(emoteId)];
    }
    return list[0];
}

static constexpr int TOTAL_BULLET_SKINS = 5;

inline const std::vector<BulletSkinInfo>& getAllBulletSkins() {
    static const std::vector<BulletSkinInfo> bullets = {
        {0, "",         "",                     "經典元素球",   0,   {90, 185, 234, 255}},
        {1, "bullet_1", "bullets/bullet_1.png", "倒立烏薩奇彈", 100, {255, 205, 75, 255}},
        {2, "bullet_2", "bullets/bullet_2.png", "花枝烏薩奇彈", 120, {255, 155, 175, 255}},
        {3, "bullet_3", "bullets/bullet_3.png", "奇蹟星星彈",   140, {255, 220, 65, 255}},
        {4, "bullet_4", "bullets/bullet_4.png", "甲蟲吉伊彈",   160, {185, 135, 90, 255}},
    };
    return bullets;
}

inline const BulletSkinInfo& getBulletSkinInfo(int bulletId) {
    const auto& list = getAllBulletSkins();
    if (bulletId >= 0 && bulletId < static_cast<int>(list.size())) {
        return list[static_cast<size_t>(bulletId)];
    }
    return list[0];
}

static constexpr int TOTAL_MONSTER_SKINS = 8;

inline const std::vector<MonsterSkinInfo>& getAllMonsterSkins() {
    static const std::vector<MonsterSkinInfo> monsters = {
        {0, "monster_goblin",      "monsters/monster_goblin.png",      "哥布林小兵",   "替換：疾速 / 分裂史萊姆", 120, {135, 205, 115, 255}},
        {1, "monster_beetle",      "monsters/monster_beetle.png",      "討伐小甲蟲",   "替換：護盾 / 抗性史萊姆", 130, {175, 130, 95, 255}},
        {2, "monster_siren",       "monsters/monster_siren.png",       "海妖人魚",     "替換：治癒 / 增益 / 吐痰怪", 150, {225, 105, 105, 255}},
        {3, "monster_witch",       "monsters/monster_witch.png",       "森林山姥",     "替換：狙擊 / 毒徑怪",     160, {115, 145, 105, 255}},
        {4, "monster_chimera",     "monsters/monster_chimera.png",     "紅面奇美拉",   "替換：衝刺 / 閃現怪",     170, {235, 95, 110, 255}},
        {5, "monster_elephant",    "monsters/monster_elephant.png",    "惡夢大象",     "替換：重力 / 自爆怪",     180, {125, 135, 150, 255}},
        {6, "monster_yellowbeast", "monsters/monster_yellowbeast.png", "黃毛大怪獸",   "替換：重裝巨坦史萊姆",    200, {245, 210, 85, 255}},
        {7, "monster_anoko",       "monsters/monster_anoko.png",       "那孩子 Boss",  "替換：章節大 Boss",       260, {245, 165, 140, 255}},
    };
    return monsters;
}

inline const MonsterSkinInfo& getMonsterSkinInfo(int monsterSkinId) {
    const auto& list = getAllMonsterSkins();
    if (monsterSkinId >= 0 && monsterSkinId < static_cast<int>(list.size())) {
        return list[static_cast<size_t>(monsterSkinId)];
    }
    return list[0];
}

// Returns the monsterSkinId (0..7) mapped to a given Enemy::getTypeName(), or -1 if none.
inline int getMonsterSkinIdForEnemyType(const char* typeName) {
    if (!typeName) return -1;
    std::string t(typeName);
    if (t == "FastSlime" || t == "SplitSlime") return 0;
    if (t == "ShieldSlime" || t == "ElementalWardSlime") return 1;
    if (t == "HealerSlime" || t == "BufferSlime" || t == "SpitterSlime") return 2;
    if (t == "SniperSlime" || t == "TrailSlime") return 3;
    if (t == "DasherSlime" || t == "BlinkSlime") return 4;
    if (t == "GravitySlime" || t == "BomberSlime") return 5;
    if (t == "TankSlime") return 6;
    if (t == "BossSlime") return 7;
    return -1;
}

} // namespace Cosmetics
