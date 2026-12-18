#include "GameEngine.h"
#include "Constants.h"
#include "RenderUtils.h"

#include <SDL_image.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <sstream>
#include <string>

GameEngine::GameEngine(const EngineConfig& cfg) : config(cfg) {}

GameEngine::~GameEngine() {
    shutdown();
}

bool GameEngine::init() {
    if (config.headless) {
        SDL_SetHint(SDL_HINT_VIDEODRIVER, "dummy");
        SDL_SetHint(SDL_HINT_AUDIODRIVER, "dummy");
    }

    Uint32 sdlFlags = SDL_INIT_VIDEO | SDL_INIT_AUDIO;
    if (SDL_Init(sdlFlags) != 0) {
        std::cerr << "[Error] SDL_Init failed: " << SDL_GetError() << "\n";
        return false;
    }

    Uint32 windowFlags = SDL_WINDOW_SHOWN | SDL_WINDOW_ALLOW_HIGHDPI | SDL_WINDOW_RESIZABLE;
    if (config.headless) {
        windowFlags = SDL_WINDOW_HIDDEN;
    }

    window = SDL_CreateWindow(
        "AlchemiCore：吉伊討伐元素防衛戰",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        Constants::SCREEN_WIDTH,
        Constants::SCREEN_HEIGHT,
        windowFlags
    );
    if (!window) {
        std::cerr << "[Error] SDL_CreateWindow failed: " << SDL_GetError() << "\n";
        return false;
    }

    Uint32 rendererFlags = config.headless
        ? SDL_RENDERER_SOFTWARE
        : (SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);

    renderer = SDL_CreateRenderer(window, -1, rendererFlags);
    if (!renderer) {
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    }
    if (!renderer) {
        std::cerr << "[Error] SDL_CreateRenderer failed: " << SDL_GetError() << "\n";
        return false;
    }

    SDL_RenderSetLogicalSize(renderer, Constants::SCREEN_WIDTH, Constants::SCREEN_HEIGHT);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

    textureManager.init(renderer);
    uiManager.init(config.headless);
    audioManager.init(config.headless);
    loadHighScore();
    if (!config.smokeTest) {
        saveManager.load();
    }
    selectedWorldChapter = saveManager.getMaxUnlockedChapter();
    resetGame();

    initialized = true;
    running = true;
    state = config.smokeTest ? GameState::PLAYING : GameState::MENU;
    return true;
}

void GameEngine::loadHighScore() {
    std::string path = "highscore.txt";
    if (char* basePath = SDL_GetBasePath()) {
        path = std::string(basePath) + "highscore.txt";
        SDL_free(basePath);
    }
    std::ifstream in(path);
    if (!in.is_open()) {
        in.open("highscore.txt");
    }
    if (in.is_open()) {
        int val = 0;
        if (in >> val && val >= 0) {
            highScore = val;
        }
    }
}

void GameEngine::saveHighScore() {
    if (config.smokeTest) return;
    std::string path = "highscore.txt";
    if (char* basePath = SDL_GetBasePath()) {
        path = std::string(basePath) + "highscore.txt";
        SDL_free(basePath);
    }
    std::ofstream out(path);
    if (!out.is_open()) {
        out.open("highscore.txt");
    }
    if (out.is_open()) {
        out << highScore << "\n";
    }
}

void GameEngine::checkAndRecordHighScore() {
    if (score > highScore) {
        highScore = score;
        isNewRecord = true;
        saveHighScore();
    }
}

void GameEngine::saveScreenshotIfRequested(const std::string& filename) {
    if (config.captureDir.empty() || !renderer) return;
    SDL_Surface* shot = SDL_CreateRGBSurfaceWithFormat(
        0, Constants::SCREEN_WIDTH, Constants::SCREEN_HEIGHT, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!shot) return;
    if (SDL_RenderReadPixels(renderer, nullptr, SDL_PIXELFORMAT_ARGB8888, shot->pixels, shot->pitch) == 0) {
        std::string fullPath = config.captureDir + "/" + filename;
        IMG_SavePNG(shot, fullPath.c_str());
    }
    SDL_FreeSurface(shot);
}

void GameEngine::addScreenShake(float intensity, float duration) {
    shakeIntensity = std::max(shakeIntensity, intensity);
    shakeTimer = std::max(shakeTimer, duration);
}

void GameEngine::openShop(bool isBetweenWaves) {
    shopBetweenWaves = isBetweenWaves;
    shopSellMode = false;
    mouseLeftDown = false;
    if (isBetweenWaves) {
        int bonus = 8 * waveManager.getCurrentWave();
        shopManager.addGold(bonus);
        shopStatusMsg = "波次獎金 +" + std::to_string(bonus) + " G！";
    } else {
        shopStatusMsg = "按 [S] 可賣出舊裝備湊錢，[X] 秒賣保命裝";
    }
    state = GameState::SHOP;
}

void GameEngine::closeShop() {
    shopStatusMsg.clear();
    shopSellMode = false;
    if (shopBetweenWaves) {
        shopBetweenWaves = false;
        if (waveManager.getCurrentWave() >= WaveManager::MAX_WAVES) {
            waveManager.startSubStage(waveManager.getCurrentSubStage() + 1);
        } else {
            waveManager.startWave(waveManager.getCurrentWave() + 1);
        }
    }
    state = GameState::PLAYING;
    syncBgm();
}

void GameEngine::buyOrSellShopItem(int slotIndex) {
    std::string msg;
    if (shopSellMode) {
        if (shopManager.trySellStandard(slotIndex, player, msg)) {
            audioManager.playSfx("coin");
        } else {
            audioManager.playSfx("hit");
        }
    } else {
        if (shopManager.tryPurchase(slotIndex, player, reactor, msg)) {
            audioManager.playSfx("buy");
        } else {
            audioManager.playSfx("hit");
        }
    }
    shopStatusMsg = msg;
}

void GameEngine::buyClutchItem(int clutchIndex) {
    std::string msg;
    if (shopManager.tryBuyClutchGear(clutchIndex, msg)) {
        audioManager.playSfx("buy");
    } else {
        audioManager.playSfx("hit");
    }
    shopStatusMsg = msg;
}

void GameEngine::sellClutchItem() {
    std::string msg;
    if (shopManager.sellClutchGear(msg)) {
        audioManager.playSfx("coin");
    } else {
        audioManager.playSfx("hit");
    }
    shopStatusMsg = msg;
}

void GameEngine::fireSingleShot() {
    size_t before = pendingProjectiles.size();
    if (player.tryFire(pendingProjectiles)) {
        audioManager.playSfx("shoot");
        projectilesSpawned += static_cast<int>(pendingProjectiles.size() - before);
    }
}

void GameEngine::tryActivateStasis() {
    if (shopManager.getReadyClutchGear() != ClutchGearId::STASIS_SHIELD) {
        return;
    }
    if (player.activateStasis(2.0f)) {
        // Stasis protects BOTH Hero AND ReactorCore for 2.0s!
        reactor.activateShield(2.0f);
        shopManager.triggerClutchCooldown(ClutchGearId::STASIS_SHIELD);
        audioManager.playSfx("ult");
        particles.spawnShockwave(player.getPos(), 95.0f, {255, 220, 80, 255}, Constants::COLOR_REACTOR, 0.35f);
        particles.spawnShockwave(reactor.getPos(), 95.0f, {255, 220, 80, 255}, Constants::COLOR_REACTOR, 0.35f);
        particles.spawnFloatingText(player.getPos() + Vec2{0.0f, -28.0f}, "凝時屏障！英雄+主堡2秒無敵！", {255, 225, 85, 255}, 2, 1.0f);
    }
}

void GameEngine::applyReactorDamage(float dmg) {
    if (dmg <= 0.0f || reactor.hasShield() || reactor.isDestroyed()) return;

    float hpBefore = reactor.getHp();
    if (hpBefore - dmg <= 0.0f) {
        ClutchGearId readyGear = shopManager.getReadyClutchGear();
        if (readyGear == ClutchGearId::REVIVE_ARMOR) {
            shopManager.triggerClutchCooldown(ClutchGearId::REVIVE_ARMOR);
            reactor.heal(reactor.getMaxHp() * 0.50f);
            reactor.activateShield(2.0f);
            audioManager.playSfx("ult");
            addScreenShake(7.5f, 0.24f);
            particles.spawnShockwave(reactor.getPos(), 210.0f, {255, 215, 75, 255}, Constants::COLOR_ACID, 0.45f);
            particles.spawnFloatingText(reactor.getPos() + Vec2{0.0f, -45.0f}, "主堡賢者護符觸發！2秒無敵！", {255, 225, 85, 255}, 2, 1.3f);
            for (auto& e : enemies) {
                if (!e || !e->isAlive()) continue;
                if (Vec2::distSq(reactor.getPos(), e->getPos()) <= 230.0f * 230.0f) {
                    Vec2 dir = (e->getPos() - reactor.getPos()).normalized();
                    if (dir.lengthSq() < 1e-4f) dir = {1.0f, 0.0f};
                    e->applyKnockback(dir * 380.0f);
                }
            }
            return;
        }
        if (readyGear == ClutchGearId::DEATH_DEFIANCE) {
            // Preserve exact pre-hit HP + 1.5s invulnerability!
            shopManager.triggerClutchCooldown(ClutchGearId::DEATH_DEFIANCE);
            reactor.activateShield(1.5f);
            audioManager.playSfx("ult");
            addScreenShake(6.5f, 0.20f);
            particles.spawnShockwave(reactor.getPos(), 160.0f, {255, 110, 135, 255}, Constants::COLOR_ELECTRIC, 0.40f);
            particles.spawnFloatingText(reactor.getPos() + Vec2{0.0f, -45.0f}, "主堡免死結晶！保留原血無敵1.5秒！", {255, 125, 145, 255}, 2, 1.2f);
            return;
        }
    }

    reactor.takeDamage(dmg);
    audioManager.playSfx("hit");
    addScreenShake(5.5f, 0.18f);
}

void GameEngine::applyPlayerDamage(float dmg) {
    if (dmg <= 0.0f || !player.isAlive()) return;
    ClutchGearId readyGear = shopManager.getReadyClutchGear();
    bool triggered = false;
    DamageOutcome outcome = player.takeDamage(dmg, readyGear, triggered);

    if (outcome == DamageOutcome::IGNORED) return;

    if (outcome == DamageOutcome::DAMAGED) {
        audioManager.playSfx("hit");
        addScreenShake(5.5f, 0.16f);
        particles.spawnBurst(player.getPos(), 10, Constants::COLOR_DANGER, 60.0f, 180.0f, 0.20f, 0.40f, 4.0f);
        particles.spawnFloatingText(player.getPos() + Vec2{0.0f, -20.0f},
                                    "-" + std::to_string(static_cast<int>(std::round(dmg))),
                                    Constants::COLOR_DANGER, 2, 0.70f);
    } else if (outcome == DamageOutcome::TRIGGERED_REVIVE) {
        shopManager.triggerClutchCooldown(ClutchGearId::REVIVE_ARMOR);
        audioManager.playSfx("ult");
        addScreenShake(7.0f, 0.22f);
        particles.spawnShockwave(player.getPos(), 140.0f, {255, 215, 75, 255}, Constants::COLOR_ACID, 0.45f);
        particles.spawnFloatingText(player.getPos() + Vec2{0.0f, -32.0f}, "賢者護符觸發！按[B]可秒換裝！", {255, 225, 85, 255}, 2, 1.4f);
    } else if (outcome == DamageOutcome::TRIGGERED_UNDYING) {
        shopManager.triggerClutchCooldown(ClutchGearId::DEATH_DEFIANCE);
        audioManager.playSfx("ult");
        addScreenShake(6.5f, 0.20f);
        particles.spawnShockwave(player.getPos(), 130.0f, {255, 110, 135, 255}, Constants::COLOR_ELECTRIC, 0.40f);
        particles.spawnFloatingText(player.getPos() + Vec2{0.0f, -32.0f}, "免死結晶！保留原血無敵1.5秒！", {255, 125, 145, 255}, 2, 1.2f);
    } else if (outcome == DamageOutcome::DIED) {
        checkAndRecordHighScore();
        audioManager.stopBgm();
        audioManager.playSfx("gameover");
        state = GameState::GAME_OVER;
        mouseLeftDown = false;
    }
}

void GameEngine::advanceToNextChapter() {
    int nextChap = std::min(WaveManager::MAX_CHAPTERS, waveManager.getCurrentChapter() + 1);
    selectedWorldChapter = saveManager.isChapterUnlocked(nextChap) ? nextChap : saveManager.getMaxUnlockedChapter();
    resetGame();
    state = GameState::WORLD_MAP;
    audioManager.stopBgm();
}

void GameEngine::syncBgm() {
    if (state == GameState::PLAYING || state == GameState::SHOP) {
        audioManager.playBgm(waveManager.isBossWave() ? "boss" : "battle");
    } else if (state == GameState::COOP_PLAYING) {
        if (coopManager.isRunEnded()) audioManager.stopBgm();
        else audioManager.playBgm(coopManager.isBossWaveActive() ? "boss" : "battle");
    } else if (state == GameState::DUEL_PLAYING) {
        bool criticalTower = (duelManager.getBlueTower().hp < 260.0f) || (duelManager.getRedTower().hp < 260.0f);
        audioManager.playBgm(criticalTower ? "boss" : "battle");
    } else if (state == GameState::GAME_OVER || state == GameState::VICTORY ||
               state == GameState::DUEL_OVER || state == GameState::COOP_OVER || state == GameState::MENU) {
        audioManager.stopBgm();
    }
}

void GameEngine::enterCoopSelect(bool hostTab) {
    coopIsHost = hostTab;
    state = GameState::COOP_SELECT;
    if (hostTab) {
        SDL_StopTextInput();
        networkManager.startHost();
    } else {
        networkManager.startClientDiscovery();
        SDL_StartTextInput();
    }
}

void GameEngine::startCoopMatch() {
    if (coopIsHost && !config.smokeTest) {
        if (!networkManager.isConnected()) {
            audioManager.playSfx("hit");
            return;
        }
        ++netMatchSeq;
        coopP2Char = networkManager.getLobbyState().clientChar;
        networkManager.sendLobbyState(coopP1Char, coopP2Char, true, netMatchSeq, true, hardMode);
    }
    pausedFromCoop = false;
    pausedFromDuel = false;
    mouseLeftDown = false;
    clientQueuedInput = NetInputPacket{};
    SDL_StopTextInput();
    coopManager.startCoopRun(coopP1Char, coopP2Char, coopIsHost, hardMode);
    coopManager.setPlayerSkins(saveManager.getEquippedSkin(coopP1Char),
                               saveManager.getEquippedSkin(coopP2Char));
    state = GameState::COOP_PLAYING;
    syncBgm();
}

void GameEngine::openCosmeticShop(GameState returnTo) {
    cosmeticReturnState = returnTo;
    cosmeticStatusMsg.clear();
    state = GameState::COSMETIC_SHOP;
    audioManager.playSfx("buy");
}

void GameEngine::setDuelMode(DuelMode mode) {
    duelMode = mode;
    if (mode == DuelMode::NET_HOST) {
        SDL_StopTextInput();
        networkManager.startHost();
    } else if (mode == DuelMode::NET_CLIENT) {
        networkManager.startClientDiscovery();
        SDL_StartTextInput();
    } else {
        SDL_StopTextInput();
        networkManager.disconnect();
    }
}

void GameEngine::startDuelMatch() {
    if (duelMode == DuelMode::NET_HOST && !config.smokeTest) {
        if (!networkManager.isConnected()) {
            audioManager.playSfx("hit");
            return;
        }
        ++netMatchSeq;
        duelP2Char = networkManager.getLobbyState().clientChar;
        networkManager.sendLobbyState(duelP1Char, duelP2Char, true, netMatchSeq);
    }
    pausedFromDuel = false;
    mouseLeftDown = false;
    clientQueuedInput = NetInputPacket{};
    SDL_StopTextInput();
    duelManager.startMatch(duelP1Char, duelP2Char, duelMode);
    duelManager.setPlayerSkins(saveManager.getEquippedSkin(duelP1Char),
                               saveManager.getEquippedSkin(duelP2Char));
    state = GameState::DUEL_PLAYING;
    syncBgm();
}

