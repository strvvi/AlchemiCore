#include "Particle.h"
#include "Constants.h"
#include "RenderUtils.h"

#include <algorithm>
#include <cmath>

void Particle::update(float dt) {
    pos += vel * dt;
    vel *= std::exp(-3.5f * dt);
    life -= dt;
}

void Particle::render(SDL_Renderer* renderer) const {
    if (life <= 0.0f || maxLife <= 0.0f) return;
    float t = std::clamp(life / maxLife, 0.0f, 1.0f);
    Uint8 alpha = static_cast<Uint8>(255.0f * t);
    RenderUtils::drawFilledCircle(renderer, pos, radius * (0.4f + 0.6f * t), color, alpha);
}

void LightningArc::update(float dt) {
    life -= dt;
    seed += 17u;
}

void LightningArc::render(SDL_Renderer* renderer) const {
    if (life <= 0.0f || maxLife <= 0.0f) return;
    float t = std::clamp(life / maxLife, 0.0f, 1.0f);
    Uint8 alpha = static_cast<Uint8>(255.0f * t);
    RenderUtils::drawLightning(renderer, start, end, color, alpha, 7, seed);
}

void LaserBeam::update(float dt) {
    life -= dt;
}

void LaserBeam::render(SDL_Renderer* renderer) const {
    if (life <= 0.0f || maxLife <= 0.0f) return;
    float t = std::clamp(life / maxLife, 0.0f, 1.0f);
    Uint8 outerA = static_cast<Uint8>(140.0f * t);
    Uint8 coreA = static_cast<Uint8>(255.0f * t);
    RenderUtils::drawLineThick(renderer, start, end, 12.0f * t + 2.0f, color, outerA);
    RenderUtils::drawLineThick(renderer, start, end, 4.0f * t + 1.0f, Constants::COLOR_WHITE, coreA);
}

void ShockwaveRing::update(float dt) {
    life -= dt;
}

void ShockwaveRing::render(SDL_Renderer* renderer) const {
    if (life <= 0.0f || maxLife <= 0.0f) return;
    float progress = 1.0f - std::clamp(life / maxLife, 0.0f, 1.0f);
    float currentRadius = startRadius + (endRadius - startRadius) * progress;
    Uint8 alpha = static_cast<Uint8>(240.0f * (1.0f - progress));

    RenderUtils::drawFilledCircle(renderer, center, currentRadius, primaryColor, static_cast<Uint8>(alpha / 5));
    RenderUtils::drawCircleOutline(renderer, center, currentRadius, primaryColor, alpha, 40);
    RenderUtils::drawCircleOutline(renderer, center, currentRadius * 0.82f, secondaryColor, alpha, 32);
}

void SteamCloud::update(float dt) {
    life -= dt;
    pulseTimer += dt;
}

void SteamCloud::render(SDL_Renderer* renderer) const {
    if (life <= 0.0f || maxLife <= 0.0f) return;
    float fade = std::min(1.0f, life / 0.6f);
    float pulse = 0.5f + 0.5f * std::sin(pulseTimer * 3.0f);
    SDL_Color mist{195, 225, 245, 255};

    RenderUtils::drawFilledCircle(renderer, center, radius, mist, static_cast<Uint8>(42.0f * fade));
    RenderUtils::drawCircleOutline(renderer, center, radius, mist, static_cast<Uint8>(120.0f * fade), 40);

    for (int i = 0; i < 4; ++i) {
        float angle = pulseTimer * 0.6f + static_cast<float>(i) * 1.5707963f;
        Vec2 puffPos = center + Vec2{std::cos(angle), std::sin(angle)} * (radius * 0.42f);
        RenderUtils::drawFilledCircle(renderer, puffPos, radius * (0.32f + 0.05f * pulse), mist, static_cast<Uint8>(38.0f * fade));
    }
}

void Afterimage::update(float dt) {
    life -= dt;
}

void Afterimage::render(SDL_Renderer* renderer) const {
    if (life <= 0.0f || maxLife <= 0.0f) return;
    float t = std::clamp(life / maxLife, 0.0f, 1.0f);
    RenderUtils::drawFilledCircle(renderer, pos, radius * (0.65f + 0.35f * t), color, static_cast<Uint8>(110.0f * t));
}

void HazardZone::update(float dt) {
    if (detonated) return;
    timer -= dt;
}

void HazardZone::render(SDL_Renderer* renderer) const {
    if (detonated || maxTime <= 0.0f) return;
    float progress = 1.0f - std::clamp(timer / maxTime, 0.0f, 1.0f);
    SDL_Color warn{255, 65, 65, 255};
    // Translucent danger zone + expanding inner fill circle showing exact detonation timing
    RenderUtils::drawFilledCircle(renderer, center, radius, warn, 35);
    RenderUtils::drawFilledCircle(renderer, center, radius * progress, warn, static_cast<Uint8>(60 + 85 * progress));
    RenderUtils::drawCircleOutline(renderer, center, radius, warn, 235, 32);
    RenderUtils::drawCircleOutline(renderer, center, radius * progress, Constants::COLOR_ELECTRIC, 220, 28);
}

void FloatingText::update(float dt) {
    pos += vel * dt;
    vel *= std::exp(-2.0f * dt);
    life -= dt;
}

// ============================================================================
// ParticleSystem
// ============================================================================

void ParticleSystem::clear() {
    particles.clear();
    lightningArcs.clear();
    laserBeams.clear();
    shockwaves.clear();
    steamClouds.clear();
    afterimages.clear();
    hazardZones.clear();
    floatingTexts.clear();
}

float ParticleSystem::nextRand01() {
    rngState = rngState * 1664525u + 1013904223u;
    return static_cast<float>((rngState >> 8) & 0x00FFFFFF) / static_cast<float>(0x01000000);
}

