#include "CoopManager.h"
#include "Constants.h"
#include "RenderUtils.h"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace {
constexpr float COOP_HP_SCALE = 1.65f;
constexpr float DOWNED_DURATION = 10.0f;
constexpr float RESCUE_SPEED_MULT = 4.0f; // 10.0s / 4.0 = 2.5s teammate rescue!
constexpr float RESCUE_RADIUS = 75.0f;

bool pointInBox(Vec2 p, const SDL_Rect& r) {
    return p.x >= r.x && p.x <= (r.x + r.w) && p.y >= r.y && p.y <= (r.y + r.h);
}

uint8_t classifyEnemyKind(const Enemy& e) {
    std::string t = e.getTypeName();
    if (t == "BossSlime") return 9;
    if (t == "VoidRift") return 8;
    if (t == "ElementalWardSlime") return 7;
    if (t == "DasherSlime") return 6;
    if (t == "HealerSlime") return 5;
    if (t == "ShieldSlime") return 4;
    if (t == "SpitterSlime") return 3;
    if (t == "SplitSlime") return 2;
    if (t == "TankSlime") return 1;
    return 0; // FastSlime
}
} // namespace

CoopManager::CoopManager() {
    startCoopRun(CharacterId::CHIIKAWA, CharacterId::HACHIWARE, true, false);
}

void CoopManager::recordNetEffect(uint8_t kind, ElementType elem, float x1, float y1, float x2, float y2) {
    if (!isHost) return;
    if (pendingNetEffects.size() < static_cast<size_t>(NetCoopSnapshot::MAX_EFFECTS)) {
        pendingNetEffects.push_back({kind, static_cast<uint8_t>(elem), x1, y1, x2, y2});
    }
}

void CoopManager::startCoopRun(CharacterId p1Char, CharacterId p2Char, bool hostAuthority, bool hardModeEnabled) {
    isHost = hostAuthority;
    hardMode = hardModeEnabled;
    phase = CoopPhase::COMBAT;

    auto initFighter = [](CoopFighterState& f, int idx, CharacterId cid, Vec2 startPos) {
        f.index = idx;
        f.hero.setCharacter(cid);
        f.hero.reset();
        f.hero.respawnAt(startPos, 2.0f);
        f.aimTarget = startPos + Vec2{0.0f, -120.0f};
        f.hero.setAimTarget(f.aimTarget);
        f.shop.reset();
        f.downTimer = 0.0f;
        f.beingRescued = false;
        f.shopOpen = false;
        f.shopSellMode = false;
        f.shopCursor = 0;
        f.shopMsg.clear();
        f.kills = 0;
    };

    initFighter(p1, 0, p1Char, {Constants::CENTER_X - 85.0f, Constants::CENTER_Y + 75.0f});
    initFighter(p2, 1, p2Char, {Constants::CENTER_X + 85.0f, Constants::CENTER_Y + 75.0f});

    reactor.reset();
    float bonusHp = p1.hero.getProfile().reactorMaxHpBonus + p2.hero.getProfile().reactorMaxHpBonus;
    reactor.setMaxHp(Constants::REACTOR_MAX_HP + bonusHp);

    waveManager.reset();
    reactionSystem.reset();
    particles.clear();
    activeCutIn.active = false;

    projectiles.clear();
    pendingProjectiles.clear();
    enemies.clear();
    pendingEnemies.clear();
    powerUps.clear();
    pendingPowerUps.clear();
    clientEnemies.clear();
    clientProjs.clear();
    clientHazards.clear();
    clientPowerUps.clear();

    powerUpDropCounter = 0;
    coopExtraSpawnCounter = 0;
    currentChapter = 1;
    currentWave = 1;
    displayWaveTimer = waveManager.getTimeRemaining();
    displaySpawningDone = false;
    displayBossesSpawned = 0;
    displayBossesTarget = 2;
    score = 0;
    displayCombo = 0;
    displayMaxCombo = 0;
    displayTotalReactions = 0;
    lastBonusGold = 0;

    animClock = 0.0f;
    hazardTimer = 3.8f;
    hitStopTimer = 0.0f;
    shakeTimer = 0.0f;
    shakeIntensity = 0.0f;
    netSnapshotTick = 0;
    pendingNetSfxMask = 0;
    pendingNetEffects.clear();
    remoteP2Move = {0.0f, 0.0f};
    remoteP2Aim = {Constants::CENTER_X + 85.0f, Constants::CENTER_Y - 60.0f};
}

void CoopManager::awardSplitKillGold(int rawGold, int killerIndex, Vec2 pos, AudioManager& audio) {
    int killerGold = std::max(1, static_cast<int>(std::round(rawGold * 0.75f)));
    int assistGold = std::max(1, static_cast<int>(std::round(rawGold * 0.50f)));

    if (killerIndex == 0) {
        p1.shop.addGold(killerGold);
        p2.shop.addGold(assistGold);
        ++p1.kills;
    } else {
        p2.shop.addGold(killerGold);
        p1.shop.addGold(assistGold);
        ++p2.kills;
    }

    audio.playSfx("coin");
    recordNetSfx(NET_SFX_COIN);
    particles.spawnFloatingText(pos + Vec2{0.0f, -22.0f},
                                "+" + std::to_string(killerGold) + "G / +" + std::to_string(assistGold) + "G",
                                {255, 225, 80, 255}, 1, 0.75f);
}

void CoopManager::firePlayerShot(CoopFighterState& f, AudioManager& audio) {
    if (phase != CoopPhase::COMBAT || f.downTimer > 0.0f || !f.hero.canFire()) return;
    size_t before = pendingProjectiles.size();
    if (f.hero.tryFire(pendingProjectiles)) {
        for (size_t i = before; i < pendingProjectiles.size(); ++i) {
            if (pendingProjectiles[i]) pendingProjectiles[i]->setOwnerIndex(f.index);
        }
        audio.playSfx("shoot");
        recordNetSfx(NET_SFX_SHOOT);
    }
}

void CoopManager::triggerPlayerStasis(CoopFighterState& f, AudioManager& audio) {
    if (f.downTimer > 0.0f) return;
    if (f.shop.getReadyClutchGear() != ClutchGearId::STASIS_SHIELD) return;
    if (f.hero.activateStasis(2.0f)) {
        reactor.activateShield(2.0f);
        f.shop.triggerClutchCooldown(ClutchGearId::STASIS_SHIELD);
        audio.playSfx("ult");
        recordNetSfx(NET_SFX_ULT);
        particles.spawnShockwave(f.hero.getPos(), 95.0f, {255, 220, 80, 255}, Constants::COLOR_REACTOR, 0.35f);
        particles.spawnShockwave(reactor.getPos(), 95.0f, {255, 220, 80, 255}, Constants::COLOR_REACTOR, 0.35f);
        recordNetEffect(1, ElementType::ELECTRIC, f.hero.getPos().x, f.hero.getPos().y, 95.0f, 0.0f);
    }
}

void CoopManager::triggerPlayerSkill(CoopFighterState& f, AudioManager& audio) {
    if (phase != CoopPhase::COMBAT || f.downTimer > 0.0f || !f.hero.canUseSkill()) return;
    f.hero.consumeSkillCooldown();

    const CharacterProfile& prof = f.hero.getProfile();
    const Vec2 pPos = f.hero.getPos();

    activeCutIn.active = true;
    activeCutIn.maxDuration = 0.68f;
    activeCutIn.timer = activeCutIn.maxDuration;
    activeCutIn.spriteKey = prof.spriteKey;
    activeCutIn.charName = prof.name;
    activeCutIn.skillLine = prof.skillDesc;
    activeCutIn.accentColor = prof.accentColor;
    hitStopTimer = 0.05f;
    audio.playSfx("ult");
    recordNetSfx(NET_SFX_ULT);

    const float rad = 185.0f * f.hero.getReactionRadiusMult();
    const float dmg = 38.0f * f.hero.getDamageMult();
    recordNetEffect(1, f.hero.getCurrentElement(), pPos.x, pPos.y, rad, 0.0f);

    if (prof.id == CharacterId::CHIIKAWA) {
        reactor.heal(12.0f);
        p1.hero.heal(16.0f);
        p2.hero.heal(16.0f);
        particles.spawnShockwave(pPos, rad, prof.accentColor, Constants::COLOR_FIRE, 0.38f);
        for (auto& e : enemies) {
            if (!e || !e->isAlive()) continue;
            if (Vec2::distSq(pPos, e->getPos()) <= rad * rad) {
                Vec2 d = (e->getPos() - pPos).normalized();
                if (e->canBeKnockedBackBy(ElementType::FIRE, true)) e->applyKnockback(d * 320.0f);
                e->applyElement(ElementType::FIRE);
                if (e->takeDamage(dmg, true)) {
                    score += e->getScoreValue() * 2;
                    awardSplitKillGold(static_cast<int>(std::round(e->getGoldValue() * 1.3f)), f.index, e->getPos(), audio);
                }
            }
        }
    } else if (prof.id == CharacterId::HACHIWARE) {
        particles.spawnSteamCloud(pPos, rad, 4.0f);
        recordNetEffect(4, ElementType::WATER, pPos.x, pPos.y, rad, 0.0f);
        for (auto& e : enemies) {
            if (!e || !e->isAlive()) continue;
            if (Vec2::distSq(pPos, e->getPos()) <= rad * rad) {
                e->applySlow(3.2f);
                e->applyElement(ElementType::WATER);
                if (e->takeDamage(dmg, true)) {
                    score += e->getScoreValue() * 2;
                    awardSplitKillGold(static_cast<int>(std::round(e->getGoldValue() * 1.3f)), f.index, e->getPos(), audio);
                }
            }
        }
    } else if (prof.id == CharacterId::USAGI) {
        float usagiRad = 230.0f * f.hero.getReactionRadiusMult();
        particles.spawnShockwave(pPos, usagiRad, Constants::COLOR_ELECTRIC, Constants::COLOR_FIRE, 0.42f);
        recordNetEffect(1, ElementType::ELECTRIC, pPos.x, pPos.y, usagiRad, 0.0f);
        for (int k = 0; k < 6; ++k) {
            float a = static_cast<float>(k) * (6.2831853f / 6.0f);
            particles.spawnLightning(pPos, {pPos.x + std::cos(a) * usagiRad * 0.9f, pPos.y + std::sin(a) * usagiRad * 0.9f},
                                     Constants::COLOR_ELECTRIC, 0.28f);
        }
        particles.spawnFloatingText(pPos + Vec2{0.0f, -28.0f}, "呀哈！天雷轟擊！", Constants::COLOR_ELECTRIC, 2, 1.0f);
        for (auto& e : enemies) {
            if (!e || !e->isAlive()) continue;
            float rSum = usagiRad + e->getRadius();
            if (Vec2::distSq(pPos, e->getPos()) <= rSum * rSum) {
                e->applyElement(ElementType::ELECTRIC);
                if (e->takeDamage(dmg * 1.45f, true)) {
                    score += e->getScoreValue() * 2;
                    awardSplitKillGold(static_cast<int>(std::round(e->getGoldValue() * 1.3f)), f.index, e->getPos(), audio);
                }
            }
        }
    } else if (prof.id == CharacterId::RAKKO) {
        Vec2 aim = f.hero.getAimDir();
        Vec2 endPos = pPos + aim * (320.0f * f.hero.getReactionRadiusMult());
        particles.spawnLaserBeam(pPos, endPos, {255, 215, 95, 255}, 0.34f);
        recordNetEffect(1, ElementType::ELECTRIC, pPos.x + aim.x * 110.0f, pPos.y + aim.y * 110.0f, 130.0f, 0.0f);
        Vec2 seg = endPos - pPos;
        float segLenSq = std::max(1.0f, seg.lengthSq());
        for (auto& e : enemies) {
            if (!e || !e->isAlive()) continue;
            float t = std::clamp(Vec2::dot(e->getPos() - pPos, seg) / segLenSq, 0.0f, 1.0f);
            Vec2 closest = pPos + seg * t;
            float hitW = 68.0f + e->getRadius();
            if (Vec2::distSq(e->getPos(), closest) <= hitW * hitW) {
                e->applyKnockback(aim * 340.0f);
                if (e->takeDamage(dmg * 1.55f, true)) {
                    score += e->getScoreValue() * 2;
                    awardSplitKillGold(static_cast<int>(std::round(e->getGoldValue() * 1.3f)), f.index, e->getPos(), audio);
                }
            }
        }
    } else if (prof.id == CharacterId::KURIMANJU) {
        f.hero.heal(30.0f);
        reactor.heal(20.0f);
        particles.spawnShockwave(pPos, rad, Constants::COLOR_ACID, {220, 170, 95, 255}, 0.42f);
        recordNetEffect(1, ElementType::ACID, pPos.x, pPos.y, rad, 0.0f);
        for (auto& e : enemies) {
            if (!e || !e->isAlive()) continue;
            if (Vec2::distSq(pPos, e->getPos()) <= rad * rad) {
                e->applyElement(ElementType::ACID);
                e->applySlow(3.0f);
                e->applyVulnerable(4.5f);
                if (e->takeDamage(dmg * 0.85f, true)) {
                    score += e->getScoreValue() * 2;
                    awardSplitKillGold(static_cast<int>(std::round(e->getGoldValue() * 1.3f)), f.index, e->getPos(), audio);
                }
            }
        }
    } else if (prof.id == CharacterId::SHISA) {
        float shisaRad = 225.0f * f.hero.getReactionRadiusMult();
        particles.spawnShockwave(pPos, shisaRad, Constants::COLOR_FIRE, Constants::COLOR_ELECTRIC, 0.40f);
        recordNetEffect(1, ElementType::FIRE, pPos.x, pPos.y, shisaRad, 0.0f);
        for (auto& e : enemies) {
            if (!e || !e->isAlive()) continue;
            if (Vec2::distSq(pPos, e->getPos()) <= shisaRad * shisaRad) {
                e->applyElement(ElementType::FIRE);
                if (e->takeDamage(dmg * 1.30f, true)) {
                    score += e->getScoreValue() * 2;
                    awardSplitKillGold(static_cast<int>(std::round(e->getGoldValue() * 1.3f)), f.index, e->getPos(), audio);
                }
            }
        }
    } else {
        reactor.activateShield(3.0f);
        f.hero.heal(22.0f);
        particles.spawnShockwave(reactor.getPos(), Constants::REACTOR_RADIUS + 42.0f, prof.accentColor, Constants::COLOR_REACTOR, 0.42f);
        for (auto& e : enemies) {
            if (!e || !e->isAlive()) continue;
            if (Vec2::distSq(pPos, e->getPos()) <= rad * rad) {
                e->applyVulnerable(5.0f);
                e->applySlow(2.5f);
            }
        }
    }
}