void GameEngine::startNewRun(CharacterId charId, int chapterNum) {
    pausedFromDuel = false;
    pausedFromCoop = false;
    selectedCharacter = charId;
    selectedWorldChapter = std::clamp(chapterNum, 1, WaveManager::MAX_CHAPTERS);
    player.setCharacter(charId);
    player.setSkin(saveManager.getEquippedSkin(charId));
    player.setBulletSkin(saveManager.getEquippedBullet());
    resetGame(); // Every chapter starts fresh with 0 equipment & 0 combat gold!
    shopManager.setChapterCapScaling(selectedWorldChapter);
    waveManager.startChapter(selectedWorldChapter);
    state = GameState::PLAYING;
    syncBgm();
}

void GameEngine::triggerCharacterSkill() {
    if (!player.canUseSkill()) {
        return;
    }
    player.consumeSkillCooldown();
    const CharacterProfile& prof = player.getProfile();
    const Vec2 pPos = player.getPos();

    // Launch Anime Cut-in Banner + 60ms Hit-Stop + Dramatic Ultimate SFX!
    ultCutIn.active = true;
    ultCutIn.maxDuration = 0.72f;
    ultCutIn.timer = ultCutIn.maxDuration;
    std::string skinKey = player.getSkinSpriteKey();
    ultCutIn.spriteKey = textureManager.has(skinKey) ? skinKey : prof.spriteKey;
    ultCutIn.charName = prof.name;
    ultCutIn.skillLine = prof.skillDesc;
    ultCutIn.accentColor = prof.accentColor;
    hitStopTimer = 0.06f;
    audioManager.playSfx("ult");

    switch (prof.id) {
        case CharacterId::CHIIKAWA: {
            const float radius = 195.0f * player.getReactionRadiusMult();
            const float dmg = 44.0f * player.getDamageMult();
            reactor.heal(10.0f);
            particles.spawnShockwave(pPos, radius, prof.accentColor, Constants::COLOR_FIRE, 0.38f);
            particles.spawnBurst(pPos, 20, prof.accentColor, 100.0f, 290.0f, 0.25f, 0.55f, 4.5f);
            particles.spawnFloatingText(pPos + Vec2{0.0f, -28.0f}, "震退！核心 +10HP", prof.accentColor, 2, 0.95f);
            addScreenShake(6.5f, 0.20f);
            audioManager.playSfx("combust");

            for (auto& e : enemies) {
                if (!e || !e->isAlive()) continue;
                float rSum = radius + e->getRadius();
                if (Vec2::distSq(pPos, e->getPos()) <= rSum * rSum) {
                    Vec2 dir = (e->getPos() - pPos).normalized();
                    if (dir.lengthSq() < 1e-4f) dir = {1.0f, 0.0f};
                    e->applyKnockback(dir * 320.0f);
                    e->applyElement(ElementType::FIRE);
                    if (e->takeDamage(dmg, true)) {
                        score += e->getScoreValue() * 2;
                        shopManager.addGold(e->getGoldValue());
                    }
                }
            }
            break;
        }
        case CharacterId::HACHIWARE: {
            const float radius = 185.0f * player.getReactionRadiusMult();
            const float dmg = 42.0f * player.getDamageMult();
            particles.spawnSteamCloud(pPos, radius, 3.8f);
            particles.spawnShockwave(pPos, radius, prof.accentColor, Constants::COLOR_REACTOR, 0.36f);
            particles.spawnBurst(pPos, 18, Constants::COLOR_WATER, 80.0f, 240.0f, 0.22f, 0.50f, 4.0f);
            particles.spawnFloatingText(pPos + Vec2{0.0f, -28.0f}, "水波減速！", prof.accentColor, 2, 0.95f);
            addScreenShake(5.0f, 0.16f);
            audioManager.playSfx("steam");

            for (auto& e : enemies) {
                if (!e || !e->isAlive()) continue;
                float rSum = radius + e->getRadius();
                if (Vec2::distSq(pPos, e->getPos()) <= rSum * rSum) {
                    e->applySlow(2.5f);
                    e->applyElement(ElementType::WATER);
                    if (e->takeDamage(dmg, true)) {
                        score += e->getScoreValue() * 2;
                        shopManager.addGold(e->getGoldValue());
                    }
                }
            }
            break;
        }
        case CharacterId::USAGI: {
            const float radius = 235.0f * player.getReactionRadiusMult();
            const float dmg = 74.0f * player.getDamageMult();

            particles.spawnShockwave(pPos, radius, Constants::COLOR_ELECTRIC, Constants::COLOR_FIRE, 0.42f);
            particles.spawnShockwave(pPos, radius * 0.58f, Constants::COLOR_WHITE, Constants::COLOR_ELECTRIC, 0.28f);
            for (int k = 0; k < 6; ++k) {
                float a = static_cast<float>(k) * (6.2831853f / 6.0f);
                Vec2 tip{pPos.x + std::cos(a) * radius * 0.92f, pPos.y + std::sin(a) * radius * 0.92f};
                particles.spawnLightning(pPos, tip, Constants::COLOR_ELECTRIC, 0.28f);
            }
            particles.spawnBurst(pPos, 28, Constants::COLOR_ELECTRIC, 95.0f, 320.0f, 0.22f, 0.52f, 4.5f);
            particles.spawnFloatingText(pPos + Vec2{0.0f, -30.0f}, "呀哈！天雷轟擊！", Constants::COLOR_ELECTRIC, 2, 1.0f);
            addScreenShake(8.0f, 0.24f);
            audioManager.playSfx("electro");

            for (auto& e : enemies) {
                if (!e || !e->isAlive()) continue;
                float rSum = radius + e->getRadius();
                if (Vec2::distSq(pPos, e->getPos()) <= rSum * rSum) {
                    e->applyElement(ElementType::ELECTRIC);
                    if (e->takeDamage(dmg, true)) {
                        score += e->getScoreValue() * 2;
                        shopManager.addGold(e->getGoldValue());
                    }
                }
            }
            break;
        }
        case CharacterId::RAKKO: {
            // Piercing golden sword-wave toward cursor + strong knockback!
            const Vec2 aim = player.getAimDir();
            const float range = 340.0f * player.getReactionRadiusMult();
            const Vec2 endPos = pPos + aim * range;
            const float dmg = 92.0f * player.getDamageMult();

            particles.spawnLaserBeam(pPos, endPos, {255, 215, 95, 255}, 0.34f);
            particles.spawnShockwave(pPos + aim * 120.0f, 125.0f, {255, 215, 95, 255}, Constants::COLOR_WHITE, 0.30f);
            particles.spawnBurst(endPos, 22, {255, 215, 95, 255}, 90.0f, 290.0f, 0.20f, 0.45f, 4.2f);
            particles.spawnFloatingText(pPos + Vec2{0.0f, -30.0f}, "討伐劍氣斬！", {255, 220, 95, 255}, 2, 1.0f);
            addScreenShake(7.5f, 0.22f);
            audioManager.playSfx("electro");

            Vec2 seg = endPos - pPos;
            float segLenSq = std::max(1.0f, seg.lengthSq());
            for (auto& e : enemies) {
                if (!e || !e->isAlive()) continue;
                float t = std::clamp(Vec2::dot(e->getPos() - pPos, seg) / segLenSq, 0.0f, 1.0f);
                Vec2 closest = pPos + seg * t;
                float hitW = 68.0f + e->getRadius();
                if (Vec2::distSq(e->getPos(), closest) <= hitW * hitW) {
                    e->applyKnockback(aim * 360.0f);
                    if (e->takeDamage(dmg, true)) {
                        score += e->getScoreValue() * 2;
                        shopManager.addGold(e->getGoldValue());
                    }
                }
            }
            break;
        }
        case CharacterId::KURIMANJU: {
            // Cheers! Heal Hero +30 & Reactor +20, corrode & slow nearby enemies!
            player.heal(30.0f);
            reactor.heal(20.0f);
            const float radius = 230.0f * player.getReactionRadiusMult();
            const float dmg = 38.0f * player.getDamageMult();
            particles.spawnShockwave(pPos, radius, Constants::COLOR_ACID, {220, 170, 95, 255}, 0.42f);
            particles.spawnBurst(pPos, 20, Constants::COLOR_ACID, 70.0f, 220.0f, 0.24f, 0.52f, 4.0f);
            particles.spawnFloatingText(pPos + Vec2{0.0f, -30.0f}, "哈啊～乾杯回復！", Constants::COLOR_ACID, 2, 1.05f);
            addScreenShake(4.5f, 0.16f);
            audioManager.playSfx("wave");

            for (auto& e : enemies) {
                if (!e || !e->isAlive()) continue;
                float rSum = radius + e->getRadius();
                if (Vec2::distSq(pPos, e->getPos()) <= rSum * rSum) {
                    e->applyElement(ElementType::ACID);
                    e->applySlow(3.0f);
                    e->applyVulnerable(4.5f);
                    if (e->takeDamage(dmg, true)) {
                        score += e->getScoreValue() * 2;
                        shopManager.addGold(e->getGoldValue());
                    }
                }
            }
            break;
        }
        case CharacterId::SHISA: {
            // Dual-element Fire + Electric lion roar nova!
            const float radius = 230.0f * player.getReactionRadiusMult();
            const float dmg = 68.0f * player.getDamageMult();
            particles.spawnShockwave(pPos, radius, Constants::COLOR_FIRE, Constants::COLOR_ELECTRIC, 0.40f);
            particles.spawnBurst(pPos, 26, {255, 145, 65, 255}, 95.0f, 300.0f, 0.22f, 0.50f, 4.4f);
            particles.spawnFloatingText(pPos + Vec2{0.0f, -30.0f}, "獅吼火雷爆！", {255, 165, 75, 255}, 2, 1.0f);
            addScreenShake(7.5f, 0.22f);
            audioManager.playSfx("combust");

            for (auto& e : enemies) {
                if (!e || !e->isAlive()) continue;
                float rSum = radius + e->getRadius();
                if (Vec2::distSq(pPos, e->getPos()) <= rSum * rSum) {
                    e->applyElement(ElementType::FIRE);
                    if (e->takeDamage(dmg, true)) {
                        score += e->getScoreValue() * 2;
                        shopManager.addGold(e->getGoldValue());
                    }
                }
            }
            break;
        }
        case CharacterId::MOMONGA:
        default: {
            reactor.activateShield(4.5f);
            const float radius = 240.0f * player.getReactionRadiusMult();
            particles.spawnShockwave(reactor.getPos(), radius, prof.accentColor, prof.secondaryColor, 0.42f);
            particles.spawnBurst(pPos, 18, prof.secondaryColor, 70.0f, 210.0f, 0.25f, 0.55f, 4.0f);
            particles.spawnFloatingText(pPos + Vec2{0.0f, -28.0f}, "核心護盾 4.5 秒！", prof.secondaryColor, 2, 0.95f);
            addScreenShake(4.5f, 0.16f);
            audioManager.playSfx("wave");

            for (auto& e : enemies) {
                if (!e || !e->isAlive()) continue;
                float rSum = radius + e->getRadius();
                if (Vec2::distSq(reactor.getPos(), e->getPos()) <= rSum * rSum ||
                    Vec2::distSq(pPos, e->getPos()) <= rSum * rSum) {
                    e->applyVulnerable(4.5f);
                    e->applySlow(2.5f);
                }
            }
            break;
        }
    }
}

bool GameEngine::runReactionSelfTest() {
    std::vector<std::unique_ptr<Enemy>> testEnemies;
    for (int i = 0; i < 7; ++i) {
        testEnemies.push_back(std::make_unique<TankSlime>(Vec2{200.0f + i * 140.0f, 300.0f}));
    }
    int testScore = 0;
    Vec2 dir{1.0f, 0.0f};

    reactionSystem.resolveHit(*testEnemies[0], ElementType::WATER, 20.0f, dir, testEnemies, particles, 1.0f, 1.0f, 0, testScore);
    ReactionType r1 = reactionSystem.resolveHit(*testEnemies[0], ElementType::ELECTRIC, 20.0f, dir, testEnemies, particles, 1.0f, 1.0f, 0, testScore);

    reactionSystem.resolveHit(*testEnemies[1], ElementType::FIRE, 20.0f, dir, testEnemies, particles, 1.0f, 1.0f, 0, testScore);
    ReactionType r2 = reactionSystem.resolveHit(*testEnemies[1], ElementType::ACID, 20.0f, dir, testEnemies, particles, 1.0f, 1.0f, 0, testScore);

    reactionSystem.resolveHit(*testEnemies[2], ElementType::WATER, 20.0f, dir, testEnemies, particles, 1.0f, 1.0f, 0, testScore);
    ReactionType r3 = reactionSystem.resolveHit(*testEnemies[2], ElementType::FIRE, 20.0f, dir, testEnemies, particles, 1.0f, 1.0f, 0, testScore);

    reactionSystem.resolveHit(*testEnemies[3], ElementType::ELECTRIC, 20.0f, dir, testEnemies, particles, 1.0f, 1.0f, 0, testScore);
    ReactionType r4 = reactionSystem.resolveHit(*testEnemies[3], ElementType::FIRE, 20.0f, dir, testEnemies, particles, 1.0f, 1.0f, 0, testScore);

    reactionSystem.resolveHit(*testEnemies[4], ElementType::WATER, 20.0f, dir, testEnemies, particles, 1.0f, 1.0f, 0, testScore);
    ReactionType r5 = reactionSystem.resolveHit(*testEnemies[4], ElementType::ACID, 20.0f, dir, testEnemies, particles, 1.0f, 1.0f, 0, testScore);

    reactionSystem.resolveHit(*testEnemies[5], ElementType::ELECTRIC, 20.0f, dir, testEnemies, particles, 1.0f, 1.0f, 0, testScore);
    ReactionType r6 = reactionSystem.resolveHit(*testEnemies[5], ElementType::ACID, 20.0f, dir, testEnemies, particles, 1.0f, 1.0f, 0, testScore);

    return (r1 == ReactionType::ELECTRO_CHARGE) &&
           (r2 == ReactionType::COMBUSTION) &&
           (r3 == ReactionType::STEAM_BLAST) &&
           (r4 == ReactionType::OVERLOAD) &&
           (r5 == ReactionType::CORROSION) &&
           (r6 == ReactionType::ELECTROLYSIS) &&
           (reactionSystem.getStats().totalReactions >= 6);
}

