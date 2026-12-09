#pragma once

#include "Enemy.h"
#include <SDL.h>
#include <functional>
#include <memory>
#include <random>
#include <vector>

struct ChapterConfig {
    int number;
    const char* name;
    const char* bossName;
    const char* subtitle;
    float hpMult;
    float dmgMult;
    float speedMult;
    float goldMult;
    SDL_Color atmosphereTint;
};

struct WaveSpawnContext {
    Enemy::MinionSpawnCallback onSpawnMinion;
    Enemy::ProjectileSpawnCallback onSpawnProjectile;
    Enemy::HazardSpawnCallback onSpawnHazard;
    Enemy::AreaHealCallback onAreaHeal;
    Enemy::TargetQueryCallback getPlayerPos;
    std::function<void()> onBossBurst;
    Enemy::AreaBuffCallback onAreaBuff = nullptr;
    Enemy::GravityPullCallback onGravityPull = nullptr;
    Enemy::LaserStrikeCallback onLaserStrike = nullptr;
};

class WaveManager {
public:
    static constexpr int MAX_WAVES = 5;
    static constexpr int MAX_CHAPTERS = 10;

    WaveManager();

    void reset();
    void startChapter(int chapterNum);
    void startWave(int waveNum);

    void update(float dt,
                const std::vector<std::unique_ptr<Enemy>>& activeEnemies,
                std::vector<std::unique_ptr<Enemy>>& outSpawned,
                const WaveSpawnContext& ctx);

    bool isWaveComplete(const std::vector<std::unique_ptr<Enemy>>& activeEnemies) const;

    void notifyBossBurst(float pauseSeconds = 6.0f) {
        burstPauseTimer = std::max(burstPauseTimer, pauseSeconds);
    }

    int getCurrentChapter() const { return currentChapter; }
    int getCurrentWave() const { return currentWave; }
    float getTimeRemaining() const { return waveTimer; }
    int getBossesSpawned() const { return bossesSpawned; }
    int getBossesTarget() const { return bossesTarget; }
    bool isBossWave() const { return currentWave == MAX_WAVES; }
    bool isSpawningFinished() const { return spawningDone; }
    bool isFinalChapter() const { return currentChapter >= MAX_CHAPTERS; }

    static ChapterConfig getChapterConfig(int chapterNum);

private:
    Vec2 randomEdgeSpawnPos();
    Vec2 randomRiftSpawnPos();
    std::unique_ptr<Enemy> spawnByWaveMix(const WaveSpawnContext& ctx);
    void spawnStageBoss(std::vector<std::unique_ptr<Enemy>>& outSpawned, const WaveSpawnContext& ctx);

    int currentChapter = 1;
    int currentWave = 1;
    float waveTimer = 25.0f;
    float spawnTimer = 0.0f;
    float spawnInterval = 2.15f;
    float riftSpawnTimer = 10.0f;
    float burstPauseTimer = 0.0f;
    bool spawningDone = false;
    int bossesSpawned = 0;
    int bossesTarget = 2;
    bool bossEnrageReinforced = false;

    std::mt19937 rng;
};