void CoopManager::applyPlayerHit(CoopFighterState& f, float dmg, AudioManager& audio) {
    if (f.downTimer > 0.0f || dmg <= 0.0f) return;
    ClutchGearId ready = f.shop.getReadyClutchGear();
    bool triggered = false;
    DamageOutcome out = f.hero.takeDamage(dmg, ready, triggered);
    if (out == DamageOutcome::IGNORED) return;

    if (out == DamageOutcome::DAMAGED) {
        audio.playSfx("hit");
        recordNetSfx(NET_SFX_HIT);
    } else if (out == DamageOutcome::TRIGGERED_REVIVE) {
        f.shop.triggerClutchCooldown(ClutchGearId::REVIVE_ARMOR);
        audio.playSfx("ult");
        recordNetSfx(NET_SFX_ULT);
        particles.spawnShockwave(f.hero.getPos(), 145.0f, {255, 215, 75, 255}, Constants::COLOR_ACID, 0.45f);
        particles.spawnFloatingText(f.hero.getPos() + Vec2{0.0f, -28.0f}, "賢者護符復活中！", {255, 225, 85, 255}, 2, 1.2f);
    } else if (out == DamageOutcome::TRIGGERED_UNDYING) {
        f.shop.triggerClutchCooldown(ClutchGearId::DEATH_DEFIANCE);
        audio.playSfx("ult");
        recordNetSfx(NET_SFX_ULT);
        particles.spawnShockwave(f.hero.getPos(), 130.0f, {255, 110, 135, 255}, Constants::COLOR_ELECTRIC, 0.40f);
        particles.spawnFloatingText(f.hero.getPos() + Vec2{0.0f, -28.0f}, "免死結晶！保留原血無敵！", {255, 125, 145, 255}, 2, 1.2f);
    } else if (out == DamageOutcome::DIED) {
        // Enter 10s downed state instead of instant Game Over (unless BOTH players are downed!)
        f.downTimer = DOWNED_DURATION;
        f.beingRescued = false;
        audio.playSfx("combust");
        recordNetSfx(NET_SFX_COMBUST);
        particles.spawnShockwave(f.hero.getPos(), 110.0f, Constants::COLOR_DANGER, Constants::COLOR_ELECTRIC, 0.35f);
        particles.spawnFloatingText(f.hero.getPos() + Vec2{0.0f, -26.0f}, "倒地！隊友靠近 2.5 秒可拉起！", Constants::COLOR_DANGER, 2, 1.5f);
    }
}

void CoopManager::applySharedReactorHit(float dmg, AudioManager& audio) {
    if (dmg <= 0.0f || reactor.hasShield() || reactor.isDestroyed()) return;

    float hpBefore = reactor.getHp();
    if (dmg >= hpBefore) {
        // Check if either P1 or P2 has a ready passive Clutch Gear to save the shared ReactorCore!
        for (CoopFighterState* fp : {&p1, &p2}) {
            ClutchGearId ready = fp->shop.getReadyClutchGear();
            if (ready == ClutchGearId::REVIVE_ARMOR) {
                fp->shop.triggerClutchCooldown(ClutchGearId::REVIVE_ARMOR);
                reactor.setHp(reactor.getMaxHp() * 0.55f);
                reactor.activateShield(2.5f);
                audio.playSfx("ult");
                recordNetSfx(NET_SFX_ULT);
                particles.spawnShockwave(reactor.getPos(), 185.0f, {255, 215, 75, 255}, Constants::COLOR_ACID, 0.50f);
                particles.spawnFloatingText(reactor.getPos() + Vec2{0.0f, -36.0f}, "隊伍賢者護符救下主堡！", {255, 225, 85, 255}, 2, 1.4f);
                return;
            }
            if (ready == ClutchGearId::DEATH_DEFIANCE) {
                fp->shop.triggerClutchCooldown(ClutchGearId::DEATH_DEFIANCE);
                reactor.setHp(std::max(1.0f, hpBefore));
                reactor.activateShield(1.5f);
                audio.playSfx("ult");
                recordNetSfx(NET_SFX_ULT);
                particles.spawnShockwave(reactor.getPos(), 160.0f, {255, 110, 135, 255}, Constants::COLOR_ELECTRIC, 0.42f);
                particles.spawnFloatingText(reactor.getPos() + Vec2{0.0f, -36.0f}, "隊伍免死結晶護住主堡！", {255, 125, 145, 255}, 2, 1.4f);
                return;
            }
        }
    }

    reactor.takeDamage(dmg);
    audio.playSfx("hit");
    recordNetSfx(NET_SFX_HIT);
    shakeIntensity = 5.0f;
    shakeTimer = 0.16f;
}

void CoopManager::executeShopSlotAction(CoopFighterState& f, AudioManager& audio) {
    std::string msg;
    if (f.shopCursor < 8) {
        bool ok = f.shopSellMode
            ? f.shop.trySellStandard(f.shopCursor, f.hero, msg)
            : f.shop.tryPurchase(f.shopCursor, f.hero, reactor, msg);
        audio.playSfx(ok ? (f.shopSellMode ? "coin" : "buy") : "hit");
        if (ok) recordNetSfx(f.shopSellMode ? NET_SFX_COIN : NET_SFX_BUY);
    } else {
        bool ok = f.shop.tryBuyClutchGear(f.shopCursor - 8, msg);
        audio.playSfx(ok ? "buy" : "hit");
        if (ok) recordNetSfx(NET_SFX_BUY);
    }
    f.shopMsg = msg;
}

void CoopManager::advanceWaveOrChapter(AudioManager& audio) {
    if (phase == CoopPhase::WAVE_REST) {
        waveManager.startWave(waveManager.getCurrentWave() + 1);
        currentWave = waveManager.getCurrentWave();
        phase = CoopPhase::COMBAT;
        audio.playSfx("wave");
    } else if (phase == CoopPhase::CHAPTER_CLEAR) {
        waveManager.startChapter(waveManager.getCurrentChapter() + 1);
        currentChapter = waveManager.getCurrentChapter();
        currentWave = waveManager.getCurrentWave();
        reactor.heal(9999.0f);
        p1.downTimer = 0.0f; p1.hero.respawnAt({Constants::CENTER_X - 85.0f, Constants::CENTER_Y + 75.0f}, 2.0f);
        p2.downTimer = 0.0f; p2.hero.respawnAt({Constants::CENTER_X + 85.0f, Constants::CENTER_Y + 75.0f}, 2.0f);
        projectiles.clear();
        enemies.clear();
        particles.clear();
        phase = CoopPhase::COMBAT;
        audio.playSfx("wave");
    }
}