bool GameEngine::runStateTransitionSelfTest() {
    state = GameState::MENU;        render(); saveScreenshotIfRequested("ui_menu.png");
    state = GameState::HOW_TO_PLAY; render(); saveScreenshotIfRequested("ui_howtoplay.png");
    state = GameState::CHAR_SELECT; render(); saveScreenshotIfRequested("ui_charselect.png");
    state = GameState::WORLD_MAP;   render(); saveScreenshotIfRequested("ui_world_map.png");
    state = GameState::DUEL_SELECT; render(); saveScreenshotIfRequested("ui_duel_select.png");
    duelMode = DuelMode::NET_CLIENT;
    render(); saveScreenshotIfRequested("ui_duel_lan.png");

    // Capture 2-Player LAN Co-op Lobby & Gameplay screenshots
    coopIsHost = true;
    state = GameState::COOP_SELECT;
    render(); saveScreenshotIfRequested("ui_coop_select.png");
    startCoopMatch();
    for (int i = 0; i < 60; ++i) {
        coopManager.updateHost(Constants::FIXED_DT, nullptr, {640.0f, 220.0f}, false, audioManager);
    }
    coopManager.handleHostKeyDown(SDLK_b, audioManager);
    render(); saveScreenshotIfRequested("ui_coop_gameplay.png");

    // Render Duel Mode live gameplay + open P1 shop & Duel End screen
    duelMode = DuelMode::VS_AI;
    startDuelMatch();
    for (int i = 0; i < 100; ++i) {
        duelManager.update(Constants::FIXED_DT, nullptr, audioManager);
    }
    duelManager.handleKeyDown(SDLK_TAB, audioManager);
    render();
    saveScreenshotIfRequested("ui_duel_gameplay.png");
    state = GameState::DUEL_OVER;
    render();
    saveScreenshotIfRequested("ui_duel_over.png");
    duelMode = DuelMode::LOCAL_2P;

    // Test all 4 Chiikawa characters & skills
    constexpr CharacterId allChars[4] = {
        CharacterId::CHIIKAWA, CharacterId::HACHIWARE, CharacterId::USAGI, CharacterId::MOMONGA
    };
    for (CharacterId cid : allChars) {
        startNewRun(cid);
        triggerCharacterSkill();
        render();
    }

    state = GameState::PAUSED;      render();
    shopManager.addGold(320);
    openShop(false);
    buyOrSellShopItem(0);
    buyClutchItem(0);
    render();
    saveScreenshotIfRequested("ui_shop.png");
    closeShop();
    openShop(true);
    closeShop();
    bool upgradedWave = (state == GameState::PLAYING && waveManager.getCurrentWave() == 2);

    // Test Chapter Clear screen & return to World Map (with reset gear!)
    lastChapterReward = {3, 160, true, true};
    state = GameState::CHAPTER_CLEAR;
    render();
    saveScreenshotIfRequested("ui_chapter_clear.png");
    advanceToNextChapter();
    bool chapter2Ok = (state == GameState::WORLD_MAP);

    state = GameState::GAME_OVER;   render();
    state = GameState::VICTORY;     render();

    startNewRun(CharacterId::CHIIKAWA);
    bool spritesLoaded = (textureManager.get("chiikawa") != nullptr) &&
                         (textureManager.get("hachiware") != nullptr) &&
                         (textureManager.get("usagi") != nullptr) &&
                         (textureManager.get("momonga") != nullptr);
    return upgradedWave && chapter2Ok && spritesLoaded && (waveManager.getCurrentWave() == 1);
}

bool GameEngine::runShopSelfTest() {
    resetGame();
    shopManager.addGold(800);
    float oldRate = player.getFireRateMult();
    float oldDmg = player.getDamageMult();
    float oldCd = player.getCooldownMult();
    float oldSpd = player.getMoveSpeedMult();

    std::string msg;
    bool b1 = shopManager.tryPurchase(static_cast<int>(EquipmentId::ATTACK_SPEED), player, reactor, msg);
    bool b2 = shopManager.tryPurchase(static_cast<int>(EquipmentId::POWER_BADGE), player, reactor, msg);
    bool b3 = shopManager.tryPurchase(static_cast<int>(EquipmentId::COOLDOWN_WATCH), player, reactor, msg);
    bool b4 = shopManager.tryPurchase(static_cast<int>(EquipmentId::MOVE_BOOTS), player, reactor, msg);
    bool b5 = shopManager.tryPurchase(static_cast<int>(EquipmentId::CRIT_LENS), player, reactor, msg);

    // Verify Chapter-scaled equipment level caps (Ch.1 = 5 -> Ch.10 = 9)
    int ch1Cap = shopManager.getItems()[static_cast<size_t>(EquipmentId::ATTACK_SPEED)].maxLevel;
    shopManager.setChapterCapScaling(10);
    int ch10Cap = shopManager.getItems()[static_cast<size_t>(EquipmentId::ATTACK_SPEED)].maxLevel;
    bool capScaledOk = (ch10Cap > ch1Cap && ch10Cap >= 9);

    // Test selling standard equipment (Attack Speed) for 70% refund!
    int goldBeforeSell = shopManager.getGold();
    bool soldStd = shopManager.trySellStandard(static_cast<int>(EquipmentId::ATTACK_SPEED), player, msg);
    bool refunded = (shopManager.getGold() > goldBeforeSell);

    // Test 1-slot Clutch Gear live-swap + ReactorCore lethal save!
    bool buyRev = shopManager.tryBuyClutchGear(0, msg);
    bool blockedSecond = !shopManager.tryBuyClutchGear(1, msg);
    applyReactorDamage(500.0f); // Lethal hit on ReactorCore saved by Revive Armor!
    bool coreSaved = !reactor.isDestroyed() && reactor.hasShield();
    bool soldRev = shopManager.sellClutchGear(msg);
    bool buyStasis = shopManager.tryBuyClutchGear(2, msg);
    tryActivateStasis();
    bool inStasis = player.isInStasis();

    bool ok = b1 && b2 && b3 && b4 && b5 && capScaledOk && soldStd && refunded &&
              buyRev && blockedSecond && coreSaved && soldRev && buyStasis && inStasis &&
              (player.getDamageMult() > oldDmg) &&
              (player.getCooldownMult() < oldCd) &&
              (player.getMoveSpeedMult() > oldSpd) &&
              (player.getCritChance() >= 0.14f);
    (void)oldRate;
    resetGame();
    state = GameState::PLAYING;
    return ok;
}

bool GameEngine::runPowerUpSelfTest() {
    reactor.takeDamage(30.0f);
    float hpBefore = reactor.getHp();

    PowerUp healPickup(player.getPos(), PowerUpType::HEAL_CORE);
    PowerUp shieldPickup(player.getPos(), PowerUpType::SHIELD_CORE);
    collectPowerUp(healPickup);
    collectPowerUp(shieldPickup);

    bool healed = (reactor.getHp() > hpBefore);
    bool shielded = reactor.hasShield();
    float hpDuringShield = reactor.getHp();
    reactor.takeDamage(25.0f);
    bool absorbed = (reactor.getHp() == hpDuringShield);

    resetGame();
    state = GameState::PLAYING;
    return healed && shielded && absorbed && !healPickup.isAlive() && !shieldPickup.isAlive();
}

bool GameEngine::runV2FeaturesSelfTest() {
    int splitSpawnCount = 0;
    SplitSlime splitter({500.0f, 300.0f}, [&](std::unique_ptr<Enemy>) { ++splitSpawnCount; });
    splitter.takeDamage(200.0f, true);
    bool splitOk = (splitSpawnCount == 2);

    // Verify new economy (6G small, 8G medium, 50G Boss) & new enemy mechanics!
    FastSlime smallSlime({200.0f, 200.0f});
    ShieldSlime shieldSlime({240.0f, 200.0f});
    bool goldTierOk = (smallSlime.getGoldValue() == 6 && shieldSlime.getGoldValue() == 8);

    float shieldHp0 = shieldSlime.getHp();
    shieldSlime.takeDamage(20.0f, false); // Reduced by 70% -> -6 HP, shield stays active!
    bool shieldBlocked = shieldSlime.hasShield() && (shieldHp0 - shieldSlime.getHp() < 8.0f);
    shieldSlime.takeDamage(20.0f, true);  // Reaction shatters shield!
    bool shieldShattered = !shieldSlime.hasShield();

    bool healerTriggered = false;
    HealerSlime healer({300.0f, 300.0f}, [&](Vec2, float, float) { healerTriggered = true; });
    for (int i = 0; i < 180; ++i) healer.update(Constants::FIXED_DT);

    DasherSlime dasher({450.0f, 360.0f}, []() { return Vec2{640.0f, 360.0f}; });
    for (int i = 0; i < 200; ++i) dasher.update(Constants::FIXED_DT);

    // Verify Boss Phase 1 sniper + hazard + Phase 2 enrage shield + 5-Chapter Stage 5 escorts!
    int bossProjCount = 0;
    int bossHazardCount = 0;
    BossSlime testBoss(
        {640.0f, 120.0f},
        [](std::unique_ptr<Enemy>) {},
        [&](std::unique_ptr<Projectile>) { ++bossProjCount; },
        [&](Vec2, float, float, float) { ++bossHazardCount; },
        []() { return Vec2{640.0f, 420.0f}; }
    );
    bool bossGoldOk = (testBoss.getGoldValue() == 50 && testBoss.getMaxHp() >= 2200.0f);
    for (int i = 0; i < 300; ++i) testBoss.update(Constants::FIXED_DT);
    bool bossPhase1RangedOk = (!testBoss.isEnraged() && bossProjCount >= 3 && bossHazardCount >= 1);
    testBoss.takeDamage(1200.0f, true); // Drop <= 50% HP
    testBoss.update(Constants::FIXED_DT);
    bool bossEnrageShieldOk = (testBoss.isEnraged() && testBoss.hasEnrageShield());

    WaveManager wmTest;
    wmTest.startChapter(10);
    bool subStageStartOk = (wmTest.getCurrentSubStage() == 1 && wmTest.getCurrentWave() == 1 && !wmTest.isFinalSubStage());
    wmTest.startSubStage(5);
    wmTest.startWave(5);
    std::vector<std::unique_ptr<Enemy>> activeTest, spawnedTest;
    WaveSpawnContext dummyCtx{
        [](std::unique_ptr<Enemy>) {},
        [](std::unique_ptr<Projectile>) {},
        [](Vec2, float, float, float) {},
        [](Vec2, float, float) {},
        []() { return Vec2{640.0f, 360.0f}; },
        []() {}
    };
    wmTest.update(Constants::FIXED_DT, activeTest, spawnedTest, dummyCtx);
    bool chapter10EscortsOk = (subStageStartOk && WaveManager::MAX_CHAPTERS == 10 &&
                               wmTest.isFinalChapter() && wmTest.isFinalSubStage() &&
                               WaveManager::getChapterConfig(1).hpMult < 0.85f &&
                               wmTest.getBossesTarget() == 3 && spawnedTest.size() >= 4 &&
                               SaveManager::runSelfTest());

    // Verify ElementalWardSlime (10% non-counter DR + no KB vs 100% counter dmg + KB)
    ElementalWardSlime fireWard({300.0f, 300.0f}, ElementType::FIRE);
    float wHp0 = fireWard.getHp();
    fireWard.takeElementalDamage(20.0f, ElementType::ELECTRIC, false); // Non-counter -> 10% dmg (-2 HP)
    bool wardResistOk = !fireWard.canBeKnockedBackBy(ElementType::ELECTRIC, false) &&
                        ((wHp0 - fireWard.getHp()) <= 2.5f);
    float wHp1 = fireWard.getHp();
    fireWard.takeElementalDamage(20.0f, ElementType::WATER, false); // Counter -> 100% dmg (-20 HP)
    bool wardCounterOk = fireWard.canBeKnockedBackBy(ElementType::WATER, false) &&
                         ((wHp1 - fireWard.getHp()) >= 19.5f);

    // Verify VoidRift has high HP (420), spawns 2 minions immediately on arrival, and awards 15G
    int riftMinions = 0;
    VoidRift rift({400.0f, 220.0f}, [&](std::unique_ptr<Enemy>) { ++riftMinions; });
    rift.update(Constants::FIXED_DT); // Immediately spawns first 2 minions on appearance!
    bool riftImmediateOk = (riftMinions == 2 && rift.getMaxHp() >= 420.0f && rift.getGoldValue() == 15);
    for (int i = 0; i < 150; ++i) rift.update(Constants::FIXED_DT);
    bool riftOk = riftImmediateOk && rift.isEmerged();

    // Verify 5-5 Boss death burst spawns 12 homing mini slimes & triggers pause callback
    int burstMinions = 0;
    bool burstCbFired = false;
    BossSlime burstBoss({640.0f, 200.0f},
                        [&](std::unique_ptr<Enemy>) { ++burstMinions; },
                        [](std::unique_ptr<Projectile>) {});
    burstBoss.setDeathBurstConfig(12, [&]() { burstCbFired = true; });
    burstBoss.takeDamage(9999.0f, true);
    bool bossBurstOk = (burstMinions == 12 && burstCbFired);

    startNewRun(CharacterId::USAGI);
    bool dashed = player.tryDash();
    triggerCharacterSkill();
    bool skillUsed = !player.canUseSkill();

    startNewRun(CharacterId::CHIIKAWA);
    return splitOk && goldTierOk && shieldBlocked && shieldShattered && healerTriggered &&
           bossGoldOk && bossPhase1RangedOk && bossEnrageShieldOk && chapter10EscortsOk &&
           wardResistOk && wardCounterOk && riftOk && bossBurstOk && dashed && skillUsed;
}

void GameEngine::trySpawnPowerUp(Vec2 pos) {
    ++powerUpDropCounter;
    if (powerUpDropCounter % 4 != 0) return;

    PowerUpType type = (powerUpDropCounter % 8 == 0)
        ? PowerUpType::SHIELD_CORE
        : PowerUpType::HEAL_CORE;

    Vec2 clamped{
        std::clamp(pos.x, Constants::PLAYFIELD_MIN_X + 20.0f, Constants::PLAYFIELD_MAX_X - 20.0f),
        std::clamp(pos.y, Constants::PLAYFIELD_MIN_Y + 20.0f, Constants::PLAYFIELD_MAX_Y - 20.0f)
    };
    pendingPowerUps.push_back(std::make_unique<PowerUp>(clamped, type));
}

void GameEngine::collectPowerUp(PowerUp& pu) {
    if (!pu.isAlive()) return;
    if (pu.getType() == PowerUpType::HEAL_CORE) {
        reactor.heal(15.0f);
        player.heal(20.0f);
        particles.spawnBurst(pu.getPos(), 14, Constants::COLOR_ACID, 60.0f, 180.0f, 0.25f, 0.50f, 4.0f);
        particles.spawnFloatingText(pu.getPos(), "雙重補血 +15/+20", Constants::COLOR_ACID, 1, 0.85f);
    } else {
        reactor.activateShield(6.0f);
        particles.spawnShockwave(reactor.getPos(), Constants::REACTOR_RADIUS + 34.0f,
                                 Constants::COLOR_ELECTRIC, Constants::COLOR_REACTOR, 0.35f);
        particles.spawnBurst(pu.getPos(), 14, Constants::COLOR_ELECTRIC, 60.0f, 180.0f, 0.25f, 0.50f, 4.0f);
        particles.spawnFloatingText(pu.getPos(), "無敵護盾 6 秒！", Constants::COLOR_ELECTRIC, 1, 0.85f);
    }
    audioManager.playSfx("wave");
    pu.kill();
    ++powerUpsCollected;
}

