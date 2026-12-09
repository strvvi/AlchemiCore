#include "WaveManager.h"
#include "Constants.h"

#include <algorithm>
#include <cmath>

WaveManager::WaveManager() : rng(421337u) {
    reset();
}

ChapterConfig WaveManager::getChapterConfig(int chapterNum) {
    switch (std::clamp(chapterNum, 1, MAX_CHAPTERS)) {
        case 1:
            return {
                1, "星光草地", "巨型史萊姆王",
                "新手入門章｜難度微調友善，熟悉六大元素反應與即時商店",
                0.80f, 0.85f, 0.94f, 1.00f,
                {0, 0, 0, 0}
            };
        case 2:
            return {
                2, "迷霧遺跡", "迷霧史萊姆王",
                "新威脅「護盾怪」＋「虛空黑洞」登場！優先拆掉黑洞",
                0.96f, 0.98f, 1.00f, 1.00f,
                {46, 18, 76, 50}
            };
        case 3:
            return {
                3, "赤紅火山口", "炎獄史萊姆王",
                "新威脅「閃電突襲怪」＋「自爆火核怪」登場！遠程提前點殺",
                1.12f, 1.08f, 1.04f, 1.00f,
                {88, 22, 16, 52}
            };
        case 4:
            return {
                4, "極寒雷鳴凍原", "雷霜史萊姆王",
                "新威脅「治癒祭司」＋「冰晶狙擊手」登場！小心紅線狙擊",
                1.28f, 1.16f, 1.08f, 1.00f,
                {18, 56, 98, 54}
            };
        case 5:
            return {
                5, "虛空元素核心", "虛空元素魔王",
                "新威脅「元素克制怪」登場！5-5 魔王炸裂爆出 8 隻回包小怪",
                1.45f, 1.24f, 1.12f, 1.00f,
                {68, 16, 86, 56}
            };
        case 6:
            return {
                6, "深海酸蝕海溝", "深海酸蝕巨王",
                "新威脅「引力漩渦怪」＋「毒霧爬行者」登場！拉扯走位大考驗",
                1.62f, 1.32f, 1.15f, 1.00f,
                {12, 68, 74, 56}
            };
        case 7:
            return {
                7, "磁暴雷域荒原", "雷霆磁暴霸主",
                "新威脅「狂暴鼓手」登場！優先切掉替全場加速減傷的後排鼓手",
                1.80f, 1.40f, 1.18f, 1.00f,
                {78, 58, 14, 54}
            };
        case 8:
            return {
                8, "鏡面星界神殿", "星界幻影魔王",
                "新威脅「閃現幻影怪」登場！瞬移側翼散彈突襲",
                1.98f, 1.48f, 1.21f, 1.00f,
                {38, 26, 96, 58}
            };
        case 9:
            return {
                9, "煉金熔爐心臟", "熔爐鍊金暴君",
                "高壓多機制軍團｜雙黑洞＋狂暴鼓手＋狙擊自爆全面壓境",
                2.18f, 1.56f, 1.24f, 1.00f,
                {96, 30, 22, 60}
            };
        case 10:
        default:
            return {
                10, "創世混沌奇點", "創世終焉魔王",
                "最終第十章！全 15 種敵軍齊聚＋終極魔王爆裂 12 小怪試煉",
                2.40f, 1.65f, 1.28f, 1.00f,
                {54, 12, 74, 66}
            };
    }
}

void WaveManager::reset() {
    rng.seed(421337u);
    startChapter(1);
}

void WaveManager::startChapter(int chapterNum) {
    currentChapter = std::clamp(chapterNum, 1, MAX_CHAPTERS);
    startSubStage(1);
}

void WaveManager::startSubStage(int subStageNum) {
    currentSubStage = std::clamp(subStageNum, 1, MAX_SUB_STAGES);
    startWave(1);
}