void CoopManager::handleHostKeyDown(SDL_Keycode key, AudioManager& audio) {
    if (key == SDLK_b || key == SDLK_TAB) {
        p1.shopOpen = !p1.shopOpen;
        p1.shopSellMode = false;
        return;
    }

    if (p1.shopOpen) {
        std::string msg;
        int slotKey = (key >= SDLK_1 && key <= SDLK_9) ? static_cast<int>(key - SDLK_1)
                    : (key == SDLK_0 ? 9 : (key == SDLK_MINUS ? 10 : -1));
        if (slotKey >= 0) {
            p1.shopCursor = slotKey;
            executeShopSlotAction(p1, audio);
            return;
        } else if (key == SDLK_x) {
            if (p1.shop.sellClutchGear(msg)) { audio.playSfx("coin"); recordNetSfx(NET_SFX_COIN); }
            else audio.playSfx("hit");
            p1.shopMsg = msg;
            return;
        } else if (key == SDLK_c || key == SDLK_s) {
            p1.shopSellMode = !p1.shopSellMode;
            p1.shopMsg = p1.shopSellMode ? "賣裝模式：按1~7賣舊裝" : "購買模式";
            return;
        }
    }

    if ((phase == CoopPhase::WAVE_REST || phase == CoopPhase::CHAPTER_CLEAR) &&
        (key == SDLK_SPACE || key == SDLK_RETURN)) {
        advanceWaveOrChapter(audio);
        return;
    }

    if (phase != CoopPhase::COMBAT) return;

    switch (key) {
        case SDLK_1: p1.hero.setElement(ElementType::FIRE); break;
        case SDLK_2: p1.hero.setElement(ElementType::WATER); break;
        case SDLK_3: p1.hero.setElement(ElementType::ELECTRIC); break;
        case SDLK_4: p1.hero.setElement(ElementType::ACID); break;
        case SDLK_SPACE:
        case SDLK_LSHIFT:
            if (p1.downTimer <= 0.0f && p1.hero.tryDash()) {
                audio.playSfx("dash");
                recordNetSfx(NET_SFX_DASH);
                particles.spawnAfterimage(p1.hero.getPos(), p1.hero.getRadius(), p1.hero.getProfile().accentColor, 0.24f);
            }
            break;
        case SDLK_e:
            triggerPlayerSkill(p1, audio);
            break;
        case SDLK_q:
            triggerPlayerStasis(p1, audio);
            break;
        default: break;
    }
}

void CoopManager::handleHostMouseDown(int button, Vec2 mousePos, AudioManager& audio) {
    p1.aimTarget = mousePos;
    p1.hero.setAimTarget(mousePos);

    if (button == SDL_BUTTON_LEFT) {
        if (p1.shopOpen) {
            const int baseX = 12;
            SDL_Rect panel{baseX, 114, 242, 412};
            if (pointInBox(mousePos, panel)) {
                for (int i = 0; i < 11; ++i) {
                    SDL_Rect row{baseX + 10, 146 + i * 28, 222, 26};
                    if (pointInBox(mousePos, row)) {
                        p1.shopCursor = i;
                        executeShopSlotAction(p1, audio);
                        return;
                    }
                }
                SDL_Rect sellClutchBtn{baseX + 10, 462, 108, 30};
                SDL_Rect sellModeBtn{baseX + 124, 462, 108, 30};
                std::string msg;
                if (pointInBox(mousePos, sellClutchBtn)) {
                    if (p1.shop.sellClutchGear(msg)) { audio.playSfx("coin"); recordNetSfx(NET_SFX_COIN); }
                    p1.shopMsg = msg;
                } else if (pointInBox(mousePos, sellModeBtn)) {
                    p1.shopSellMode = !p1.shopSellMode;
                }
                return;
            }
        }
        firePlayerShot(p1, audio);
    } else if (button == SDL_BUTTON_RIGHT) {
        triggerPlayerSkill(p1, audio);
    }
}

void CoopManager::handleHostMouseWheel(int wheelY) {
    if (wheelY > 0) p1.hero.cycleElement(1);
    else if (wheelY < 0) p1.hero.cycleElement(-1);
}

void CoopManager::triggerPlayerEmote(int playerIndex, int emoteId, AudioManager& audio) {
    if (emoteId < 0 || emoteId >= Cosmetics::TOTAL_EMOTES) return;
    CoopFighterState& f = (playerIndex == 0) ? p1 : p2;
    f.hero.triggerEmote(emoteId);
    audio.playSfx("buy");
    recordNetSfx(NET_SFX_BUY);
}

void CoopManager::applyRemoteP2Input(const NetInputPacket& in, AudioManager& audio) {
    remoteP2Move = {in.moveX, in.moveY};
    remoteP2Aim = {in.aimX, in.aimY};
    p2.aimTarget = remoteP2Aim;
    p2.hero.setAimTarget(remoteP2Aim);
    p2.hero.setSkin(static_cast<int>(in.skinId));
    if (in.emoteId >= 1 && in.emoteId <= Cosmetics::TOTAL_EMOTES) {
        triggerPlayerEmote(1, static_cast<int>(in.emoteId) - 1, audio);
    }

    if (in.setElement >= 1 && in.setElement <= 4) {
        p2.hero.setElement(static_cast<ElementType>(in.setElement));
    }
    p2.hero.setSkin(static_cast<int>(in.skinId));
    if (in.emoteId >= 1 && in.emoteId <= Cosmetics::TOTAL_EMOTES) {
        p2.hero.triggerEmote(static_cast<int>(in.emoteId - 1));
        audio.playSfx("coin");
        recordNetSfx(NET_SFX_COIN);
    }
    if (in.actionMask & NET_ACT_CYCLE_NEXT) p2.hero.cycleElement(1);
    if (in.actionMask & NET_ACT_CYCLE_PREV) p2.hero.cycleElement(-1);
    if (in.actionMask & NET_ACT_SHOOT) firePlayerShot(p2, audio);
    if (in.actionMask & NET_ACT_ULT) triggerPlayerSkill(p2, audio);
    if (in.actionMask & NET_ACT_STASIS) triggerPlayerStasis(p2, audio);
    if (in.actionMask & NET_ACT_DASH) {
        if (p2.downTimer <= 0.0f && p2.hero.tryDash()) {
            audio.playSfx("dash");
            recordNetSfx(NET_SFX_DASH);
            particles.spawnAfterimage(p2.hero.getPos(), p2.hero.getRadius(), p2.hero.getProfile().accentColor, 0.24f);
        }
    }

    auto shopAct = static_cast<NetShopAction>(in.shopAction);
    if (shopAct != NetShopAction::NONE) {
        std::string msg;
        if (shopAct == NetShopAction::BUY_STD && in.shopSlot < 8) {
            p2.shopCursor = in.shopSlot;
            p2.shopSellMode = false;
            executeShopSlotAction(p2, audio);
        } else if (shopAct == NetShopAction::SELL_STD && in.shopSlot < 8) {
            p2.shopCursor = in.shopSlot;
            p2.shopSellMode = true;
            executeShopSlotAction(p2, audio);
            p2.shopSellMode = false;
        } else if (shopAct == NetShopAction::BUY_CLUTCH && in.shopSlot < 3) {
            p2.shopCursor = 8 + in.shopSlot;
            executeShopSlotAction(p2, audio);
        } else if (shopAct == NetShopAction::SELL_CLUTCH) {
            if (p2.shop.sellClutchGear(msg)) recordNetSfx(NET_SFX_COIN);
            p2.shopMsg = msg;
        }
    }
}

void CoopManager::flushPendingEntities() {
    for (auto& p : pendingProjectiles) projectiles.push_back(std::move(p));
    pendingProjectiles.clear();
    for (auto& e : pendingEnemies) enemies.push_back(std::move(e));
    pendingEnemies.clear();
    for (auto& pu : pendingPowerUps) powerUps.push_back(std::move(pu));
    pendingPowerUps.clear();

    projectiles.erase(std::remove_if(projectiles.begin(), projectiles.end(),
                      [](const std::unique_ptr<Projectile>& p) { return !p || !p->isAlive(); }), projectiles.end());
    enemies.erase(std::remove_if(enemies.begin(), enemies.end(),
                  [](const std::unique_ptr<Enemy>& e) { return !e || !e->isAlive(); }), enemies.end());
    powerUps.erase(std::remove_if(powerUps.begin(), powerUps.end(),
                   [](const std::unique_ptr<PowerUp>& pu) { return !pu || !pu->isAlive(); }), powerUps.end());
}