int GameEngine::run() {
    if (!initialized) return 1;

    if (config.smokeTest) {
        bool statesOk = runStateTransitionSelfTest();
        bool powerUpOk = runPowerUpSelfTest();
        bool shopOk = runShopSelfTest();
        bool v2Ok = runV2FeaturesSelfTest();
        bool reactionsOk = runReactionSelfTest();
        bool duelOk = duelManager.runSelfTest(audioManager);
        bool coopOk = coopManager.runSelfTest(audioManager);
        bool netOk = NetworkManager::runLoopbackSelfTest();

        for (int i = 0; i < config.smokeTestFrames && running; ++i) {
            handleEvents();

            float angle = static_cast<float>(i) * 0.08f;
            player.setMoveInput({std::cos(angle), std::sin(angle)});
            player.setAimTarget({Constants::CENTER_X + std::cos(angle) * 200.0f,
                                 Constants::CENTER_Y + std::sin(angle) * 200.0f});
            if (i % 45 == 0) player.cycleElement(1);
            if (i == 60) player.tryDash();
            if (i == 90) triggerCharacterSkill();
            if (i == 130) player.triggerEmote(saveManager.getEquippedEmote(0));
            if (i % 15 == 0) fireSingleShot(); // Semi-auto click simulation

            update(Constants::FIXED_DT);
            render();
            if (i == 104) saveScreenshotIfRequested("ui_cutin.png");
            if (i == 145) saveScreenshotIfRequested("ui_gameplay.png");
            ++frameCount;
        }
        // Capture Cosmetic Shop (Skins + Emotes) & Character Select screenshots for visual verification!
        if (!config.captureDir.empty()) {
            state = GameState::CHAR_SELECT;
            render();
            saveScreenshotIfRequested("ui_char_select.png");

            cosmeticTab = 0;
            cosmeticSkinChar = CharacterId::USAGI;
            state = GameState::COSMETIC_SHOP;
            render();
            saveScreenshotIfRequested("ui_cosmetic_skins.png");

            cosmeticTab = 1;
            render();
            saveScreenshotIfRequested("ui_cosmetic_emotes.png");

            cosmeticTab = 2;
            render();
            saveScreenshotIfRequested("ui_cosmetic_bullets.png");
        }
        const auto& rs = reactionSystem.getStats();
        std::cout << "[SmokeTest] Passed | Frames=" << frameCount
                  << " | ProjectilesSpawned=" << projectilesSpawned
                  << " | EnemiesSpawned=" << enemiesSpawned
                  << " | ReactionsTriggered=" << rs.totalReactions
                  << " (E=" << rs.electroCount
                  << ", C=" << rs.combustionCount
                  << ", S=" << rs.steamCount
                  << ", O=" << rs.overloadCount
                  << ", Cor=" << rs.corrosionCount
                  << ", Ely=" << rs.electrolysisCount << ")"
                  << " | SpritesAndStatesOk=" << (statesOk ? "true" : "false")
                  << " | ShopOk=" << (shopOk ? "true" : "false")
                  << " | PowerUpOk=" << (powerUpOk ? "true" : "false")
                  << " | V2Ok=" << (v2Ok ? "true" : "false")
                  << " | DuelOk=" << (duelOk ? "true" : "false")
                  << " | CoopOk=" << (coopOk ? "true" : "false")
                  << " | NetOk=" << (netOk ? "true" : "false") << "\n";
        return (statesOk && shopOk && powerUpOk && v2Ok && reactionsOk && duelOk && coopOk && netOk &&
                projectilesSpawned > 0 && enemiesSpawned > 0 && rs.totalReactions >= 6) ? 0 : 1;
    }

    botBridge.start();

    Uint64 lastCounter = SDL_GetPerformanceCounter();
    const double freq = static_cast<double>(SDL_GetPerformanceFrequency());

    while (running) {
        Uint64 now = SDL_GetPerformanceCounter();
        float rawDt = static_cast<float>(static_cast<double>(now - lastCounter) / freq);
        lastCounter = now;
        float dt = std::min(rawDt, Constants::MAX_DT);

        handleEvents();
        updateBotBridge(dt);
        update(dt);
        render();
        ++frameCount;

        Uint64 frameEnd = SDL_GetPerformanceCounter();
        double elapsedMs = static_cast<double>(frameEnd - now) * 1000.0 / freq;
        double targetMs = 1000.0 / static_cast<double>(Constants::TARGET_FPS);
        if (elapsedMs < targetMs) {
            SDL_Delay(static_cast<Uint32>(targetMs - elapsedMs));
        }
    }

    return 0;
}

