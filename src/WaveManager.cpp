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
                "寧靜草地的初試身手｜熟悉六大元素反應與即時配裝",
                1.00f, 1.00f, 1.00f, 1.00f,
                {0, 0, 0, 0}
            };
        case 2:
            return {
                2, "迷霧遺跡", "迷霧史萊姆王",
                "護盾怪、元素克制怪與「虛空黑洞」登場！優先拆掉黑洞！",
                1.35f, 1.15f, 1.06f, 1.00f,
                {46, 18, 76, 52}
            };
        case 3:
            return {
                3, "赤紅火山口", "炎獄史萊姆王",
                "閃電突襲怪登場！第 5 波將連番迎戰 3 隻炎獄史萊姆王！",
                1.75f, 1.30f, 1.12f, 1.00f,
                {88, 22, 16, 54}
            };
        case 4:
            return {
                4, "極寒雷鳴凍原", "雷霜史萊姆王",
                "治癒祭司登場！4-5 魔王炸裂將爆出 8 隻四散回包小史萊姆！",
                2.25f, 1.48f, 1.18f, 1.00f,
                {18, 56, 98, 56}
            };
        case 5:
        default:
            return {
                5, "虛空元素核心", "終焉元素魔王",
                "最終決戰！5-5 終焉魔王連襲且炸裂爆出 12 隻小史萊姆！",
                2.85f, 1.65f, 1.24f, 1.00f,
                {68, 16, 86, 62}
            };
    }
}

void WaveManager::reset() {
    rng.seed(421337u);
    startChapter(1);
}

void WaveManager::startChapter(int chapterNum) {
    currentChapter = std::clamp(chapterNum, 1, MAX_CHAPTERS);
    startWave(1);
}