void CoopManager::updateHost(float dt, const Uint8* keyState, Vec2 p1MousePos, bool p1HoldFire, AudioManager& audio) {
    animClock += dt;
    p1.shop.updateCooldowns(dt);
    p2.shop.updateCooldowns(dt);

    if (activeCutIn.active) {
        activeCutIn.timer = std::max(0.0f, activeCutIn.timer - dt);
        if (activeCutIn.timer <= 0.0f) activeCutIn.active = false;
    }
    if (hitStopTimer > 0.0f) {
        hitStopTimer = std::max(0.0f, hitStopTimer - dt);
        return;
    }
    if (shakeTimer > 0.0f) shakeTimer = std::max(0.0f, shakeTimer - dt);

    if (phase == CoopPhase::VICTORY || phase == CoopPhase::GAME_OVER) {
        particles.update(dt);
        return;
    }

    // Read movement inputs (players can still walk & shop during WAVE_REST!)
    if (keyState) {
        Vec2 m1{0.0f, 0.0f};
        if (keyState[SDL_SCANCODE_W]) m1.y -= 1.0f;
        if (keyState[SDL_SCANCODE_S]) m1.y += 1.0f;
        if (keyState[SDL_SCANCODE_A]) m1.x -= 1.0f;
        if (keyState[SDL_SCANCODE_D]) m1.x += 1.0f;
        p1.hero.setMoveInput(m1);
    }
    p1.aimTarget = p1MousePos;
    p1.hero.setAimTarget(p1MousePos);

    p2.hero.setMoveInput(remoteP2Move);
    p2.aimTarget = remoteP2Aim;
    p2.hero.setAimTarget(remoteP2Aim);

    if (p1HoldFire) firePlayerShot(p1, audio);

    // Update downed & teammate rescue logic (10s base -> 2.5s when living teammate stands in rescue ring!)
    auto updateCoopHero = [&](CoopFighterState& f, const CoopFighterState& mate) {
        if (f.downTimer > 0.0f) {
            bool mateCanRescue = (mate.downTimer <= 0.0f) &&
                                 (Vec2::distSq(f.hero.getPos(), mate.hero.getPos()) <= RESCUE_RADIUS * RESCUE_RADIUS);
            f.beingRescued = mateCanRescue;
            f.downTimer -= dt * (mateCanRescue ? RESCUE_SPEED_MULT : 1.0f);
            if (f.downTimer <= 0.0f) {
                f.downTimer = 0.0f;
                f.beingRescued = false;
                f.hero.respawnAt(f.hero.getPos(), 2.0f);
                audio.playSfx("wave");
                particles.spawnShockwave(f.hero.getPos(), 130.0f, Constants::COLOR_ACID, Constants::COLOR_WHITE, 0.38f);
                particles.spawnFloatingText(f.hero.getPos() + Vec2{0.0f, -26.0f}, "隊友成功復活！", Constants::COLOR_ACID, 2, 1.1f);
            }
        } else {
            f.beingRescued = false;
            f.hero.update(dt);
            if (f.hero.consumeJustFinishedRevive()) {
                audio.playSfx("wave");
                particles.spawnShockwave(f.hero.getPos(), 180.0f, {255, 220, 75, 255}, Constants::COLOR_ACID, 0.40f);
            }
        }
    };
    updateCoopHero(p1, p2);
    updateCoopHero(p2, p1);

    reactor.update(dt);
    particles.update(dt);

    if (phase != CoopPhase::COMBAT) {
        return;
    }

    // Hard Mode red hazard circles target alternating P1 / P2!
    if (hardMode) {
        hazardTimer -= dt;
        if (hazardTimer <= 0.0f) {
            int ch = waveManager.getCurrentChapter();
            hazardTimer = (ch <= 2) ? 4.0f : 3.2f;
            Vec2 tgt = ((static_cast<int>(animClock * 10.0f) % 2) == 0 && p1.downTimer <= 0.0f) ? p1.hero.getPos() : p2.hero.getPos();
            particles.spawnHazardZone(tgt, 62.0f, 1.25f, 24.0f + ch * 4.0f);
        }
    }

    for (auto& hz : particles.getHazardZones()) {
        if (!hz.detonated && hz.timer <= 0.0f) {
            hz.detonated = true;
            particles.spawnShockwave(hz.center, hz.radius, Constants::COLOR_DANGER, Constants::COLOR_ELECTRIC, 0.28f);
            audio.playSfx("combust");
            recordNetSfx(NET_SFX_COMBUST);
            recordNetEffect(1, ElementType::FIRE, hz.center.x, hz.center.y, hz.radius, 0.0f);
            for (CoopFighterState* fp : {&p1, &p2}) {
                float rSum = hz.radius + fp->hero.getRadius() * 0.6f;
                if (fp->downTimer <= 0.0f && Vec2::distSq(fp->hero.getPos(), hz.center) <= rSum * rSum) {
                    applyPlayerHit(*fp, hz.damage, audio);
                }
            }
        }
    }

    // Spawn enemies via WaveManager + apply 1.65x Co-op HP scaling!
    size_t prevPending = pendingEnemies.size();
    WaveSpawnContext ctx{
        [this](std::unique_ptr<Enemy> minion) {
            minion->scaleStats(COOP_HP_SCALE, 1.0f, 1.0f, 1.0f);
            pendingEnemies.push_back(std::move(minion));
        },
        [this](std::unique_ptr<Projectile> enemyProj) {
            pendingProjectiles.push_back(std::move(enemyProj));
        },
        [this](Vec2 center, float radius, float chargeTime, float damage) {
            particles.spawnHazardZone(center, radius, chargeTime, damage);
        },
        [this](Vec2 center, float radius, float healAmount) {
            for (auto& ally : enemies) {
                if (!ally || !ally->isAlive()) continue;
                float r = radius + ally->getRadius();
                if (Vec2::distSq(center, ally->getPos()) <= r * r && ally->getHp() < ally->getMaxHp()) {
                    ally->heal(ally->isBoss() ? (healAmount * 1.8f) : healAmount);
                }
            }
            particles.spawnShockwave(center, radius * 0.5f, Constants::COLOR_ACID, Constants::COLOR_WHITE, 0.28f);
        },
        [this]() {
            // Boss/Dasher targets whichever living hero is closer!
            if (p1.downTimer > 0.0f && p2.downTimer <= 0.0f) return p2.hero.getPos();
            if (p2.downTimer > 0.0f && p1.downTimer <= 0.0f) return p1.hero.getPos();
            return (Vec2::distSq(reactor.getPos(), p1.hero.getPos()) <= Vec2::distSq(reactor.getPos(), p2.hero.getPos()))
                ? p1.hero.getPos() : p2.hero.getPos();
        },
        [this, &audio]() {
            waveManager.notifyBossBurst(6.0f);
            audio.playSfx("combust");
            recordNetSfx(NET_SFX_COMBUST);
        },
        [this](Vec2 center, float radius, float duration) {
            for (auto& ally : enemies) {
                if (!ally || !ally->isAlive() || ally->isRift()) continue;
                float r = radius + ally->getRadius();
                if (Vec2::distSq(center, ally->getPos()) <= r * r) {
                    ally->applyFrenzyBuff(duration);
                }
            }
            particles.spawnShockwave(center, radius * 0.55f, Constants::COLOR_DANGER, Constants::COLOR_ELECTRIC, 0.30f);
        },
        [this](Vec2 center, float radius, float pullForce) {
            for (CoopFighterState* fp : {&p1, &p2}) {
                if (fp->downTimer > 0.0f) continue;
                Vec2 toCenter = center - fp->hero.getPos();
                float d = toCenter.length();
                if (d > 18.0f && d <= radius) {
                    fp->hero.teleportClamped(fp->hero.getPos() + (toCenter * (1.0f / d)) * pullForce);
                }
            }
        },
        [this, &audio](Vec2 lp1, Vec2 lp2, float damage) {
            particles.spawnLaserBeam(lp1, lp2, Constants::COLOR_DANGER, 0.34f);
            audio.playSfx("electro");
            recordNetSfx(NET_SFX_ELECTRO);
            Vec2 seg = lp2 - lp1;
            float segLenSq = std::max(1.0f, seg.lengthSq());
            for (CoopFighterState* fp : {&p1, &p2}) {
                if (fp->downTimer > 0.0f) continue;
                float t = std::clamp(((fp->hero.getPos().x - lp1.x) * seg.x + (fp->hero.getPos().y - lp1.y) * seg.y) / segLenSq, 0.0f, 1.0f);
                Vec2 closest{lp1.x + seg.x * t, lp1.y + seg.y * t};
                if (Vec2::dist(fp->hero.getPos(), closest) <= 22.0f) {
                    applyPlayerHit(*fp, damage, audio);
                }
            }
        }
    };
    waveManager.update(dt, enemies, pendingEnemies, ctx);
    for (size_t i = prevPending; i < pendingEnemies.size(); ++i) {
        if (pendingEnemies[i]) {
            pendingEnemies[i]->scaleStats(COOP_HP_SCALE, 1.0f, 1.0f, 1.0f);
            // ~20% extra regular monster density for 2 players
            if (!pendingEnemies[i]->isBoss() && !pendingEnemies[i]->isRift()) {
                ++coopExtraSpawnCounter;
            }
        }
    }
    if (coopExtraSpawnCounter >= 5) {
        coopExtraSpawnCounter = 0;
        auto extra = std::make_unique<FastSlime>(
            Vec2{(animClock * 97.0f > 640.0f) ? -24.0f : 1304.0f, 160.0f + std::fmod(animClock * 131.0f, 400.0f)});
        ChapterConfig chap = WaveManager::getChapterConfig(waveManager.getCurrentChapter());
        extra->scaleStats(chap.hpMult * COOP_HP_SCALE, chap.dmgMult, chap.speedMult, 1.0f);
        pendingEnemies.push_back(std::move(extra));
    }

    // Projectiles update & enemy projectile hits vs Reactor / P1 / P2
    for (auto& proj : projectiles) {
        if (!proj || !proj->isAlive()) continue;
        proj->update(dt);
        if (proj->isEnemyProjectile() && proj->isAlive()) {
            float rCore = proj->getRadius() + reactor.getRadius();
            if (Vec2::distSq(proj->getPos(), reactor.getPos()) <= rCore * rCore) {
                applySharedReactorHit(proj->getDamage(), audio);
                proj->kill();
            } else {
                for (CoopFighterState* fp : {&p1, &p2}) {
                    if (fp->downTimer > 0.0f) continue;
                    float rp = proj->getRadius() + fp->hero.getRadius();
                    if (Vec2::distSq(proj->getPos(), fp->hero.getPos()) <= rp * rp) {
                        applyPlayerHit(*fp, proj->getDamage() * 1.35f, audio);
                        proj->kill();
                        break;
                    }
                }
            }
        }
    }

    reactionSystem.update(dt, enemies, particles);

    // Enemies update & contact vs Reactor / P1 / P2
    for (auto& enemy : enemies) {
        if (!enemy || !enemy->isAlive()) continue;
        enemy->update(dt);
        if (!enemy->isAlive()) continue;

        if (enemy->isBoss()) {
            if (auto* boss = dynamic_cast<BossSlime*>(enemy.get())) {
                if (boss->consumeEnrageEvent()) {
                    audio.playSfx("ult");
                    recordNetSfx(NET_SFX_ULT);
                    particles.spawnShockwave(boss->getPos(), 210.0f, Constants::COLOR_DANGER, Constants::COLOR_ELECTRIC, 0.45f);
                }
            }
        }

        float hitCore = enemy->getRadius() + reactor.getRadius();
        if (Vec2::distSq(enemy->getPos(), reactor.getPos()) <= hitCore * hitCore) {
            if (enemy->isBoss()) {
                applySharedReactorHit(enemy->getContactDamage() * 0.65f, audio);
                Vec2 away = (enemy->getPos() - reactor.getPos()).normalized();
                if (away.lengthSq() < 1e-4f) away = {0.0f, -1.0f};
                enemy->applyKnockback(away * 340.0f);
            } else {
                applySharedReactorHit(enemy->getContactDamage(), audio);
                enemy->kill();
                continue;
            }
        }

        for (CoopFighterState* fp : {&p1, &p2}) {
            if (fp->downTimer > 0.0f) continue;
            float pHit = enemy->getRadius() + fp->hero.getRadius() - 3.0f;
            if (Vec2::distSq(enemy->getPos(), fp->hero.getPos()) <= pHit * pHit) {
                applyPlayerHit(*fp, enemy->getContactDamage() * 0.9f, audio);
                Vec2 push = (enemy->getPos() - fp->hero.getPos()).normalized();
                if (push.lengthSq() < 1e-4f) push = {1.0f, 0.0f};
                enemy->applyKnockback(push * 210.0f);
            }
        }
    }

    // Combined Elemental Reactions (P1 + P2 projectiles seamlessly trigger combos together!)
    float teamDmgMult = std::max(p1.hero.getDamageMult(), p2.hero.getDamageMult());
    float teamRadMult = std::max(p1.hero.getReactionRadiusMult(), p2.hero.getReactionRadiusMult());
    int teamJumps = std::max(p1.hero.getExtraChainJumps(), p2.hero.getExtraChainJumps());

    reactionSystem.processCollisions(
        projectiles, enemies, particles,
        teamDmgMult, teamRadMult, teamJumps, score,
        [this, &audio](ReactionType r) {
            switch (r) {
                case ReactionType::ELECTRO_CHARGE: audio.playSfx("electro"); recordNetSfx(NET_SFX_ELECTRO); break;
                case ReactionType::COMBUSTION:     audio.playSfx("combust"); recordNetSfx(NET_SFX_COMBUST); break;
                case ReactionType::STEAM_BLAST:    audio.playSfx("steam");   recordNetSfx(NET_SFX_STEAM);   break;
                case ReactionType::OVERLOAD:       audio.playSfx("electro"); recordNetSfx(NET_SFX_ELECTRO); break;
                case ReactionType::CORROSION:      audio.playSfx("steam");   recordNetSfx(NET_SFX_STEAM);   break;
                case ReactionType::ELECTROLYSIS:   audio.playSfx("combust"); recordNetSfx(NET_SFX_COMBUST); break;
                default: break;
            }
        },
        [this, &audio](int goldAmount, Vec2 pos) {
            awardSplitKillGold(goldAmount, reactionSystem.getCurrentHitOwner(), pos, audio);
        }
    );

    // Check VoidRift shockwaves & PowerUp drops
    for (const auto& enemy : enemies) {
        if (enemy && !enemy->isAlive() && enemy->getHp() <= 0.0f) {
            if (enemy->isRift()) {
                audio.playSfx("ult");
                recordNetSfx(NET_SFX_ULT);
                particles.spawnShockwave(enemy->getPos(), 220.0f, {180, 90, 255, 255}, Constants::COLOR_REACTOR, 0.40f);
                recordNetEffect(1, ElementType::ELECTRIC, enemy->getPos().x, enemy->getPos().y, 220.0f, 0.0f);
                for (auto& other : enemies) {
                    if (other && other->isAlive() && !other->isRift() &&
                        Vec2::distSq(enemy->getPos(), other->getPos()) <= 230.0f * 230.0f) {
                        other->applyKnockback((other->getPos() - enemy->getPos()).normalized() * 380.0f);
                    }
                }
            }
            ++powerUpDropCounter;
            if (powerUpDropCounter % 5 == 0) {
                PowerUpType pt = (powerUpDropCounter % 10 == 0) ? PowerUpType::SHIELD_CORE : PowerUpType::HEAL_CORE;
                Vec2 cp{
                    std::clamp(enemy->getPos().x, 80.0f, Constants::SCREEN_WIDTH - 80.0f),
                    std::clamp(enemy->getPos().y, 80.0f, Constants::SCREEN_HEIGHT - 80.0f)
                };
                pendingPowerUps.push_back(std::make_unique<PowerUp>(cp, pt));
            }
        }
    }

    for (auto& pu : powerUps) {
        if (!pu || !pu->isAlive()) continue;
        pu->update(dt);
        for (CoopFighterState* fp : {&p1, &p2}) {
            if (fp->downTimer > 0.0f) continue;
            float d = fp->hero.getRadius() + pu->getRadius() + 4.0f;
            if (Vec2::distSq(fp->hero.getPos(), pu->getPos()) <= d * d) {
                if (pu->getType() == PowerUpType::HEAL_CORE) {
                    reactor.heal(18.0f);
                    p1.hero.heal(20.0f);
                    p2.hero.heal(20.0f);
                } else {
                    reactor.activateShield(6.0f);
                }
                audio.playSfx("wave");
                pu->kill();
                break;
            }
        }
    }

    flushPendingEntities();

    currentChapter = waveManager.getCurrentChapter();
    currentWave = waveManager.getCurrentWave();
    displayWaveTimer = waveManager.getTimeRemaining();
    displaySpawningDone = waveManager.isSpawningFinished();
    displayBossesSpawned = waveManager.getBossesSpawned();
    displayBossesTarget = waveManager.getBossesTarget();
    displayCombo = reactionSystem.getCombo();
    displayMaxCombo = reactionSystem.getMaxCombo();
    displayTotalReactions = reactionSystem.getStats().totalReactions;

    // Defeat if Reactor is destroyed OR BOTH players are downed simultaneously!
    if (reactor.isDestroyed() || (p1.downTimer > 0.0f && p2.downTimer > 0.0f)) {
        phase = CoopPhase::GAME_OVER;
        audio.playSfx("gameover");
        return;
    }

    if (waveManager.isWaveComplete(enemies)) {
        if (waveManager.getCurrentWave() >= WaveManager::MAX_WAVES) {
            audio.playSfx("victory");
            recordNetSfx(NET_SFX_VICTORY);
            if (waveManager.isFinalChapter()) {
                phase = CoopPhase::VICTORY;
            } else {
                lastBonusGold = 45 + 15 * waveManager.getCurrentChapter();
                p1.shop.addGold(lastBonusGold);
                p2.shop.addGold(lastBonusGold);
                phase = CoopPhase::CHAPTER_CLEAR;
            }
        } else {
            lastBonusGold = 8 * waveManager.getCurrentWave();
            p1.shop.addGold(lastBonusGold);
            p2.shop.addGold(lastBonusGold);
            reactor.heal(15.0f);
            if (p1.downTimer > 0.0f) { p1.downTimer = 0.0f; p1.hero.respawnAt(p1.hero.getPos(), 1.5f); }
            if (p2.downTimer > 0.0f) { p2.downTimer = 0.0f; p2.hero.respawnAt(p2.hero.getPos(), 1.5f); }
            phase = CoopPhase::WAVE_REST;
            audio.playSfx("wave");
        }
    }
}

