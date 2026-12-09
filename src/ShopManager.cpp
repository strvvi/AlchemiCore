#include "ShopManager.h"
#include "Constants.h"
#include <algorithm>
#include <cmath>

ShopManager::ShopManager() {
    reset();
}

void ShopManager::reset(int chapterNum) {
    gold = 0;
    totalPurchases = 0;
    equippedClutch = ClutchGearId::NONE;
    clutchCooldowns.clear();

    items = {
        {
            EquipmentId::ATTACK_SPEED,
            "攻速護腕",
            "射擊攻速 +18%",
            "縮短射擊間隔、火力更密集",
            Constants::COLOR_ELECTRIC,
            65, 45, 0, 5
        },
        {
            EquipmentId::POWER_BADGE,
            "戰力徽章",
            "所有傷害 +20%",
            "提升普攻、技能與反應傷害",
            Constants::COLOR_FIRE,
            75, 50, 0, 5
        },
        {
            EquipmentId::COOLDOWN_WATCH,
            "冷卻懷錶",
            "衝刺與右鍵技冷卻 -18%",
            "更頻繁施放大招與衝刺閃避",
            Constants::COLOR_REACTOR,
            70, 50, 0, 4
        },
        {
            EquipmentId::MULTISHOT,
            "多重彈匣",
            "每次射擊 +1 顆元素彈",
            "扇形多重彈幕火力壓制",
            {210, 130, 255, 255},
            150, 110, 0, 3
        },
        {
            EquipmentId::REACTION_CRYSTAL,
            "範圍結晶",
            "元素反應範圍 +20%",
            "感電連鎖額外 +1 跳",
            Constants::COLOR_WATER,
            80, 50, 0, 4
        },
        {
            EquipmentId::MOVE_BOOTS,
            "疾風長靴",
            "移動速度 +14%",
            "衝刺冷卻 -8%，走位更靈活",
            {110, 235, 195, 255},
            60, 40, 0, 4
        },
        {
            EquipmentId::CRIT_LENS,
            "爆擊透鏡",
            "暴擊機率 +15%",
            "暴擊造成 1.75 倍爆發傷害",
            {255, 130, 185, 255},
            85, 55, 0, 4
        },
        {
            EquipmentId::CORE_REPAIR,
            "雙重維修組",
            "核心 +30 HP｜角色 +35 HP",
            "上限永久提升 核心+25｜角色+20",
            Constants::COLOR_ACID,
            55, 30, 0, 6
        }
    };

    setChapterCapScaling(chapterNum);

    clutchItems = {
        {
            ClutchGearId::REVIVE_ARMOR,
            "賢者護符",
            "致命 2秒無敵復活回60% (45s)",
            {255, 210, 75, 255},
            145, 45.0f
        },
        {
            ClutchGearId::DEATH_DEFIANCE,
            "免死結晶",
            "免除致命傷保留原血+1.5s無敵 (35s)",
            {255, 115, 135, 255},
            125, 35.0f
        },
        {
            ClutchGearId::STASIS_SHIELD,
            "凝時屏障",
            "按[Q]主動 2秒無敵凝結 (30s)",
            {115, 225, 255, 255},
            115, 30.0f
        }
    };
}

void ShopManager::setChapterCapScaling(int chapterNum) {
    scalingChapter = std::clamp(chapterNum, 1, 10);
    int bonus = scalingChapter - 1; // Ch.1 = 0, Ch.10 = 9

    for (auto& item : items) {
        switch (item.id) {
            case EquipmentId::ATTACK_SPEED:     item.maxLevel = 5 + bonus / 2; break; // 5..9
            case EquipmentId::POWER_BADGE:      item.maxLevel = 5 + bonus / 2; break; // 5..9
            case EquipmentId::COOLDOWN_WATCH:   item.maxLevel = 4 + bonus / 3; break; // 4..7
            case EquipmentId::MULTISHOT:        item.maxLevel = 3 + bonus / 3; break; // 3..6
            case EquipmentId::REACTION_CRYSTAL: item.maxLevel = 4 + bonus / 2; break; // 4..8
            case EquipmentId::MOVE_BOOTS:       item.maxLevel = 4 + bonus / 3; break; // 4..7
            case EquipmentId::CRIT_LENS:        item.maxLevel = 4 + bonus / 3; break; // 4..7
            case EquipmentId::CORE_REPAIR:      item.maxLevel = 6 + bonus / 2; break; // 6..10
            case EquipmentId::COUNT:
            default: break;
        }
    }
}

void ShopManager::updateCooldowns(float dt) {
    for (auto& kv : clutchCooldowns) {
        if (kv.second > 0.0f) {
            kv.second = std::max(0.0f, kv.second - dt);
        }
    }
}

void ShopManager::addGold(int amount) {
    if (amount > 0) gold += amount;
}

bool ShopManager::canAfford(int slotIndex) const {
    if (slotIndex < 0 || slotIndex >= static_cast<int>(items.size())) return false;
    const auto& item = items[static_cast<size_t>(slotIndex)];
    return !item.isMaxed() && gold >= item.getCurrentCost();
}