void WaveManager::startWave(int waveNum) {
    currentWave = std::clamp(waveNum, 1, MAX_WAVES);
    spawningDone = false;
    bossesSpawned = 0;
    bossesTarget = (currentSubStage <= 2) ? 2 : 3;
    bossEnrageReinforced = false;
    burstPauseTimer = 0.0f;
    spawnTimer = 0.6f;
    riftSpawnTimer = (currentSubStage <= 2 && currentChapter <= 2) ? 9.5f : 6.8f;

    // Gentle Ch.1 entry, ramping smoothly across both sub-stages (1-1..5-5) and Worlds (Ch.1..10)!
    float worldFactor = (currentChapter == 1)
        ? 1.08f
        : std::max(0.74f, 1.0f - static_cast<float>(currentChapter - 2) * 0.032f);
    float subFactor = std::max(0.76f, 1.0f - static_cast<float>(currentSubStage - 1) * 0.06f);
    float combinedFactor = std::max(0.62f, worldFactor * subFactor);

    switch (currentWave) {
        case 1:
            waveTimer = 25.0f;
            spawnInterval = 2.05f * combinedFactor;
            break;
        case 2:
            waveTimer = 30.0f;
            spawnInterval = 1.60f * combinedFactor;
            break;
        case 3:
            waveTimer = 35.0f;
            spawnInterval = 1.32f * combinedFactor;
            break;
        case 4:
            waveTimer = 40.0f;
            spawnInterval = (currentChapter == 1 && currentSubStage == 1) ? 1.25f : (1.20f * combinedFactor);
            break;
        case 5:
        default:
            waveTimer = 45.0f;
            spawnInterval = 2.38f * combinedFactor;
            break;
    }
}

Vec2 WaveManager::randomEdgeSpawnPos() {
    std::uniform_int_distribution<int> edgeDist(0, 3);
    std::uniform_real_distribution<float> xDist(40.0f, static_cast<float>(Constants::SCREEN_WIDTH) - 40.0f);
    std::uniform_real_distribution<float> yDist(40.0f, static_cast<float>(Constants::SCREEN_HEIGHT) - 40.0f);

    int edge = edgeDist(rng);
    constexpr float margin = 28.0f;
    switch (edge) {
        case 0: return {xDist(rng), -margin};
        case 1: return {xDist(rng), static_cast<float>(Constants::SCREEN_HEIGHT) + margin};
        case 2: return {-margin, yDist(rng)};
        case 3:
        default: return {static_cast<float>(Constants::SCREEN_WIDTH) + margin, yDist(rng)};
    }
}

Vec2 WaveManager::randomRiftSpawnPos() {
    std::uniform_real_distribution<float> angDist(0.0f, 6.2831853f);
    std::uniform_real_distribution<float> radDist(220.0f, 320.0f);
    float a = angDist(rng);
    float r = radDist(rng);
    float x = std::clamp(Constants::CENTER_X + std::cos(a) * r, 130.0f, static_cast<float>(Constants::SCREEN_WIDTH) - 130.0f);
    float y = std::clamp(Constants::CENTER_Y + std::sin(a) * r, 115.0f, static_cast<float>(Constants::SCREEN_HEIGHT) - 130.0f);
    return {x, y};
}