void GameEngine::handleEvents() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            running = false;
            continue;
        }

        if (event.type == SDL_TEXTINPUT) {
            bool typingIp = (state == GameState::DUEL_SELECT && duelMode == DuelMode::NET_CLIENT) ||
                            (state == GameState::COOP_SELECT && !coopIsHost);
            if (typingIp) {
                for (const char* p = event.text.text; *p != '\0'; ++p) {
                    if (((*p >= '0' && *p <= '9') || *p == '.') && netIpInput.size() < 15) {
                        netIpInput.push_back(*p);
                    }
                }
            }
            continue;
        }

        if (event.type == SDL_MOUSEMOTION) {
            mouseLogicalPos = {static_cast<float>(event.motion.x), static_cast<float>(event.motion.y)};
        } else if (event.type == SDL_MOUSEBUTTONDOWN) {
            mouseLogicalPos = {static_cast<float>(event.button.x), static_cast<float>(event.button.y)};
            if (event.button.button == SDL_BUTTON_LEFT) {
                if (state == GameState::MENU) {
                    if (uiManager.hitTestMenuCosmeticButton(mouseLogicalPos)) {
                        openCosmeticShop(GameState::MENU);
                    } else if (uiManager.hitTestStartButton(mouseLogicalPos)) {
                        state = GameState::CHAR_SELECT;
                    } else if (uiManager.hitTestCoopModeButton(mouseLogicalPos)) {
                        enterCoopSelect(true);
                        audioManager.playSfx("buy");
                    } else if (uiManager.hitTestDuelModeButton(mouseLogicalPos)) {
                        state = GameState::DUEL_SELECT;
                        audioManager.playSfx("buy");
                    } else if (uiManager.hitTestHelpButton(mouseLogicalPos)) {
                        state = GameState::HOW_TO_PLAY;
                    } else if (uiManager.hitTestDifficultyButton(mouseLogicalPos)) {
                        hardMode = !hardMode;
                        audioManager.playSfx("buy");
                    } else if (uiManager.hitTestAudioButton(mouseLogicalPos)) {
                        audioManager.toggleMute();
                    }
                } else if (state == GameState::COOP_SELECT) {
                    int cTab = uiManager.hitTestCoopNetTab(mouseLogicalPos);
                    int p1Idx = uiManager.hitTestDuelP1CharAvatar(mouseLogicalPos);
                    int p2Idx = uiManager.hitTestDuelP2CharAvatar(mouseLogicalPos);
                    if (cTab == 0 || cTab == 1) {
                        enterCoopSelect(cTab == 0);
                        audioManager.playSfx("buy");
                    } else if (!coopIsHost && uiManager.hitTestDuelConnectButton(mouseLogicalPos)) {
                        networkManager.connectToHost(netIpInput);
                        audioManager.playSfx("buy");
                    } else if (!coopIsHost && uiManager.hitTestDuelRoomCard(mouseLogicalPos) >= 0) {
                        int ri = uiManager.hitTestDuelRoomCard(mouseLogicalPos);
                        const auto& rooms = networkManager.getDiscoveredRooms();
                        if (ri < static_cast<int>(rooms.size())) {
                            netIpInput = rooms[static_cast<size_t>(ri)].ip;
                            networkManager.connectToHost(netIpInput);
                            audioManager.playSfx("buy");
                        }
                    } else if (p1Idx >= 0 && p1Idx < CHARACTER_COUNT && coopIsHost) {
                        coopP1Char = static_cast<CharacterId>(p1Idx);
                        audioManager.playSfx("buy");
                    } else if (p2Idx >= 0 && p2Idx < CHARACTER_COUNT && !coopIsHost) {
                        coopP2Char = static_cast<CharacterId>(p2Idx);
                        audioManager.playSfx("buy");
                    } else if (uiManager.hitTestDuelStartButton(mouseLogicalPos)) {
                        if (!coopIsHost) {
                            if (!networkManager.isConnected()) networkManager.connectToHost(netIpInput);
                        } else {
                            startCoopMatch();
                        }
                    }
                } else if (state == GameState::COOP_PLAYING) {
                    if (coopIsHost) {
                        mouseLeftDown = true;
                        coopManager.handleHostMouseDown(SDL_BUTTON_LEFT, mouseLogicalPos, audioManager);
                    } else {
                        NetShopAction act = NetShopAction::NONE;
                        uint8_t slot = 0;
                        if (coopManager.handleClientShopClick(mouseLogicalPos, act, slot)) {
                            if (act != NetShopAction::NONE) {
                                clientQueuedInput.shopAction = static_cast<uint8_t>(act);
                                clientQueuedInput.shopSlot = slot;
                            }
                        } else {
                            mouseLeftDown = true;
                            clientQueuedInput.actionMask |= NET_ACT_SHOOT;
                        }
                    }
                } else if (state == GameState::DUEL_SELECT) {
                    int tab = uiManager.hitTestDuelModeTab(mouseLogicalPos);
                    int p1Idx = uiManager.hitTestDuelP1CharAvatar(mouseLogicalPos);
                    int p2Idx = uiManager.hitTestDuelP2CharAvatar(mouseLogicalPos);
                    if (tab >= 0 && tab <= 3) {
                        setDuelMode(static_cast<DuelMode>(tab));
                        audioManager.playSfx("buy");
                    } else if (duelMode == DuelMode::NET_CLIENT && uiManager.hitTestDuelConnectButton(mouseLogicalPos)) {
                        networkManager.connectToHost(netIpInput);
                        audioManager.playSfx("buy");
                    } else if (duelMode == DuelMode::NET_CLIENT && uiManager.hitTestDuelRoomCard(mouseLogicalPos) >= 0) {
                        int ri = uiManager.hitTestDuelRoomCard(mouseLogicalPos);
                        const auto& rooms = networkManager.getDiscoveredRooms();
                        if (ri < static_cast<int>(rooms.size())) {
                            netIpInput = rooms[static_cast<size_t>(ri)].ip;
                            networkManager.connectToHost(netIpInput);
                            audioManager.playSfx("buy");
                        }
                    } else if (p1Idx >= 0 && p1Idx < CHARACTER_COUNT && duelMode != DuelMode::NET_CLIENT) {
                        duelP1Char = static_cast<CharacterId>(p1Idx);
                        audioManager.playSfx("buy");
                    } else if (p2Idx >= 0 && p2Idx < CHARACTER_COUNT && duelMode != DuelMode::NET_HOST) {
                        duelP2Char = static_cast<CharacterId>(p2Idx);
                        audioManager.playSfx("buy");
                    } else if (uiManager.hitTestDuelStartButton(mouseLogicalPos)) {
                        if (duelMode == DuelMode::NET_CLIENT) {
                            if (!networkManager.isConnected()) networkManager.connectToHost(netIpInput);
                        } else {
                            startDuelMatch();
                        }
                    }
                } else if (state == GameState::DUEL_PLAYING) {
                    if (duelMode == DuelMode::NET_HOST) {
                        mouseLeftDown = true;
                        duelManager.handleHostMouseDown(SDL_BUTTON_LEFT, mouseLogicalPos, audioManager);
                    } else if (duelMode == DuelMode::NET_CLIENT) {
                        NetShopAction act = NetShopAction::NONE;
                        uint8_t slot = 0;
                        if (duelManager.handleClientShopClick(mouseLogicalPos, act, slot)) {
                            if (act != NetShopAction::NONE) {
                                clientQueuedInput.shopAction = static_cast<uint8_t>(act);
                                clientQueuedInput.shopSlot = slot;
                            }
                        } else {
                            mouseLeftDown = true;
                            clientQueuedInput.actionMask |= NET_ACT_SHOOT;
                        }
                    } else {
                        duelManager.handleMouseClick(mouseLogicalPos, audioManager);
                    }
                } else if (state == GameState::HOW_TO_PLAY) {
                    if (uiManager.hitTestHelpBackButton(mouseLogicalPos)) {
                        state = GameState::MENU;
                    } else if (uiManager.hitTestHelpStartButton(mouseLogicalPos)) {
                        state = GameState::CHAR_SELECT;
                    }
                } else if (state == GameState::CHAR_SELECT) {
                    int skinDelta = 0;
                    int arrowChar = uiManager.hitTestCharacterSkinArrow(mouseLogicalPos, skinDelta);
                    if (uiManager.hitTestCharSelectCosmeticButton(mouseLogicalPos)) {
                        openCosmeticShop(GameState::CHAR_SELECT);
                    } else if (arrowChar >= 0 && arrowChar <= 3) {
                        saveManager.cycleOwnedSkin(static_cast<CharacterId>(arrowChar), skinDelta);
                        if (!config.smokeTest) saveManager.save();
                        audioManager.playSfx("buy");
                    } else {
                        int card = uiManager.hitTestCharacterCard(mouseLogicalPos);
                        if (card >= 0 && card < CHARACTER_COUNT) {
                            selectedCharacter = static_cast<CharacterId>(card);
                            selectedWorldChapter = std::clamp(selectedWorldChapter, 1, saveManager.getMaxUnlockedChapter());
                            state = GameState::WORLD_MAP;
                            audioManager.playSfx("buy");
                        }
                    }
                } else if (state == GameState::WORLD_MAP) {
                    int node = uiManager.hitTestWorldMapNode(mouseLogicalPos);
                    if (uiManager.hitTestWorldMapCharButton(mouseLogicalPos)) {
                        state = GameState::CHAR_SELECT;
                        audioManager.playSfx("buy");
                    } else if (uiManager.hitTestWorldMapCosmeticButton(mouseLogicalPos)) {
                        openCosmeticShop(GameState::WORLD_MAP);
                    } else if (node >= 1 && node <= WaveManager::MAX_CHAPTERS) {
                        if (node == selectedWorldChapter && saveManager.isChapterUnlocked(node)) {
                            startNewRun(selectedCharacter, node);
                        } else {
                            selectedWorldChapter = node;
                            audioManager.playSfx("buy");
                        }
                    } else if (uiManager.hitTestWorldMapStartButton(mouseLogicalPos)) {
                        if (saveManager.isChapterUnlocked(selectedWorldChapter)) {
                            startNewRun(selectedCharacter, selectedWorldChapter);
                        } else {
                            audioManager.playSfx("hit");
                        }
                    }
                } else if (state == GameState::COSMETIC_SHOP) {
                    if (uiManager.hitTestCosmeticBackButton(mouseLogicalPos)) {
                        state = cosmeticReturnState;
                        audioManager.playSfx("buy");
                    } else if (int tab = uiManager.hitTestCosmeticTab(mouseLogicalPos); tab >= 0) {
                        cosmeticTab = tab;
                        cosmeticStatusMsg.clear();
                        audioManager.playSfx("buy");
                    } else if (cosmeticTab == 0) {
                        int cTab = uiManager.hitTestCosmeticCharTab(mouseLogicalPos);
                        if (cTab >= 0 && cTab < CHARACTER_COUNT) {
                            cosmeticSkinChar = static_cast<CharacterId>(cTab);
                            cosmeticStatusMsg.clear();
                            audioManager.playSfx("buy");
                        } else {
                            const auto& skins = Cosmetics::getSkinsForCharacter(cosmeticSkinChar);
                            int cardIdx = uiManager.hitTestCosmeticSkinCard(mouseLogicalPos, static_cast<int>(skins.size()));
                            if (cardIdx >= 0) {
                                bool ok = saveManager.buySkin(cosmeticSkinChar, skins[static_cast<size_t>(cardIdx)].skinId, cosmeticStatusMsg);
                                if (ok && !config.smokeTest) saveManager.save();
                                audioManager.playSfx(ok ? "buy" : "hit");
                            }
                        }
                    } else if (cosmeticTab == 1) {
                        int slotIdx = uiManager.hitTestCosmeticEmoteSlot(mouseLogicalPos);
                        int emIdx = uiManager.hitTestCosmeticEmoteCard(mouseLogicalPos);
                        if (slotIdx >= 0) {
                            cosmeticEmoteSlot = slotIdx;
                            cosmeticStatusMsg = "已選擇按鍵 [" + std::to_string(5 + slotIdx) + "]，點擊下方表情即可裝備！";
                            audioManager.playSfx("buy");
                        } else if (emIdx >= 0) {
                            if (saveManager.isEmoteUnlocked(emIdx)) {
                                saveManager.equipEmoteToSlot(cosmeticEmoteSlot, emIdx);
                                cosmeticStatusMsg = "已將「" + std::string(Cosmetics::getEmoteInfo(emIdx).name) +
                                                    "」裝備至按鍵 [" + std::to_string(5 + cosmeticEmoteSlot) + "]！";
                                if (!config.smokeTest) saveManager.save();
                                audioManager.playSfx("buy");
                            } else {
                                bool ok = saveManager.buyEmote(emIdx, cosmeticStatusMsg);
                                if (ok) {
                                    saveManager.equipEmoteToSlot(cosmeticEmoteSlot, emIdx);
                                    if (!config.smokeTest) saveManager.save();
                                }
                                audioManager.playSfx(ok ? "buy" : "hit");
                            }
                        }
                    } else if (cosmeticTab == 2) {
                        int bIdx = uiManager.hitTestCosmeticBulletCard(mouseLogicalPos);
                        if (bIdx >= 0) {
                            bool ok = saveManager.buyBullet(bIdx, cosmeticStatusMsg);
                            if (ok && !config.smokeTest) saveManager.save();
                            audioManager.playSfx(ok ? "buy" : "hit");
                        }
                    } else if (cosmeticTab == 3) {
                        int mIdx = uiManager.hitTestCosmeticMonsterCard(mouseLogicalPos);
                        if (mIdx >= 0) {
                            bool ok = saveManager.buyMonsterSkin(mIdx, cosmeticStatusMsg);
                            if (ok && !config.smokeTest) saveManager.save();
                            audioManager.playSfx(ok ? "buy" : "hit");
                        }
                    }
                } else if (state == GameState::SHOP) {
                    int itemIdx = uiManager.hitTestShopItemCard(mouseLogicalPos);
                    int clutchIdx = uiManager.hitTestClutchItemCard(mouseLogicalPos);
                    if (uiManager.hitTestSellModeButton(mouseLogicalPos)) {
                        shopSellMode = !shopSellMode;
                        shopStatusMsg = shopSellMode ? "已進入賣裝模式：點擊 1~5 賣出舊裝備" : "已切回購買模式";
                        audioManager.playSfx("buy");
                    } else if (itemIdx >= 0) {
                        buyOrSellShopItem(itemIdx);
                    } else if (clutchIdx >= 0) {
                        buyClutchItem(clutchIdx);
                    } else if (uiManager.hitTestSellClutchButton(mouseLogicalPos)) {
                        sellClutchItem();
                    } else if (uiManager.hitTestShopContinueButton(mouseLogicalPos)) {
                        closeShop();
                    }
                } else if (state == GameState::CHAPTER_CLEAR) {
                    if (uiManager.hitTestNextChapterButton(mouseLogicalPos)) {
                        advanceToNextChapter();
                    }
                } else if (state == GameState::PLAYING) {
                    mouseLeftDown = true;
                    fireSingleShot();
                }
            } else if (event.button.button == SDL_BUTTON_RIGHT) {
                if (state == GameState::PLAYING) {
                    triggerCharacterSkill();
                } else if (state == GameState::COOP_PLAYING) {
                    if (coopIsHost) {
                        coopManager.handleHostMouseDown(SDL_BUTTON_RIGHT, mouseLogicalPos, audioManager);
                    } else {
                        clientQueuedInput.actionMask |= NET_ACT_ULT;
                    }
                } else if (state == GameState::DUEL_PLAYING) {
                    if (duelMode == DuelMode::NET_HOST) {
                        duelManager.handleHostMouseDown(SDL_BUTTON_RIGHT, mouseLogicalPos, audioManager);
                    } else if (duelMode == DuelMode::NET_CLIENT) {
                        clientQueuedInput.actionMask |= NET_ACT_ULT;
                    }
                }
            }
        } else if (event.type == SDL_MOUSEBUTTONUP && event.button.button == SDL_BUTTON_LEFT) {
            mouseLeftDown = false;
        } else if (event.type == SDL_MOUSEWHEEL) {
            if (state == GameState::PLAYING) {
                if (event.wheel.y > 0) player.cycleElement(1);
                else if (event.wheel.y < 0) player.cycleElement(-1);
            } else if (state == GameState::COOP_PLAYING) {
                if (coopIsHost) {
                    coopManager.handleHostMouseWheel(event.wheel.y);
                } else {
                    if (event.wheel.y > 0) clientQueuedInput.actionMask |= NET_ACT_CYCLE_NEXT;
                    else if (event.wheel.y < 0) clientQueuedInput.actionMask |= NET_ACT_CYCLE_PREV;
                }
            } else if (state == GameState::DUEL_PLAYING) {
                if (duelMode == DuelMode::NET_HOST) {
                    duelManager.handleHostMouseWheel(event.wheel.y);
                } else if (duelMode == DuelMode::NET_CLIENT) {
                    if (event.wheel.y > 0) clientQueuedInput.actionMask |= NET_ACT_CYCLE_NEXT;
                    else if (event.wheel.y < 0) clientQueuedInput.actionMask |= NET_ACT_CYCLE_PREV;
                }
            }
        } else if (event.type == SDL_KEYDOWN) {
            SDL_Keycode key = event.key.keysym.sym;
            if (key == SDLK_F11 || (key == SDLK_RETURN && (event.key.keysym.mod & KMOD_ALT))) {
                bool isFs = (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN_DESKTOP) != 0;
                SDL_SetWindowFullscreen(window, isFs ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
                continue;
            }
            if (state == GameState::MENU) {
                if (key == SDLK_SPACE || key == SDLK_RETURN) state = GameState::CHAR_SELECT;
                else if (key == SDLK_t) openCosmeticShop(GameState::MENU);
                else if (key == SDLK_c) { enterCoopSelect(true); audioManager.playSfx("buy"); }
                else if (key == SDLK_v) { state = GameState::DUEL_SELECT; audioManager.playSfx("buy"); }
                else if (key == SDLK_h) state = GameState::HOW_TO_PLAY;
                else if (key == SDLK_d) { hardMode = !hardMode; audioManager.playSfx("buy"); }
                else if (key == SDLK_m) { audioManager.toggleMute(); }
                else if (key == SDLK_ESCAPE) running = false;
            } else if (state == GameState::COOP_SELECT) {
                if (key == SDLK_BACKSPACE && !coopIsHost && !netIpInput.empty()) {
                    netIpInput.pop_back();
                } else if (key == SDLK_t) {
                    enterCoopSelect(!coopIsHost);
                    audioManager.playSfx("buy");
                } else if (key == SDLK_a && coopIsHost) {
                    coopP1Char = static_cast<CharacterId>((static_cast<int>(coopP1Char) + CHARACTER_COUNT - 1) % CHARACTER_COUNT);
                    audioManager.playSfx("buy");
                } else if (key == SDLK_d && coopIsHost) {
                    coopP1Char = static_cast<CharacterId>((static_cast<int>(coopP1Char) + 1) % CHARACTER_COUNT);
                    audioManager.playSfx("buy");
                } else if (key == SDLK_LEFT && !coopIsHost) {
                    coopP2Char = static_cast<CharacterId>((static_cast<int>(coopP2Char) + CHARACTER_COUNT - 1) % CHARACTER_COUNT);
                    audioManager.playSfx("buy");
                } else if (key == SDLK_RIGHT && !coopIsHost) {
                    coopP2Char = static_cast<CharacterId>((static_cast<int>(coopP2Char) + 1) % CHARACTER_COUNT);
                    audioManager.playSfx("buy");
                } else if (key == SDLK_SPACE || key == SDLK_RETURN || key == SDLK_KP_ENTER) {
                    if (!coopIsHost) {
                        if (!networkManager.isConnected()) networkManager.connectToHost(netIpInput);
                    } else {
                        startCoopMatch();
                    }
                } else if (key == SDLK_ESCAPE) {
                    SDL_StopTextInput();
                    networkManager.disconnect();
                    state = GameState::MENU;
                }
            } else if (state == GameState::COOP_PLAYING) {
                if (coopManager.isRunEnded()) {
                    if (key == SDLK_r && coopIsHost) {
                        startCoopMatch();
                    } else if (key == SDLK_m || key == SDLK_ESCAPE) {
                        SDL_StopTextInput();
                        networkManager.disconnect();
                        resetGame();
                        state = GameState::MENU;
                        syncBgm();
                    }
                } else if (key == SDLK_ESCAPE) {
                    pausedFromCoop = true;
                    mouseLeftDown = false;
                    state = GameState::PAUSED;
                } else if (key == SDLK_m) {
                    audioManager.toggleMute();
                } else if (coopIsHost) {
                    if (key >= SDLK_5 && key <= SDLK_8) {
                        coopManager.triggerPlayerEmote(0, saveManager.getEquippedEmote(key - SDLK_5), audioManager);
                    } else {
                        coopManager.handleHostKeyDown(key, audioManager);
                    }
                } else {
                    if (key == SDLK_b || key == SDLK_TAB) {
                        coopManager.toggleClientShop();
                    } else if (coopManager.isClientShopOpen()) {
                        if (key >= SDLK_1 && key <= SDLK_8) {
                            clientQueuedInput.shopAction = static_cast<uint8_t>(
                                coopManager.isClientShopSellMode() ? NetShopAction::SELL_STD : NetShopAction::BUY_STD);
                            clientQueuedInput.shopSlot = static_cast<uint8_t>(key - SDLK_1);
                        } else if (key == SDLK_9 || key == SDLK_0 || key == SDLK_MINUS) {
                            clientQueuedInput.shopAction = static_cast<uint8_t>(NetShopAction::BUY_CLUTCH);
                            clientQueuedInput.shopSlot = static_cast<uint8_t>(key == SDLK_9 ? 0 : (key == SDLK_0 ? 1 : 2));
                        } else if (key == SDLK_x) {
                            clientQueuedInput.shopAction = static_cast<uint8_t>(NetShopAction::SELL_CLUTCH);
                        } else if (key == SDLK_c || key == SDLK_s) {
                            coopManager.toggleClientShopSellMode();
                        }
                    } else {
                        if (key == SDLK_1) clientQueuedInput.setElement = static_cast<uint8_t>(ElementType::FIRE);
                        else if (key == SDLK_2) clientQueuedInput.setElement = static_cast<uint8_t>(ElementType::WATER);
                        else if (key == SDLK_3) clientQueuedInput.setElement = static_cast<uint8_t>(ElementType::ELECTRIC);
                        else if (key == SDLK_4) clientQueuedInput.setElement = static_cast<uint8_t>(ElementType::ACID);
                        else if (key >= SDLK_5 && key <= SDLK_8) {
                            int emId = saveManager.getEquippedEmote(key - SDLK_5);
                            clientQueuedInput.emoteId = static_cast<uint8_t>(emId + 1);
                            audioManager.playSfx("buy");
                        }
                        else if (key == SDLK_SPACE || key == SDLK_LSHIFT) clientQueuedInput.actionMask |= NET_ACT_DASH;
                        else if (key == SDLK_e) clientQueuedInput.actionMask |= NET_ACT_ULT;
                        else if (key == SDLK_q) clientQueuedInput.actionMask |= NET_ACT_STASIS;
                    }
                }
            } else if (state == GameState::DUEL_SELECT) {
                if (key == SDLK_BACKSPACE && duelMode == DuelMode::NET_CLIENT && !netIpInput.empty()) {
                    netIpInput.pop_back();
                } else if (key == SDLK_t) {
                    setDuelMode(static_cast<DuelMode>((static_cast<int>(duelMode) + 1) % 4));
                    audioManager.playSfx("buy");
                } else if (key == SDLK_a && duelMode != DuelMode::NET_CLIENT) {
                    duelP1Char = static_cast<CharacterId>((static_cast<int>(duelP1Char) + CHARACTER_COUNT - 1) % CHARACTER_COUNT);
                    audioManager.playSfx("buy");
                } else if (key == SDLK_d && duelMode != DuelMode::NET_CLIENT) {
                    duelP1Char = static_cast<CharacterId>((static_cast<int>(duelP1Char) + 1) % CHARACTER_COUNT);
                    audioManager.playSfx("buy");
                } else if (key == SDLK_LEFT && duelMode != DuelMode::NET_HOST) {
                    duelP2Char = static_cast<CharacterId>((static_cast<int>(duelP2Char) + CHARACTER_COUNT - 1) % CHARACTER_COUNT);
                    audioManager.playSfx("buy");
                } else if (key == SDLK_RIGHT && duelMode != DuelMode::NET_HOST) {
                    duelP2Char = static_cast<CharacterId>((static_cast<int>(duelP2Char) + 1) % CHARACTER_COUNT);
                    audioManager.playSfx("buy");
                } else if (key == SDLK_SPACE || key == SDLK_RETURN || key == SDLK_KP_ENTER) {
                    if (duelMode == DuelMode::NET_CLIENT) {
                        if (!networkManager.isConnected()) networkManager.connectToHost(netIpInput);
                    } else {
                        startDuelMatch();
                    }
                } else if (key == SDLK_ESCAPE) {
                    SDL_StopTextInput();
                    networkManager.disconnect();
                    state = GameState::MENU;
                }
            } else if (state == GameState::DUEL_PLAYING) {
                if (key == SDLK_ESCAPE) {
                    pausedFromDuel = true;
                    mouseLeftDown = false;
                    state = GameState::PAUSED;
                } else if (key == SDLK_m) {
                    audioManager.toggleMute();
                } else if (duelMode == DuelMode::NET_HOST) {
                    duelManager.handleHostKeyDown(key, audioManager);
                } else if (duelMode == DuelMode::NET_CLIENT) {
                    if (key == SDLK_b || key == SDLK_TAB) {
                        duelManager.toggleClientShop();
                    } else if (duelManager.isClientShopOpen()) {
                        if (key >= SDLK_1 && key <= SDLK_8) {
                            clientQueuedInput.shopAction = static_cast<uint8_t>(
                                duelManager.isClientShopSellMode() ? NetShopAction::SELL_STD : NetShopAction::BUY_STD);
                            clientQueuedInput.shopSlot = static_cast<uint8_t>(key - SDLK_1);
                        } else if (key == SDLK_9 || key == SDLK_0 || key == SDLK_MINUS) {
                            clientQueuedInput.shopAction = static_cast<uint8_t>(NetShopAction::BUY_CLUTCH);
                            clientQueuedInput.shopSlot = static_cast<uint8_t>(key == SDLK_9 ? 0 : (key == SDLK_0 ? 1 : 2));
                        } else if (key == SDLK_x) {
                            clientQueuedInput.shopAction = static_cast<uint8_t>(NetShopAction::SELL_CLUTCH);
                        } else if (key == SDLK_c || key == SDLK_s) {
                            duelManager.toggleClientShopSellMode();
                        }
                    } else {
                        if (key == SDLK_1) clientQueuedInput.setElement = static_cast<uint8_t>(ElementType::FIRE);
                        else if (key == SDLK_2) clientQueuedInput.setElement = static_cast<uint8_t>(ElementType::WATER);
                        else if (key == SDLK_3) clientQueuedInput.setElement = static_cast<uint8_t>(ElementType::ELECTRIC);
                        else if (key == SDLK_4) clientQueuedInput.setElement = static_cast<uint8_t>(ElementType::ACID);
                        else if (key == SDLK_SPACE || key == SDLK_LSHIFT) clientQueuedInput.actionMask |= NET_ACT_DASH;
                        else if (key == SDLK_e) clientQueuedInput.actionMask |= NET_ACT_ULT;
                        else if (key == SDLK_q) clientQueuedInput.actionMask |= NET_ACT_STASIS;
                    }
                } else {
                    duelManager.handleKeyDown(key, audioManager);
                }
            } else if (state == GameState::DUEL_OVER) {
                if (key == SDLK_r && duelMode != DuelMode::NET_CLIENT) startDuelMatch();
                else if (key == SDLK_c) {
                    state = GameState::DUEL_SELECT;
                    if (duelMode == DuelMode::NET_CLIENT) SDL_StartTextInput();
                } else if (key == SDLK_m || key == SDLK_ESCAPE) {
                    SDL_StopTextInput();
                    networkManager.disconnect();
                    resetGame();
                    state = GameState::MENU;
                    syncBgm();
                }
            } else if (state == GameState::HOW_TO_PLAY) {
                if (key == SDLK_ESCAPE || key == SDLK_h || key == SDLK_m) state = GameState::MENU;
                else if (key == SDLK_SPACE || key == SDLK_RETURN) state = GameState::CHAR_SELECT;
            } else if (state == GameState::CHAR_SELECT) {
                if (key >= SDLK_1 && key <= SDLK_7) {
                    selectedCharacter = static_cast<CharacterId>(key - SDLK_1);
                    selectedWorldChapter = std::clamp(selectedWorldChapter, 1, saveManager.getMaxUnlockedChapter());
                    state = GameState::WORLD_MAP;
                    audioManager.playSfx("buy");
                } else if (key == SDLK_ESCAPE) {
                    state = GameState::MENU;
                }
            } else if (state == GameState::WORLD_MAP) {
                if (key == SDLK_LEFT || key == SDLK_a) {
                    selectedWorldChapter = std::max(1, selectedWorldChapter - 1);
                    audioManager.playSfx("buy");
                } else if (key == SDLK_RIGHT || key == SDLK_d) {
                    selectedWorldChapter = std::min(WaveManager::MAX_CHAPTERS, selectedWorldChapter + 1);
                    audioManager.playSfx("buy");
                } else if (key == SDLK_UP || key == SDLK_w) {
                    if (selectedWorldChapter > 5) selectedWorldChapter -= 5;
                    audioManager.playSfx("buy");
                } else if (key == SDLK_DOWN || key == SDLK_s) {
                    if (selectedWorldChapter <= 5) selectedWorldChapter += 5;
                    audioManager.playSfx("buy");
                } else if (key == SDLK_c) {
                    state = GameState::CHAR_SELECT;
                } else if (key == SDLK_SPACE || key == SDLK_RETURN) {
                    if (saveManager.isChapterUnlocked(selectedWorldChapter)) {
                        startNewRun(selectedCharacter, selectedWorldChapter);
                    } else {
                        audioManager.playSfx("hit");
                    }
                } else if (key == SDLK_ESCAPE) {
                    state = GameState::MENU;
                }
            } else if (state == GameState::PLAYING) {
                switch (key) {
                    case SDLK_ESCAPE: state = GameState::PAUSED; mouseLeftDown = false; break;
                    case SDLK_1: player.setElement(ElementType::FIRE); break;
                    case SDLK_2: player.setElement(ElementType::WATER); break;
                    case SDLK_3: player.setElement(ElementType::ELECTRIC); break;
                    case SDLK_4: player.setElement(ElementType::ACID); break;
                    case SDLK_5:
                    case SDLK_6:
                    case SDLK_7:
                    case SDLK_8:
                        player.triggerEmote(saveManager.getEquippedEmote(static_cast<int>(key - SDLK_5)));
                        audioManager.playSfx("buy");
                        break;
                    case SDLK_SPACE:
                    case SDLK_LSHIFT:
                        if (player.tryDash()) {
                            audioManager.playSfx("dash");
                            particles.spawnAfterimage(player.getPos(), player.getRadius(), player.getProfile().accentColor, 0.24f);
                        }
                        break;
                    case SDLK_e:
                        triggerCharacterSkill();
                        break;
                    case SDLK_q:
                        tryActivateStasis();
                        break;
                    case SDLK_b:
                        openShop(false);
                        break;
                    case SDLK_m:
                        audioManager.toggleMute();
                        break;
                    default: break;
                }
            } else if (state == GameState::CHAPTER_CLEAR) {
                if (key == SDLK_SPACE || key == SDLK_RETURN) {
                    advanceToNextChapter();
                }
            } else if (state == GameState::PAUSED) {
                if (pausedFromCoop) {
                    if (key == SDLK_ESCAPE) { pausedFromCoop = false; state = GameState::COOP_PLAYING; }
                    else if (key == SDLK_r && coopIsHost) startCoopMatch();
                    else if (key == SDLK_m) { pausedFromCoop = false; networkManager.disconnect(); resetGame(); state = GameState::MENU; syncBgm(); }
                } else if (pausedFromDuel) {
                    if (key == SDLK_ESCAPE) { pausedFromDuel = false; state = GameState::DUEL_PLAYING; }
                    else if (key == SDLK_r) startDuelMatch();
                    else if (key == SDLK_c) { pausedFromDuel = false; state = GameState::DUEL_SELECT; audioManager.stopBgm(); }
                    else if (key == SDLK_m) { pausedFromDuel = false; resetGame(); state = GameState::MENU; syncBgm(); }
                } else {
                    if (key == SDLK_ESCAPE) state = GameState::PLAYING;
                    else if (key == SDLK_r) startNewRun(selectedCharacter, waveManager.getCurrentChapter());
                    else if (key == SDLK_c) state = GameState::WORLD_MAP;
                    else if (key == SDLK_m) { resetGame(); state = GameState::MENU; syncBgm(); }
                }
            } else if (state == GameState::SHOP) {
                if (key >= SDLK_1 && key <= SDLK_8) {
                    buyOrSellShopItem(static_cast<int>(key - SDLK_1));
                } else if (key == SDLK_z) {
                    buyClutchItem(0);
                } else if (key == SDLK_c) {
                    buyClutchItem(1);
                } else if (key == SDLK_v) {
                    buyClutchItem(2);
                } else if (key == SDLK_s) {
                    shopSellMode = !shopSellMode;
                    shopStatusMsg = shopSellMode ? "已進入賣裝模式：按 1~7 賣出舊裝備" : "已切回購買模式";
                    audioManager.playSfx("buy");
                } else if (key == SDLK_x) {
                    sellClutchItem();
                } else if (key == SDLK_q && !shopBetweenWaves) {
                    tryActivateStasis();
                } else if (key == SDLK_SPACE || key == SDLK_RETURN) {
                    closeShop();
                } else if ((key == SDLK_b || key == SDLK_ESCAPE) && !shopBetweenWaves) {
                    closeShop();
                }
            } else if (state == GameState::GAME_OVER || state == GameState::VICTORY) {
                if (key == SDLK_r) startNewRun(selectedCharacter, waveManager.getCurrentChapter());
                else if (key == SDLK_c) state = GameState::WORLD_MAP;
                else if (key == SDLK_m) { resetGame(); state = GameState::MENU; }
                else if (key == SDLK_ESCAPE) running = false;
            }
        }
    }

    bool liveCombat = (state == GameState::PLAYING) || (state == GameState::SHOP && !shopBetweenWaves);
    if (!config.smokeTest && liveCombat) {
        const Uint8* keys = SDL_GetKeyboardState(nullptr);
        Vec2 move{0.0f, 0.0f};
        if (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP])    move.y -= 1.0f;
        if (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN])  move.y += 1.0f;
        if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT])  move.x -= 1.0f;
        if (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT]) move.x += 1.0f;
        player.setMoveInput(move);
        player.setAimTarget(mouseLogicalPos);
    }
}