void CoopManager::buildSnapshot(NetCoopSnapshot& out) {
    out = NetCoopSnapshot{};
    out.tick = ++netSnapshotTick;
    out.chapter = static_cast<uint8_t>(currentChapter);
    out.wave = static_cast<uint8_t>(currentWave);
    out.phase = static_cast<uint8_t>(phase);
    out.hardMode = hardMode ? 1u : 0u;
    out.bossesSpawned = static_cast<uint8_t>(displayBossesSpawned);
    out.bossesTarget = static_cast<uint8_t>(displayBossesTarget);
    out.cutInActive = activeCutIn.active ? 1u : 0u;
    out.cutInTimer = activeCutIn.timer;
    out.cutInCharId = static_cast<uint8_t>(
        (activeCutIn.charName == getCharacterProfile(CharacterId::HACHIWARE).name) ? CharacterId::HACHIWARE :
        (activeCutIn.charName == getCharacterProfile(CharacterId::USAGI).name)     ? CharacterId::USAGI :
        (activeCutIn.charName == getCharacterProfile(CharacterId::MOMONGA).name)   ? CharacterId::MOMONGA :
                                                                                     CharacterId::CHIIKAWA);
    out.waveTimer = displayWaveTimer;
    out.spawningDone = displaySpawningDone ? 1u : 0u;
    out.score = score;
    out.combo = static_cast<int16_t>(displayCombo);
    out.maxCombo = static_cast<int16_t>(displayMaxCombo);
    out.totalReactions = displayTotalReactions;
    out.reactorHp = reactor.getHp();
    out.reactorMaxHp = reactor.getMaxHp();
    out.reactorShielded = reactor.hasShield() ? 1u : 0u;
    out.sfxMask = pendingNetSfxMask;
    pendingNetSfxMask = 0;

    auto packFighter = [](const CoopFighterState& f, NetFighterSnap& dst) {
        dst.charId = static_cast<uint8_t>(f.hero.getProfile().id);
        dst.skinId = static_cast<uint8_t>(f.hero.getSkinId());
        dst.activeEmote = f.hero.getEmoteBubble().active() ? static_cast<uint8_t>(f.hero.getEmoteBubble().emoteId + 1) : 0u;
        dst.currentElement = static_cast<uint8_t>(f.hero.getCurrentElement());
        uint8_t flags = 0;
        if (f.downTimer <= 0.0f) flags |= (1u << 0);
        if (f.hero.isInvulnerable()) flags |= (1u << 1);
        if (f.hero.isInStasis()) flags |= (1u << 2);
        if (f.hero.isReviving()) flags |= (1u << 3);
        if (f.hero.isDashing()) flags |= (1u << 4);
        dst.statusFlags = flags;
        dst.x = f.hero.getPos().x;
        dst.y = f.hero.getPos().y;
        dst.aimX = f.aimTarget.x;
        dst.aimY = f.aimTarget.y;
        dst.hp = f.hero.getHp();
        dst.maxHp = f.hero.getMaxHp();
        dst.respawnTimer = f.downTimer;
        dst.skillCd = f.hero.getSkillCooldownTimer();
        dst.dashCd = f.hero.getDashCooldownTimer();
        dst.gold = f.shop.getGold();
        dst.kills = static_cast<int16_t>(f.kills);
        const auto& items = f.shop.getItems();
        for (size_t i = 0; i < items.size() && i < 8; ++i) {
            dst.itemLevels[i] = static_cast<uint8_t>(items[i].level);
        }
        dst.clutchGearId = static_cast<uint8_t>(f.shop.getEquippedClutchGear());
        dst.clutchCdSec[0] = static_cast<uint8_t>(std::ceil(f.shop.getClutchCooldownRemaining(ClutchGearId::REVIVE_ARMOR)));
        dst.clutchCdSec[1] = static_cast<uint8_t>(std::ceil(f.shop.getClutchCooldownRemaining(ClutchGearId::DEATH_DEFIANCE)));
        dst.clutchCdSec[2] = static_cast<uint8_t>(std::ceil(f.shop.getClutchCooldownRemaining(ClutchGearId::STASIS_SHIELD)));
    };
    packFighter(p1, out.p1);
    packFighter(p2, out.p2);
    out.p1Beingrescued = p1.beingRescued ? 1u : 0u;
    out.p2Beingrescued = p2.beingRescued ? 1u : 0u;

    out.enemyCount = static_cast<uint8_t>(std::min<size_t>(enemies.size(), NetCoopSnapshot::MAX_ENEMIES));
    for (uint8_t i = 0; i < out.enemyCount; ++i) {
        const Enemy& e = *enemies[i];
        uint8_t kind = classifyEnemyKind(e);
        uint8_t wardEl = 0;
        uint8_t flags = 0;
        if (kind == 4) {
            if (auto* sh = dynamic_cast<const ShieldSlime*>(&e); sh && sh->hasShield()) flags |= (1u << 0);
        } else if (kind == 7) {
            if (auto* wd = dynamic_cast<const ElementalWardSlime*>(&e)) wardEl = static_cast<uint8_t>(wd->getWardElement());
        } else if (kind == 8) {
            if (auto* rf = dynamic_cast<const VoidRift*>(&e); rf && !rf->isEmerged()) flags |= (1u << 2);
        } else if (kind == 9) {
            if (e.isEnraged()) flags |= (1u << 0);
            if (auto* bs = dynamic_cast<const BossSlime*>(&e); bs && bs->hasEnrageShield()) flags |= (1u << 3);
        }
        out.enemies[i] = {
            kind, static_cast<uint8_t>(e.getAttachedElement()), wardEl, flags,
            e.getPos().x, e.getPos().y, e.getRadius(), e.getHp(), e.getMaxHp()
        };
    }

    out.projCount = static_cast<uint8_t>(std::min<size_t>(projectiles.size(), NetCoopSnapshot::MAX_PROJS));
    for (uint8_t i = 0; i < out.projCount; ++i) {
        const auto& pr = *projectiles[i];
        out.projs[i] = {
            static_cast<uint8_t>(pr.isEnemyProjectile() ? 1 : 0), 0u,
            static_cast<uint8_t>(pr.getElement()), static_cast<uint8_t>(std::round(pr.getRadius())),
            pr.getPos().x, pr.getPos().y
        };
    }

    const auto& hzs = particles.getHazardZones();
    uint8_t hc = 0;
    for (const auto& hz : hzs) {
        if (hz.detonated || hc >= NetCoopSnapshot::MAX_HAZARDS) continue;
        float prog = 1.0f - std::clamp(hz.timer / std::max(0.1f, hz.maxTime), 0.0f, 1.0f);
        out.hazards[hc++] = {hz.center.x, hz.center.y, hz.radius, prog};
    }
    out.hazardCount = hc;

    out.powerUpCount = static_cast<uint8_t>(std::min<size_t>(powerUps.size(), NetCoopSnapshot::MAX_POWERUPS));
    for (uint8_t i = 0; i < out.powerUpCount; ++i) {
        out.powerUps[i] = {
            static_cast<uint8_t>(powerUps[i]->getType() == PowerUpType::SHIELD_CORE ? 1 : 0),
            powerUps[i]->getPos().x, powerUps[i]->getPos().y
        };
    }

    out.effectCount = static_cast<uint8_t>(std::min<size_t>(pendingNetEffects.size(), NetCoopSnapshot::MAX_EFFECTS));
    for (uint8_t i = 0; i < out.effectCount; ++i) out.effects[i] = pendingNetEffects[i];
    pendingNetEffects.clear();
}