void ParticleSystem::update(float dt) {
    for (auto& p : particles) p.update(dt);
    for (auto& l : lightningArcs) l.update(dt);
    for (auto& b : laserBeams) b.update(dt);
    for (auto& s : shockwaves) s.update(dt);
    for (auto& c : steamClouds) c.update(dt);
    for (auto& a : afterimages) a.update(dt);
    for (auto& h : hazardZones) h.update(dt);
    for (auto& f : floatingTexts) f.update(dt);

    particles.erase(std::remove_if(particles.begin(), particles.end(), [](const Particle& x) { return !x.isAlive(); }), particles.end());
    lightningArcs.erase(std::remove_if(lightningArcs.begin(), lightningArcs.end(), [](const LightningArc& x) { return !x.isAlive(); }), lightningArcs.end());
    laserBeams.erase(std::remove_if(laserBeams.begin(), laserBeams.end(), [](const LaserBeam& x) { return !x.isAlive(); }), laserBeams.end());
    shockwaves.erase(std::remove_if(shockwaves.begin(), shockwaves.end(), [](const ShockwaveRing& x) { return !x.isAlive(); }), shockwaves.end());
    steamClouds.erase(std::remove_if(steamClouds.begin(), steamClouds.end(), [](const SteamCloud& x) { return !x.isAlive(); }), steamClouds.end());
    afterimages.erase(std::remove_if(afterimages.begin(), afterimages.end(), [](const Afterimage& x) { return !x.isAlive(); }), afterimages.end());
    hazardZones.erase(std::remove_if(hazardZones.begin(), hazardZones.end(), [](const HazardZone& x) { return !x.isAlive(); }), hazardZones.end());
    floatingTexts.erase(std::remove_if(floatingTexts.begin(), floatingTexts.end(), [](const FloatingText& x) { return !x.isAlive(); }), floatingTexts.end());
}

void ParticleSystem::renderGroundEffects(SDL_Renderer* renderer) const {
    for (const auto& c : steamClouds) c.render(renderer);
    for (const auto& h : hazardZones) h.render(renderer);
    for (const auto& a : afterimages) a.render(renderer);
}

void ParticleSystem::renderOverlayEffects(SDL_Renderer* renderer) const {
    for (const auto& s : shockwaves) s.render(renderer);
    for (const auto& b : laserBeams) b.render(renderer);
    for (const auto& l : lightningArcs) l.render(renderer);
    for (const auto& p : particles) p.render(renderer);
}

void ParticleSystem::spawnBurst(Vec2 center, int count, SDL_Color color,
                                float minSpeed, float maxSpeed,
                                float minLife, float maxLife, float radius) {
    constexpr float TWO_PI = 6.28318530718f;
    for (int i = 0; i < count; ++i) {
        float angle = nextRand01() * TWO_PI;
        float speed = minSpeed + (maxSpeed - minSpeed) * nextRand01();
        float life = minLife + (maxLife - minLife) * nextRand01();
        Particle p;
        p.pos = center;
        p.vel = Vec2{std::cos(angle), std::sin(angle)} * speed;
        p.radius = radius * (0.7f + 0.6f * nextRand01());
        p.life = life;
        p.maxLife = life;
        p.color = color;
        particles.push_back(p);
    }
}

void ParticleSystem::spawnLightning(Vec2 start, Vec2 end, SDL_Color color, float duration) {
    LightningArc arc;
    arc.start = start;
    arc.end = end;
    arc.life = duration;
    arc.maxLife = duration;
    arc.color = color;
    arc.seed = rngState + 1u;
    nextRand01();
    lightningArcs.push_back(arc);
}

void ParticleSystem::spawnLaserBeam(Vec2 start, Vec2 end, SDL_Color color, float duration) {
    LaserBeam beam;
    beam.start = start;
    beam.end = end;
    beam.life = duration;
    beam.maxLife = duration;
    beam.color = color;
    laserBeams.push_back(beam);
}

void ParticleSystem::spawnShockwave(Vec2 center, float endRadius, SDL_Color primary, SDL_Color secondary, float duration) {
    ShockwaveRing ring;
    ring.center = center;
    ring.startRadius = 10.0f;
    ring.endRadius = endRadius;
    ring.life = duration;
    ring.maxLife = duration;
    ring.primaryColor = primary;
    ring.secondaryColor = secondary;
    shockwaves.push_back(ring);
}

void ParticleSystem::spawnSteamCloud(Vec2 center, float radius, float duration) {
    SteamCloud cloud;
    cloud.center = center;
    cloud.radius = radius;
    cloud.life = duration;
    cloud.maxLife = duration;
    steamClouds.push_back(cloud);
}

void ParticleSystem::spawnAfterimage(Vec2 pos, float radius, SDL_Color color, float duration) {
    Afterimage img;
    img.pos = pos;
    img.radius = radius;
    img.color = color;
    img.life = duration;
    img.maxLife = duration;
    afterimages.push_back(img);
}

void ParticleSystem::spawnFloatingText(Vec2 pos, const std::string& text, SDL_Color color, int sizeTier, float duration) {
    FloatingText ft;
    ft.pos = pos;
    ft.vel = {(nextRand01() - 0.5f) * 28.0f, -52.0f};
    ft.text = text;
    ft.color = color;
    ft.sizeTier = sizeTier;
    ft.life = duration;
    ft.maxLife = duration;
    floatingTexts.push_back(ft);
}

void ParticleSystem::spawnHazardZone(Vec2 center, float radius, float chargeTime, float damage) {
    HazardZone hz;
    hz.center = center;
    hz.radius = radius;
    hz.timer = chargeTime;
    hz.maxTime = chargeTime;
    hz.damage = damage;
    hz.detonated = false;
    hazardZones.push_back(hz);
}
