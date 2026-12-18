#pragma once

#include "Constants.h"
#include <SDL.h>

enum class ElementType {
    NONE = 0,
    FIRE,
    WATER,
    ELECTRIC,
    ACID
};

enum class GameState {
    MENU,
    HOW_TO_PLAY,
    CHAR_SELECT,
    WORLD_MAP,
    COSMETIC_SHOP,
    PLAYING,
    SHOP,
    CHAPTER_CLEAR,
    PAUSED,
    GAME_OVER,
    VICTORY,
    DUEL_SELECT,
    DUEL_PLAYING,
    DUEL_OVER,
    COOP_SELECT,
    COOP_PLAYING,
    COOP_OVER
};

enum class CharacterId {
    CHIIKAWA = 0,
    HACHIWARE,
    USAGI,
    MOMONGA,
    RAKKO,      // 海獺師傅
    KURIMANJU,  // 栗子饅頭
    SHISA,      // 獅薩
    COUNT
};

constexpr int CHARACTER_COUNT = static_cast<int>(CharacterId::COUNT);

enum class EquipmentId {
    ATTACK_SPEED = 0,   // 攻速護腕：攻速 +18%
    POWER_BADGE,        // 戰力徽章：傷害 +20%
    COOLDOWN_WATCH,     // 冷卻懷錶：衝刺與技能冷卻 -18%
    MULTISHOT,          // 多重彈匣：額外 +1 顆元素彈
    REACTION_CRYSTAL,   // 範圍結晶：反應範圍 +20% & 感電 +1 跳
    MOVE_BOOTS,         // 疾風長靴：移動速度 +14% & 衝刺冷卻 -8%
    CRIT_LENS,          // 爆擊透鏡：暴擊率 +15%（暴擊造成 1.75x 傷害）
    CORE_REPAIR,        // 雙重維修組：回復反應爐 +30 HP & 玩家 +35 HP
    COUNT
};

// Single-slot clutch survival gear (MOBA-style live sell & swap!)
enum class ClutchGearId {
    NONE = 0,
    REVIVE_ARMOR,   // 復活甲：致命傷時 2.0s 無敵復活並回復 60% HP (CD 45s)
    DEATH_DEFIANCE, // 名刀：致命傷時鎖血 1 HP + 1.5s 無敵與加速 (CD 35s)
    STASIS_SHIELD   // 金身：[Q] 主動開啟 2.0s 絕對無敵凝結 (CD 30s)
};

enum class ReactionType {
    NONE = 0,
    ELECTRO_CHARGE, // WATER + ELECTRIC
    COMBUSTION,     // FIRE + ACID
    STEAM_BLAST,    // WATER + FIRE
    OVERLOAD,       // ELECTRIC + FIRE
    CORROSION,      // WATER + ACID
    ELECTROLYSIS    // ELECTRIC + ACID
};

inline SDL_Color getElementColor(ElementType elem) {
    switch (elem) {
        case ElementType::FIRE:     return Constants::COLOR_FIRE;
        case ElementType::WATER:    return Constants::COLOR_WATER;
        case ElementType::ELECTRIC: return Constants::COLOR_ELECTRIC;
        case ElementType::ACID:     return Constants::COLOR_ACID;
        case ElementType::NONE:
        default:                    return Constants::COLOR_WHITE;
    }
}

inline const char* getElementName(ElementType elem) {
    switch (elem) {
        case ElementType::FIRE:     return "火 FIRE";
        case ElementType::WATER:    return "水 WATER";
        case ElementType::ELECTRIC: return "雷 ELEC";
        case ElementType::ACID:     return "酸 ACID";
        case ElementType::NONE:
        default:                    return "無";
    }
}