void GameEngine::update(float dt) {
    elapsedTime += dt;

    if (state == GameState::MENU || state == GameState::HOW_TO_PLAY ||
        state == GameState::CHAR_SELECT || state == GameState::WORLD_MAP) {
        reactor.update(dt);
        particles.update(dt);
        return;
    }

    if (state == GameState::COOP_SELECT) {
        reactor.update(dt);
        particles.update(dt);
        CharacterId myChar = coopIsHost ? coopP1Char : coopP2Char;
        networkManager.poll(dt, myChar, false, netMatchSeq, true, hardMode);
        if (coopIsHost && networkManager.isConnected()) {
            coopP2Char = networkManager.getLobbyState().clientChar;
        } else if (!coopIsHost && networkManager.isConnected()) {
            coopP1Char = networkManager.getLobbyState().hostChar;
            hardMode = networkManager.getLobbyState().hardMode;
            if (networkManager.getLobbyState().matchStarted &&
                networkManager.getLobbyState().matchSeq != netMatchSeq) {
                netMatchSeq = networkManager.getLobbyState().matchSeq;
                startCoopMatch();
            }
        }
        return;
    }

    if (state == GameState::COOP_PLAYING) {
        const Uint8* keys = config.smokeTest ? nullptr : SDL_GetKeyboardState(nullptr);
        if (coopIsHost) {
            networkManager.poll(dt, coopP1Char, true, netMatchSeq, true, hardMode);
            NetInputPacket inPkt{};
            if (networkManager.consumeLatestInput(inPkt)) {
                coopManager.applyRemoteP2Input(inPkt, audioManager);
            }
            coopManager.updateHost(dt, keys, mouseLogicalPos, autoFireMode && mouseLeftDown, audioManager);
            NetCoopSnapshot snap{};
            coopManager.buildSnapshot(snap);
            networkManager.sendCoopSnapshot(snap);
            if (networkManager.hasTimedOut()) {
                state = GameState::COOP_SELECT;
                syncBgm();
                return;
            }
        } else {
            NetInputPacket pkt = clientQueuedInput;
            pkt.seq = ++clientInputSeq;
            pkt.moveX = 0.0f;
            pkt.moveY = 0.0f;
            if (keys) {
                if (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP])    pkt.moveY -= 1.0f;
                if (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN])  pkt.moveY += 1.0f;
                if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT])  pkt.moveX -= 1.0f;
                if (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT]) pkt.moveX += 1.0f;
            }
            pkt.aimX = mouseLogicalPos.x;
            pkt.aimY = mouseLogicalPos.y;
            if (autoFireMode && mouseLeftDown) pkt.actionMask |= NET_ACT_SHOOT;
            pkt.selectedChar = static_cast<uint8_t>(coopP2Char);
            networkManager.sendClientInput(pkt);
            clientQueuedInput = NetInputPacket{};

            networkManager.poll(dt, coopP2Char, true, netMatchSeq, true, hardMode);
            NetCoopSnapshot snap{};
            if (networkManager.consumeLatestCoopSnapshot(snap)) {
                coopManager.applySnapshot(snap, audioManager);
            }
            coopManager.updateClientVisuals(dt, mouseLogicalPos);
            if (networkManager.hasTimedOut()) {
                state = GameState::COOP_SELECT;
                SDL_StartTextInput();
                syncBgm();
                return;
            }
        }
        syncBgm();
        return;
    }

    if (state == GameState::DUEL_SELECT) {
        reactor.update(dt);
        particles.update(dt);
        if (duelMode == DuelMode::NET_HOST || duelMode == DuelMode::NET_CLIENT) {
            CharacterId myChar = (duelMode == DuelMode::NET_HOST) ? duelP1Char : duelP2Char;
            networkManager.poll(dt, myChar, false, netMatchSeq);
            if (duelMode == DuelMode::NET_HOST && networkManager.isConnected()) {
                duelP2Char = networkManager.getLobbyState().clientChar;
            } else if (duelMode == DuelMode::NET_CLIENT && networkManager.isConnected()) {
                duelP1Char = networkManager.getLobbyState().hostChar;
                if (networkManager.getLobbyState().matchStarted &&
                    networkManager.getLobbyState().matchSeq != netMatchSeq) {
                    netMatchSeq = networkManager.getLobbyState().matchSeq;
                    startDuelMatch();
                }
            }
        }
        return;
    }

    if (state == GameState::DUEL_PLAYING) {
        const Uint8* keys = config.smokeTest ? nullptr : SDL_GetKeyboardState(nullptr);
        if (duelMode == DuelMode::NET_HOST) {
            networkManager.poll(dt, duelP1Char, true, netMatchSeq);
            NetInputPacket inPkt{};
            if (networkManager.consumeLatestInput(inPkt)) {
                duelManager.applyRemoteP2Input(inPkt, audioManager);
            }
            duelManager.updateHost(dt, keys, mouseLogicalPos, autoFireMode && mouseLeftDown, audioManager);
            NetDuelSnapshot snap{};
            duelManager.buildSnapshot(snap);
            networkManager.sendSnapshot(snap);
            if (networkManager.hasTimedOut()) {
                state = GameState::DUEL_SELECT;
                syncBgm();
                return;
            }
        } else if (duelMode == DuelMode::NET_CLIENT) {
            NetInputPacket pkt = clientQueuedInput;
            pkt.seq = ++clientInputSeq;
            pkt.moveX = 0.0f;
            pkt.moveY = 0.0f;
            if (keys) {
                if (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP])    pkt.moveY -= 1.0f;
                if (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN])  pkt.moveY += 1.0f;
                if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT])  pkt.moveX -= 1.0f;
                if (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT]) pkt.moveX += 1.0f;
            }
            pkt.aimX = mouseLogicalPos.x;
            pkt.aimY = mouseLogicalPos.y;
            if (autoFireMode && mouseLeftDown) pkt.actionMask |= NET_ACT_SHOOT;
            pkt.selectedChar = static_cast<uint8_t>(duelP2Char);
            networkManager.sendClientInput(pkt);
            clientQueuedInput = NetInputPacket{};

            networkManager.poll(dt, duelP2Char, true, netMatchSeq);
            NetDuelSnapshot snap{};
            if (networkManager.consumeLatestSnapshot(snap)) {
                duelManager.applySnapshot(snap, audioManager);
            }
            duelManager.updateClientVisuals(dt, mouseLogicalPos);
            if (networkManager.hasTimedOut()) {
                state = GameState::DUEL_SELECT;
                SDL_StartTextInput();
                syncBgm();
                return;
            }
        } else {
            duelManager.update(dt, keys, audioManager);
        }

        if (duelManager.isMatchOver()) {
            state = GameState::DUEL_OVER;
            syncBgm();
        } else {
            syncBgm();
        }
        return;
    }

    if (state == GameState::DUEL_OVER) {
        return;
    }

    // Mid-combat shop does NOT pause the game (live MOBA gear-swapping!)
    bool liveCombat = (state == GameState::PLAYING) || (state == GameState::SHOP && !shopBetweenWaves);
    if (!liveCombat) return;

    shopManager.updateCooldowns(dt);

    if (ultCutIn.active) {
        ultCutIn.timer -= dt;
        if (ultCutIn.timer <= 0.0f) {
            ultCutIn.active = false;
            ultCutIn.timer = 0.0f;
        }
    }

    if (hitStopTimer > 0.0f) {
        hitStopTimer = std::max(0.0f, hitStopTimer - dt);
        return;
    }

    if (shakeTimer > 0.0f) {
        shakeTimer = std::max(0.0f, shakeTimer - dt);
        if (shakeTimer <= 0.0f) shakeIntensity = 0.0f;
    }

    reactor.update(dt);
    player.update(dt);
    particles.update(dt);

    // Handle Revive Armor completion shockwave!
    if (player.consumeJustFinishedRevive()) {
        audioManager.playSfx("wave");
        particles.spawnShockwave(player.getPos(), 200.0f, {255, 220, 75, 255}, Constants::COLOR_ACID, 0.42f);
        particles.spawnFloatingText(player.getPos() + Vec2{0.0f, -26.0f}, "復活完成！", {255, 225, 85, 255}, 2, 1.0f);
        for (auto& e : enemies) {
            if (!e || !e->isAlive()) continue;
            if (Vec2::distSq(player.getPos(), e->getPos()) <= 210.0f * 210.0f) {
                Vec2 dir = (e->getPos() - player.getPos()).normalized();
                if (dir.lengthSq() < 1e-4f) dir = {1.0f, 0.0f};
                e->applyKnockback(dir * 360.0f);
            }
        }
    }

    // Spawn red telegraphed Ground Hazard Zones ONLY in Hard Mode!
    if (hardMode) {
        hazardSpawnTimer -= dt;
        if (hazardSpawnTimer <= 0.0f) {
            int ch = waveManager.getCurrentChapter();
            hazardSpawnTimer = (ch == 1) ? 4.4f : (ch == 2 ? 3.6f : 3.0f);
            particles.spawnHazardZone(player.getPos(), 62.0f, 1.25f, 24.0f + ch * 4.0f);
        }
    }

    // Resolve detonating hazard zones
    for (auto& hz : particles.getHazardZones()) {
        if (!hz.detonated && hz.timer <= 0.0f) {
            hz.detonated = true;
            particles.spawnShockwave(hz.center, hz.radius, Constants::COLOR_DANGER, Constants::COLOR_ELECTRIC, 0.28f);
            particles.spawnBurst(hz.center, 12, Constants::COLOR_DANGER, 70.0f, 200.0f, 0.18f, 0.38f, 3.8f);
            audioManager.playSfx("combust");
            float rSum = hz.radius + player.getRadius() * 0.6f;
            if (Vec2::distSq(player.getPos(), hz.center) <= rSum * rSum) {
                applyPlayerDamage(hz.damage);
            }
        }
    }

    if (player.isDashing()) {
        afterimageSpawnTimer -= dt;
        if (afterimageSpawnTimer <= 0.0f) {
            afterimageSpawnTimer = 0.035f;
            particles.spawnAfterimage(player.getPos(), player.getRadius(), player.getProfile().accentColor, 0.22f);
        }
    } else {
        afterimageSpawnTimer = 0.0f;
    }

    // Continuous shooting ONLY when Auto-Fire Mode is enabled in Main Menu settings!
    if (autoFireMode && mouseLeftDown && state == GameState::PLAYING) {
        fireSingleShot();
    }

    const size_t beforeSpawn = pendingEnemies.size();
    WaveSpawnContext spawnCtx{
        [this](std::unique_ptr<Enemy> minion) {
            pendingEnemies.push_back(std::move(minion));
            ++enemiesSpawned;
        },
        [this](std::unique_ptr<Projectile> enemyProj) {
            pendingProjectiles.push_back(std::move(enemyProj));
        },
        [this](Vec2 center, float radius, float chargeTime, float damage) {
            particles.spawnHazardZone(center, radius, chargeTime, damage);
        },
        [this](Vec2 center, float radius, float healAmount) {
            int healedCount = 0;
            for (auto& ally : enemies) {
                if (!ally || !ally->isAlive()) continue;
                float r = radius + ally->getRadius();
                if (Vec2::distSq(center, ally->getPos()) <= r * r && ally->getHp() < ally->getMaxHp()) {
                    ally->heal(ally->isBoss() ? (healAmount * 1.6f) : healAmount);
                    ++healedCount;
                }
            }
            if (healedCount > 0) {
                particles.spawnShockwave(center, radius * 0.55f, Constants::COLOR_ACID, Constants::COLOR_WHITE, 0.30f);
                particles.spawnFloatingText(center + Vec2{0.0f, -18.0f},
                                            "群體治療 +" + std::to_string(static_cast<int>(std::round(healAmount))),
                                            Constants::COLOR_ACID, 1, 0.75f);
            }
        },
        [this]() {
            return player.getPos();
        },
        [this]() {
            waveManager.notifyBossBurst(6.0f);
            audioManager.playSfx("combust");
            addScreenShake(8.0f, 0.30f);
            particles.spawnFloatingText(reactor.getPos() + Vec2{0.0f, -72.0f},
                                        "魔王爆裂！四散小史萊姆回包襲來！",
                                        Constants::COLOR_ELECTRIC, 2, 1.35f);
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
            Vec2 toCenter = center - player.getPos();
            float d = toCenter.length();
            if (d > 18.0f && d <= radius) {
                player.teleportClamped(player.getPos() + (toCenter * (1.0f / d)) * pullForce);
            }
        },
        [this](Vec2 lp1, Vec2 lp2, float damage) {
            particles.spawnLaserBeam(lp1, lp2, Constants::COLOR_DANGER, 0.35f);
            audioManager.playSfx("electro");
            addScreenShake(5.5f, 0.20f);
            Vec2 seg = lp2 - lp1;
            float segLenSq = std::max(1.0f, seg.lengthSq());
            float t = std::clamp(((player.getPos().x - lp1.x) * seg.x + (player.getPos().y - lp1.y) * seg.y) / segLenSq, 0.0f, 1.0f);
            Vec2 closest{lp1.x + seg.x * t, lp1.y + seg.y * t};
            if (Vec2::dist(player.getPos(), closest) <= 22.0f) {
                applyPlayerDamage(damage);
            }
        }
    };
    waveManager.update(dt, enemies, pendingEnemies, spawnCtx);
    enemiesSpawned += static_cast<int>(pendingEnemies.size() - beforeSpawn);

    for (auto& proj : projectiles) {
        if (!proj || !proj->isAlive()) continue;
        proj->update(dt);

        if (proj->isEnemyProjectile() && proj->isAlive()) {
            // Check enemy projectile vs ReactorCore
            float hitDist = proj->getRadius() + reactor.getRadius();
            if (Vec2::distSq(proj->getPos(), reactor.getPos()) <= hitDist * hitDist) {
                applyReactorDamage(proj->getDamage());
                particles.spawnBurst(proj->getPos(), 8, Constants::COLOR_DANGER, 50.0f, 150.0f, 0.18f, 0.35f, 3.5f);
                proj->kill();
            } else {
                // Check enemy projectile vs Player!
                float pHitDist = proj->getRadius() + player.getRadius();
                if (Vec2::distSq(proj->getPos(), player.getPos()) <= pHitDist * pHitDist) {
                    applyPlayerDamage(proj->getDamage() * 1.4f);
                    proj->kill();
                }
            }
        }
    }

    reactionSystem.update(dt, enemies, particles);

    for (auto& enemy : enemies) {
        if (!enemy || !enemy->isAlive()) continue;
        enemy->update(dt);
        if (!enemy->isAlive()) continue;

        if (enemy->isBoss()) {
            if (auto* boss = dynamic_cast<BossSlime*>(enemy.get())) {
                if (boss->consumeEnrageEvent()) {
                    audioManager.playSfx("ult");
                    addScreenShake(8.0f, 0.28f);
                    particles.spawnShockwave(boss->getPos(), 210.0f, Constants::COLOR_DANGER, Constants::COLOR_ELECTRIC, 0.45f);
                    particles.spawnFloatingText(boss->getPos() + Vec2{0.0f, -56.0f},
                                                "魔王狂暴！減傷護盾＋四角精英增援！",
                                                Constants::COLOR_ELECTRIC, 2, 1.35f);
                }
            }
        }

        // Enemy vs ReactorCore
        float hitDist = enemy->getRadius() + reactor.getRadius();
        if (Vec2::distSq(enemy->getPos(), reactor.getPos()) <= hitDist * hitDist) {
            if (enemy->isBoss()) {
                applyReactorDamage(enemy->getContactDamage() * 0.65f);
                Vec2 away = (enemy->getPos() - reactor.getPos()).normalized();
                if (away.lengthSq() < 1e-4f) away = {0.0f, -1.0f};
                enemy->applyKnockback(away * 340.0f);
                particles.spawnBurst(reactor.getPos(), 14, Constants::COLOR_DANGER, 80.0f, 220.0f, 0.20f, 0.42f, 4.2f);
            } else {
                applyReactorDamage(enemy->getContactDamage());
                particles.spawnBurst(enemy->getPos(), 10, Constants::COLOR_DANGER, 60.0f, 180.0f, 0.20f, 0.40f, 4.0f);
                enemy->kill();
                continue;
            }
        }

        // Enemy vs Player (contact damages player & knocks enemy away)
        float pHit = enemy->getRadius() + player.getRadius() - 3.0f;
        if (Vec2::distSq(enemy->getPos(), player.getPos()) <= pHit * pHit) {
            applyPlayerDamage(enemy->getContactDamage() * 0.9f);
            Vec2 push = (enemy->getPos() - player.getPos()).normalized();
            if (push.lengthSq() < 1e-4f) push = {1.0f, 0.0f};
            enemy->applyKnockback(push * 210.0f);
        }
    }

    reactionSystem.processCollisions(
        projectiles, enemies, particles,
        player.getDamageMult(), player.getReactionRadiusMult(), player.getExtraChainJumps(),
        score,
        [this](ReactionType r) {
            switch (r) {
                case ReactionType::ELECTRO_CHARGE: audioManager.playSfx("electro"); addScreenShake(3.0f, 0.12f); break;
                case ReactionType::COMBUSTION:     audioManager.playSfx("combust"); addScreenShake(7.5f, 0.22f); break;
                case ReactionType::STEAM_BLAST:    audioManager.playSfx("steam");   addScreenShake(3.5f, 0.14f); break;
                case ReactionType::OVERLOAD:       audioManager.playSfx("electro"); addScreenShake(6.0f, 0.18f); break;
                case ReactionType::CORROSION:      audioManager.playSfx("steam");   break;
                case ReactionType::ELECTROLYSIS:   audioManager.playSfx("combust"); addScreenShake(4.5f, 0.15f); break;
                case ReactionType::NONE:
                default: break;
            }
        },
        [this](int goldAmount, Vec2 /*pos*/) {
            shopManager.addGold(goldAmount);
            audioManager.playSfx("coin");
        }
    );

    for (const auto& enemy : enemies) {
        if (enemy && !enemy->isAlive() && enemy->getHp() <= 0.0f) {
            if (enemy->isRift()) {
                audioManager.playSfx("ult");
                addScreenShake(5.5f, 0.22f);
                particles.spawnShockwave(enemy->getPos(), 220.0f, {180, 90, 255, 255}, Constants::COLOR_REACTOR, 0.40f);
                particles.spawnFloatingText(enemy->getPos() + Vec2{0.0f, -24.0f},
                                            "虛空黑洞摧毀！震退周圍！", {215, 145, 255, 255}, 2, 1.1f);
                for (auto& other : enemies) {
                    if (!other || !other->isAlive() || other->isRift()) continue;
                    if (Vec2::distSq(enemy->getPos(), other->getPos()) <= 230.0f * 230.0f) {
                        Vec2 push = (other->getPos() - enemy->getPos()).normalized();
                        if (push.lengthSq() < 1e-4f) push = {1.0f, 0.0f};
                        other->applyKnockback(push * 380.0f);
                    }
                }
            }
            trySpawnPowerUp(enemy->getPos());
        }
    }

    for (auto& pu : powerUps) {
        if (!pu || !pu->isAlive()) continue;
        pu->update(dt);
        if (!pu->isAlive()) continue;
        float pickupDist = player.getRadius() + pu->getRadius() + 4.0f;
        if (Vec2::distSq(player.getPos(), pu->getPos()) <= pickupDist * pickupDist) {
            collectPowerUp(*pu);
        }
    }

    flushPendingAndCleanup();

    if (reactor.isDestroyed()) {
        checkAndRecordHighScore();
        audioManager.stopBgm();
        audioManager.playSfx("gameover");
        state = GameState::GAME_OVER;
        mouseLeftDown = false;
        return;
    }

    if (waveManager.isWaveComplete(enemies)) {
        mouseLeftDown = false;
        if (waveManager.getCurrentWave() >= WaveManager::MAX_WAVES) {
            audioManager.playSfx("victory");
            if (waveManager.isFinalSubStage()) {
                // Cleared 5-5 of this World Chapter -> Award Stars + Permanent Star Coins & return to World Map!
                audioManager.stopBgm();
                checkAndRecordHighScore();
                float hpRatio = reactor.getHp() / std::max(1.0f, reactor.getMaxHp());
                lastChapterReward = saveManager.recordChapterClear(waveManager.getCurrentChapter(), hpRatio, score);
                if (!config.smokeTest) {
                    saveManager.save();
                }
                state = GameState::CHAPTER_CLEAR;
            } else {
                // Cleared 1-5 / 2-5 / 3-5 / 4-5 -> Keep combat gear, heal Reactor, pause in Shop before next sub-stage (2-1..5-1)!
                int curSub = waveManager.getCurrentSubStage();
                int subBonus = 45 + 15 * curSub;
                shopManager.addGold(subBonus);
                reactor.heal(reactor.getMaxHp());
                player.heal(player.getMaxHp());
                projectiles.clear();
                pendingProjectiles.clear();
                enemies.clear();
                pendingEnemies.clear();
                particles.clear();
                shopBetweenWaves = true;
                shopSellMode = false;
                mouseLeftDown = false;
                state = GameState::SHOP;
                shopStatusMsg = "完成 " + std::to_string(curSub) + "-5！獎金 +" +
                                std::to_string(subBonus) + "G，整裝後進入 " + std::to_string(curSub + 1) + "-1！";
            }
        } else {
            audioManager.playSfx("wave");
            openShop(true);
        }
    }
}

