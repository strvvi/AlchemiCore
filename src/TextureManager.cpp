#include "TextureManager.h"

#include <SDL_image.h>
#include <cmath>
#include <iostream>
#include <vector>

TextureManager::~TextureManager() {
    shutdown();
}

bool TextureManager::init(SDL_Renderer* renderer) {
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");

    int flags = IMG_INIT_PNG | IMG_INIT_JPG;
    if ((IMG_Init(flags) & IMG_INIT_PNG) == 0) {
        std::cerr << "[Warning] IMG_Init failed (" << IMG_GetError()
                  << "). Falling back to procedural vector rendering.\n";
        return false;
    }
    imgInitialized = true;

    loadTexture(renderer, "chiikawa",  "char_chiikawa.png");
    loadTexture(renderer, "hachiware", "char_hachiware.png");
    loadTexture(renderer, "usagi",     "char_usagi.png");
    loadTexture(renderer, "momonga",   "char_momonga.png");
    loadTexture(renderer, "arena_bg",  "arena_bg.png");
    loadTexture(renderer, "menu_bg",   "menu_bg.png");

    return true;
}

void TextureManager::loadTexture(SDL_Renderer* renderer, const std::string& key, const std::string& filename) {
    if (!renderer) return;

    std::vector<std::string> candidates;
    if (char* basePath = SDL_GetBasePath()) {
        candidates.push_back(std::string(basePath) + "assets/sprites/" + filename);
        SDL_free(basePath);
    }
    candidates.push_back("assets/sprites/" + filename);

    for (const auto& path : candidates) {
        SDL_Texture* tex = IMG_LoadTexture(renderer, path.c_str());
        if (tex) {
            SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
            textures[key] = tex;
            return;
        }
    }

    std::cerr << "[Warning] Could not load texture '" << filename << "' (using vector fallback).\n";
}

SDL_Texture* TextureManager::get(const std::string& key) const {
    auto it = textures.find(key);
    return (it != textures.end()) ? it->second : nullptr;
}

bool TextureManager::drawSprite(SDL_Renderer* renderer,
                                const std::string& key,
                                Vec2 center,
                                float width,
                                float height,
                                double angleDeg,
                                bool flipHorizontal,
                                Uint8 alpha) const {
    SDL_Texture* tex = get(key);
    if (!tex) {
        return false;
    }
    SDL_SetTextureAlphaMod(tex, alpha);
    SDL_SetTextureColorMod(tex, 255, 255, 255);

    SDL_FRect dst{
        center.x - width * 0.5f,
        center.y - height * 0.5f,
        width,
        height
    };
    SDL_RendererFlip flip = flipHorizontal ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
    SDL_RenderCopyExF(renderer, tex, nullptr, &dst, angleDeg, nullptr, flip);
    return true;
}

void TextureManager::shutdown() {
    for (auto& kv : textures) {
        if (kv.second) {
            SDL_DestroyTexture(kv.second);
        }
    }
    textures.clear();

    if (imgInitialized) {
        IMG_Quit();
        imgInitialized = false;
    }
}