std::unique_ptr<Enemy> WaveManager::spawnByWaveMix(const WaveSpawnContext& ctx) {
    std::uniform_real_distribution<float> prob(0.0f, 1.0f);
    std::uniform_int_distribution<int> elemDist(1, 4);
    float r = prob(rng);
    Vec2 pos = randomEdgeSpawnPos();
    ChapterConfig chap = getChapterConfig(currentChapter);

    std::unique_ptr<Enemy> spawned;
    float waveSpeedMult = 1.0f;
    // Sub-stage 1..5 ramps cleanly inside each World (1-1 ~ 5-5), multiplied by World chapter scaling!
    float subHpMult  = 1.0f + static_cast<float>(currentSubStage - 1) * 0.34f;
    float subDmgMult = 1.0f + static_cast<float>(currentSubStage - 1) * 0.14f;
    float subSpdMult = 1.0f + static_cast<float>(currentSubStage - 1) * 0.045f;
    float waveHpMult = 1.0f + static_cast<float>(currentWave - 1) * 0.07f;
    float waveDmgMult = 1.0f + static_cast<float>(currentWave - 1) * 0.04f;

    auto makeChapterSignatureEnemy = [&]() -> std::unique_ptr<Enemy> {
        // Unlock enemy archetypes both by World Chapter AND sub-stage (so 1-1..5-5 ramps richly!)
        int effTier = std::max(currentChapter, currentSubStage);
        std::vector<int> pool;
        if (effTier >= 2) pool.push_back(1); // ShieldSlime
        if (effTier >= 3) { pool.push_back(2); pool.push_back(3); } // Dasher, Bomber
        if (effTier >= 4) { pool.push_back(4); pool.push_back(5); } // Healer, Sniper
        if (effTier >= 5) pool.push_back(6); // ElementalWard
        if (currentChapter >= 6) { pool.push_back(7); pool.push_back(8); } // Gravity, Trail
        if (currentChapter >= 7) pool.push_back(9); // Buffer
        if (currentChapter >= 8) pool.push_back(10); // Blink
        if (pool.empty()) return std::make_unique<SplitSlime>(pos, ctx.onSpawnMinion);

        // Bias toward the current chapter's newly introduced enemies so every chapter feels distinct!
        int pick = pool[static_cast<size_t>(prob(rng) * pool.size()) % pool.size()];
        if (prob(rng) < 0.42f) pick = pool.back();

        switch (pick) {
            case 1: return std::make_unique<ShieldSlime>(pos);
            case 2: return std::make_unique<DasherSlime>(pos, ctx.getPlayerPos);
            case 3: return std::make_unique<BomberSlime>(pos, ctx.onSpawnHazard);
            case 4: return std::make_unique<HealerSlime>(pos, ctx.onAreaHeal);
            case 5: return std::make_unique<SniperSlime>(pos, ctx.onSpawnProjectile, ctx.getPlayerPos);
            case 6: return std::make_unique<ElementalWardSlime>(pos, static_cast<ElementType>(elemDist(rng)));
            case 7: return std::make_unique<GravitySlime>(pos, ctx.onGravityPull);
            case 8: return std::make_unique<TrailSlime>(pos, ctx.onSpawnHazard);
            case 9: return std::make_unique<BufferSlime>(pos, ctx.onAreaBuff);
            case 10: return std::make_unique<BlinkSlime>(pos, ctx.onSpawnProjectile, ctx.getPlayerPos);
            default: return std::make_unique<FastSlime>(pos);
        }
    };

    if (currentWave == 1) {
        if (currentChapter >= 2 && r > 0.72f) spawned = makeChapterSignatureEnemy();
        else if (r < 0.72f) spawned = std::make_unique<FastSlime>(pos);
        else spawned = std::make_unique<SplitSlime>(pos, ctx.onSpawnMinion);
        waveSpeedMult = 0.84f;
    } else if (currentWave == 2) {
        if (currentChapter >= 2 && r > 0.62f) spawned = makeChapterSignatureEnemy();
        else if (r < 0.42f) spawned = std::make_unique<FastSlime>(pos);
        else if (r < 0.58f) spawned = std::make_unique<TankSlime>(pos);
        else spawned = std::make_unique<SplitSlime>(pos, ctx.onSpawnMinion);
        waveSpeedMult = 0.90f;
    } else if (currentWave == 3) {
        if (r < 0.14f) spawned = std::make_unique<SpitterSlime>(pos, ctx.onSpawnProjectile);
        else if (currentChapter >= 2 && r < 0.56f) spawned = makeChapterSignatureEnemy();
        else if (r < 0.74f) spawned = std::make_unique<FastSlime>(pos);
        else if (r < 0.88f) spawned = std::make_unique<SplitSlime>(pos, ctx.onSpawnMinion);
        else spawned = std::make_unique<TankSlime>(pos);
        waveSpeedMult = 0.98f;
    } else {
        // Wave 4 & Boss Wave 5 continuous spawns
        if (r < 0.15f) spawned = std::make_unique<SpitterSlime>(pos, ctx.onSpawnProjectile);
        else if (currentChapter >= 2 && r < 0.62f) spawned = makeChapterSignatureEnemy();
        else if (r < 0.78f) spawned = std::make_unique<FastSlime>(pos);
        else if (r < 0.90f) spawned = std::make_unique<SplitSlime>(pos, ctx.onSpawnMinion);
        else spawned = std::make_unique<TankSlime>(pos);
        waveSpeedMult = (currentWave == 4) ? 1.05f : 1.10f;
    }

    spawned->scaleStats(chap.hpMult * subHpMult * waveHpMult,
                        chap.dmgMult * subDmgMult * waveDmgMult,
                        waveSpeedMult * subSpdMult * chap.speedMult,
                        chap.goldMult);
    return spawned;
}