void GameEngine::flushPendingAndCleanup() {
    if (!pendingProjectiles.empty()) {
        for (auto& p : pendingProjectiles) projectiles.push_back(std::move(p));
        pendingProjectiles.clear();
    }
    if (!pendingEnemies.empty()) {
        for (auto& e : pendingEnemies) enemies.push_back(std::move(e));
        pendingEnemies.clear();
    }
    if (!pendingPowerUps.empty()) {
        for (auto& pu : pendingPowerUps) powerUps.push_back(std::move(pu));
        pendingPowerUps.clear();
    }

    projectiles.erase(
        std::remove_if(projectiles.begin(), projectiles.end(),
                       [](const std::unique_ptr<Projectile>& p) { return !p || !p->isAlive(); }),
        projectiles.end());
    enemies.erase(
        std::remove_if(enemies.begin(), enemies.end(),
                       [](const std::unique_ptr<Enemy>& e) { return !e || !e->isAlive(); }),
        enemies.end());
    powerUps.erase(
        std::remove_if(powerUps.begin(), powerUps.end(),
                       [](const std::unique_ptr<PowerUp>& pu) { return !pu || !pu->isAlive(); }),
        powerUps.end());
}

void GameEngine::render() {
    SDL_SetRenderDrawColor(renderer,
        Constants::COLOR_BG.r,
        Constants::COLOR_BG.g,
        Constants::COLOR_BG.b,
        Constants::COLOR_BG.a);
    SDL_RenderClear(renderer);

    if (state == GameState::COOP_SELECT) {
        uiManager.renderCoopSelectScreen(
            renderer, textureManager, coopP1Char, coopP2Char, coopIsHost, hardMode,
            netIpInput, networkManager.isConnected(), networkManager.getStatusText(),
            networkManager.getDiscoveredRooms(), mouseLogicalPos, elapsedTime);
        SDL_RenderPresent(renderer);
        return;
    }

    if (state == GameState::COOP_PLAYING || (state == GameState::PAUSED && pausedFromCoop)) {
        coopManager.render(renderer, textureManager, uiManager, mouseLogicalPos, audioManager.isMuted());
        if (state == GameState::PAUSED) {
            uiManager.renderPauseOverlay(renderer);
        }
        SDL_RenderPresent(renderer);
        return;
    }

    if (state == GameState::DUEL_SELECT) {
        uiManager.renderDuelSelectScreen(
            renderer, textureManager, duelP1Char, duelP2Char, duelMode,
            netIpInput, networkManager.isConnected(), networkManager.getStatusText(),
            networkManager.getDiscoveredRooms(), mouseLogicalPos, elapsedTime);
        SDL_RenderPresent(renderer);
        return;
    }

    if (state == GameState::DUEL_PLAYING || state == GameState::DUEL_OVER ||
        (state == GameState::PAUSED && pausedFromDuel)) {
        if (SDL_Texture* arenaBg = textureManager.get("arena_bg")) {
            SDL_RenderCopy(renderer, arenaBg, nullptr, nullptr);
        } else {
            RenderUtils::drawBackgroundGrid(renderer, Constants::SCREEN_WIDTH, Constants::SCREEN_HEIGHT);
        }
        duelManager.render(renderer, textureManager, uiManager, mouseLogicalPos, audioManager.isMuted());
        if (state == GameState::PAUSED) {
            uiManager.renderPauseOverlay(renderer);
        } else if (state == GameState::DUEL_OVER) {
            uiManager.renderDuelEndScreen(
                renderer, textureManager,
                duelManager.getWinner() == TeamSide::BLUE,
                duelManager.isP2Ai(),
                duelManager.getP1().hero.getProfile().id,
                duelManager.getP2().hero.getProfile().id,
                duelManager.getP1().kills,
                duelManager.getP2().kills,
                duelManager.getP1().minionKills,
                duelManager.getP2().minionKills,
                duelManager.getMatchTime());
        }
        SDL_RenderPresent(renderer);
        return;
    }

    if (shakeTimer > 0.0f && state == GameState::PLAYING) {
        int ox = static_cast<int>(std::sin(elapsedTime * 73.0f) * shakeIntensity);
        int oy = static_cast<int>(std::cos(elapsedTime * 89.0f) * shakeIntensity);
        SDL_Rect vp{ox, oy, Constants::SCREEN_WIDTH, Constants::SCREEN_HEIGHT};
        SDL_RenderSetViewport(renderer, &vp);
    }

    // Render illustrated magical meadow arena background + Chapter atmosphere tint
    if (SDL_Texture* arenaBg = textureManager.get("arena_bg")) {
        SDL_RenderCopy(renderer, arenaBg, nullptr, nullptr);
    } else {
        RenderUtils::drawBackgroundGrid(renderer, Constants::SCREEN_WIDTH, Constants::SCREEN_HEIGHT);
    }
    ChapterConfig chap = WaveManager::getChapterConfig(waveManager.getCurrentChapter());
    if (chap.atmosphereTint.a > 0) {
        SDL_SetRenderDrawColor(renderer, chap.atmosphereTint.r, chap.atmosphereTint.g,
                               chap.atmosphereTint.b, chap.atmosphereTint.a);
        SDL_Rect full{0, 0, Constants::SCREEN_WIDTH, Constants::SCREEN_HEIGHT};
        SDL_RenderFillRect(renderer, &full);
    }

    particles.renderGroundEffects(renderer);
    reactor.render(renderer);

    Enemy::setMonsterSkinConfig(&textureManager, saveManager.getEnabledMonsterSkinsMask());
    for (const auto& enemy : enemies) {
        if (enemy && enemy->isAlive()) {
            if (!enemy->renderMonsterSkinOverride(renderer)) {
                enemy->render(renderer);
            }
        }
    }
    for (const auto& proj : projectiles) {
        if (proj && proj->isAlive()) proj->renderWithTexture(renderer, textureManager);
    }
    for (const auto& pu : powerUps) {
        if (pu && pu->isAlive()) pu->render(renderer);
    }
    if (state != GameState::MENU && state != GameState::HOW_TO_PLAY &&
        state != GameState::CHAR_SELECT && state != GameState::WORLD_MAP &&
        state != GameState::COSMETIC_SHOP) {
        player.renderWithSprite(renderer, textureManager, mouseLogicalPos);
        uiManager.renderEmoteBubble(renderer, textureManager, player.getPos(), player.getEmoteBubble());
    }
    particles.renderOverlayEffects(renderer);
    uiManager.renderFloatingTexts(renderer, particles);

    SDL_RenderSetViewport(renderer, nullptr);

    if (state == GameState::MENU) {
        uiManager.renderMenu(renderer, textureManager, saveManager, mouseLogicalPos, highScore, hardMode, autoFireMode, audioManager.isMuted(), elapsedTime);
    } else if (state == GameState::HOW_TO_PLAY) {
        uiManager.renderHowToPlay(renderer, textureManager, mouseLogicalPos, elapsedTime);
    } else if (state == GameState::CHAR_SELECT) {
        uiManager.renderCharacterSelect(renderer, textureManager, saveManager, mouseLogicalPos, elapsedTime);
    } else if (state == GameState::WORLD_MAP) {
        uiManager.renderWorldMap(renderer, textureManager, saveManager, selectedCharacter,
                                 selectedWorldChapter, hardMode, mouseLogicalPos, elapsedTime);
    } else if (state == GameState::COSMETIC_SHOP) {
        uiManager.renderCosmeticShop(renderer, textureManager, saveManager,
                                     cosmeticTab, cosmeticSkinChar, cosmeticEmoteSlot,
                                     cosmeticStatusMsg, mouseLogicalPos, elapsedTime);
    } else {
        uiManager.renderEdgeWarnings(renderer, enemies, elapsedTime);
        uiManager.renderHUD(renderer, reactor, player, waveManager, reactionSystem, shopManager, enemies, textureManager,
                            score, highScore, audioManager.isMuted(), hardMode);
        if (state == GameState::PLAYING && ultCutIn.active) {
            uiManager.renderUltCutIn(renderer, ultCutIn, textureManager);
        } else if (state == GameState::SHOP) {
            uiManager.renderShopScreen(renderer, shopManager, player, reactor, textureManager,
                                       waveManager.getCurrentWave(), shopBetweenWaves, shopSellMode, shopStatusMsg, mouseLogicalPos);
        } else if (state == GameState::CHAPTER_CLEAR) {
            uiManager.renderChapterClearScreen(renderer, textureManager, player,
                                               waveManager.getCurrentChapter(), lastChapterReward,
                                               score, saveManager.getStarCoins(), mouseLogicalPos);
        } else if (state == GameState::PAUSED) {
            uiManager.renderPauseOverlay(renderer);
        } else if (state == GameState::GAME_OVER) {
            uiManager.renderEndScreen(renderer, false, score, highScore, isNewRecord,
                                      waveManager.getCurrentChapter(), waveManager.getCurrentWave(),
                                      reactionSystem.getMaxCombo(), reactionSystem.getStats());
        } else if (state == GameState::VICTORY) {
            uiManager.renderEndScreen(renderer, true, score, highScore, isNewRecord,
                                      waveManager.getCurrentChapter(), waveManager.getCurrentWave(),
                                      reactionSystem.getMaxCombo(), reactionSystem.getStats());
        }
    }

    SDL_RenderPresent(renderer);
}

