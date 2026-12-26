#pragma once

#include "Vec2.h"
#include <SDL.h>
#include <string>
#include <vector>

struct Particle {
    Vec2 pos;
    Vec2 vel;
    float radius = 3.0f;
    float life = 0.5f;
    float maxLife = 0.5f;
    SDL_Color color{255, 255, 255, 255};

    void update(float dt);
    void render(SDL_Renderer* renderer) const;
    bool isAlive() const { return life > 0.0f; }
};

struct LightningArc {
    Vec2 start;
    Vec2 end;
    float life = 0.25f;
    float maxLife = 0.25f;
    SDL_Color color{241, 196, 15, 255};
    unsigned int seed = 1;

    void update(float dt);
    void render(SDL_Renderer* renderer) const;
    bool isAlive() const { return life > 0.0f; }
};

struct LaserBeam {
    Vec2 start;
    Vec2 end;
    float life = 0.28f;
    float maxLife = 0.28f;
    SDL_Color color{255, 140, 40, 255};

    void update(float dt);
    void render(SDL_Renderer* renderer) const;
    bool isAlive() const { return life > 0.0f; }
};

struct ShockwaveRing {
    Vec2 center;
    float startRadius = 10.0f;
    float endRadius = 120.0f;
    float life = 0.35f;
    float maxLife = 0.35f;
    SDL_Color primaryColor{255, 110, 45, 255};
    SDL_Color secondaryColor{46, 204, 113, 255};

    void update(float dt);
    void render(SDL_Renderer* renderer) const;
    bool isAlive() const { return life > 0.0f; }
};

struct SteamCloud {
    Vec2 center;
    float radius = 140.0f;
    float life = 3.5f;
    float maxLife = 3.5f;
    float pulseTimer = 0.0f;

    void update(float dt);
    void render(SDL_Renderer* renderer) const;
    bool isAlive() const { return life > 0.0f; }
};

struct Afterimage {
    Vec2 pos;
    float radius = 16.0f;
    float life = 0.22f;
    float maxLife = 0.22f;
    SDL_Color color{0, 229, 255, 255};

    void update(float dt);
    void render(SDL_Renderer* renderer) const;
    bool isAlive() const { return life > 0.0f; }
};

struct HazardZone {
    Vec2 center;
    float radius = 62.0f;
    float timer = 1.25f;
    float maxTime = 1.25f;
    float damage = 26.0f;
    bool detonated = false;

    void update(float dt);
    void render(SDL_Renderer* renderer) const;
    bool isAlive() const { return !detonated; }
};

struct FloatingText {
    Vec2 pos;
    Vec2 vel{0.0f, -45.0f};
    std::string text;
    SDL_Color color{255, 255, 255, 255};
    float life = 0.85f;
    float maxLife = 0.85f;
    int sizeTier = 1;

    void update(float dt);
    bool isAlive() const { return life > 0.0f; }
};

class ParticleSystem {
public:
    void clear();
    void update(float dt);

    void renderGroundEffects(SDL_Renderer* renderer) const;
    void renderOverlayEffects(SDL_Renderer* renderer) const;

    void spawnBurst(Vec2 center, int count, SDL_Color color, float minSpeed, float maxSpeed, float minLife, float maxLife, float radius = 3.5f);
    void spawnLightning(Vec2 start, Vec2 end, SDL_Color color, float duration = 0.25f);
    void spawnLaserBeam(Vec2 start, Vec2 end, SDL_Color color, float duration = 0.28f);
    void spawnShockwave(Vec2 center, float endRadius, SDL_Color primary, SDL_Color secondary, float duration = 0.35f);
    void spawnSteamCloud(Vec2 center, float radius, float duration = 3.5f);
    void spawnAfterimage(Vec2 pos, float radius, SDL_Color color, float duration = 0.22f);
    void spawnFloatingText(Vec2 pos, const std::string& text, SDL_Color color, int sizeTier = 1, float duration = 0.85f);
    void spawnHazardZone(Vec2 center, float radius = 62.0f, float chargeTime = 1.25f, float damage = 26.0f);

    const std::vector<SteamCloud>& getSteamClouds() const { return steamClouds; }
    const std::vector<FloatingText>& getFloatingTexts() const { return floatingTexts; }
    std::vector<HazardZone>& getHazardZones() { return hazardZones; }
    const std::vector<HazardZone>& getHazardZones() const { return hazardZones; }

private:
    std::vector<Particle> particles;
    std::vector<LightningArc> lightningArcs;
    std::vector<LaserBeam> laserBeams;
    std::vector<ShockwaveRing> shockwaves;
    std::vector<SteamCloud> steamClouds;
    std::vector<Afterimage> afterimages;
    std::vector<HazardZone> hazardZones;
    std::vector<FloatingText> floatingTexts;
    unsigned int rngState = 1234567u;

    float nextRand01();
};