void WaveManager::spawnStageBoss(std::vector<std::unique_ptr<Enemy>>& outSpawned,
                                 const WaveSpawnContext& ctx) {
    ChapterConfig chap = getChapterConfig(currentChapter);
    constexpr Vec2 BOSS_SPAWNS[3] = {
        {Constants::CENTER_X, -52.0f},
        {-52.0f, Constants::CENTER_Y},
        {static_cast<float>(Constants::SCREEN_WIDTH) + 52.0f, Constants::CENTER_Y}
    };
    Vec2 bossPos = BOSS_SPAWNS[bossesSpawned % 3];
    ++bossesSpawned;

    auto boss = std::make_unique<BossSlime>(
        bossPos, ctx.onSpawnMinion, ctx.onSpawnProjectile, ctx.onSpawnHazard, ctx.getPlayerPos, ctx.onLaserStrike);
    float subHpMult  = 1.0f + static_cast<float>(currentSubStage - 1) * 0.34f;
    float subDmgMult = 1.0f + static_cast<float>(currentSubStage - 1) * 0.14f;
    float bossHpFactor = (currentChapter == 1 && currentSubStage == 1) ? 0.62f : 0.80f;
    boss->scaleStats(chap.hpMult * subHpMult * bossHpFactor, chap.dmgMult * subDmgMult, chap.speedMult, chap.goldMult);

    // Sub-stage 4-5 explodes into 8 mini slimes; 5-5 explodes into 12!
    if (currentSubStage == 4) {
        boss->setDeathBurstConfig(8, ctx.onBossBurst);
    } else if (currentSubStage >= 5) {
        boss->setDeathBurstConfig(12, ctx.onBossBurst);
    }
    outSpawned.push_back(std::move(boss));

    if (bossesSpawned == 1) {
        auto addEscort = [&](std::unique_ptr<Enemy> e) {
            e->scaleStats(chap.hpMult * 1.05f, chap.dmgMult, chap.speedMult, chap.goldMult);
            outSpawned.push_back(std::move(e));
        };
        addEscort(std::make_unique<ShieldSlime>(Vec2{Constants::CENTER_X - 240.0f, -32.0f}));
        addEscort(std::make_unique<TankSlime>(Vec2{Constants::CENTER_X + 240.0f, -32.0f}));
        if (currentChapter >= 7) {
            addEscort(std::make_unique<BufferSlime>(Vec2{-30.0f, Constants::CENTER_Y}, ctx.onAreaBuff));
        } else {
            addEscort(std::make_unique<SpitterSlime>(Vec2{-30.0f, Constants::CENTER_Y}, ctx.onSpawnProjectile));
        }
    }
}