void GameEngine::resetGame() {
    reactor.reset();
    reactor.setMaxHp(Constants::REACTOR_MAX_HP + player.getProfile().reactorMaxHpBonus);
    player.reset();
    waveManager.reset();
    particles.clear();
    reactionSystem.reset();
    shopManager.reset();
    shopBetweenWaves = false;
    shopStatusMsg.clear();
    ultCutIn.active = false;
    ultCutIn.timer = 0.0f;
    hitStopTimer = 0.0f;
    hazardSpawnTimer = 3.5f;
    lastChapterBonusGold = 0;
    projectiles.clear();
    pendingProjectiles.clear();
    enemies.clear();
    pendingEnemies.clear();
    powerUps.clear();
    pendingPowerUps.clear();
    powerUpDropCounter = 0;
    score = 0;
    isNewRecord = false;
    shakeTimer = 0.0f;
    shakeIntensity = 0.0f;
    mouseLeftDown = false;
    projectilesSpawned = 0;
    enemiesSpawned = 0;
    powerUpsCollected = 0;
}

void GameEngine::shutdown() {
    botBridge.stop();
    SDL_StopTextInput();
    networkManager.disconnect();
    projectiles.clear();
    pendingProjectiles.clear();
    enemies.clear();
    pendingEnemies.clear();
    powerUps.clear();
    pendingPowerUps.clear();
    particles.clear();
    audioManager.shutdown();
    uiManager.shutdown();
    textureManager.shutdown();

    if (renderer) {
        SDL_DestroyRenderer(renderer);
        renderer = nullptr;
    }
    if (window) {
        SDL_DestroyWindow(window);
        window = nullptr;
    }
    if (initialized) {
        SDL_Quit();
        initialized = false;
    }
}

namespace {
const char* gameStateToString(GameState st) {
    switch (st) {
        case GameState::MENU:          return "MENU";
        case GameState::HOW_TO_PLAY:   return "HOW_TO_PLAY";
        case GameState::CHAR_SELECT:   return "CHAR_SELECT";
        case GameState::WORLD_MAP:     return "WORLD_MAP";
        case GameState::COSMETIC_SHOP: return "COSMETIC_SHOP";
        case GameState::PLAYING:       return "PLAYING";
        case GameState::SHOP:          return "SHOP";
        case GameState::CHAPTER_CLEAR: return "CHAPTER_CLEAR";
        case GameState::PAUSED:        return "PAUSED";
        case GameState::GAME_OVER:     return "GAME_OVER";
        case GameState::VICTORY:       return "VICTORY";
        case GameState::DUEL_SELECT:   return "DUEL_SELECT";
        case GameState::DUEL_PLAYING:  return "DUEL_PLAYING";
        case GameState::DUEL_OVER:     return "DUEL_OVER";
        case GameState::COOP_SELECT:   return "COOP_SELECT";
        case GameState::COOP_PLAYING:  return "COOP_PLAYING";
        case GameState::COOP_OVER:     return "COOP_OVER";
        default:                       return "UNKNOWN";
    }
}
} // namespace

std::string GameEngine::buildBotStateJson() const {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1);
    oss << "{\"frame\":" << frameCount
        << ",\"state\":\"" << gameStateToString(state) << "\""
        << ",\"chapter\":" << waveManager.getCurrentChapter()
        << ",\"subStage\":" << waveManager.getCurrentSubStage()
        << ",\"wave\":" << waveManager.getCurrentWave()
        << ",\"timeRemaining\":" << waveManager.getTimeRemaining()
        << ",\"score\":" << score
        << ",\"gold\":" << shopManager.getGold()
        << ",\"hardMode\":" << (hardMode ? "true" : "false")
        << ",\"player\":{"
        << "\"x\":" << player.getPos().x
        << ",\"y\":" << player.getPos().y
        << ",\"hp\":" << player.getHp()
        << ",\"maxHp\":" << player.getMaxHp()
        << ",\"r\":" << player.getRadius()
        << ",\"elem\":" << static_cast<int>(player.getCurrentElement())
        << ",\"canFire\":" << (player.canFire() ? "true" : "false")
        << ",\"canSkill\":" << (player.canUseSkill() ? "true" : "false")
        << ",\"skillCd\":" << player.getSkillCooldownTimer()
        << ",\"dashCd\":" << player.getDashCooldownTimer()
        << ",\"dashing\":" << (player.isDashing() ? "true" : "false")
        << ",\"invuln\":" << (player.isInvulnerable() ? "true" : "false")
        << ",\"incap\":" << (player.isIncapacitated() ? "true" : "false")
        << "}"
        << ",\"reactor\":{"
        << "\"x\":" << reactor.getPos().x
        << ",\"y\":" << reactor.getPos().y
        << ",\"hp\":" << reactor.getHp()
        << ",\"maxHp\":" << reactor.getMaxHp()
        << ",\"shield\":" << (reactor.hasShield() ? "true" : "false")
        << "}";

    oss << ",\"enemies\":[";
    bool first = true;
    for (const auto& e : enemies) {
        if (!e || !e->isAlive()) continue;
        if (!first) oss << ",";
        first = false;
        oss << "{\"x\":" << e->getPos().x
            << ",\"y\":" << e->getPos().y
            << ",\"vx\":" << e->getVel().x
            << ",\"vy\":" << e->getVel().y
            << ",\"r\":" << e->getRadius()
            << ",\"hp\":" << e->getHp()
            << ",\"maxHp\":" << e->getMaxHp()
            << ",\"elem\":" << static_cast<int>(e->getAttachedElement())
            << ",\"boss\":" << (e->isBoss() ? "true" : "false")
            << ",\"rift\":" << (e->isRift() ? "true" : "false")
            << ",\"type\":\"" << e->getTypeName() << "\"}";
    }
    oss << "]";

    oss << ",\"enemyProjectiles\":[";
    first = true;
    for (const auto& p : projectiles) {
        if (!p || !p->isAlive() || !p->isEnemyProjectile()) continue;
        if (!first) oss << ",";
        first = false;
        oss << "{\"x\":" << p->getPos().x
            << ",\"y\":" << p->getPos().y
            << ",\"vx\":" << p->getVel().x
            << ",\"vy\":" << p->getVel().y
            << ",\"r\":" << p->getRadius() << "}";
    }
    oss << "]";

    oss << ",\"hazards\":[";
    first = true;
    for (const auto& hz : particles.getHazardZones()) {
        if (hz.detonated) continue;
        if (!first) oss << ",";
        first = false;
        oss << "{\"x\":" << hz.center.x
            << ",\"y\":" << hz.center.y
            << ",\"r\":" << hz.radius
            << ",\"timer\":" << hz.timer << "}";
    }
    oss << "]";

    oss << ",\"powerUps\":[";
    first = true;
    for (const auto& pu : powerUps) {
        if (!pu || !pu->isAlive()) continue;
        if (!first) oss << ",";
        first = false;
        oss << "{\"x\":" << pu->getPos().x
            << ",\"y\":" << pu->getPos().y
            << ",\"r\":" << pu->getRadius() << "}";
    }
    oss << "]";

    oss << ",\"shop\":{\"clutchEquipped\":" << static_cast<int>(shopManager.getEquippedClutchGear())
        << ",\"clutchCds\":["
        << shopManager.getClutchCooldownRemaining(ClutchGearId::REVIVE_ARMOR) << ","
        << shopManager.getClutchCooldownRemaining(ClutchGearId::DEATH_DEFIANCE) << ","
        << shopManager.getClutchCooldownRemaining(ClutchGearId::STASIS_SHIELD) << "]"
        << ",\"items\":[";
    const auto& items = shopManager.getItems();
    for (size_t i = 0; i < items.size(); ++i) {
        if (i > 0) oss << ",";
        oss << "{\"idx\":" << i
            << ",\"level\":" << items[i].level
            << ",\"maxLevel\":" << items[i].maxLevel
            << ",\"cost\":" << items[i].getCurrentCost()
            << ",\"canAfford\":" << (shopManager.canAfford(static_cast<int>(i)) ? "true" : "false") << "}";
    }
    oss << "]}}";
    return oss.str();
}

void GameEngine::updateBotBridge(float dt) {
    botBridge.poll(dt);
    if (!botBridge.isClientConnected()) return;

    // Stream game state at 30 Hz (every 2 frames) to the external bot
    if (frameCount % 2 == 0) {
        botBridge.sendStateJson(buildBotStateJson());
    }

    if (!botBridge.isBotControlling()) return;

    const BotCommand cmd = botBridge.getCommand();
    botBridge.clearOneShotActions();

    // Handle discrete state transitions
    if (cmd.reqStart && (state == GameState::MENU || state == GameState::CHAR_SELECT ||
                         state == GameState::WORLD_MAP || state == GameState::GAME_OVER ||
                         state == GameState::VICTORY)) {
        int cIdx = std::clamp(cmd.startChar, 0, 3);
        int ch = std::clamp(cmd.startChapter, 1, WaveManager::MAX_CHAPTERS);
        selectedCharacter = static_cast<CharacterId>(cIdx);
        selectedWorldChapter = ch;
        startNewRun(selectedCharacter, selectedWorldChapter);
        return;
    }

    if (state == GameState::SHOP) {
        if (cmd.reqBuySlot >= 0) {
            shopSellMode = false;
            buyOrSellShopItem(cmd.reqBuySlot);
        }
        if (cmd.reqBuyClutch >= 0) {
            buyClutchItem(cmd.reqBuyClutch);
        }
        if (cmd.reqSwapClutch >= 0) {
            if (shopManager.getEquippedClutchGear() != ClutchGearId::NONE) {
                sellClutchItem();
            }
            buyClutchItem(cmd.reqSwapClutch);
        }
        if (cmd.reqCloseShop) {
            closeShop();
        }
        return;
    }

    if (state == GameState::CHAPTER_CLEAR) {
        if (cmd.reqNextChapter) {
            advanceToNextChapter();
        }
        return;
    }

    if (state == GameState::PLAYING) {
        if (cmd.reqSwapClutch >= 0) {
            if (shopManager.getEquippedClutchGear() != ClutchGearId::NONE) {
                sellClutchItem();
            }
            buyClutchItem(cmd.reqSwapClutch);
        }

        player.setMoveInput({cmd.moveX, cmd.moveY});
        mouseLogicalPos = {cmd.aimX, cmd.aimY};
        player.setAimTarget(mouseLogicalPos);

        if (cmd.element >= 1 && cmd.element <= 4) {
            player.setElement(static_cast<ElementType>(cmd.element));
        }
        if (cmd.dash) {
            if (player.tryDash()) {
                audioManager.playSfx("dash");
                particles.spawnBurst(player.getPos(), 10, player.getProfile().accentColor, 60.0f, 180.0f, 0.14f, 0.28f, 3.2f);
            }
        }
        if (cmd.skill) {
            triggerCharacterSkill();
        }
        if (cmd.stasis) {
            tryActivateStasis();
        }
        if (cmd.fire) {
            fireSingleShot();
        }
    }
}