bool ShopManager::canSellStandard(int slotIndex) const {
    if (slotIndex < 0 || slotIndex >= static_cast<int>(items.size())) return false;
    const auto& item = items[static_cast<size_t>(slotIndex)];
    // Consumable core repair cannot be un-drunk; all 5 gear slots (1..5) can be sold!
    return item.id != EquipmentId::CORE_REPAIR && item.level > 0;
}

int ShopManager::getStandardSellRefund(int slotIndex) const {
    if (!canSellStandard(slotIndex)) return 0;
    const auto& item = items[static_cast<size_t>(slotIndex)];
    int lastPaid = item.baseCost + (item.level - 1) * item.costStep;
    return static_cast<int>(std::round(lastPaid * 0.70f));
}

bool ShopManager::trySellStandard(int slotIndex, Player& player, std::string& outStatusMsg) {
    if (slotIndex < 0 || slotIndex >= static_cast<int>(items.size())) return false;
    auto& item = items[static_cast<size_t>(slotIndex)];
    if (item.id == EquipmentId::CORE_REPAIR) {
        outStatusMsg = "維修組為消耗品，無法賣出！";
        return false;
    }
    if (item.level <= 0) {
        outStatusMsg = std::string(item.name) + " 尚未購買！";
        return false;
    }
    int refund = getStandardSellRefund(slotIndex);
    --item.level;
    gold += refund;
    player.removeEquipment(item.id);
    outStatusMsg = "已賣出 " + std::string(item.name) + " (+" + std::to_string(refund) + " G)";
    return true;
}

bool ShopManager::tryPurchase(int slotIndex, Player& player, ReactorCore& reactor, std::string& outStatusMsg) {
    if (slotIndex < 0 || slotIndex >= static_cast<int>(items.size())) return false;
    auto& item = items[static_cast<size_t>(slotIndex)];
    if (item.isMaxed()) {
        outStatusMsg = std::string(item.name) + " 已達最高等級！";
        return false;
    }
    int cost = item.getCurrentCost();
    if (gold < cost) {
        outStatusMsg = "金幣不足！還差 " + std::to_string(cost - gold) + " G";
        return false;
    }

    gold -= cost;
    ++item.level;
    ++totalPurchases;

    player.applyEquipment(item.id);
    if (item.id == EquipmentId::CORE_REPAIR) {
        reactor.increaseMaxHp(25.0f);
        reactor.heal(30.0f);
    }

    outStatusMsg = "已購買 " + std::string(item.name) + " Lv." + std::to_string(item.level) + "！";
    return true;
}

const ClutchGearItem* ShopManager::getClutchItemInfo(ClutchGearId id) const {
    for (const auto& c : clutchItems) {
        if (c.id == id) return &c;
    }
    return nullptr;
}

bool ShopManager::tryBuyClutchGear(int clutchIndex, std::string& outStatusMsg) {
    if (clutchIndex < 0 || clutchIndex >= static_cast<int>(clutchItems.size())) return false;
    const auto& item = clutchItems[static_cast<size_t>(clutchIndex)];

    if (equippedClutch == item.id) {
        outStatusMsg = "已裝備 " + std::string(item.name) + "！";
        return false;
    }
    if (equippedClutch != ClutchGearId::NONE) {
        outStatusMsg = "保命欄位已滿！請先按 [X] 賣出目前保命裝";
        return false;
    }
    if (gold < item.cost) {
        outStatusMsg = "金幣不足！還差 " + std::to_string(item.cost - gold) + " G";
        return false;
    }

    gold -= item.cost;
    equippedClutch = item.id;
    ++totalPurchases;
    outStatusMsg = "已裝備保命神裝：" + std::string(item.name) + "！";
    return true;
}

bool ShopManager::sellClutchGear(std::string& outStatusMsg) {
    if (equippedClutch == ClutchGearId::NONE) {
        outStatusMsg = "目前保命欄位是空的！";
        return false;
    }
    const ClutchGearItem* info = getClutchItemInfo(equippedClutch);
    int refund = info ? static_cast<int>(std::round(info->cost * 0.70f)) : 0;
    std::string soldName = info ? info->name : "裝備";
    gold += refund;
    equippedClutch = ClutchGearId::NONE;
    outStatusMsg = "已賣出 " + soldName + "（退還 +" + std::to_string(refund) + " G）";
    return true;
}

ClutchGearId ShopManager::getReadyClutchGear() const {
    if (equippedClutch == ClutchGearId::NONE) return ClutchGearId::NONE;
    if (getClutchCooldownRemaining(equippedClutch) > 0.0f) return ClutchGearId::NONE;
    return equippedClutch;
}

void ShopManager::triggerClutchCooldown(ClutchGearId id) {
    if (const ClutchGearItem* info = getClutchItemInfo(id)) {
        clutchCooldowns[id] = info->cooldownSeconds;
    }
}

float ShopManager::getClutchCooldownRemaining(ClutchGearId id) const {
    auto it = clutchCooldowns.find(id);
    return (it != clutchCooldowns.end()) ? it->second : 0.0f;
}

float ShopManager::getClutchCooldownMax(ClutchGearId id) const {
    const ClutchGearItem* info = getClutchItemInfo(id);
    return info ? info->cooldownSeconds : 1.0f;
}
