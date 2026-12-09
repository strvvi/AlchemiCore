#pragma once

#include "ElementType.h"
#include "Player.h"
#include "ReactorCore.h"

#include <SDL.h>
#include <map>
#include <string>
#include <vector>

struct EquipmentItem {
    EquipmentId id;
    const char* name;
    const char* effectLine1;
    const char* effectLine2;
    SDL_Color accentColor;
    int baseCost = 60;
    int costStep = 40;
    int level = 0;
    int maxLevel = 5;

    int getCurrentCost() const {
        return baseCost + level * costStep;
    }

    bool isMaxed() const {
        return maxLevel > 0 && level >= maxLevel;
    }
};

struct ClutchGearItem {
    ClutchGearId id;
    const char* name;
    const char* shortDesc;
    SDL_Color accentColor;
    int cost;
    float cooldownSeconds;
};

// Manages gold economy, 6 standard upgrades, and the 1-slot MOBA Clutch Survival Gear system.
class ShopManager {
public:
    ShopManager();

    void reset(int chapterNum = 1);
    void setChapterCapScaling(int chapterNum);
    int getScalingChapter() const { return scalingChapter; }
    void updateCooldowns(float dt);
    void addGold(int amount);

    // Standard equipment (buy or sell 1 level for 70% refund)
    bool canAfford(int slotIndex) const;
    bool canSellStandard(int slotIndex) const;
    int getStandardSellRefund(int slotIndex) const;
    bool tryPurchase(int slotIndex, Player& player, ReactorCore& reactor, std::string& outStatusMsg);
    bool trySellStandard(int slotIndex, Player& player, std::string& outStatusMsg);

    // Single-slot Clutch Survival Gear (Revive Armor / Death Defiance / Stasis Shield)
    bool tryBuyClutchGear(int clutchIndex, std::string& outStatusMsg);
    bool sellClutchGear(std::string& outStatusMsg);
    ClutchGearId getEquippedClutchGear() const { return equippedClutch; }
    // Returns equipped gear ONLY if off cooldown (ready to trigger/cast)
    ClutchGearId getReadyClutchGear() const;
    void triggerClutchCooldown(ClutchGearId id);
    float getClutchCooldownRemaining(ClutchGearId id) const;
    float getClutchCooldownMax(ClutchGearId id) const;
    const ClutchGearItem* getClutchItemInfo(ClutchGearId id) const;

    int getGold() const { return gold; }
    int getTotalPurchases() const { return totalPurchases; }
    const std::vector<EquipmentItem>& getItems() const { return items; }
    const std::vector<ClutchGearItem>& getClutchItems() const { return clutchItems; }

    void syncFromNetwork(int goldVal, const uint8_t levels[8], ClutchGearId clutchId, const uint8_t clutchCds[3]) {
        gold = goldVal;
        for (size_t i = 0; i < items.size() && i < 8; ++i) {
            items[i].level = levels[i];
        }
        equippedClutch = clutchId;
        clutchCooldowns[ClutchGearId::REVIVE_ARMOR] = static_cast<float>(clutchCds[0]);
        clutchCooldowns[ClutchGearId::DEATH_DEFIANCE] = static_cast<float>(clutchCds[1]);
        clutchCooldowns[ClutchGearId::STASIS_SHIELD] = static_cast<float>(clutchCds[2]);
    }

private:
    std::vector<EquipmentItem> items;
    std::vector<ClutchGearItem> clutchItems;
    ClutchGearId equippedClutch = ClutchGearId::NONE;
    std::map<ClutchGearId, float> clutchCooldowns;
    int scalingChapter = 1;
    int gold = 0;
    int totalPurchases = 0;
};
