#pragma once

#include "ElementType.h"
#include "GameObject.h"
#include "TextureManager.h"
#include <deque>

class Projectile : public GameObject {
public:
    Projectile(Vec2 startPos,
               Vec2 dir,
               ElementType elem,
               float dmg,
               float speed = Constants::PROJECTILE_SPEED,
               bool isEnemyProj = false,
               bool isCritShot = false,
               int customBulletSkin = 0);

    void update(float dt) override;
    void render(SDL_Renderer* renderer) const override;
    void renderWithTexture(SDL_Renderer* renderer, const TextureManager& textures) const;

    ElementType getElement() const { return element; }
    float getDamage() const { return damage; }
    bool isEnemyProjectile() const { return enemyOwned; }
    bool isCrit() const { return crit; }
    int getBulletSkinId() const { return bulletSkinId; }
    int getOwnerIndex() const { return ownerIndex; }
    void setOwnerIndex(int idx) { ownerIndex = idx; }

private:
    ElementType element;
    float damage;
    float lifetime;
    bool enemyOwned = false;
    bool crit = false;
    int bulletSkinId = 0;
    float spinAngle = 0.0f;
    int ownerIndex = 0;
    std::deque<Vec2> trail;
};