void WaveManager::update(float dt,
                         const std::vector<std::unique_ptr<Enemy>>& activeEnemies,
                         std::vector<std::unique_ptr<Enemy>>& outSpawned,
                         const WaveSpawnContext& ctx) {
    ChapterConfig chap = getChapterConfig(currentChapter);

    if (burstPauseTimer > 0.0f) {
        burstPauseTimer = std::max(0.0f, burstPauseTimer - dt);
    }

    if (!spawningDone && (currentChapter >= 2 || currentSubStage >= 2) && burstPauseTimer <= 0.0f) {
        int activeRifts = 0;
        for (const auto& e : activeEnemies) {
            if (e && e->isAlive() && e->isRift()) ++activeRifts;
        }
        if (activeRifts < 2) {
            riftSpawnTimer -= dt;
            if (riftSpawnTimer <= 0.0f) {
                riftSpawnTimer = (currentChapter <= 4) ? 14.0f : 11.0f;
                auto rift = std::make_unique<VoidRift>(randomRiftSpawnPos(), ctx.onSpawnMinion);
                rift->scaleStats(chap.hpMult, chap.dmgMult, 1.0f, 1.0f);
                outSpawned.push_back(std::move(rift));
            }
        }
    }

    if (isBossWave()) {
        if (waveTimer > 0.0f) {
            waveTimer = std::max(0.0f, waveTimer - dt);
        }

        bool anyEnraged = false;
        for (const auto& e : activeEnemies) {
            if (e && e->isAlive() && e->isBoss() && e->isEnraged()) {
                anyEnraged = true;
                break;
            }
        }

        bool needBoss = false;
        if (bossesSpawned == 0) {
            needBoss = true;
        } else if (bossesSpawned < bossesTarget) {
            if (bossesTarget == 2 && bossesSpawned == 1 && waveTimer <= 33.0f) needBoss = true;
            else if (bossesTarget >= 3 && bossesSpawned == 1 && waveTimer <= 34.0f) needBoss = true;
            else if (bossesTarget >= 3 && bossesSpawned == 2 && waveTimer <= 22.0f) needBoss = true;
        }
        if (needBoss) {
            spawnStageBoss(outSpawned, ctx);
        }

        if (anyEnraged && !bossEnrageReinforced && burstPauseTimer <= 0.0f) {
            bossEnrageReinforced = true;
            auto addReinforce = [&](std::unique_ptr<Enemy> e) {
                e->scaleStats(chap.hpMult * 1.10f, chap.dmgMult * 1.10f, chap.speedMult, chap.goldMult);
                outSpawned.push_back(std::move(e));
            };
            addReinforce(std::make_unique<ShieldSlime>(Vec2{60.0f, -28.0f}));
            addReinforce(std::make_unique<DasherSlime>(
                Vec2{static_cast<float>(Constants::SCREEN_WIDTH) - 60.0f, -28.0f}, ctx.getPlayerPos));
            addReinforce(std::make_unique<HealerSlime>(
                Vec2{60.0f, static_cast<float>(Constants::SCREEN_HEIGHT) + 28.0f}, ctx.onAreaHeal));
            addReinforce(std::make_unique<SniperSlime>(
                Vec2{static_cast<float>(Constants::SCREEN_WIDTH) - 60.0f, static_cast<float>(Constants::SCREEN_HEIGHT) + 28.0f},
                ctx.onSpawnProjectile, ctx.getPlayerPos));
        }

        if (waveTimer <= 0.0f && bossesSpawned >= bossesTarget) {
            spawningDone = true;
            return;
        }

        if (burstPauseTimer <= 0.0f) {
            spawnTimer -= dt;
            if (spawnTimer <= 0.0f) {
                spawnTimer = spawnInterval;
                outSpawned.push_back(spawnByWaveMix(ctx));
            }
        }
        return;
    }

    if (waveTimer > 0.0f) {
        waveTimer = std::max(0.0f, waveTimer - dt);
    }

    if (waveTimer <= 0.0f) {
        spawningDone = true;
        return;
    }

    spawnTimer -= dt;
    if (spawnTimer <= 0.0f) {
        spawnTimer = spawnInterval;
        outSpawned.push_back(spawnByWaveMix(ctx));
        if (currentWave == 4 || (currentChapter >= 5 && currentWave >= 3)) {
            outSpawned.push_back(spawnByWaveMix(ctx));
        }
    }
}

bool WaveManager::isWaveComplete(const std::vector<std::unique_ptr<Enemy>>& activeEnemies) const {
    if (!spawningDone) return false;
    for (const auto& e : activeEnemies) {
        if (e && e->isAlive()) return false;
    }
    return true;
}
