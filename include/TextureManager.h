#pragma once

#include "ElementType.h"
#include "Vec2.h"
#include <SDL.h>
#include <map>
#include <string>

class TextureManager {
public:
    TextureManager() = default;
    ~TextureManager();

    TextureManager(const TextureManager&) = delete;
    TextureManager& operator=(const TextureManager&) = delete;

    bool init(SDL_Renderer* renderer);
    void shutdown();

    SDL_Texture* get(const std::string& key) const;
    bool has(const std::string& key) const { return get(key) != nullptr; }

    // Draws centered sprite with optional rotation, horizontal flip, and alpha
    bool drawSprite(SDL_Renderer* renderer,
                    const std::string& key,
                    Vec2 center,
                    float width,
                    float height,
                    double angleDeg = 0.0,
                    bool flipHorizontal = false,
                    Uint8 alpha = 255) const;

    // Draws character with equipped skin (falls back cleanly to default character sprite if PNG not yet supplied)
    bool drawCharacterSprite(SDL_Renderer* renderer,
                             CharacterId charId,
                             int skinId,
                             Vec2 center,
                             float width,
                             float height,
                             double angleDeg = 0.0,
                             bool flipHorizontal = false,
                             Uint8 alpha = 255) const;

private:
    void loadTexture(SDL_Renderer* renderer, const std::string& key, const std::string& filename, bool optional = false);

    bool imgInitialized = false;
    std::map<std::string, SDL_Texture*> textures;
};