bool CoopManager::handleClientShopClick(Vec2 mousePos, NetShopAction& outAct, uint8_t& outSlot) {
    outAct = NetShopAction::NONE;
    outSlot = 0;
    if (!p2.shopOpen) return false;
    const int baseX = Constants::SCREEN_WIDTH - 254;
    SDL_Rect panel{baseX, 114, 242, 412};
    if (!pointInBox(mousePos, panel)) return false;

    for (int i = 0; i < 11; ++i) {
        SDL_Rect row{baseX + 10, 146 + i * 28, 222, 26};
        if (pointInBox(mousePos, row)) {
            p2.shopCursor = i;
            if (i < 8) {
                outAct = p2.shopSellMode ? NetShopAction::SELL_STD : NetShopAction::BUY_STD;
                outSlot = static_cast<uint8_t>(i);
            } else {
                outAct = NetShopAction::BUY_CLUTCH;
                outSlot = static_cast<uint8_t>(i - 8);
            }
            return true;
        }
    }
    SDL_Rect sellClutchBtn{baseX + 10, 462, 108, 30};
    SDL_Rect sellModeBtn{baseX + 124, 462, 108, 30};
    if (pointInBox(mousePos, sellClutchBtn)) { outAct = NetShopAction::SELL_CLUTCH; return true; }
    if (pointInBox(mousePos, sellModeBtn)) { p2.shopSellMode = !p2.shopSellMode; return true; }
    return true;
}

void CoopManager::applySnapshot(const NetCoopSnapshot& snap, AudioManager& audio) {
    currentChapter = snap.chapter;
    currentWave = snap.wave;
    phase = static_cast<CoopPhase>(snap.phase);
    hardMode = (snap.hardMode != 0);
    displayBossesSpawned = snap.bossesSpawned;
    displayBossesTarget = snap.bossesTarget;
    displayWaveTimer = snap.waveTimer;
    displaySpawningDone = (snap.spawningDone != 0);
    score = snap.score;
    displayCombo = snap.combo;
    displayMaxCombo = snap.maxCombo;
    displayTotalReactions = snap.totalReactions;

    reactor.setMaxHp(snap.reactorMaxHp);
    reactor.setHp(snap.reactorHp);
    if (snap.reactorShielded) reactor.activateShield(0.25f);

    if (snap.cutInActive) {
        const CharacterProfile& cp = getCharacterProfile(static_cast<CharacterId>(std::min<uint8_t>(snap.cutInCharId, CHARACTER_COUNT - 1)));
        activeCutIn.active = true;
        activeCutIn.maxDuration = 0.68f;
        activeCutIn.timer = snap.cutInTimer;
        activeCutIn.spriteKey = cp.spriteKey;
        activeCutIn.charName = cp.name;
        activeCutIn.skillLine = cp.skillDesc;
        activeCutIn.accentColor = cp.accentColor;
    } else {
        activeCutIn.active = false;
    }

    auto unpackFighter = [](const NetFighterSnap& src, CoopFighterState& dst) {
        CharacterId cid = static_cast<CharacterId>(std::min<uint8_t>(src.charId, CHARACTER_COUNT - 1));
        if (dst.hero.getProfile().id != cid) dst.hero.setCharacter(cid);
        dst.hero.setSkin(static_cast<int>(src.skinId));
        if (src.activeEmote >= 1 && src.activeEmote <= Cosmetics::TOTAL_EMOTES) {
            int emId = static_cast<int>(src.activeEmote) - 1;
            if (!dst.hero.getEmoteBubble().active() || dst.hero.getEmoteBubble().emoteId != emId) {
                dst.hero.triggerEmote(emId);
            }
        } else {
            dst.hero.clearEmote();
        }
        dst.hero.setSkin(static_cast<int>(src.skinId));
        if (src.activeEmote >= 1 && src.activeEmote <= Cosmetics::TOTAL_EMOTES) {
            if (!dst.hero.getEmoteBubble().active() || dst.hero.getEmoteBubble().emoteId != static_cast<int>(src.activeEmote - 1)) {
                dst.hero.triggerEmote(static_cast<int>(src.activeEmote - 1));
            }
        } else if (dst.hero.getEmoteBubble().active()) {
            dst.hero.clearEmote();
        }
        dst.hero.syncFromNetwork(
            {src.x, src.y}, {src.aimX, src.aimY}, src.hp, src.maxHp,
            static_cast<ElementType>(src.currentElement),
            (src.statusFlags & (1u << 0)) != 0,
            (src.statusFlags & (1u << 1)) != 0,
            (src.statusFlags & (1u << 2)) != 0,
            (src.statusFlags & (1u << 3)) != 0,
            (src.statusFlags & (1u << 4)) != 0,
            src.skillCd, src.dashCd);
        dst.aimTarget = {src.aimX, src.aimY};
        dst.downTimer = src.respawnTimer;
        dst.kills = src.kills;
        dst.shop.syncFromNetwork(src.gold, src.itemLevels, static_cast<ClutchGearId>(src.clutchGearId), src.clutchCdSec);
    };
    unpackFighter(snap.p1, p1);
    unpackFighter(snap.p2, p2);
    p1.beingRescued = (snap.p1Beingrescued != 0);
    p2.beingRescued = (snap.p2Beingrescued != 0);

    clientEnemies.assign(snap.enemies, snap.enemies + snap.enemyCount);
    clientProjs.assign(snap.projs, snap.projs + snap.projCount);
    clientHazards.assign(snap.hazards, snap.hazards + snap.hazardCount);
    clientPowerUps.assign(snap.powerUps, snap.powerUps + snap.powerUpCount);

    for (uint8_t i = 0; i < snap.effectCount; ++i) {
        const auto& ef = snap.effects[i];
        SDL_Color col = getElementColor(static_cast<ElementType>(ef.element));
        if (ef.kind == 1) particles.spawnShockwave({ef.x1, ef.y1}, ef.x2, col, Constants::COLOR_ELECTRIC, 0.34f);
        else if (ef.kind == 4) particles.spawnSteamCloud({ef.x1, ef.y1}, ef.x2, 3.0f);
    }

    if (snap.sfxMask & NET_SFX_SHOOT)   audio.playSfx("shoot");
    if (snap.sfxMask & NET_SFX_HIT)     audio.playSfx("hit");
    if (snap.sfxMask & NET_SFX_COIN)    audio.playSfx("coin");
    if (snap.sfxMask & NET_SFX_BUY)     audio.playSfx("buy");
    if (snap.sfxMask & NET_SFX_DASH)    audio.playSfx("dash");
    if (snap.sfxMask & NET_SFX_ULT)     audio.playSfx("ult");
    if (snap.sfxMask & NET_SFX_ELECTRO) audio.playSfx("electro");
    if (snap.sfxMask & NET_SFX_COMBUST) audio.playSfx("combust");
    if (snap.sfxMask & NET_SFX_STEAM)   audio.playSfx("steam");
    if (snap.sfxMask & NET_SFX_VICTORY) audio.playSfx("victory");
}

void CoopManager::updateClientVisuals(float dt, Vec2 localP2MousePos) {
    animClock += dt;
    p2.aimTarget = localP2MousePos;
    p2.hero.setAimTarget(localP2MousePos);
    reactor.update(dt);
    particles.update(dt);
    if (activeCutIn.active) {
        activeCutIn.timer = std::max(0.0f, activeCutIn.timer - dt);
        if (activeCutIn.timer <= 0.0f) activeCutIn.active = false;
    }
}

void CoopManager::renderClientEnemy(SDL_Renderer* renderer, const NetCoopEnemySnap& es) const {
    Vec2 pos{es.x, es.y};
    float r = es.radius;
    SDL_Color col{155, 95, 240, 255};
    if (es.kind == 1) col = {78, 92, 118, 255};
    else if (es.kind == 2) col = {58, 195, 160, 255};
    else if (es.kind == 3) col = {215, 70, 155, 255};
    else if (es.kind == 4) col = {45, 130, 205, 255};
    else if (es.kind == 5) col = {42, 195, 110, 255};
    else if (es.kind == 6) col = {245, 155, 35, 255};
    else if (es.kind == 7) col = getElementColor(static_cast<ElementType>(es.wardElement));
    else if (es.kind == 8) col = {22, 10, 42, 255};
    else if (es.kind == 9) col = (es.flags & 1u) ? SDL_Color{215, 32, 48, 255} : SDL_Color{150, 32, 86, 255};

    RenderUtils::drawFilledCircle(renderer, pos, r, col, 240);
    RenderUtils::drawCircleOutline(renderer, pos, r, Constants::COLOR_WHITE, 220, 24);

    if (es.kind == 4 && (es.flags & 1u)) {
        RenderUtils::drawCircleOutline(renderer, pos, r + 5.0f, Constants::COLOR_REACTOR, 245, 28);
    } else if (es.kind == 7) {
        ElementType w = static_cast<ElementType>(es.wardElement);
        ElementType weak = (w == ElementType::FIRE) ? ElementType::WATER :
                           (w == ElementType::WATER) ? ElementType::ELECTRIC :
                           (w == ElementType::ELECTRIC) ? ElementType::ACID : ElementType::FIRE;
        RenderUtils::drawFilledCircle(renderer, pos, 5.5f, getElementColor(weak), 255);
    } else if (es.kind == 8) {
        RenderUtils::drawCircleOutline(renderer, pos, r + 5.0f, {210, 125, 255, 255}, 240, 28);
    } else if (es.kind == 9 && (es.flags & 8u)) {
        RenderUtils::drawCircleOutline(renderer, pos, r + 15.0f, Constants::COLOR_ELECTRIC, 245, 32);
    }

    if (es.attachedElement != 0) {
        SDL_Color ec = getElementColor(static_cast<ElementType>(es.attachedElement));
        RenderUtils::drawCircleOutline(renderer, pos, r + 4.0f, ec, 230, 20);
        RenderUtils::drawFilledCircle(renderer, {pos.x, pos.y - r - 10.0f}, 5.0f, ec, 245);
    }

    if (es.kind != 9 && es.hp < es.maxHp) {
        int bw = std::max(24, static_cast<int>(r * 2.0f));
        float ratio = std::clamp(es.hp / std::max(1.0f, es.maxHp), 0.0f, 1.0f);
        SDL_Rect bg{static_cast<int>(pos.x - bw / 2), static_cast<int>(pos.y + r + 4.0f), bw, 4};
        SDL_Rect fg{bg.x, bg.y, static_cast<int>(bw * ratio), 4};
        SDL_SetRenderDrawColor(renderer, 20, 24, 34, 210); SDL_RenderFillRect(renderer, &bg);
        SDL_SetRenderDrawColor(renderer, 240, 85, 85, 235); SDL_RenderFillRect(renderer, &fg);
    }
}