void WaveManager::startWave(int waveNum) {
    currentWave = std::clamp(waveNum, 1, MAX_WAVES);
    spawningDone = false;
    bossesSpawned = 0;
    bossesTarget = (currentChapter <= 2) ? 2 : 3;
    bossEnrageReinforced = false;
    burstPauseTimer = 0.0f;
    spawnTimer = 0.6f;
    riftSpawnTimer = (currentChapter <= 3) ? 8.5f : 6.5f;

    float chapterIntervalFactor = std::max(0.72f, 1.0f - static_cast<float>(currentChapter - 1) * 0.065f);

    switch (currentWave) {
        case 1:
            waveTimer = 25.0f;
            spawnInterval = 2.05f * chapterIntervalFactor;
            break;
        case 2:
            waveTimer = 30.0f;
            spawnInterval = 1.60f * chapterIntervalFactor;
            break;
        case 3:
            waveTimer = 35.0f;
            spawnInterval = 1.32f * chapterIntervalFactor;
            break;
        case 4:
            waveTimer = 40.0f;
            spawnInterval = (currentChapter == 1) ? 1.25f : (1.20f * chapterIntervalFactor);
            break;
        case 5:
        default:
            // 45s timed multi-Boss wave (2 Bosses in Ch.1~2, 3 Bosses in Ch.3~5!)
            waveTimer = 45.0f;
            spawnInterval = 2.45f * chapterIntervalFactor;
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
    float waveHpMult = 1.0f + static_cast<float>(currentWave - 1) * 0.08f;
    float waveDmgMult = 1.0f + static_cast<float>(currentWave - 1) * 0.05f;

    const bool canShield = (currentChapter >= 2);
    const bool canWard   = (currentChapter >= 2 || (currentChapter == 1 && currentWave >= 4));
    const bool canDash   = (currentChapter >= 3);
    const bool canHeal   = (currentChapter >= 4);
    auto makeWard = [&]() {
        return std::make_unique<ElementalWardSlime>(pos, static_cast<ElementType>(elemDist(rng)));
    };

    if (currentWave == 1) {
        if (canWard && r > 0.86f) spawned = makeWard();
        else if (canDash && r > 0.78f) spawned = std::make_unique<DasherSlime>(pos, ctx.getPlayerPos);
        else if (canShield && r > 0.68f) spawned = std::make_unique<ShieldSlime>(pos);
        else if (r < 0.72f) spawned = std::make_unique<FastSlime>(pos);
        else spawned = std::make_unique<SplitSlime>(pos, ctx.onSpawnMinion);
        waveSpeedMult = 0.82f;
    } else if (currentWave == 2) {
        if (canHeal && r > 0.88f) spawned = std::make_unique<HealerSlime>(pos, ctx.onAreaHeal);
        else if (canWard && r > 0.76f) spawned = makeWard();
        else if (canShield && r > 0.64f) spawned = std::make_unique<ShieldSlime>(pos);
        else if (r < 0.42f) spawned = std::make_unique<FastSlime>(pos);
        else if (r < 0.58f) spawned = std::make_unique<TankSlime>(pos);
        else spawned = std::make_unique<SplitSlime>(pos, ctx.onSpawnMinion);
        waveSpeedMult = 0.90f;
    } else if (currentWave == 3) {
        if (r < 0.16f) spawned = std::make_unique<SpitterSlime>(pos, ctx.onSpawnProjectile);
        else if (r < 0.28f) spawned = canWard ? std::unique_ptr<Enemy>(makeWard())
                                              : std::unique_ptr<Enemy>(std::make_unique<SplitSlime>(pos, ctx.onSpawnMinion));
        else if (r < 0.40f) spawned = canHeal ? std::unique_ptr<Enemy>(std::make_unique<HealerSlime>(pos, ctx.onAreaHeal))
                                              : std::unique_ptr<Enemy>(std::make_unique<TankSlime>(pos));
        else if (r < 0.52f) spawned = canDash ? std::unique_ptr<Enemy>(std::make_unique<DasherSlime>(pos, ctx.getPlayerPos))
                                              : std::unique_ptr<Enemy>(std::make_unique<FastSlime>(pos));
        else if (r < 0.64f) spawned = canShield ? std::unique_ptr<Enemy>(std::make_unique<ShieldSlime>(pos))
                                                : std::unique_ptr<Enemy>(std::make_unique<TankSlime>(pos));
        else if (r < 0.82f) spawned = std::make_unique<FastSlime>(pos);
        else spawned = std::make_unique<SplitSlime>(pos, ctx.onSpawnMinion);
        waveSpeedMult = 0.98f;
    } else {
        // Wave 4 & Boss Wave 5 continuous spawns: capped ranged ratio + ElementalWardSlime!
        if (r < 0.17f) spawned = std::make_unique<SpitterSlime>(pos, ctx.onSpawnProjectile);
        else if (r < 0.30f) spawned = canWard ? std::unique_ptr<Enemy>(makeWard())
                                              : std::unique_ptr<Enemy>(std::make_unique<TankSlime>(pos));
        else if (r < 0.42f) spawned = canHeal ? std::unique_ptr<Enemy>(std::make_unique<HealerSlime>(pos, ctx.onAreaHeal))
                                              : std::unique_ptr<Enemy>(std::make_unique<TankSlime>(pos));
        else if (r < 0.54f) spawned = canDash ? std::unique_ptr<Enemy>(std::make_unique<DasherSlime>(pos, ctx.getPlayerPos))
                                              : std::unique_ptr<Enemy>(std::make_unique<SplitSlime>(pos, ctx.onSpawnMinion));
        else if (r < 0.68f) spawned = canShield ? std::unique_ptr<Enemy>(std::make_unique<ShieldSlime>(pos))
                                                : std::unique_ptr<Enemy>(std::make_unique<TankSlime>(pos));
        else if (r < 0.84f) spawned = std::make_unique<FastSlime>(pos);
        else spawned = std::make_unique<SplitSlime>(pos, ctx.onSpawnMinion);
        waveSpeedMult = (currentWave == 4) ? 1.05f : 1.10f;
    }

    spawned->scaleStats(chap.hpMult * waveHpMult,
                        chap.dmgMult * waveDmgMult,
                        waveSpeedMult * chap.speedMult,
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
        bossPos, ctx.onSpawnMinion, ctx.onSpawnProjectile, ctx.onSpawnHazard, ctx.getPlayerPos);
    // Tuned to 0.55x single-boss HP since 2~3 Bosses appear within the 45s wave!
    boss->scaleStats(chap.hpMult * 0.55f, chap.dmgMult, chap.speedMult, chap.goldMult);

    // Chapter 4-5 explodes into 8 homing burst slimes; Chapter 5-5 explodes into 12!
    if (currentChapter == 4) {
        boss->setDeathBurstConfig(8, ctx.onBossBurst);
    } else if (currentChapter >= 5) {
        boss->setDeathBurstConfig(12, ctx.onBossBurst);
    }
    outSpawned.push_back(std::move(boss));

    // Opening escort squad for Boss #1 so the arena is lively right away
    if (bossesSpawned == 1) {
        auto addEscort = [&](std::unique_ptr<Enemy> e) {
            e->scaleStats(chap.hpMult * 1.05f, chap.dmgMult, chap.speedMult, chap.goldMult);
            outSpawned.push_back(std::move(e));
        };
        addEscort(std::make_unique<ShieldSlime>(Vec2{Constants::CENTER_X - 240.0f, -32.0f}));
        addEscort(std::make_unique<TankSlime>(Vec2{Constants::CENTER_X + 240.0f, -32.0f}));
        addEscort(std::make_unique<SpitterSlime>(Vec2{-30.0f, Constants::CENTER_Y}, ctx.onSpawnProjectile));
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

    // Chapter 2+: Periodically open emerging VoidRift portals (max 2 simultaneously!)
    if (!spawningDone && currentChapter >= 2 && burstPauseTimer <= 0.0f) {
        int activeRifts = 0;
        for (const auto& e : activeEnemies) {
            if (e && e->isAlive() && e->isRift()) ++activeRifts;
        }
        if (activeRifts < 2) {
            riftSpawnTimer -= dt;
            if (riftSpawnTimer <= 0.0f) {
                riftSpawnTimer = (currentChapter <= 3) ? 14.0f : 11.5f;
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

        // Mid-wave overlapping Boss arrivals across the 45s wave (not strictly one-after-another!)
        bool needBoss = false;
        if (bossesSpawned == 0) {
            needBoss = true;
        } else if (bossesSpawned < bossesTarget) {
            if (bossesTarget == 2 && bossesSpawned == 1 && waveTimer <= 33.0f) {
                needBoss = true;
            } else if (bossesTarget >= 3 && bossesSpawned == 1 && waveTimer <= 34.0f) {
                needBoss = true;
            } else if (bossesTarget >= 3 && bossesSpawned == 2 && waveTimer <= 22.0f) {
                needBoss = true;
            }
        }
        if (needBoss) {
            spawnStageBoss(outSpawned, ctx);
        }

        // Phase 2 Enrage 4-Corner Elite Reinforcement (once per Stage 5)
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
            addReinforce(std::make_unique<SpitterSlime>(
                Vec2{static_cast<float>(Constants::SCREEN_WIDTH) - 60.0f, static_cast<float>(Constants::SCREEN_HEIGHT) + 28.0f},
                ctx.onSpawnProjectile));
        }

        if (waveTimer <= 0.0f && bossesSpawned >= bossesTarget) {
            spawningDone = true;
            return;
        }

        // Pause regular spawns for 6s right after a 4-5 / 5-5 Boss explodes into mini slimes!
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
        if (currentWave == 4 || (currentChapter >= 4 && currentWave >= 3)) {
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
