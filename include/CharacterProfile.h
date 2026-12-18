#pragma once

#include "Constants.h"
#include "ElementType.h"
#include <SDL.h>

struct CharacterProfile {
    CharacterId id;
    const char* spriteKey;
    const char* name;
    const char* weaponLabel;
    const char* passiveDesc;
    const char* skillName;
    const char* skillDesc;
    SDL_Color accentColor;
    SDL_Color secondaryColor;

    float fireRateMult;
    float moveSpeedMult;
    float damageMult;
    float reactionRadiusMult;
    float reactorMaxHpBonus;
    int extraChainJumps;
    float cooldownMult;
    float skillCooldown;
    float baseCritChance;

    int statOffense; // 1..5
    int statSpeed;   // 1..5
    int statDefense; // 1..5
};

inline CharacterProfile getCharacterProfile(CharacterId id) {
    switch (id) {
        case CharacterId::CHIIKAWA:
            return {
                CharacterId::CHIIKAWA,
                "chiikawa",
                "吉伊卡哇",
                "粉紅討伐棒",
                "核心血量上限 +25｜反應範圍 +15%",
                "右鍵技能 [右鍵/E]",
                "擊退周圍敵人並回復核心 10 HP",
                {255, 140, 175, 255},
                Constants::COLOR_FIRE,
                1.02f, 1.00f, 1.08f, 1.15f, 25.0f, 0, 1.00f, 7.5f, 0.0f,
                3, 3, 5
            };
        case CharacterId::HACHIWARE:
            return {
                CharacterId::HACHIWARE,
                "hachiware",
                "小八貓",
                "藍色討伐棒",
                "感電多跳 +2 隻｜反應範圍 +20%",
                "右鍵技能 [右鍵/E]",
                "範圍水波傷害＋產生減速區域",
                {95, 185, 255, 255},
                Constants::COLOR_REACTOR,
                1.10f, 1.05f, 1.05f, 1.20f, 10.0f, 2, 1.00f, 7.0f, 0.0f,
                4, 4, 4
            };
        case CharacterId::USAGI:
            return {
                CharacterId::USAGI,
                "usagi",
                "烏薩奇",
                "黃色討伐棒",
                "傷害 +20%｜攻速 +20%",
                "右鍵技能 [右鍵/E]",
                "釋放超大範圍金色雷電轟擊並附加雷元素",
                {255, 205, 55, 255},
                Constants::COLOR_FIRE,
                1.20f, 1.10f, 1.20f, 1.05f, 0.0f, 1, 1.00f, 6.0f, 0.0f,
                5, 5, 2
            };
        case CharacterId::MOMONGA:
            return {
                CharacterId::MOMONGA,
                "momonga",
                "小桃鼠",
                "可愛飛鼠",
                "跑速 +20%｜技能與衝刺冷卻 -20%",
                "右鍵技能 [右鍵/E]",
                "開啟 4.5 秒核心護盾＋敵人易傷",
                {155, 225, 255, 255},
                {255, 165, 210, 255},
                1.05f, 1.20f, 1.00f, 1.10f, 15.0f, 0, 0.80f, 8.5f, 0.0f,
                3, 5, 4
            };
        case CharacterId::RAKKO:
            return {
                CharacterId::RAKKO,
                "rakko",
                "海獺師傅",
                "討伐大劍",
                "天生暴擊 +18%｜傷害 +12%｜攻速 +12%",
                "右鍵技能 [右鍵/E]",
                "朝游標揮出貫穿金色劍氣斬＋擊退",
                {235, 185, 85, 255},
                Constants::COLOR_ELECTRIC,
                1.12f, 1.08f, 1.12f, 1.05f, 10.0f, 0, 0.95f, 6.5f, 0.18f,
                5, 4, 3
            };
        case CharacterId::KURIMANJU:
            return {
                CharacterId::KURIMANJU,
                "kurimanju",
                "栗子饅頭",
                "冰涼飲料",
                "核心血量上限 +30｜反應範圍 +15%",
                "右鍵技能 [右鍵/E]",
                "乾杯回復自身+30與核心+20並腐蝕敵群",
                {185, 130, 88, 255},
                Constants::COLOR_ACID,
                1.02f, 1.00f, 1.08f, 1.15f, 30.0f, 0, 0.95f, 8.0f, 0.05f,
                3, 3, 5
            };
        case CharacterId::SHISA:
        default:
            return {
                CharacterId::SHISA,
                "shisa",
                "獅薩",
                "風獅之力",
                "反應範圍 +25%｜感電 +1 跳｜攻速 +10%",
                "右鍵技能 [右鍵/E]",
                "釋放火雷雙元素獅吼衝擊波引爆敵群",
                {245, 145, 78, 255},
                Constants::COLOR_FIRE,
                1.10f, 1.06f, 1.10f, 1.25f, 15.0f, 1, 0.95f, 6.8f, 0.05f,
                4, 4, 4
            };
    }
}