void CoopManager::renderSideShop(SDL_Renderer* renderer, const CoopFighterState& f, const UIManager& ui, Vec2 mousePos) const {
    if (!f.shopOpen) return;
    const bool isLeft = (f.index == 0);
    const int baseX = isLeft ? 12 : (Constants::SCREEN_WIDTH - 254);
    SDL_Color teamCol = isLeft ? Constants::COLOR_REACTOR : Constants::COLOR_ACID;

    SDL_Rect panel{baseX, 114, 242, 412};
    ui.drawPublicPanel(renderer, panel, f.shopSellMode ? Constants::COLOR_DANGER : teamCol, false, 198);
    ui.drawPublicText(renderer, isLeft ? "P1 商店 (點選或1~0,-/X賣)" : "P2 商店 (點選或1~0,-/X賣)", baseX + 10, 122, teamCol, 1, false);

    const auto& stdItems = f.shop.getItems();
    const auto& clItems = f.shop.getClutchItems();
    for (int i = 0; i < 11; ++i) {
        SDL_Rect row{baseX + 10, 146 + i * 28, 222, 26};
        bool sel = (f.shopCursor == i);
        ui.drawPublicPanel(renderer, row, sel ? Constants::COLOR_ELECTRIC : Constants::COLOR_TEXT_DIM, sel, 210);
        if (i < 8) {
            const auto& it = stdItems[static_cast<size_t>(i)];
            std::ostringstream l, r;
            l << "[" << (i + 1) << "] " << it.name << " Lv" << it.level;
            if (f.shopSellMode) r << (f.shop.canSellStandard(i) ? ("+" + std::to_string(f.shop.getStandardSellRefund(i)) + "G") : "-");
            else r << (it.isMaxed() ? "滿" : (std::to_string(it.getCurrentCost()) + "G"));
            ui.drawPublicText(renderer, l.str(), row.x + 6, row.y + 4, Constants::COLOR_WHITE, 1, false);
            ui.drawPublicText(renderer, r.str(), row.x + 166, row.y + 4, {255, 220, 75, 255}, 1, false);
        } else {
            const auto& ci = clItems[static_cast<size_t>(i - 8)];
            bool eq = (f.shop.getEquippedClutchGear() == ci.id);
            float cd = f.shop.getClutchCooldownRemaining(ci.id);
            std::ostringstream l, r;
            l << "★ " << ci.name;
            if (eq) r << "裝備中";
            else if (cd > 0.0f) r << static_cast<int>(std::ceil(cd)) << "s";
            else r << ci.cost << "G";
            ui.drawPublicText(renderer, l.str(), row.x + 6, row.y + 4, ci.accentColor, 1, false);
            ui.drawPublicText(renderer, r.str(), row.x + 162, row.y + 4, eq ? Constants::COLOR_ACID : SDL_Color{255, 220, 75, 255}, 1, false);
        }
    }

    SDL_Rect sellClutchBtn{baseX + 10, 462, 108, 30};
    SDL_Rect sellModeBtn{baseX + 124, 462, 108, 30};
    ui.drawPublicButton(renderer, sellClutchBtn, "[X]秒賣", Constants::COLOR_DANGER, pointInBox(mousePos, sellClutchBtn), 1);
    ui.drawPublicButton(renderer, sellModeBtn, f.shopSellMode ? "回購買" : "[C]賣裝", Constants::COLOR_ELECTRIC, pointInBox(mousePos, sellModeBtn), 1);
}

void CoopManager::renderCoopHUD(SDL_Renderer* renderer, const TextureManager& textures, const UIManager& ui) const {
    ChapterConfig chap = WaveManager::getChapterConfig(currentChapter);

    // Top-Left Shared Reactor Card
    SDL_Rect coreCard{16, 12, 260, 82};
    ui.drawPublicPanel(renderer, coreCard, Constants::COLOR_REACTOR, false, 200);
    ui.drawPublicText(renderer, "共同守護反應爐：" + std::to_string(static_cast<int>(std::ceil(reactor.getHp()))) + "/" +
                                std::to_string(static_cast<int>(reactor.getMaxHp())),
                      28, 20, Constants::COLOR_REACTOR, 1, false);
    float cRatio = std::clamp(reactor.getHp() / std::max(1.0f, reactor.getMaxHp()), 0.0f, 1.0f);
    SDL_Rect cBg{28, 48, 234, 16};
    SDL_Rect cFg{29, 49, static_cast<int>(232 * cRatio), 14};
    SDL_SetRenderDrawColor(renderer, 16, 22, 34, 235); SDL_RenderFillRect(renderer, &cBg);
    SDL_SetRenderDrawColor(renderer, 0, 229, 255, 240); SDL_RenderFillRect(renderer, &cFg);
    ui.drawPublicText(renderer, "擊殺分潤：尾刀 75%｜隊友 50%", 28, 68, Constants::COLOR_TEXT_DIM, 1, false);

    // Top-Center Chapter & Wave Pill
    SDL_Rect waveCard{Constants::SCREEN_WIDTH / 2 - 255, 12, 510, 44};
    ui.drawPublicPanel(renderer, waveCard, Constants::COLOR_ACID, false, 200);
    std::ostringstream wt;
    wt << "[雙人合作] 第" << chap.number << "/" << WaveManager::MAX_CHAPTERS << "章 " << chap.name
       << "｜第 " << currentWave << "/5 波";
    if (!displaySpawningDone) wt << "｜" << static_cast<int>(std::ceil(displayWaveTimer)) << "秒";
    else wt << "｜清場";
    ui.drawPublicText(renderer, wt.str(), Constants::SCREEN_WIDTH / 2, 22, Constants::COLOR_WHITE, 2, true);

    // Boss HP Bar (works identically on Host & Client!)
    float bossHpSum = 0.0f, bossMaxSum = 0.0f;
    int aliveBosses = 0;
    if (isHost) {
        for (const auto& e : enemies) {
            if (e && e->isAlive() && e->isBoss()) {
                ++aliveBosses; bossHpSum += e->getHp(); bossMaxSum += e->getMaxHp();
            }
        }
    } else {
        for (const auto& es : clientEnemies) {
            if (es.kind == 9) { ++aliveBosses; bossHpSum += es.hp; bossMaxSum += es.maxHp; }
        }
    }
    if (aliveBosses > 0 && bossMaxSum > 0.0f) {
        SDL_Rect bBg{Constants::SCREEN_WIDTH / 2 - 230, 64, 460, 16};
        SDL_Rect bFg{bBg.x + 2, bBg.y + 2, static_cast<int>(456 * std::clamp(bossHpSum / bossMaxSum, 0.0f, 1.0f)), 12};
        SDL_SetRenderDrawColor(renderer, 30, 14, 24, 230); SDL_RenderFillRect(renderer, &bBg);
        SDL_SetRenderDrawColor(renderer, 245, 65, 115, 245); SDL_RenderFillRect(renderer, &bFg);
        std::ostringstream bl;
        bl << chap.bossName << (aliveBosses > 1 ? (" x" + std::to_string(aliveBosses)) : "")
           << " (" << displayBossesSpawned << "/" << displayBossesTarget << ")";
        ui.drawPublicText(renderer, bl.str(), Constants::SCREEN_WIDTH / 2, 82, {255, 130, 160, 255}, 1, true);
    }

    // Top-Right Team Score & Combo
    SDL_Rect scoreCard{Constants::SCREEN_WIDTH - 256, 12, 240, 82};
    ui.drawPublicPanel(renderer, scoreCard, Constants::COLOR_ELECTRIC, false, 200);
    ui.drawPublicText(renderer, "團隊總分：" + std::to_string(score), scoreCard.x + 14, 20, Constants::COLOR_WHITE, 2, false);
    ui.drawPublicText(renderer, "合體 COMBO：x" + std::to_string(displayCombo) + " (最高 x" + std::to_string(displayMaxCombo) + ")",
                      scoreCard.x + 14, 54, Constants::COLOR_ELECTRIC, 1, false);

    // Bottom P1 & P2 Cards
    auto drawHeroCard = [&](const CoopFighterState& f, int x, bool left) {
        SDL_Color tc = left ? Constants::COLOR_REACTOR : Constants::COLOR_ACID;
        SDL_Rect card{x, Constants::SCREEN_HEIGHT - 102, 405, 90};
        ui.drawPublicPanel(renderer, card, tc, false, 210);
        const CharacterProfile& cp = f.hero.getProfile();
        textures.drawCharacterSprite(renderer, cp.id, f.hero.getSkinId(), {static_cast<float>(x + 36), static_cast<float>(card.y + 45)}, 56.0f, 56.0f);

        std::ostringstream l1;
        l1 << (left ? "P1(主機) " : "P2(連線) ") << cp.name << "｜" << f.shop.getGold() << "G｜["
           << getElementName(f.hero.getCurrentElement()) << "]";
        ui.drawPublicText(renderer, l1.str(), x + 74, card.y + 10, Constants::COLOR_WHITE, 1, false);

        if (f.downTimer > 0.0f) {
            std::ostringstream dn;
            dn << (f.beingRescued ? "★隊友救援中！剩 " : "倒地待救：") << static_cast<int>(std::ceil(f.downTimer)) << " 秒";
            ui.drawPublicText(renderer, dn.str(), x + 74, card.y + 36, f.beingRescued ? Constants::COLOR_ACID : Constants::COLOR_DANGER, 1, false);
        } else {
            float hr = std::clamp(f.hero.getHp() / std::max(1.0f, f.hero.getMaxHp()), 0.0f, 1.0f);
            SDL_Rect hBg{x + 74, card.y + 36, 310, 13};
            SDL_Rect hFg{hBg.x + 1, hBg.y + 1, static_cast<int>(308 * hr), 11};
            SDL_SetRenderDrawColor(renderer, 16, 22, 34, 235); SDL_RenderFillRect(renderer, &hBg);
            SDL_SetRenderDrawColor(renderer, 46, 204, 113, 240); SDL_RenderFillRect(renderer, &hFg);
        }

        const ClutchGearItem* ci = f.shop.getClutchItemInfo(f.shop.getEquippedClutchGear());
        std::string gName = ci ? ci->name : "無";
        bool isLocal = (left && isHost) || (!left && !isHost);
        std::string l3 = "保命裝：" + gName + (isLocal ? "｜[B]商店 [1-4]元素 [右鍵/E]大招 [Q]金身" : "｜連線協同作戰中");
        ui.drawPublicText(renderer, l3, x + 74, card.y + 58, Constants::COLOR_ELECTRIC, 1, false);
    };
    drawHeroCard(p1, 16, true);
    drawHeroCard(p2, Constants::SCREEN_WIDTH - 421, false);
}

void CoopManager::renderPhaseOverlay(SDL_Renderer* renderer, const TextureManager& /*textures*/, const UIManager& ui) const {
    if (phase == CoopPhase::WAVE_REST) {
        SDL_Rect banner{Constants::SCREEN_WIDTH / 2 - 330, 112, 660, 86};
        ui.drawPublicPanel(renderer, banner, Constants::COLOR_ACID, false, 228);
        ui.drawPublicText(renderer, "★ 第 " + std::to_string(currentWave) + " 波防守成功！雙方各獲波次獎金 ★",
                          Constants::SCREEN_WIDTH / 2, 126, Constants::COLOR_ACID, 2, true);
        ui.drawPublicText(renderer, isHost ? "按 [B] 開個人商店升級裝備，準備好後按 [SPACE] 開始下一波！"
                                           : "按 [B] 開個人商店升級裝備，等待房主按 [SPACE] 開始下一波...",
                          Constants::SCREEN_WIDTH / 2, 162, Constants::COLOR_WHITE, 1, true);
    } else if (phase == CoopPhase::CHAPTER_CLEAR) {
        ChapterConfig doneChap = WaveManager::getChapterConfig(currentChapter);
        ChapterConfig nextChap = WaveManager::getChapterConfig(currentChapter + 1);
        SDL_Rect box{Constants::SCREEN_WIDTH / 2 - 380, 150, 760, 320};
        ui.drawPublicPanel(renderer, box, Constants::COLOR_ACID, false, 238);
        ui.drawPublicText(renderer, "★ 雙人合作突破第 " + std::to_string(doneChap.number) + " 章「" + doneChap.name + "」！ ★",
                          Constants::SCREEN_WIDTH / 2, 180, Constants::COLOR_ACID, 3, true);
        ui.drawPublicText(renderer, "下一章：第 " + std::to_string(nextChap.number) + " 章「" + nextChap.name + "」",
                          Constants::SCREEN_WIDTH / 2, 260, Constants::COLOR_REACTOR, 2, true);
        ui.drawPublicText(renderer, nextChap.subtitle, Constants::SCREEN_WIDTH / 2, 300, Constants::COLOR_TEXT_DIM, 1, true);
        ui.drawPublicText(renderer, isHost ? "按 [B] 可先買裝備，房主按 [SPACE] 前往下一章！"
                                           : "按 [B] 可先買裝備，等待房主按 [SPACE] 前往下一章...",
                          Constants::SCREEN_WIDTH / 2, 390, Constants::COLOR_ELECTRIC, 2, true);
    } else if (phase == CoopPhase::VICTORY || phase == CoopPhase::GAME_OVER) {
        bool won = (phase == CoopPhase::VICTORY);
        SDL_Color col = won ? Constants::COLOR_ACID : Constants::COLOR_DANGER;
        SDL_Rect box{Constants::SCREEN_WIDTH / 2 - 390, 150, 780, 340};
        ui.drawPublicPanel(renderer, box, col, false, 240);
        ui.drawPublicText(renderer, won ? "★ 雙人合作全十章完全破關！大勝利 ★" : "反應爐失守或全隊倒地｜合作挑戰失敗",
                          Constants::SCREEN_WIDTH / 2, 188, col, 3, true);
        ui.drawPublicText(renderer, "團隊最終分數：" + std::to_string(score) + "  ｜  最高合體 COMBO：x" + std::to_string(displayMaxCombo),
                          Constants::SCREEN_WIDTH / 2, 278, Constants::COLOR_WHITE, 2, true);
        ui.drawPublicText(renderer, "P1 擊殺：" + std::to_string(p1.kills) + " 隻  ｜  P2 擊殺：" + std::to_string(p2.kills) +
                                    " 隻  ｜  總反應：" + std::to_string(displayTotalReactions) + " 次",
                          Constants::SCREEN_WIDTH / 2, 326, Constants::COLOR_ELECTRIC, 1, true);
        ui.drawPublicText(renderer, isHost ? "房主按 [R] 重新挑戰  ｜  [M / ESC] 返回主選單"
                                           : "等待房主重開，或按 [M / ESC] 返回主選單",
                          Constants::SCREEN_WIDTH / 2, 418, Constants::COLOR_REACTOR, 2, true);
    }
}

void CoopManager::render(SDL_Renderer* renderer, const TextureManager& textures, const UIManager& ui, Vec2 mousePos, bool /*audioMuted*/) const {
    if (SDL_Texture* arenaBg = textures.get("arena_bg")) {
        SDL_RenderCopy(renderer, arenaBg, nullptr, nullptr);
    } else {
        RenderUtils::drawBackgroundGrid(renderer, Constants::SCREEN_WIDTH, Constants::SCREEN_HEIGHT);
    }
    ChapterConfig chap = WaveManager::getChapterConfig(currentChapter);
    if (chap.atmosphereTint.a > 0) {
        SDL_SetRenderDrawColor(renderer, chap.atmosphereTint.r, chap.atmosphereTint.g, chap.atmosphereTint.b, chap.atmosphereTint.a);
        SDL_Rect full{0, 0, Constants::SCREEN_WIDTH, Constants::SCREEN_HEIGHT};
        SDL_RenderFillRect(renderer, &full);
    }

    particles.renderGroundEffects(renderer);
    if (!isHost) {
        for (const auto& hz : clientHazards) {
            RenderUtils::drawFilledCircle(renderer, {hz.x, hz.y}, hz.radius * hz.progress, Constants::COLOR_DANGER, 65);
            RenderUtils::drawCircleOutline(renderer, {hz.x, hz.y}, hz.radius, Constants::COLOR_DANGER, 220, 28);
        }
    }

    reactor.render(renderer);

    if (isHost) {
        for (const auto& e : enemies) {
            if (e && e->isAlive()) {
                if (!e->renderMonsterSkinOverride(renderer)) {
                    e->render(renderer);
                }
            }
        }
        for (const auto& pr : projectiles) if (pr && pr->isAlive()) pr->render(renderer);
        for (const auto& pu : powerUps) if (pu && pu->isAlive()) pu->render(renderer);
    } else {
        for (const auto& es : clientEnemies) renderClientEnemy(renderer, es);
        for (const auto& ps : clientProjs) {
            SDL_Color pc = ps.team ? Constants::COLOR_DANGER : getElementColor(static_cast<ElementType>(ps.element));
            RenderUtils::drawFilledCircle(renderer, {ps.x, ps.y}, ps.radius, pc, 245);
            RenderUtils::drawFilledCircle(renderer, {ps.x, ps.y}, ps.radius * 0.45f, Constants::COLOR_WHITE, 235);
        }
        for (const auto& pu : clientPowerUps) {
            SDL_Color puc = pu.type ? Constants::COLOR_ELECTRIC : Constants::COLOR_ACID;
            RenderUtils::drawFilledCircle(renderer, {pu.x, pu.y}, 13.0f, puc, 235);
            RenderUtils::drawCircleOutline(renderer, {pu.x, pu.y}, 15.0f, Constants::COLOR_WHITE, 230, 18);
        }
    }

    auto renderCoopFighter = [&](const CoopFighterState& f) {
        if (f.downTimer > 0.0f) {
            SDL_Color ringCol = f.beingRescued ? Constants::COLOR_ACID : Constants::COLOR_DANGER;
            RenderUtils::drawFilledCircle(renderer, f.hero.getPos(), RESCUE_RADIUS, ringCol, 38);
            RenderUtils::drawCircleOutline(renderer, f.hero.getPos(), RESCUE_RADIUS, ringCol, 225, 32);
            textures.drawCharacterSprite(renderer, f.hero.getProfile().id, f.hero.getSkinId(), f.hero.getPos(), 52.0f, 52.0f, 0.0, false, 150);
        } else {
            f.hero.renderWithSprite(renderer, textures, f.aimTarget);
        }
        ui.renderEmoteBubble(renderer, textures, f.hero.getPos(), f.hero.getEmoteBubble());
    };
    renderCoopFighter(p1);
    renderCoopFighter(p2);

    particles.renderOverlayEffects(renderer);
    ui.renderFloatingTexts(renderer, particles);

    renderCoopHUD(renderer, textures, ui);
    if (isHost) renderSideShop(renderer, p1, ui, mousePos);
    else renderSideShop(renderer, p2, ui, mousePos);

    if (activeCutIn.active) {
        ui.renderUltCutIn(renderer, activeCutIn, textures);
    }
    renderPhaseOverlay(renderer, textures, ui);
}

bool CoopManager::runSelfTest(AudioManager& audio) {
    startCoopRun(CharacterId::CHIIKAWA, CharacterId::USAGI, true, false);

    // 1) Verify 0.75x / 0.50x gold split when P2 lands a 20G kill -> P2 gets 15G, P1 gets 10G!
    awardSplitKillGold(20, 1, {500.0f, 300.0f}, audio);
    bool splitGoldOk = (p2.shop.getGold() == 15 && p1.shop.getGold() == 10);

    // 2) Verify 10s downed + 2.5s (4x speed) teammate rescue when P2 stands beside downed P1!
    p1.hero.respawnAt(p1.hero.getPos(), 0.0f);
    applyPlayerHit(p1, 999.0f, audio);
    bool enteredDowned = (p1.downTimer >= 9.9f && phase == CoopPhase::COMBAT);
    p2.hero.teleportClamped(p1.hero.getPos() + Vec2{20.0f, 0.0f});
    for (int i = 0; i < 160; ++i) { // ~2.66s > 2.5s rescue time!
        updateHost(Constants::FIXED_DT, nullptr, {640.0f, 200.0f}, false, audio);
    }
    bool rescuedFastOk = (p1.downTimer <= 0.0f && p1.hero.isAlive());

    // 3) Verify Host -> NetCoopSnapshot -> Client round-trip
    NetCoopSnapshot snap{};
    buildSnapshot(snap);
    CoopManager clientMirror;
    clientMirror.startCoopRun(CharacterId::CHIIKAWA, CharacterId::USAGI, false, false);
    clientMirror.applySnapshot(snap, audio);
    bool mirrorOk = (clientMirror.p2.shop.getGold() == 15 && clientMirror.p1.shop.getGold() == 10);

    // 4) Verify simultaneous wipeout triggers GAME_OVER
    p1.hero.respawnAt({300.0f, 300.0f}, 0.0f);
    p2.hero.respawnAt({900.0f, 300.0f}, 0.0f);
    applyPlayerHit(p1, 999.0f, audio);
    applyPlayerHit(p2, 999.0f, audio);
    updateHost(Constants::FIXED_DT, nullptr, {640.0f, 200.0f}, false, audio);
    bool wipeoutOk = (phase == CoopPhase::GAME_OVER);

    startCoopRun(CharacterId::CHIIKAWA, CharacterId::HACHIWARE, true, false);
    return splitGoldOk && enteredDowned && rescuedFastOk && mirrorOk && wipeoutOk;
}
