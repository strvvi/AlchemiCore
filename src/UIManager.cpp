#include "UIManager.h"
#include "Constants.h"
#include "RenderUtils.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <iostream>
#include <sstream>

namespace {

struct Glyph5x7 {
    char ch;
    std::array<uint8_t, 7> rows;
};

const std::array<uint8_t, 7>& getGlyph(char raw) {
    char c = static_cast<char>(std::toupper(static_cast<unsigned char>(raw)));
    static const Glyph5x7 TABLE[] = {
        {' ', {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
        {'0', {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E}},
        {'1', {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E}},
        {'2', {0x0E, 0x11, 0x01, 0x06, 0x08, 0x10, 0x1F}},
        {'3', {0x1E, 0x01, 0x01, 0x0E, 0x01, 0x01, 0x1E}},
        {'4', {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}},
        {'5', {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E}},
        {'6', {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E}},
        {'7', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08}},
        {'8', {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}},
        {'9', {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C}},
        {'A', {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}},
        {'B', {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E}},
        {'C', {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E}},
        {'D', {0x1C, 0x12, 0x11, 0x11, 0x11, 0x12, 0x1C}},
        {'E', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F}},
        {'F', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10}},
        {'G', {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F}},
        {'H', {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}},
        {'I', {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E}},
        {'J', {0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C}},
        {'K', {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11}},
        {'L', {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F}},
        {'M', {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11}},
        {'N', {0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11}},
        {'O', {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
        {'P', {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10}},
        {'Q', {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D}},
        {'R', {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11}},
        {'S', {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E}},
        {'T', {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04}},
        {'U', {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
        {'V', {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04}},
        {'W', {0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11}},
        {'X', {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11}},
        {'Y', {0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04}},
        {'Z', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F}},
        {':', {0x00, 0x04, 0x04, 0x00, 0x04, 0x04, 0x00}},
        {'/', {0x01, 0x02, 0x02, 0x04, 0x08, 0x08, 0x10}},
        {'-', {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00}},
        {'+', {0x00, 0x04, 0x04, 0x1F, 0x04, 0x04, 0x00}},
        {'%', {0x18, 0x19, 0x02, 0x04, 0x08, 0x13, 0x03}},
        {'|', {0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04}},
        {'[', {0x0E, 0x08, 0x08, 0x08, 0x08, 0x08, 0x0E}},
        {']', {0x0E, 0x02, 0x02, 0x02, 0x02, 0x02, 0x0E}},
        {'!', {0x04, 0x04, 0x04, 0x04, 0x04, 0x00, 0x04}}
    };
    for (const auto& g : TABLE) {
        if (g.ch == c) return g.rows;
    }
    return TABLE[0].rows;
}

bool pointInRect(Vec2 p, const SDL_Rect& r) {
    return p.x >= r.x && p.x <= (r.x + r.w) &&
           p.y >= r.y && p.y <= (r.y + r.h);
}

void drawStatRow(SDL_Renderer* renderer, int x, int y, int filled, int total, SDL_Color col, bool cozy = false) {
    for (int i = 0; i < total; ++i) {
        SDL_Rect seg{x + i * 24, y, 18, 8};
        if (i < filled) {
            SDL_SetRenderDrawColor(renderer, col.r, col.g, col.b, 240);
        } else if (cozy) {
            SDL_SetRenderDrawColor(renderer, 226, 216, 204, 220);
        } else {
            SDL_SetRenderDrawColor(renderer, 42, 54, 76, 175);
        }
        SDL_RenderFillRect(renderer, &seg);
    }
}

void drawMenuBackdrop(SDL_Renderer* renderer, const TextureManager& textures) {
    if (SDL_Texture* bg = textures.get("menu_bg")) {
        SDL_RenderCopy(renderer, bg, nullptr, nullptr);
        // Gentle sunlit cream glaze so foreground pastel cards read effortlessly
        SDL_SetRenderDrawColor(renderer, 255, 253, 246, 28);
        SDL_Rect full{0, 0, Constants::SCREEN_WIDTH, Constants::SCREEN_HEIGHT};
        SDL_RenderFillRect(renderer, &full);
    } else {
        SDL_SetRenderDrawColor(renderer, 248, 244, 236, 255);
        SDL_Rect full{0, 0, Constants::SCREEN_WIDTH, Constants::SCREEN_HEIGHT};
        SDL_RenderFillRect(renderer, &full);
    }
}

struct CozyThemeGuard {
    bool& flag;
    bool prev;
    explicit CozyThemeGuard(bool& f) : flag(f), prev(f) { flag = true; }
    ~CozyThemeGuard() { flag = prev; }
};

SDL_Color remapColorForCozy(SDL_Color c) {
    // Remap pure white & dark-theme neons to warm, high-contrast storybook ink colors on cream cards
    if (c.r >= 240 && c.g >= 240 && c.b >= 240) {
        return {78, 62, 54, c.a};       // Warm Cocoa Brown (#4E3E36)
    }
    if (c.r == Constants::COLOR_TEXT_DIM.r && c.g == Constants::COLOR_TEXT_DIM.g && c.b == Constants::COLOR_TEXT_DIM.b) {
        return {130, 112, 100, c.a};    // Soft Warm Taupe
    }
    if (c.r == Constants::COLOR_REACTOR.r && c.g == Constants::COLOR_REACTOR.g && c.b == Constants::COLOR_REACTOR.b) {
        return {42, 134, 184, c.a};     // Cerulean Sky Blue
    }
    if (c.r == Constants::COLOR_ELECTRIC.r && c.g == Constants::COLOR_ELECTRIC.g && c.b == Constants::COLOR_ELECTRIC.b) {
        return {196, 128, 22, c.a};     // Warm Honey Amber
    }
    if (c.r == Constants::COLOR_ACID.r && c.g == Constants::COLOR_ACID.g && c.b == Constants::COLOR_ACID.b) {
        return {56, 152, 96, c.a};      // Fresh Meadow Mint Green
    }
    if (c.r == Constants::COLOR_WATER.r && c.g == Constants::COLOR_WATER.g && c.b == Constants::COLOR_WATER.b) {
        return {66, 136, 208, c.a};     // Soft Storybook Blue
    }
    if (c.r > 235 && c.g > 200 && c.b < 110) {
        return {196, 128, 22, c.a};     // Warm Honey Gold
    }
    return c;
}

} // namespace

UIManager::~UIManager() {
    shutdown();
}

bool UIManager::init(bool /*headless*/) {
    if (TTF_Init() != 0) {
        std::cerr << "[Warning] TTF_Init failed (" << TTF_GetError()
                  << "). Using built-in 5x7 bitmap font fallback.\n";
        useBitmapFallback = true;
        return true;
    }
    ttfInitialized = true;

    // Prioritize CJK fonts so Traditional Chinese renders cleanly across macOS & Linux
    std::vector<std::string> candidates;
    if (char* basePath = SDL_GetBasePath()) {
        candidates.push_back(std::string(basePath) + "assets/fonts/font.ttf");
        SDL_free(basePath);
    }
    candidates.push_back("assets/fonts/font.ttf");
#ifdef _WIN32
    candidates.push_back("C:/Windows/Fonts/msjhbd.ttc");
    candidates.push_back("C:/Windows/Fonts/msjh.ttc");
    candidates.push_back("C:/Windows/Fonts/msyhbd.ttc");
    candidates.push_back("C:/Windows/Fonts/msyh.ttc");
    candidates.push_back("C:/Windows/Fonts/mingliu.ttc");
#endif
    candidates.push_back("/System/Library/Fonts/STHeiti Medium.ttc");
    candidates.push_back("/System/Library/Fonts/STHeiti Light.ttc");
    candidates.push_back("/System/Library/Fonts/Hiragino Sans GB.ttc");
    candidates.push_back("/System/Library/Fonts/Supplemental/Arial Unicode.ttf");
    candidates.push_back("/System/Library/Fonts/Supplemental/Songti.ttc");
    candidates.push_back("/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc");
    candidates.push_back("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf");

    for (const auto& path : candidates) {
        TTF_Font* test = TTF_OpenFont(path.c_str(), 16);
        if (test) {
            fontSmall = test;
            fontMedium = TTF_OpenFont(path.c_str(), 22);
            fontLarge = TTF_OpenFont(path.c_str(), 42);
            useBitmapFallback = false;
            return true;
        }
    }

    std::cerr << "[Warning] No TTF font found. Using built-in 5x7 bitmap font fallback.\n";
    useBitmapFallback = true;
    return true;
}

void UIManager::clearTextCache() const {
    for (auto& kv : textCache) {
        if (kv.second.tex) {
            SDL_DestroyTexture(kv.second.tex);
        }
    }
    textCache.clear();
}

void UIManager::shutdown() {
    clearTextCache();
    if (fontSmall)  { TTF_CloseFont(fontSmall);  fontSmall = nullptr; }
    if (fontMedium) { TTF_CloseFont(fontMedium); fontMedium = nullptr; }
    if (fontLarge)  { TTF_CloseFont(fontLarge);  fontLarge = nullptr; }
    if (ttfInitialized) {
        TTF_Quit();
        ttfInitialized = false;
    }
}

void UIManager::drawPanel(SDL_Renderer* renderer, const SDL_Rect& rect, SDL_Color accent,
                          bool hovered, Uint8 bgAlpha) const {
    if (cozyTheme) {
        SDL_Color a = remapColorForCozy(accent);
        // Warm pastel drop shadow
        SDL_Rect shadow{rect.x + 4, rect.y + 5, rect.w, rect.h};
        SDL_SetRenderDrawColor(renderer, 128, 106, 90, 48);
        SDL_RenderFillRect(renderer, &shadow);

        // Warm cream storybook card fill
        Uint8 alpha = std::max<Uint8>(bgAlpha, 224);
        SDL_SetRenderDrawColor(renderer,
                               hovered ? 255 : 255,
                               hovered ? 248 : 252,
                               hovered ? 230 : 244,
                               alpha);
        SDL_RenderFillRect(renderer, &rect);

        // Soft pastel top accent ribbon
        SDL_Rect topStrip{rect.x, rect.y, rect.w, 5};
        SDL_SetRenderDrawColor(renderer, a.r, a.g, a.b, hovered ? 245 : 205);
        SDL_RenderFillRect(renderer, &topStrip);

        // Warm cocoa-brown / accent border
        SDL_SetRenderDrawColor(renderer, hovered ? a.r : 156, hovered ? a.g : 134, hovered ? a.b : 118, hovered ? 240 : 185);
        SDL_RenderDrawRect(renderer, &rect);
        if (hovered) {
            SDL_Rect glow{rect.x - 2, rect.y - 2, rect.w + 4, rect.h + 4};
            SDL_SetRenderDrawColor(renderer, a.r, a.g, a.b, 175);
            SDL_RenderDrawRect(renderer, &glow);
        }
        return;
    }

    // Soft drop shadow
    SDL_Rect shadow{rect.x + 5, rect.y + 6, rect.w, rect.h};
    SDL_SetRenderDrawColor(renderer, 4, 8, 16, 120);
    SDL_RenderFillRect(renderer, &shadow);

    // Glassmorphic panel fill
    SDL_SetRenderDrawColor(renderer,
                           hovered ? 28 : 16,
                           hovered ? 42 : 24,
                           hovered ? 64 : 40,
                           bgAlpha);
    SDL_RenderFillRect(renderer, &rect);

    // Top accent bar
    SDL_Rect topStrip{rect.x, rect.y, rect.w, 4};
    SDL_SetRenderDrawColor(renderer, accent.r, accent.g, accent.b, hovered ? 255 : 215);
    SDL_RenderFillRect(renderer, &topStrip);

    // Crisp outer border (+ hover outer glow)
    SDL_SetRenderDrawColor(renderer, accent.r, accent.g, accent.b, hovered ? 255 : 155);
    SDL_RenderDrawRect(renderer, &rect);
    if (hovered) {
        SDL_Rect glow{rect.x - 2, rect.y - 2, rect.w + 4, rect.h + 4};
        SDL_SetRenderDrawColor(renderer, accent.r, accent.g, accent.b, 190);
        SDL_RenderDrawRect(renderer, &glow);
    }
}

void UIManager::drawButton(SDL_Renderer* renderer, const SDL_Rect& rect, const std::string& label,
                           SDL_Color accent, bool hovered, int textTier) const {
    if (cozyTheme) {
        SDL_Color a = remapColorForCozy(accent);
        SDL_Rect shadow{rect.x + 3, rect.y + 4, rect.w, rect.h};
        SDL_SetRenderDrawColor(renderer, 128, 106, 90, 52);
        SDL_RenderFillRect(renderer, &shadow);

        if (hovered) {
            SDL_SetRenderDrawColor(renderer,
                                   static_cast<Uint8>(255 - (255 - a.r) * 0.20f),
                                   static_cast<Uint8>(252 - (252 - a.g) * 0.20f),
                                   static_cast<Uint8>(244 - (244 - a.b) * 0.20f),
                                   248);
        } else {
            SDL_SetRenderDrawColor(renderer, 255, 251, 240, 242);
        }
        SDL_RenderFillRect(renderer, &rect);

        SDL_Rect leftTab{rect.x, rect.y, 7, rect.h};
        SDL_SetRenderDrawColor(renderer, a.r, a.g, a.b, 240);
        SDL_RenderFillRect(renderer, &leftTab);

        SDL_SetRenderDrawColor(renderer, hovered ? a.r : 162, hovered ? a.g : 140, hovered ? a.b : 124, hovered ? 245 : 195);
        SDL_RenderDrawRect(renderer, &rect);
        if (hovered) {
            SDL_Rect outer{rect.x - 1, rect.y - 1, rect.w + 2, rect.h + 2};
            SDL_RenderDrawRect(renderer, &outer);
        }

        int textY = rect.y + (rect.h - (textTier >= 2 ? 26 : 18)) / 2;
        drawText(renderer, label, rect.x + rect.w / 2 + 2, textY, {78, 62, 54, 255}, textTier, true, false);
        return;
    }

    SDL_Rect shadow{rect.x + 4, rect.y + 5, rect.w, rect.h};
    SDL_SetRenderDrawColor(renderer, 4, 8, 16, 130);
    SDL_RenderFillRect(renderer, &shadow);

    if (hovered) {
        SDL_SetRenderDrawColor(renderer,
                               static_cast<Uint8>(accent.r * 0.42f + 25),
                               static_cast<Uint8>(accent.g * 0.42f + 35),
                               static_cast<Uint8>(accent.b * 0.42f + 55),
                               245);
    } else {
        SDL_SetRenderDrawColor(renderer, 20, 32, 52, 235);
    }
    SDL_RenderFillRect(renderer, &rect);

    SDL_Rect leftTab{rect.x, rect.y, 6, rect.h};
    SDL_SetRenderDrawColor(renderer, accent.r, accent.g, accent.b, 255);
    SDL_RenderFillRect(renderer, &leftTab);

    SDL_SetRenderDrawColor(renderer, accent.r, accent.g, accent.b, hovered ? 255 : 190);
    SDL_RenderDrawRect(renderer, &rect);
    if (hovered) {
        SDL_Rect outer{rect.x - 2, rect.y - 2, rect.w + 4, rect.h + 4};
        SDL_RenderDrawRect(renderer, &outer);
    }

    int textY = rect.y + (rect.h - (textTier >= 2 ? 26 : 18)) / 2;
    drawText(renderer, label, rect.x + rect.w / 2, textY, Constants::COLOR_WHITE, textTier, true);
}

void UIManager::drawBitmapText(SDL_Renderer* renderer, const std::string& text,
                               int x, int y, SDL_Color color, int scale, bool centered) const {
    if (text.empty()) return;
    const int charAdvance = 6 * scale;
    const int totalW = static_cast<int>(text.size()) * charAdvance - scale;
    int startX = centered ? (x - totalW / 2) : x;

    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    for (size_t i = 0; i < text.size(); ++i) {
        const auto& rows = getGlyph(text[i]);
        int gx = startX + static_cast<int>(i) * charAdvance;
        for (int row = 0; row < 7; ++row) {
            uint8_t bits = rows[static_cast<size_t>(row)];
            for (int col = 0; col < 5; ++col) {
                if (bits & (1u << (4 - col))) {
                    SDL_Rect px{gx + col * scale, y + row * scale, scale, scale};
                    SDL_RenderFillRect(renderer, &px);
                }
            }
        }
    }
}

void UIManager::drawText(SDL_Renderer* renderer, const std::string& text,
                         int x, int y, SDL_Color color, int sizeTier, bool centered, bool shadow) const {
    if (text.empty()) return;

    TTF_Font* font = fontSmall;
    int bitmapScale = 2;
    if (sizeTier == 2) {
        font = fontMedium;
        bitmapScale = 3;
    } else if (sizeTier >= 3) {
        font = fontLarge;
        bitmapScale = 5;
    }

    if (useBitmapFallback || !font) {
        drawBitmapText(renderer, text, x, y, color, bitmapScale, centered);
        return;
    }

    if (textCache.size() > 320) {
        clearTextCache();
    }

    std::string key = std::to_string(sizeTier) + "|" + text;
    auto it = textCache.find(key);
    if (it == textCache.end()) {
        SDL_Surface* surf = TTF_RenderUTF8_Blended(font, text.c_str(), {255, 255, 255, 255});
        if (!surf) {
            drawBitmapText(renderer, text, x, y, color, bitmapScale, centered);
            return;
        }
        SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
        CachedText entry{tex, surf->w, surf->h};
        SDL_FreeSurface(surf);
        if (!tex) return;
        SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
        it = textCache.emplace(std::move(key), entry).first;
    }

    const CachedText& ct = it->second;
    int drawX = centered ? (x - ct.w / 2) : x;
    SDL_Color drawCol = cozyTheme ? remapColorForCozy(color) : color;

    if (shadow) {
        if (cozyTheme) {
            SDL_SetTextureColorMod(ct.tex, 255, 252, 244);
            SDL_SetTextureAlphaMod(ct.tex, static_cast<Uint8>(drawCol.a * 0.70f));
            SDL_Rect sDst{drawX + 1, y + 1, ct.w, ct.h};
            SDL_RenderCopy(renderer, ct.tex, nullptr, &sDst);
        } else {
            SDL_SetTextureColorMod(ct.tex, 6, 10, 18);
            SDL_SetTextureAlphaMod(ct.tex, static_cast<Uint8>(drawCol.a * 0.75f));
            SDL_Rect sDst{drawX + 2, y + 2, ct.w, ct.h};
            SDL_RenderCopy(renderer, ct.tex, nullptr, &sDst);
        }
    }

    SDL_SetTextureColorMod(ct.tex, drawCol.r, drawCol.g, drawCol.b);
    SDL_SetTextureAlphaMod(ct.tex, drawCol.a);
    SDL_Rect dst{drawX, y, ct.w, ct.h};
    SDL_RenderCopy(renderer, ct.tex, nullptr, &dst);
}

void UIManager::renderFloatingTexts(SDL_Renderer* renderer, const ParticleSystem& particles) const {
    for (const auto& ft : particles.getFloatingTexts()) {
        if (!ft.isAlive() || ft.maxLife <= 0.0f) continue;
        float t = std::clamp(ft.life / ft.maxLife, 0.0f, 1.0f);
        SDL_Color c = ft.color;
        c.a = static_cast<Uint8>(255.0f * std::min(1.0f, t * 1.4f));
        drawText(renderer, ft.text, static_cast<int>(ft.pos.x), static_cast<int>(ft.pos.y), c, ft.sizeTier, true);
    }
}

void UIManager::renderEdgeWarnings(SDL_Renderer* renderer,
                                   const std::vector<std::unique_ptr<Enemy>>& enemies,
                                   float time) const {
    float blink = 0.5f + 0.5f * std::sin(time * 12.0f);
    Uint8 alpha = static_cast<Uint8>(120.0f + 125.0f * blink);

    for (const auto& e : enemies) {
        if (!e || !e->isAlive()) continue;
        Vec2 p = e->getPos();
        if (p.x >= 10.0f && p.x <= Constants::SCREEN_WIDTH - 10.0f &&
            p.y >= 10.0f && p.y <= Constants::SCREEN_HEIGHT - 10.0f) {
            continue;
        }
        Vec2 clamped{
            std::clamp(p.x, 22.0f, static_cast<float>(Constants::SCREEN_WIDTH) - 22.0f),
            std::clamp(p.y, 22.0f, static_cast<float>(Constants::SCREEN_HEIGHT) - 22.0f)
        };
        SDL_Color warnCol = e->isBoss() ? Constants::COLOR_ELECTRIC : Constants::COLOR_DANGER;
        float r = e->isBoss() ? 11.0f : 7.0f;
        RenderUtils::drawFilledCircle(renderer, clamped, r, warnCol, alpha);
        RenderUtils::drawCircleOutline(renderer, clamped, r + 3.0f, Constants::COLOR_WHITE, alpha, 12);
    }
}

void UIManager::renderUltCutIn(SDL_Renderer* renderer, const UltCutIn& cutIn, const TextureManager& textures) const {
    if (!cutIn.active || cutIn.timer <= 0.0f || cutIn.maxDuration <= 0.0f) return;

    float elapsed = cutIn.maxDuration - cutIn.timer;
    float p = std::clamp(elapsed / cutIn.maxDuration, 0.0f, 1.0f);

    // Smooth ease-out slide in (0..0.22), hold (0.22..0.75), slide/fade out (0.75..1.0)
    float slide = 1.0f;
    float alphaF = 1.0f;
    if (p < 0.22f) {
        float t = p / 0.22f;
        slide = 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
        alphaF = t;
    } else if (p > 0.75f) {
        float t = (p - 0.75f) / 0.25f;
        slide = 1.0f + t * 0.35f;
        alphaF = 1.0f - t;
    }

    Uint8 bandAlpha = static_cast<Uint8>(210.0f * alphaF);
    Uint8 glowAlpha = static_cast<Uint8>(245.0f * alphaF);

    // Full-width dramatic horizontal cut-in ribbon
    const int bandY = 235;
    const int bandH = 128;
    SDL_Rect ribbon{0, bandY, Constants::SCREEN_WIDTH, bandH};
    SDL_SetRenderDrawColor(renderer, 10, 16, 28, bandAlpha);
    SDL_RenderFillRect(renderer, &ribbon);

    // Top & bottom glowing accent borders
    SDL_Rect topBar{0, bandY, Constants::SCREEN_WIDTH, 5};
    SDL_Rect botBar{0, bandY + bandH - 5, Constants::SCREEN_WIDTH, 5};
    SDL_SetRenderDrawColor(renderer, cutIn.accentColor.r, cutIn.accentColor.g, cutIn.accentColor.b, glowAlpha);
    SDL_RenderFillRect(renderer, &topBar);
    SDL_RenderFillRect(renderer, &botBar);

    // Dynamic anime speed streaks flying horizontally
    for (int i = 0; i < 10; ++i) {
        int ly = bandY + 14 + (i * 11);
        int lx = static_cast<int>(std::fmod(elapsed * (900.0f + i * 110.0f) + i * 190.0f,
                                            static_cast<float>(Constants::SCREEN_WIDTH + 300))) - 220;
        SDL_Rect streak{lx, ly, 160 + (i % 3) * 60, 2};
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, static_cast<Uint8>(90.0f * alphaF));
        SDL_RenderFillRect(renderer, &streak);
    }

    // Large character portrait sliding in from the left!
    float spriteX = -100.0f + 500.0f * slide;
    float spriteY = static_cast<float>(bandY + bandH / 2);
    RenderUtils::drawFilledCircle(renderer, {spriteX, spriteY}, 78.0f, cutIn.accentColor, static_cast<Uint8>(95.0f * alphaF));
    RenderUtils::drawCircleOutline(renderer, {spriteX, spriteY}, 78.0f, Constants::COLOR_WHITE, glowAlpha, 36);
    textures.drawSprite(renderer, cutIn.spriteKey, {spriteX, spriteY}, 148.0f, 148.0f, 0.0, true, static_cast<Uint8>(255.0f * alphaF));

    // Character Name & Skill Callout sliding in beside portrait
    int textX = static_cast<int>(spriteX + 106.0f);
    SDL_Color titleCol = cutIn.accentColor;
    titleCol.a = static_cast<Uint8>(255.0f * alphaF);
    SDL_Color subCol = Constants::COLOR_WHITE;
    subCol.a = static_cast<Uint8>(255.0f * alphaF);

    drawText(renderer, cutIn.charName, textX, bandY + 20, titleCol, 3, false);
    drawText(renderer, cutIn.skillLine, textX, bandY + 76, subCol, 2, false);
}

void UIManager::renderHUD(SDL_Renderer* renderer,
                          const ReactorCore& reactor,
                          const Player& player,
                          const WaveManager& waveManager,
                          const ReactionSystem& reactionSystem,
                          const ShopManager& shop,
                          const std::vector<std::unique_ptr<Enemy>>& enemies,
                          const TextureManager& textures,
                          int score,
                          int highScore,
                          bool muted,
                          bool hardMode) const {
    const CharacterProfile& prof = player.getProfile();
    int gold = shop.getGold();

    // 1) Top-left HUD Card: Avatar + Player HP + Reactor HP + Status
    bool hasStatus = reactor.hasShield() || player.isReviving() || player.isInStasis();
    SDL_Rect topLeftCard{16, 12, 326, hasStatus ? 116 : 94};
    drawPanel(renderer, topLeftCard, prof.accentColor, false, 195);

    textures.drawCharacterSprite(renderer, prof.id, player.getSkinId(), {48.0f, 54.0f}, 50.0f, 50.0f, 0.0, false, 255);

    const int barX = 82;
    const int barW = 244;

    // Player HP bar
    float pRatio = std::clamp(player.getHp() / player.getMaxHp(), 0.0f, 1.0f);
    SDL_Color pCol = (pRatio > 0.35f) ? Constants::COLOR_ACID : Constants::COLOR_DANGER;
    std::ostringstream pLabel;
    pLabel << prof.name << " HP：" << static_cast<int>(std::ceil(player.getHp())) << "/" << static_cast<int>(player.getMaxHp());
    drawText(renderer, pLabel.str(), barX, 18, Constants::COLOR_WHITE, 1, false);
    SDL_Rect pBg{barX, 38, barW, 13};
    SDL_Rect pFill{barX + 1, 39, static_cast<int>((barW - 2) * pRatio), 11};
    SDL_SetRenderDrawColor(renderer, 16, 22, 34, 235);
    SDL_RenderFillRect(renderer, &pBg);
    SDL_SetRenderDrawColor(renderer, pCol.r, pCol.g, pCol.b, 240);
    SDL_RenderFillRect(renderer, &pFill);

    // Reactor HP bar
    float hpRatio = std::clamp(reactor.getHp() / reactor.getMaxHp(), 0.0f, 1.0f);
    SDL_Color hpColor = (hpRatio > 0.35f) ? Constants::COLOR_REACTOR : Constants::COLOR_DANGER;
    std::ostringstream hpLabel;
    hpLabel << "反應爐 HP：" << static_cast<int>(std::ceil(reactor.getHp())) << "/" << static_cast<int>(reactor.getMaxHp());
    drawText(renderer, hpLabel.str(), barX, 56, Constants::COLOR_TEXT_DIM, 1, false);
    SDL_Rect hpBg{barX, 76, barW, 13};
    SDL_Rect hpFill{barX + 1, 77, static_cast<int>((barW - 2) * hpRatio), 11};
    SDL_SetRenderDrawColor(renderer, 16, 22, 34, 235);
    SDL_RenderFillRect(renderer, &hpBg);
    SDL_SetRenderDrawColor(renderer, hpColor.r, hpColor.g, hpColor.b, 240);
    SDL_RenderFillRect(renderer, &hpFill);

    if (player.isReviving()) {
        std::ostringstream rv;
        rv << "復活讀條中 (" << static_cast<int>(std::ceil(player.getReviveTimer())) << "秒) 按[B]秒換裝!";
        drawText(renderer, rv.str(), barX, 94, {255, 220, 75, 255}, 1, false);
    } else if (player.isInStasis()) {
        std::ostringstream st;
        st << "凝時屏障無敵 (" << static_cast<int>(std::ceil(player.getStasisTimer())) << "秒)";
        drawText(renderer, st.str(), barX, 94, Constants::COLOR_REACTOR, 1, false);
    } else if (reactor.hasShield()) {
        std::ostringstream shieldLabel;
        shieldLabel << "核心護盾生效 (" << static_cast<int>(std::ceil(reactor.getShieldTime())) << "秒)";
        drawText(renderer, shieldLabel.str(), barX, 94, Constants::COLOR_ELECTRIC, 1, false);
    }

    // 2) Top-center Chapter & Wave Pill + Boss HP Bar
    ChapterConfig chap = WaveManager::getChapterConfig(waveManager.getCurrentChapter());
    SDL_Rect waveCard{Constants::SCREEN_WIDTH / 2 - 255, 12, 510, 44};
    drawPanel(renderer, waveCard, Constants::COLOR_REACTOR, false, 195);

    std::ostringstream waveText;
    if (hardMode) waveText << "[困難] ";
    waveText << "Ch." << chap.number << " " << chap.name
             << "｜關卡 " << waveManager.getCurrentSubStage() << "-" << waveManager.getCurrentWave();
    if (waveManager.isBossWave()) {
        if (!waveManager.isSpawningFinished()) {
            waveText << "｜頭目戰 " << static_cast<int>(std::ceil(waveManager.getTimeRemaining())) << "秒";
        } else {
            waveText << "｜頭目清場";
        }
    } else if (!waveManager.isSpawningFinished()) {
        waveText << "｜" << static_cast<int>(std::ceil(waveManager.getTimeRemaining())) << "秒";
    } else {
        waveText << "｜清場";
    }
    drawText(renderer, waveText.str(), Constants::SCREEN_WIDTH / 2, 22, Constants::COLOR_WHITE, 2, true);

    int aliveBosses = 0;
    float bossHpSum = 0.0f;
    float bossMaxSum = 0.0f;
    bool anyBossEnraged = false;
    for (const auto& e : enemies) {
        if (e && e->isAlive() && e->isBoss()) {
            ++aliveBosses;
            bossHpSum += e->getHp();
            bossMaxSum += e->getMaxHp();
            if (e->isEnraged()) anyBossEnraged = true;
        }
    }
    if (aliveBosses > 0 && bossMaxSum > 0.0f) {
        const int bossW = 460;
        const int bossH = 18;
        const int bossX = (Constants::SCREEN_WIDTH - bossW) / 2;
        const int bossY = 64;
        float bRatio = std::clamp(bossHpSum / bossMaxSum, 0.0f, 1.0f);

        SDL_Rect bBg{bossX, bossY, bossW, bossH};
        SDL_Rect bFill{bossX + 2, bossY + 2, static_cast<int>((bossW - 4) * bRatio), bossH - 4};
        SDL_SetRenderDrawColor(renderer, 30, 14, 24, 230);
        SDL_RenderFillRect(renderer, &bBg);
        SDL_Color barCol = anyBossEnraged ? Constants::COLOR_ELECTRIC : SDL_Color{245, 65, 115, 255};
        SDL_SetRenderDrawColor(renderer, barCol.r, barCol.g, barCol.b, 245);
        SDL_RenderFillRect(renderer, &bFill);
        SDL_SetRenderDrawColor(renderer, 255, 170, 195, 240);
        SDL_RenderDrawRect(renderer, &bBg);
        std::ostringstream bLbl;
        bLbl << chap.bossName;
        if (aliveBosses > 1) bLbl << " x" << aliveBosses;
        bLbl << "（" << waveManager.getBossesSpawned() << "/" << waveManager.getBossesTarget() << "）";
        if (anyBossEnraged) bLbl << "【二階段狂暴！】";
        drawText(renderer, bLbl.str(), Constants::SCREEN_WIDTH / 2, bossY + 20, barCol, 1, true);
    }

    // 3) Top-right Score, Gold & Combo Card
    SDL_Rect scoreCard{Constants::SCREEN_WIDTH - 246, 12, 230, reactionSystem.getCombo() > 0 ? 112 : 90};
    drawPanel(renderer, scoreCard, Constants::COLOR_ELECTRIC, false, 195);

    std::ostringstream scoreText;
    scoreText << "分數：" << score;
    drawText(renderer, scoreText.str(), scoreCard.x + 16, scoreCard.y + 10, Constants::COLOR_WHITE, 2, false);

    std::ostringstream goldText;
    goldText << "金幣：" << gold << " G  [B 商店]";
    drawText(renderer, goldText.str(), scoreCard.x + 16, scoreCard.y + 40, {255, 220, 75, 255}, 1, false);

    std::ostringstream bestText;
    bestText << "最高紀錄：" << std::max(score, highScore);
    drawText(renderer, bestText.str(), scoreCard.x + 16, scoreCard.y + 62, Constants::COLOR_TEXT_DIM, 1, false);

    if (reactionSystem.getCombo() > 0) {
        std::ostringstream comboText;
        comboText << "連鎖 COMBO x" << reactionSystem.getCombo();
        drawText(renderer, comboText.str(), scoreCard.x + 16, scoreCard.y + 84, Constants::COLOR_ELECTRIC, 1, false);
    }

    // 4) Bottom-left Cooldown Card (Dash + Skill)
    SDL_Rect cdCard{16, Constants::SCREEN_HEIGHT - 96, 206, 82};
    drawPanel(renderer, cdCard, prof.accentColor, false, 195);

    const int cdX = 28;
    const int cdW = 182;
    const int cdH = 10;

    float dashRatio = player.getDashCooldownRatio();
    drawText(renderer, dashRatio >= 0.999f ? "衝刺 [空白鍵] 就緒" : "衝刺冷卻中...",
             cdX, Constants::SCREEN_HEIGHT - 86,
             dashRatio >= 0.999f ? Constants::COLOR_REACTOR : Constants::COLOR_TEXT_DIM, 1, false);
    SDL_Rect dashBg{cdX, Constants::SCREEN_HEIGHT - 64, cdW, cdH};
    SDL_Rect dashFg{cdX + 1, Constants::SCREEN_HEIGHT - 63, static_cast<int>((cdW - 2) * dashRatio), cdH - 2};
    SDL_SetRenderDrawColor(renderer, 16, 22, 34, 230);
    SDL_RenderFillRect(renderer, &dashBg);
    SDL_SetRenderDrawColor(renderer, 0, 229, 255, 235);
    SDL_RenderFillRect(renderer, &dashFg);

    float skillRatio = player.getSkillCooldownRatio();
    SDL_Color skillCol = prof.accentColor;
    drawText(renderer, skillRatio >= 0.999f ? "專屬技 [右鍵/E] 就緒" : "專屬技冷卻中...",
             cdX, Constants::SCREEN_HEIGHT - 48,
             skillRatio >= 0.999f ? skillCol : Constants::COLOR_TEXT_DIM, 1, false);
    SDL_Rect skillBg{cdX, Constants::SCREEN_HEIGHT - 26, cdW, cdH};
    SDL_Rect skillFg{cdX + 1, Constants::SCREEN_HEIGHT - 25, static_cast<int>((cdW - 2) * skillRatio), cdH - 2};
    SDL_SetRenderDrawColor(renderer, 16, 22, 34, 230);
    SDL_RenderFillRect(renderer, &skillBg);
    SDL_SetRenderDrawColor(renderer, skillCol.r, skillCol.g, skillCol.b, 235);
    SDL_RenderFillRect(renderer, &skillFg);

    // 5) Bottom-center 4 Element Slots + Reaction Quick Bar
    constexpr ElementType slots[4] = {
        ElementType::FIRE,
        ElementType::WATER,
        ElementType::ELECTRIC,
        ElementType::ACID
    };
    const int slotW = 116;
    const int slotH = 42;
    const int gap = 12;
    const int totalW = 4 * slotW + 3 * gap;
    const int startX = (Constants::SCREEN_WIDTH - totalW) / 2;
    const int slotY = Constants::SCREEN_HEIGHT - 78;

    for (int i = 0; i < 4; ++i) {
        bool active = (player.getCurrentElement() == slots[i]);
        SDL_Color col = getElementColor(slots[i]);
        SDL_Rect box{startX + i * (slotW + gap), slotY, slotW, slotH};
        drawPanel(renderer, box, col, active, active ? 235 : 185);
        if (active) {
            SDL_SetRenderDrawColor(renderer, col.r, col.g, col.b, 65);
            SDL_RenderFillRect(renderer, &box);
        }

        std::ostringstream label;
        label << "[" << (i + 1) << "] " << getElementName(slots[i]);
        drawText(renderer, label.str(), box.x + box.w / 2, box.y + 11,
                 active ? Constants::COLOR_WHITE : col, 1, true);
    }

    // 6) Bottom-right Single-Slot Clutch Survival Gear HUD
    SDL_Rect clutchCard{Constants::SCREEN_WIDTH - 246, Constants::SCREEN_HEIGHT - 96, 230, 82};
    ClutchGearId eq = shop.getEquippedClutchGear();
    const ClutchGearItem* cInfo = shop.getClutchItemInfo(eq);
    SDL_Color clutchAccent = cInfo ? cInfo->accentColor : Constants::COLOR_TEXT_DIM;
    drawPanel(renderer, clutchCard, clutchAccent, false, 195);

    if (!cInfo) {
        drawText(renderer, "保命裝備欄 (0/1)：空", clutchCard.x + 14, clutchCard.y + 12, Constants::COLOR_TEXT_DIM, 1, false);
        drawText(renderer, "按 [B] 即時開商店購買", clutchCard.x + 14, clutchCard.y + 38, Constants::COLOR_WHITE, 1, false);
        drawText(renderer, "賢者護符 / 免死結晶 / 凝時屏障", clutchCard.x + 14, clutchCard.y + 58, {255, 215, 75, 255}, 1, false);
    } else {
        float rem = shop.getClutchCooldownRemaining(eq);
        float maxCd = shop.getClutchCooldownMax(eq);
        float readyRatio = 1.0f - std::clamp(rem / std::max(1.0f, maxCd), 0.0f, 1.0f);

        std::ostringstream cTitle;
        cTitle << "保命裝：" << cInfo->name;
        if (eq == ClutchGearId::STASIS_SHIELD) cTitle << " [Q]";
        drawText(renderer, cTitle.str(), clutchCard.x + 14, clutchCard.y + 10, cInfo->accentColor, 1, false);

        std::ostringstream cState;
        if (rem <= 0.0f) {
            cState << "就緒！(按[B]可即時賣出換裝)";
        } else {
            cState << "冷卻中 " << static_cast<int>(std::ceil(rem)) << "秒 (按[B]秒換裝!)";
        }
        drawText(renderer, cState.str(), clutchCard.x + 14, clutchCard.y + 34,
                 rem <= 0.0f ? Constants::COLOR_ACID : Constants::COLOR_ELECTRIC, 1, false);

        SDL_Rect cBg{clutchCard.x + 14, clutchCard.y + 60, 202, 10};
        SDL_Rect cFg{clutchCard.x + 15, clutchCard.y + 61, static_cast<int>(200 * readyRatio), 8};
        SDL_SetRenderDrawColor(renderer, 16, 22, 34, 230);
        SDL_RenderFillRect(renderer, &cBg);
        SDL_SetRenderDrawColor(renderer, cInfo->accentColor.r, cInfo->accentColor.g, cInfo->accentColor.b, 235);
        SDL_RenderFillRect(renderer, &cFg);
    }

    drawText(renderer,
             muted ? "[M 音樂:關] [5~8 表情]  水+雷:感電  火+酸:爆燃  水+火:蒸氣  雷+火:雷射  水+酸:腐蝕  雷+酸:電解"
                   : "[M 音樂:開] [5~8 表情]  水+雷:感電  火+酸:爆燃  水+火:蒸氣  雷+火:雷射  水+酸:腐蝕  雷+酸:電解",
             Constants::SCREEN_WIDTH / 2, Constants::SCREEN_HEIGHT - 26,
             Constants::COLOR_TEXT_DIM, 1, true);
}

void UIManager::renderEmoteBubble(SDL_Renderer* renderer,
                                  const TextureManager& textures,
                                  Vec2 anchorPos,
                                  const ActiveEmoteBubble& bubble) const {
    if (!bubble.active()) return;
    const EmoteInfo& em = Cosmetics::getEmoteInfo(bubble.emoteId);

    float elapsed = bubble.maxDuration - bubble.timer;
    float popScale = (elapsed < 0.16f) ? (0.55f + 0.55f * (elapsed / 0.16f)) : 1.0f;
    if (elapsed >= 0.16f && elapsed < 0.24f) {
        popScale = 1.10f - 0.10f * ((elapsed - 0.16f) / 0.08f);
    }
    float fade = (bubble.timer < 0.35f) ? std::clamp(bubble.timer / 0.35f, 0.0f, 1.0f) : 1.0f;
    float floatY = std::sin(elapsed * 5.0f) * 3.0f;
    Uint8 alpha = static_cast<Uint8>(245.0f * fade);

    const bool hasImg = textures.has(em.spriteKey);
    int bw = static_cast<int>((hasImg ? 88.0f : 112.0f) * popScale);
    int bh = static_cast<int>((hasImg ? 88.0f : 42.0f) * popScale);
    int bx = static_cast<int>(anchorPos.x) - bw / 2;
    int by = static_cast<int>(anchorPos.y - 52.0f + floatY) - bh;

    SDL_Rect rect{bx, by, bw, bh};
    SDL_SetRenderDrawColor(renderer, 255, 252, 244, static_cast<Uint8>(240.0f * fade));
    SDL_RenderFillRect(renderer, &rect);
    SDL_SetRenderDrawColor(renderer, em.accentColor.r, em.accentColor.g, em.accentColor.b, alpha);
    SDL_RenderDrawRect(renderer, &rect);
    SDL_Rect inner{bx + 1, by + 1, std::max(0, bw - 2), std::max(0, bh - 2)};
    SDL_RenderDrawRect(renderer, &inner);

    // Little speech tail pointing down toward hero
    Vec2 tailCenter{anchorPos.x, static_cast<float>(by + bh + 3)};
    RenderUtils::drawFilledCircle(renderer, tailCenter, 4.0f * popScale, em.accentColor, alpha);

    if (hasImg) {
        textures.drawSprite(renderer, em.spriteKey,
                            {static_cast<float>(bx + bw / 2), static_cast<float>(by + bh / 2)},
                            static_cast<float>(bw - 10), static_cast<float>(bh - 10), 0.0, false, alpha);
    } else {
        SDL_Color txtCol = em.accentColor;
        txtCol.a = alpha;
        drawText(renderer, em.bubbleText, bx + bw / 2, by + bh / 2 - 10, txtCol, 1, true, true);
    }
}

SDL_Rect UIManager::getStartButtonRect() const {
    return {Constants::SCREEN_WIDTH / 2 - 470, 532, 300, 52};
}

SDL_Rect UIManager::getCoopModeButtonRect() const {
    return {Constants::SCREEN_WIDTH / 2 - 150, 532, 300, 52};
}

SDL_Rect UIManager::getDuelModeButtonRect() const {
    return {Constants::SCREEN_WIDTH / 2 + 170, 532, 300, 52};
}

SDL_Rect UIManager::getHelpButtonRect() const {
    return {Constants::SCREEN_WIDTH / 2 - 470, 600, 224, 44};
}

SDL_Rect UIManager::getDifficultyButtonRect() const {
    return {Constants::SCREEN_WIDTH / 2 - 232, 600, 224, 44};
}

SDL_Rect UIManager::getAutoFireButtonRect() const {
    return {Constants::SCREEN_WIDTH / 2 + 6, 600, 224, 44};
}

SDL_Rect UIManager::getAudioButtonRect() const {
    return {Constants::SCREEN_WIDTH / 2 + 244, 600, 226, 44};
}

SDL_Rect UIManager::getHelpBackButtonRect() const {
    return {Constants::SCREEN_WIDTH / 2 - 320, 636, 290, 50};
}

SDL_Rect UIManager::getHelpStartButtonRect() const {
    return {Constants::SCREEN_WIDTH / 2 + 30, 636, 290, 50};
}

bool UIManager::hitTestStartButton(Vec2 mousePos) const { return pointInRect(mousePos, getStartButtonRect()); }
bool UIManager::hitTestCoopModeButton(Vec2 mousePos) const { return pointInRect(mousePos, getCoopModeButtonRect()); }
bool UIManager::hitTestDuelModeButton(Vec2 mousePos) const { return pointInRect(mousePos, getDuelModeButtonRect()); }
bool UIManager::hitTestHelpButton(Vec2 mousePos) const { return pointInRect(mousePos, getHelpButtonRect()); }
bool UIManager::hitTestDifficultyButton(Vec2 mousePos) const { return pointInRect(mousePos, getDifficultyButtonRect()); }
bool UIManager::hitTestAutoFireButton(Vec2 mousePos) const { return pointInRect(mousePos, getAutoFireButtonRect()); }
bool UIManager::hitTestAudioButton(Vec2 mousePos) const { return pointInRect(mousePos, getAudioButtonRect()); }
bool UIManager::hitTestHelpBackButton(Vec2 mousePos) const { return pointInRect(mousePos, getHelpBackButtonRect()); }
bool UIManager::hitTestHelpStartButton(Vec2 mousePos) const { return pointInRect(mousePos, getHelpStartButtonRect()); }

void UIManager::renderMenu(SDL_Renderer* renderer,
                           const TextureManager& textures,
                           const SaveManager& save,
                           Vec2 mousePos,
                           int highScore,
                           bool hardMode,
                           bool /*autoFireMode*/,
                           bool audioMuted,
                           float menuTime) const {
    CozyThemeGuard guard(cozyTheme);
    drawMenuBackdrop(renderer, textures);

    // Airy floating cream storybook showcase card (plenty of breathing room!)
    SDL_Rect heroCard{Constants::SCREEN_WIDTH / 2 - 470, 58, 940, 442};
    drawPanel(renderer, heroCard, {90, 185, 234, 255}, false, 222);

    drawText(renderer, "ALCHEMICORE：元素防衛戰", Constants::SCREEN_WIDTH / 2, 86, {42, 134, 184, 255}, 3, true);
    drawText(renderer, "四元素連鎖反應 × 討伐史萊姆冒險", Constants::SCREEN_WIDTH / 2, 146, {108, 90, 78, 255}, 2, true);

    std::ostringstream meta;
    if (highScore > 0) {
        meta << "★ 最高紀錄：" << highScore << " 分   ｜   ";
    }
    meta << "星光幣：" << save.getStarCoins() << " ★G";
    drawText(renderer, meta.str(), Constants::SCREEN_WIDTH / 2, 188, {196, 128, 22, 255}, 2, true);

    // Showcase all 7 cute heroes (with their equipped skins!) bobbing happily in the center!
    for (int i = 0; i < CHARACTER_COUNT; ++i) {
        CharacterId cid = static_cast<CharacterId>(i);
        CharacterProfile p = getCharacterProfile(cid);
        int eqSkin = save.getEquippedSkin(cid);
        float cx = Constants::CENTER_X - 384.0f + static_cast<float>(i) * 128.0f;
        float bob = std::sin(menuTime * 3.2f + static_cast<float>(i) * 0.9f) * 5.0f;
        Vec2 pos{cx, 316.0f + bob};

        RenderUtils::drawFilledCircle(renderer, {cx, 318.0f}, 44.0f, p.accentColor, 48);
        RenderUtils::drawCircleOutline(renderer, {cx, 318.0f}, 44.0f, p.accentColor, 185, 28);
        textures.drawCharacterSprite(renderer, cid, eqSkin, pos, 84.0f, 84.0f, 0.0, false, 255);
        drawText(renderer, p.name, static_cast<int>(cx), 374, {78, 62, 54, 255}, 1, true);
        drawText(renderer, eqSkin > 0 ? Cosmetics::getSkinInfo(cid, eqSkin).name : p.weaponLabel,
                 static_cast<int>(cx), 398, eqSkin > 0 ? SDL_Color{196, 128, 22, 255} : SDL_Color{130, 112, 100, 255}, 1, true);
    }

    SDL_Rect startBtn = getStartButtonRect();
    SDL_Rect coopBtn  = getCoopModeButtonRect();
    SDL_Rect duelBtn  = getDuelModeButtonRect();
    SDL_Rect helpBtn  = getHelpButtonRect();
    SDL_Rect diffBtn  = getDifficultyButtonRect();
    SDL_Rect cosBtn   = getAutoFireButtonRect(); // Reclaimed 3rd bottom slot for Cosmetic & Emote Shop!
    SDL_Rect audioBtn = getAudioButtonRect();

    // Top Row: 3 Main Game Modes side-by-side!
    drawButton(renderer, startBtn, "單人故事闖關 [SPACE]", {90, 185, 234, 255},  pointInRect(mousePos, startBtn), 2);
    drawButton(renderer, coopBtn,  "雙人合作闖關 [C]",     {92, 192, 134, 255},  pointInRect(mousePos, coopBtn), 2);
    drawButton(renderer, duelBtn,  "雙人推塔對決 [V]",     {245, 134, 158, 255}, pointInRect(mousePos, duelBtn), 2);

    // Bottom Row: Help | Difficulty | Cosmetic & Emote Shop | Audio
    drawButton(renderer, helpBtn, "玩法與技能說明 [H]", {166, 138, 224, 255}, pointInRect(mousePos, helpBtn), 1);

    drawButton(renderer, diffBtn,
               hardMode ? "難度：困難(紅圈) [D]" : "難度：普通(無圈) [D]",
               hardMode ? SDL_Color{232, 95, 108, 255} : SDL_Color{92, 192, 134, 255},
               pointInRect(mousePos, diffBtn), 1);

    drawButton(renderer, cosBtn,
               "★ 造型＆表情商店 [T]",
               {235, 168, 52, 255},
               pointInRect(mousePos, cosBtn), 1);

    drawButton(renderer, audioBtn,
               audioMuted ? "音樂音效：靜音 [M]" : "音樂音效：開啟 [M]",
               audioMuted ? SDL_Color{165, 152, 142, 255} : SDL_Color{92, 192, 134, 255},
               pointInRect(mousePos, audioBtn), 1);

    drawText(renderer, "按 [ESC] 離開遊戲", Constants::SCREEN_WIDTH / 2, 668, {118, 100, 88, 255}, 1, true);
}

void UIManager::renderHowToPlay(SDL_Renderer* renderer,
                                const TextureManager& textures,
                                Vec2 mousePos,
                                float /*menuTime*/) const {
    CozyThemeGuard guard(cozyTheme);
    drawMenuBackdrop(renderer, textures);

    drawText(renderer, "討伐指南：玩法、元素反應與夥伴技能", Constants::SCREEN_WIDTH / 2, 28, Constants::COLOR_REACTOR, 3, true);

    // 3 Glassmorphic Columns
    SDL_Rect col1{32, 96, 386, 516};
    SDL_Rect col2{447, 96, 386, 516};
    SDL_Rect col3{862, 96, 386, 516};
    drawPanel(renderer, col1, Constants::COLOR_REACTOR, false, 225);
    drawPanel(renderer, col2, Constants::COLOR_ELECTRIC, false, 225);
    drawPanel(renderer, col3, {255, 145, 185, 255}, false, 225);

    // Column 1: Controls & Rules
    drawText(renderer, "一、基本操作與討伐規則", col1.x + col1.w / 2, col1.y + 18, Constants::COLOR_REACTOR, 2, true);
    int y1 = col1.y + 64;
    const std::pair<const char*, const char*> controls[] = {
        {"[W / A / S / D]", "移動閃避敵人與地面紅色危險圈"},
        {"[滑鼠左鍵 單點]", "沿輔助線單發射擊（無法按住連發）"},
        {"[數字鍵 1~4 / 滾輪]", "切換 火 / 水 / 雷 / 酸 四種元素"},
        {"[空白鍵 / Shift]", "高速衝刺閃避（附殘影）"},
        {"[滑鼠右鍵 / E 鍵]", "施放角色專屬大招（附 Cut-in 動畫）"},
        {"[B 商店 / Q 金身]", "戰鬥中開商店不暫停！可[X]賣裝秒換裝"}
    };
    for (const auto& kv : controls) {
        drawText(renderer, kv.first, col1.x + 22, y1, Constants::COLOR_ELECTRIC, 1, false);
        drawText(renderer, kv.second, col1.x + 22, y1 + 22, Constants::COLOR_WHITE, 1, false);
        y1 += 52;
    }
    drawText(renderer, "★ 金幣商店與戰場掉落：", col1.x + 22, y1 + 8, Constants::COLOR_ACID, 1, false);
    drawText(renderer, "- 擊殺敵人賺金幣（反應擊殺 +30% 金幣）", col1.x + 22, y1 + 32, Constants::COLOR_WHITE, 1, false);
    drawText(renderer, "- 用金幣買攻速、戰力、冷卻、多重射擊裝備", col1.x + 22, y1 + 56, Constants::COLOR_WHITE, 1, false);
    drawText(renderer, "- 戰場隨機掉落補血球(+15)與無敵盾(6秒)", col1.x + 22, y1 + 80, Constants::COLOR_TEXT_DIM, 1, false);

    // Column 2: 6 Elemental Reactions
    drawText(renderer, "二、六大元素化學反應", col2.x + col2.w / 2, col2.y + 18, Constants::COLOR_ELECTRIC, 2, true);
    drawText(renderer, "不同元素先後命中同一隻敵人即可觸發：", col2.x + col2.w / 2, col2.y + 52, Constants::COLOR_TEXT_DIM, 1, true);

    struct ReactHelp {
        const char* formula;
        const char* desc;
        SDL_Color col;
    };
    const ReactHelp reacts[] = {
        {"水 + 雷 ＝ 感電連鎖", "1.5倍傷害＋閃電彈跳周圍多隻敵人", Constants::COLOR_ELECTRIC},
        {"火 + 酸 ＝ 劇烈爆燃", "大範圍高傷爆炸＋強力震飛敵群", Constants::COLOR_FIRE},
        {"水 + 火 ＝ 高壓蒸氣", "範圍傷害＋生成 3.5 秒 55% 減速雲", Constants::COLOR_WATER},
        {"雷 + 火 ＝ 超載雷射", "射出貫穿整排敵人的高熱雷射光束", {255, 165, 55, 255}},
        {"水 + 酸 ＝ 強酸腐蝕", "附加 4 秒持續腐蝕扣血＋30% 易傷", Constants::COLOR_ACID},
        {"雷 + 酸 ＝ 電解裂變", "電擊爆破並使範圍敵人易傷與減速", {175, 255, 95, 255}}
    };
    int y2 = col2.y + 84;
    for (const auto& rh : reacts) {
        drawText(renderer, rh.formula, col2.x + 22, y2, rh.col, 1, false);
        drawText(renderer, rh.desc, col2.x + 22, y2 + 22, Constants::COLOR_WHITE, 1, false);
        y2 += 68;
    }

    // Column 3: 4 Characters & Skills
    drawText(renderer, "三、四位討伐夥伴技能", col3.x + col3.w / 2, col3.y + 18, {255, 150, 190, 255}, 2, true);
    constexpr CharacterId ids[4] = {
        CharacterId::CHIIKAWA, CharacterId::HACHIWARE, CharacterId::USAGI, CharacterId::MOMONGA
    };
    int y3 = col3.y + 62;
    for (int i = 0; i < 4; ++i) {
        CharacterProfile p = getCharacterProfile(ids[i]);
        textures.drawSprite(renderer, p.spriteKey, {static_cast<float>(col3.x + 44), static_cast<float>(y3 + 34)}, 64.0f, 64.0f);
        drawText(renderer, p.name, col3.x + 84, y3, p.accentColor, 2, false);
        drawText(renderer, p.passiveDesc, col3.x + 84, y3 + 28, Constants::COLOR_TEXT_DIM, 1, false);
        drawText(renderer, p.skillDesc, col3.x + 84, y3 + 50, Constants::COLOR_WHITE, 1, false);
        y3 += 108;
    }

    SDL_Rect backBtn = getHelpBackButtonRect();
    SDL_Rect goBtn = getHelpStartButtonRect();
    drawButton(renderer, backBtn, "返回主選單 [ESC]",      Constants::COLOR_TEXT_DIM, pointInRect(mousePos, backBtn), 2);
    drawButton(renderer, goBtn,   "前往選擇夥伴 [SPACE]",  Constants::COLOR_REACTOR,  pointInRect(mousePos, goBtn), 2);
}

SDL_Rect UIManager::getCharacterCardRect(int index) const {
    const int cardW = 282;
    const int cardH = 264;
    const int gap = 22;
    if (index < 4) {
        const int totalW = 4 * cardW + 3 * gap;
        const int startX = (Constants::SCREEN_WIDTH - totalW) / 2;
        return {startX + index * (cardW + gap), 134, cardW, cardH};
    } else {
        int col = index - 4;
        const int totalW = 3 * cardW + 2 * gap;
        const int startX = (Constants::SCREEN_WIDTH - totalW) / 2;
        return {startX + col * (cardW + gap), 416, cardW, cardH};
    }
}

bool UIManager::hitTestMenuCosmeticButton(Vec2 mousePos) const {
    return pointInRect(mousePos, getAutoFireButtonRect());
}

bool UIManager::hitTestWorldMapCosmeticButton(Vec2 mousePos) const {
    return pointInRect(mousePos, {Constants::SCREEN_WIDTH - 344, 78, 296, 36});
}

bool UIManager::hitTestCharSelectCosmeticButton(Vec2 mousePos) const {
    return pointInRect(mousePos, {Constants::SCREEN_WIDTH - 252, 36, 204, 42});
}

int UIManager::hitTestCharacterSkinArrow(Vec2 mousePos, int& outDelta) const {
    outDelta = 0;
    for (int i = 0; i < CHARACTER_COUNT; ++i) {
        SDL_Rect card = getCharacterCardRect(i);
        SDL_Rect leftArr{card.x + 16, card.y + 138, 32, 26};
        SDL_Rect rightArr{card.x + card.w - 48, card.y + 138, 32, 26};
        if (pointInRect(mousePos, leftArr)) {
            outDelta = -1;
            return i;
        }
        if (pointInRect(mousePos, rightArr)) {
            outDelta = 1;
            return i;
        }
    }
    return -1;
}

int UIManager::hitTestCharacterCard(Vec2 mousePos) const {
    for (int i = 0; i < CHARACTER_COUNT; ++i) {
        if (pointInRect(mousePos, getCharacterCardRect(i))) {
            return i;
        }
    }
    return -1;
}

void UIManager::renderCharacterSelect(SDL_Renderer* renderer,
                                      const TextureManager& textures,
                                      const SaveManager& save,
                                      Vec2 mousePos,
                                      float menuTime) const {
    CozyThemeGuard guard(cozyTheme);
    drawMenuBackdrop(renderer, textures);

    drawText(renderer, "選擇角色與造型（共 7 位夥伴）", Constants::SCREEN_WIDTH / 2, 34, Constants::COLOR_REACTOR, 3, true);
    drawText(renderer, "點擊卡片或按 [1~7] 選角進入大地圖  ｜  點卡片上 < > 可切換已擁有造型  ｜  [ESC] 返回主選單",
             Constants::SCREEN_WIDTH / 2, 92, Constants::COLOR_TEXT_DIM, 1, true);

    SDL_Rect shopBtn{Constants::SCREEN_WIDTH - 252, 36, 204, 42};
    drawButton(renderer, shopBtn, "造型＆表情商店 [T]", Constants::COLOR_ELECTRIC, pointInRect(mousePos, shopBtn), 1);

    for (int i = 0; i < CHARACTER_COUNT; ++i) {
        CharacterId cid = static_cast<CharacterId>(i);
        CharacterProfile prof = getCharacterProfile(cid);
        int eqSkin = save.getEquippedSkin(cid);
        const SkinInfo& skinInfo = Cosmetics::getSkinInfo(cid, eqSkin);

        SDL_Rect card = getCharacterCardRect(i);
        bool hover = pointInRect(mousePos, card);
        drawPanel(renderer, card, prof.accentColor, hover, 232);

        int cx = card.x + card.w / 2;
        float bob = std::sin(menuTime * 3.5f + static_cast<float>(i) * 0.9f) * (hover ? 4.5f : 2.5f);
        Vec2 avatarPos{static_cast<float>(cx), static_cast<float>(card.y + 52) + bob};

        RenderUtils::drawFilledCircle(renderer, {static_cast<float>(cx), static_cast<float>(card.y + 54)},
                                      hover ? 42.0f : 38.0f, prof.accentColor, hover ? 65 : 42);
        RenderUtils::drawCircleOutline(renderer, {static_cast<float>(cx), static_cast<float>(card.y + 54)},
                                       hover ? 42.0f : 38.0f, prof.accentColor, 200, 28);

        float sprSize = hover ? 82.0f : 76.0f;
        textures.drawCharacterSprite(renderer, cid, eqSkin, avatarPos, sprSize, sprSize, 0.0, false, 255);

        std::ostringstream keyBadge;
        keyBadge << "[" << (i + 1) << "] " << prof.name;
        drawText(renderer, keyBadge.str(), cx, card.y + 102, Constants::COLOR_WHITE, 2, true);

        // Inline Skin Switcher Bar (< Skin Name >)
        SDL_Rect leftArr{card.x + 16, card.y + 138, 32, 26};
        SDL_Rect rightArr{card.x + card.w - 48, card.y + 138, 32, 26};
        drawButton(renderer, leftArr, "<", Constants::COLOR_ELECTRIC, pointInRect(mousePos, leftArr), 1);
        drawButton(renderer, rightArr, ">", Constants::COLOR_ELECTRIC, pointInRect(mousePos, rightArr), 1);
        drawText(renderer, skinInfo.name, cx, card.y + 142,
                 eqSkin > 0 ? Constants::COLOR_ELECTRIC : prof.accentColor, 1, true);

        drawText(renderer, prof.passiveDesc, cx, card.y + 178, Constants::COLOR_TEXT_DIM, 1, true);
        drawText(renderer, prof.skillName, cx, card.y + 206, prof.accentColor, 1, true);
        drawText(renderer, prof.skillDesc, cx, card.y + 230, Constants::COLOR_WHITE, 1, true);
    }
}

SDL_Rect UIManager::getShopItemRect(int index) const {
    const int col = index % 2;
    const int row = index / 2;
    const int cardW = 400;
    const int cardH = 92;
    const int gapX = 22;
    const int gapY = 8;
    const int startX = 48;
    const int startY = 104;
    return {startX + col * (cardW + gapX), startY + row * (cardH + gapY), cardW, cardH};
}

SDL_Rect UIManager::getClutchItemRect(int index) const {
    const int cardW = 264;
    const int cardH = 112;
    const int gap = 15;
    return {48 + index * (cardW + gap), 532, cardW, cardH};
}

SDL_Rect UIManager::getSellClutchButtonRect() const {
    return {924, 502, 290, 34};
}

SDL_Rect UIManager::getSellModeButtonRect() const {
    return {644, 28, 240, 46};
}

SDL_Rect UIManager::getShopContinueButtonRect() const {
    return {906, 584, 326, 54};
}

int UIManager::hitTestShopItemCard(Vec2 mousePos) const {
    for (int i = 0; i < static_cast<int>(EquipmentId::COUNT); ++i) {
        if (pointInRect(mousePos, getShopItemRect(i))) return i;
    }
    return -1;
}

int UIManager::hitTestClutchItemCard(Vec2 mousePos) const {
    for (int i = 0; i < 3; ++i) {
        if (pointInRect(mousePos, getClutchItemRect(i))) return i;
    }
    return -1;
}

bool UIManager::hitTestSellClutchButton(Vec2 mousePos) const {
    return pointInRect(mousePos, getSellClutchButtonRect());
}

bool UIManager::hitTestSellModeButton(Vec2 mousePos) const {
    return pointInRect(mousePos, getSellModeButtonRect());
}

bool UIManager::hitTestShopContinueButton(Vec2 mousePos) const {
    return pointInRect(mousePos, getShopContinueButtonRect());
}

void UIManager::renderShopScreen(SDL_Renderer* renderer,
                                 const ShopManager& shop,
                                 const Player& player,
                                 const ReactorCore& reactor,
                                 const TextureManager& textures,
                                 int currentWave,
                                 bool betweenWaves,
                                 bool sellMode,
                                 const std::string& statusMsg,
                                 Vec2 mousePos) const {
    SDL_SetRenderDrawColor(renderer, 8, 12, 22, betweenWaves ? 215 : 148);
    SDL_Rect full{0, 0, Constants::SCREEN_WIDTH, Constants::SCREEN_HEIGHT};
    SDL_RenderFillRect(renderer, &full);

    std::ostringstream header;
    if (sellMode) {
        header << "【賣裝換錢模式】點 1~7 賣出舊裝備！";
    } else if (betweenWaves) {
        header << "第 " << currentWave << " 波通關！裝備商店";
    } else {
        header << "即時裝備商店（戰鬥進行中！）";
    }
    SDL_Color hdrCol = sellMode ? Constants::COLOR_DANGER
                                : (betweenWaves ? Constants::COLOR_REACTOR : Constants::COLOR_ELECTRIC);
    drawText(renderer, header.str(), 48, 22, hdrCol, 3, false);
    std::string subTip = "[1~8] 買裝備｜[S] 賣 1~7 舊裝｜[Z/C/V] 保命神裝｜[X] 秒賣保命裝｜第 " +
                         std::to_string(shop.getScalingChapter()) + " 章上限加成";
    drawText(renderer, subTip, 48, 76, Constants::COLOR_TEXT_DIM, 1, false);

    // Sell Mode Toggle Button
    SDL_Rect sellModeBtn = getSellModeButtonRect();
    drawButton(renderer, sellModeBtn,
               sellMode ? "[S] 切回購買模式" : "[S] 賣出舊裝湊錢",
               sellMode ? Constants::COLOR_DANGER : Constants::COLOR_ELECTRIC,
               pointInRect(mousePos, sellModeBtn), 1);

    // Top-right Gold Counter Pill
    SDL_Rect goldPill{906, 22, 326, 62};
    drawPanel(renderer, goldPill, {255, 215, 65, 255}, false, 235);
    std::ostringstream gLabel;
    gLabel << "持有金幣：" << shop.getGold() << " G";
    drawText(renderer, gLabel.str(), goldPill.x + goldPill.w / 2, goldPill.y + 18, {255, 220, 75, 255}, 2, true);

    // 2x3 Grid of Standard Equipment Cards
    const auto& items = shop.getItems();
    for (int i = 0; i < static_cast<int>(items.size()); ++i) {
        const auto& item = items[static_cast<size_t>(i)];
        SDL_Rect card = getShopItemRect(i);
        bool hover = pointInRect(mousePos, card);

        if (sellMode) {
            bool sellable = shop.canSellStandard(i);
            SDL_Color borderCol = sellable ? Constants::COLOR_DANGER : Constants::COLOR_TEXT_DIM;
            drawPanel(renderer, card, borderCol, hover && sellable, 228);

            std::ostringstream title;
            title << "[" << (i + 1) << "] " << item.name;
            drawText(renderer, title.str(), card.x + 14, card.y + 8, Constants::COLOR_WHITE, 2, false);

            std::ostringstream lvl;
            lvl << "Lv." << item.level;
            drawText(renderer, lvl.str(), card.x + card.w - 72, card.y + 12, borderCol, 1, false);

            drawText(renderer, item.effectLine1, card.x + 14, card.y + 38, Constants::COLOR_TEXT_DIM, 1, false);
            drawText(renderer, sellable ? "點擊降 1 級並立即退還 70% 金幣" : "無法賣出",
                     card.x + 14, card.y + 60, sellable ? Constants::COLOR_DANGER : Constants::COLOR_TEXT_DIM, 1, false);

            SDL_Rect priceRect{card.x + card.w - 132, card.y + card.h - 30, 118, 22};
            SDL_SetRenderDrawColor(renderer, sellable ? 95 : 35, sellable ? 28 : 40, sellable ? 32 : 52, 235);
            SDL_RenderFillRect(renderer, &priceRect);
            std::string refStr = sellable ? ("賣出 +" + std::to_string(shop.getStandardSellRefund(i)) + " G") : "無可賣";
            drawText(renderer, refStr, priceRect.x + priceRect.w / 2, priceRect.y + 2,
                     sellable ? SDL_Color{255, 225, 85, 255} : Constants::COLOR_TEXT_DIM, 1, true);
        } else {
            bool affordable = shop.canAfford(i);
            SDL_Color borderCol = item.isMaxed() ? Constants::COLOR_ACID
                                : (affordable ? item.accentColor : Constants::COLOR_TEXT_DIM);
            drawPanel(renderer, card, borderCol, hover && affordable, 228);

            std::ostringstream title;
            title << "[" << (i + 1) << "] " << item.name;
            drawText(renderer, title.str(), card.x + 14, card.y + 8, Constants::COLOR_WHITE, 2, false);

            std::ostringstream lvl;
            if (item.maxLevel >= 50) lvl << "已購 " << item.level << " 次";
            else lvl << "Lv." << item.level << "/" << item.maxLevel;
            drawText(renderer, lvl.str(), card.x + card.w - 92, card.y + 12, borderCol, 1, false);

            drawText(renderer, item.effectLine1, card.x + 14, card.y + 38, item.accentColor, 1, false);
            drawText(renderer, item.effectLine2, card.x + 14, card.y + 60, Constants::COLOR_TEXT_DIM, 1, false);

            SDL_Rect priceRect{card.x + card.w - 116, card.y + card.h - 30, 102, 22};
            if (item.isMaxed()) {
                SDL_SetRenderDrawColor(renderer, 30, 80, 55, 230);
                SDL_RenderFillRect(renderer, &priceRect);
                drawText(renderer, "已滿級", priceRect.x + priceRect.w / 2, priceRect.y + 2, Constants::COLOR_ACID, 1, true);
            } else {
                SDL_SetRenderDrawColor(renderer, affordable ? 75 : 35, affordable ? 62 : 40, affordable ? 22 : 52, 235);
                SDL_RenderFillRect(renderer, &priceRect);
                SDL_SetRenderDrawColor(renderer, borderCol.r, borderCol.g, borderCol.b, 210);
                SDL_RenderDrawRect(renderer, &priceRect);
                std::ostringstream costStr;
                costStr << item.getCurrentCost() << " G";
                drawText(renderer, costStr.str(), priceRect.x + priceRect.w / 2, priceRect.y + 2,
                         affordable ? SDL_Color{255, 225, 85, 255} : Constants::COLOR_TEXT_DIM, 1, true);
            }
        }
    }

    // Bottom Row: 3 Clutch Survival Gear Cards (Protects BOTH Hero & ReactorCore!)
    drawText(renderer, "★ 保命神裝區（角色與主堡雙重守護！僅 1 格，[Z/C/V] 購買，[X] 秒賣退 70%）",
             48, 506, {255, 215, 75, 255}, 1, false);

    const char* clutchKeys[3] = {"Z", "C", "V"};
    const auto& clutchList = shop.getClutchItems();
    for (int i = 0; i < static_cast<int>(clutchList.size()); ++i) {
        const auto& cItem = clutchList[static_cast<size_t>(i)];
        SDL_Rect card = getClutchItemRect(i);
        bool hover = pointInRect(mousePos, card);
        bool isEquipped = (shop.getEquippedClutchGear() == cItem.id);
        bool canBuy = !isEquipped && (shop.getEquippedClutchGear() == ClutchGearId::NONE) && (shop.getGold() >= cItem.cost);
        float cdRem = shop.getClutchCooldownRemaining(cItem.id);

        SDL_Color bCol = isEquipped ? Constants::COLOR_ACID : (canBuy ? cItem.accentColor : Constants::COLOR_TEXT_DIM);
        drawPanel(renderer, card, bCol, hover && canBuy, 230);

        std::ostringstream cTitle;
        cTitle << "[" << clutchKeys[i % 3] << "] " << cItem.name;
        drawText(renderer, cTitle.str(), card.x + 14, card.y + 12, cItem.accentColor, 2, false);
        drawText(renderer, cItem.shortDesc, card.x + 14, card.y + 44, Constants::COLOR_WHITE, 1, false);

        if (cdRem > 0.0f) {
            std::ostringstream cdStr;
            cdStr << "冷卻中 " << static_cast<int>(std::ceil(cdRem)) << " 秒";
            drawText(renderer, cdStr.str(), card.x + 14, card.y + 72, Constants::COLOR_DANGER, 1, false);
        }

        SDL_Rect badge{card.x + card.w - 108, card.y + card.h - 32, 94, 24};
        if (isEquipped) {
            SDL_SetRenderDrawColor(renderer, 30, 85, 55, 235);
            SDL_RenderFillRect(renderer, &badge);
            drawText(renderer, "已裝備", badge.x + badge.w / 2, badge.y + 3, Constants::COLOR_ACID, 1, true);
        } else {
            SDL_SetRenderDrawColor(renderer, canBuy ? 75 : 35, canBuy ? 62 : 40, canBuy ? 22 : 52, 235);
            SDL_RenderFillRect(renderer, &badge);
            std::ostringstream costStr;
            costStr << cItem.cost << " G";
            drawText(renderer, costStr.str(), badge.x + badge.w / 2, badge.y + 3,
                     canBuy ? SDL_Color{255, 225, 85, 255} : Constants::COLOR_TEXT_DIM, 1, true);
        }
    }

    // Right Panel: Character Stats + 1-Slot Clutch Gear & Instant Sell Button
    SDL_Rect statsPanel{906, 104, 326, 468};
    const CharacterProfile& prof = player.getProfile();
    drawPanel(renderer, statsPanel, prof.accentColor, false, 232);

    textures.drawCharacterSprite(renderer, prof.id, player.getSkinId(), {static_cast<float>(statsPanel.x + 52), static_cast<float>(statsPanel.y + 46)}, 68.0f, 68.0f);
    drawText(renderer, prof.name, statsPanel.x + 100, statsPanel.y + 18, Constants::COLOR_WHITE, 2, false);
    drawText(renderer, prof.weaponLabel, statsPanel.x + 100, statsPanel.y + 48, prof.accentColor, 1, false);

    auto pct = [](float v) { return std::to_string(static_cast<int>(std::round(v * 100.0f))) + "%"; };
    int cdReduction = static_cast<int>(std::round((1.0f - player.getCooldownMult()) * 100.0f));

    std::vector<std::pair<std::string, std::string>> rows = {
        {"角色 HP",   std::to_string(static_cast<int>(std::ceil(player.getHp()))) + " / " + std::to_string(static_cast<int>(player.getMaxHp()))},
        {"反應爐 HP", std::to_string(static_cast<int>(std::ceil(reactor.getHp()))) + " / " + std::to_string(static_cast<int>(reactor.getMaxHp()))},
        {"攻擊傷害",  pct(player.getDamageMult())},
        {"射擊攻速",  pct(player.getFireRateMult())},
        {"移動速度",  pct(player.getMoveSpeedMult())},
        {"暴擊機率",  pct(player.getCritChance())},
        {"冷卻縮減",  (cdReduction >= 0 ? "-" : "+") + std::to_string(std::abs(cdReduction)) + "%"},
        {"單發彈數",  std::to_string(player.getProjectileCount()) + " 顆"}
    };

    int ry = statsPanel.y + 92;
    for (const auto& r : rows) {
        drawText(renderer, r.first, statsPanel.x + 22, ry, Constants::COLOR_TEXT_DIM, 1, false);
        drawText(renderer, r.second, statsPanel.x + 185, ry, Constants::COLOR_WHITE, 1, false);
        ry += 24;
    }

    // Current Equipped Clutch Gear box inside Right Panel
    const ClutchGearItem* eqInfo = shop.getClutchItemInfo(shop.getEquippedClutchGear());
    drawText(renderer, "目前保命欄 (1/1)：", statsPanel.x + 22, statsPanel.y + 306, {255, 215, 75, 255}, 1, false);
    if (eqInfo) {
        drawText(renderer, eqInfo->name, statsPanel.x + 178, statsPanel.y + 306, eqInfo->accentColor, 1, false);
        SDL_Rect sellBtn = getSellClutchButtonRect();
        int refund = static_cast<int>(std::round(eqInfo->cost * 0.70f));
        std::string sellLabel = "[X] 賣出 " + std::string(eqInfo->name) + " (+" + std::to_string(refund) + "G)";
        drawButton(renderer, sellBtn, sellLabel, Constants::COLOR_DANGER, pointInRect(mousePos, sellBtn), 1);
    } else {
        drawText(renderer, "空（可按 Z/C/V 購買）", statsPanel.x + 156, statsPanel.y + 306, Constants::COLOR_TEXT_DIM, 1, false);
    }

    if (!statusMsg.empty()) {
        drawText(renderer, statusMsg, statsPanel.x + statsPanel.w / 2, statsPanel.y + statsPanel.h - 28,
                 Constants::COLOR_ELECTRIC, 1, true);
    }

    SDL_Rect contBtn = getShopContinueButtonRect();
    std::string contLabel = betweenWaves
        ? ("進入第 " + std::to_string(currentWave + 1) + " 波 [SPACE]")
        : "關閉商店 [B / ESC]";
    drawButton(renderer, contBtn, contLabel, Constants::COLOR_REACTOR, pointInRect(mousePos, contBtn), 2);
}

SDL_Rect UIManager::getNextChapterButtonRect() const {
    return {Constants::SCREEN_WIDTH / 2 - 190, 500, 380, 58};
}

bool UIManager::hitTestNextChapterButton(Vec2 mousePos) const {
    return pointInRect(mousePos, getNextChapterButtonRect());
}

namespace {
SDL_Rect getWorldMapNodeRect(int chapterNum) {
    int idx = std::clamp(chapterNum, 1, 10) - 1;
    int row = idx / 5;
    int col = idx % 5;
    int x = 58 + col * 240;
    int waveOff = ((col % 2) == 1) ? -14 : 10;
    int y = (row == 0 ? 158 : 316) + waveOff;
    return {x, y, 204, 110};
}
} // namespace

int UIManager::hitTestWorldMapNode(Vec2 mousePos) const {
    for (int ch = 1; ch <= WaveManager::MAX_CHAPTERS; ++ch) {
        if (pointInRect(mousePos, getWorldMapNodeRect(ch))) return ch;
    }
    return -1;
}

bool UIManager::hitTestWorldMapStartButton(Vec2 mousePos) const {
    return pointInRect(mousePos, {Constants::SCREEN_WIDTH - 360, 566, 300, 62});
}

bool UIManager::hitTestWorldMapCharButton(Vec2 mousePos) const {
    return pointInRect(mousePos, {48, 24, 240, 44});
}

void UIManager::renderWorldMap(SDL_Renderer* renderer,
                               const TextureManager& textures,
                               const SaveManager& save,
                               CharacterId selectedChar,
                               int selectedChapter,
                               bool hardMode,
                               Vec2 mousePos,
                               float menuTime) const {
    CozyThemeGuard guard(cozyTheme);
    drawMenuBackdrop(renderer, textures);

    // Top Header Bar: Hero Button | Title | Permanent Star Coins & Total Stars
    CharacterProfile prof = getCharacterProfile(selectedChar);
    SDL_Rect charBtn{48, 24, 240, 44};
    drawButton(renderer, charBtn, std::string("角色：") + prof.name + " [C 更換]", prof.accentColor, pointInRect(mousePos, charBtn), 1);

    drawText(renderer, "世界冒險大地圖｜十大章節挑戰", Constants::SCREEN_WIDTH / 2, 22, Constants::COLOR_REACTOR, 3, true);

    SDL_Rect metaBox{Constants::SCREEN_WIDTH - 344, 20, 296, 52};
    drawPanel(renderer, metaBox, Constants::COLOR_ELECTRIC, false, 220);
    std::ostringstream metaLine;
    metaLine << "★ " << save.getTotalStars() << "/30  ｜  星光幣：" << save.getStarCoins() << " ★G";
    drawText(renderer, metaLine.str(), metaBox.x + metaBox.w / 2, metaBox.y + 15, Constants::COLOR_ELECTRIC, 1, true);

    SDL_Rect cosBtn{Constants::SCREEN_WIDTH - 344, 78, 296, 36};
    drawButton(renderer, cosBtn, "★ 造型＆表情商店 [T]", Constants::COLOR_ELECTRIC, pointInRect(mousePos, cosBtn), 1);

    // Draw adventure path connectors between Chapter 1 -> 10
    for (int ch = 1; ch < WaveManager::MAX_CHAPTERS; ++ch) {
        SDL_Rect r1 = getWorldMapNodeRect(ch);
        SDL_Rect r2 = getWorldMapNodeRect(ch + 1);
        Vec2 c1{static_cast<float>(r1.x + r1.w / 2), static_cast<float>(r1.y + r1.h / 2)};
        Vec2 c2{static_cast<float>(r2.x + r2.w / 2), static_cast<float>(r2.y + r2.h / 2)};
        bool pathOpen = save.isChapterUnlocked(ch + 1);
        RenderUtils::drawLineThick(renderer, c1, c2, pathOpen ? 4.0f : 2.0f,
                                   pathOpen ? Constants::COLOR_REACTOR : Constants::COLOR_TEXT_DIM,
                                   pathOpen ? 190 : 75);
    }

    // Draw 10 Chapter Nodes
    for (int ch = 1; ch <= WaveManager::MAX_CHAPTERS; ++ch) {
        ChapterConfig cfg = WaveManager::getChapterConfig(ch);
        SDL_Rect node = getWorldMapNodeRect(ch);
        bool unlocked = save.isChapterUnlocked(ch);
        bool selected = (ch == selectedChapter);
        bool hovered  = pointInRect(mousePos, node);
        int stars     = save.getChapterStars(ch);

        SDL_Color border = !unlocked ? Constants::COLOR_TEXT_DIM
                         : (selected ? Constants::COLOR_ELECTRIC
                         : (stars > 0 ? Constants::COLOR_ACID : Constants::COLOR_REACTOR));
        drawPanel(renderer, node, border, selected || (unlocked && hovered), unlocked ? 235 : 150);

        std::string chTag = "Ch." + std::to_string(ch) + "  " + cfg.name;
        drawText(renderer, chTag, node.x + node.w / 2, node.y + 14,
                 unlocked ? Constants::COLOR_WHITE : Constants::COLOR_TEXT_DIM, 1, true);

        if (!unlocked) {
            drawText(renderer, "未解鎖（需過第 " + std::to_string(ch - 1) + " 章）",
                     node.x + node.w / 2, node.y + 48, Constants::COLOR_TEXT_DIM, 1, true);
        } else {
            std::string starStr;
            for (int s = 0; s < 3; ++s) starStr += (s < stars ? "★ " : "☆ ");
            drawText(renderer, starStr, node.x + node.w / 2, node.y + 44,
                     stars > 0 ? Constants::COLOR_ELECTRIC : Constants::COLOR_TEXT_DIM, 2, true);
            drawText(renderer, std::string("魔王：") + cfg.bossName,
                     node.x + node.w / 2, node.y + 78, Constants::COLOR_TEXT_DIM, 1, true);
        }

        if (selected && unlocked) {
            float bob = std::sin(menuTime * 4.5f) * 3.5f;
            textures.drawCharacterSprite(renderer, selectedChar, save.getEquippedSkin(selectedChar),
                                         {static_cast<float>(node.x + 26), static_cast<float>(node.y + 10) + bob}, 42.0f, 42.0f);
        }
    }

    // Bottom Selected Chapter Detail & Launch Panel
    ChapterConfig selCfg = WaveManager::getChapterConfig(selectedChapter);
    bool selUnlocked = save.isChapterUnlocked(selectedChapter);
    SDL_Rect infoBox{48, 494, 1184, 174};
    drawPanel(renderer, infoBox, selUnlocked ? Constants::COLOR_REACTOR : Constants::COLOR_TEXT_DIM, false, 232);

    std::ostringstream hdr;
    hdr << "第 " << selCfg.number << " 章「" << selCfg.name << "」（完整 1-1 ～ 5-5 共 25 波）  ｜  最終魔王：" << selCfg.bossName;
    if (hardMode) hdr << "  [困難紅圈]";
    drawText(renderer, hdr.str(), infoBox.x + 26, infoBox.y + 18, Constants::COLOR_REACTOR, 2, false);
    drawText(renderer, selCfg.subtitle, infoBox.x + 26, infoBox.y + 56, Constants::COLOR_WHITE, 1, false);

    std::ostringstream rec;
    rec << "本章最高紀錄：" << save.getChapterBestScore(selectedChapter)
        << " 分  ｜  規則：每章從 0 裝備、0 局內金幣重新起步，破關可獲得永久「星光幣 ★G」！";
    drawText(renderer, rec.str(), infoBox.x + 26, infoBox.y + 92, Constants::COLOR_ELECTRIC, 1, false);
    drawText(renderer, "提示：可用滑鼠點擊或方向鍵選擇已解鎖章節  ｜  [ESC] 返回主選單",
             infoBox.x + 26, infoBox.y + 132, Constants::COLOR_TEXT_DIM, 1, false);

    SDL_Rect goBtn{Constants::SCREEN_WIDTH - 360, 566, 300, 62};
    drawButton(renderer, goBtn,
               selUnlocked ? ("出發挑戰第 " + std::to_string(selectedChapter) + " 章 [SPACE]") : "尚未解鎖",
               selUnlocked ? Constants::COLOR_ACID : Constants::COLOR_TEXT_DIM,
               selUnlocked && pointInRect(mousePos, goBtn), 2);
}

void UIManager::renderChapterClearScreen(SDL_Renderer* renderer,
                                         const TextureManager& textures,
                                         const Player& player,
                                         int clearedChapter,
                                         const ChapterClearReward& reward,
                                         int score,
                                         int totalStarCoins,
                                         Vec2 mousePos) const {
    SDL_SetRenderDrawColor(renderer, 8, 12, 22, 220);
    SDL_Rect full{0, 0, Constants::SCREEN_WIDTH, Constants::SCREEN_HEIGHT};
    SDL_RenderFillRect(renderer, &full);

    ChapterConfig doneChap = WaveManager::getChapterConfig(clearedChapter);

    SDL_Rect panel{Constants::SCREEN_WIDTH / 2 - 430, 92, 860, 510};
    drawPanel(renderer, panel, Constants::COLOR_ACID, false, 238);

    std::ostringstream title;
    title << "★ 第 " << doneChap.number << " 章「" << doneChap.name << "」破關！ ★";
    drawText(renderer, title.str(), Constants::SCREEN_WIDTH / 2, 126, Constants::COLOR_ACID, 3, true);

    const CharacterProfile& prof = player.getProfile();
    textures.drawCharacterSprite(renderer, prof.id, player.getSkinId(), {Constants::CENTER_X, 236.0f}, 112.0f, 112.0f);

    std::string starDisplay;
    for (int i = 0; i < 3; ++i) starDisplay += (i < reward.starsEarned ? "★ " : "☆ ");
    drawText(renderer, "通關評等：" + starDisplay, Constants::SCREEN_WIDTH / 2, 306, Constants::COLOR_ELECTRIC, 2, true);

    std::ostringstream rewardLine;
    rewardLine << "永久星光幣獎勵：+" << reward.starCoinsEarned << " ★G"
               << (reward.firstTimeClear ? "（含首通加碼！）" : "")
               << "  ｜  目前持有：" << totalStarCoins << " ★G";
    drawText(renderer, rewardLine.str(), Constants::SCREEN_WIDTH / 2, 352, {255, 220, 75, 255}, 2, true);

    drawText(renderer, "本章分數：" + std::to_string(score) + " 分  ｜  進度已自動存檔（進入下一章時局內裝備將重置歸零）",
             Constants::SCREEN_WIDTH / 2, 394, Constants::COLOR_WHITE, 1, true);

    if (clearedChapter < WaveManager::MAX_CHAPTERS) {
        ChapterConfig nextChap = WaveManager::getChapterConfig(clearedChapter + 1);
        std::ostringstream nextTitle;
        nextTitle << (reward.newlyUnlockedNext ? "★ 已解鎖新章節：" : "下一章：")
                  << "第 " << nextChap.number << " 章「" << nextChap.name << "」";
        drawText(renderer, nextTitle.str(), Constants::SCREEN_WIDTH / 2, 434, Constants::COLOR_REACTOR, 2, true);
        drawText(renderer, nextChap.subtitle, Constants::SCREEN_WIDTH / 2, 466, Constants::COLOR_TEXT_DIM, 1, true);
    } else {
        drawText(renderer, "★ 恭喜征服全部 10 大章節！你是真正的元素反應大師！ ★",
                 Constants::SCREEN_WIDTH / 2, 444, Constants::COLOR_ELECTRIC, 2, true);
    }

    SDL_Rect btn = getNextChapterButtonRect();
    drawButton(renderer, btn, "返回世界大地圖 [SPACE]", Constants::COLOR_REACTOR, pointInRect(mousePos, btn), 2);
}

void UIManager::renderPauseOverlay(SDL_Renderer* renderer) const {
    SDL_SetRenderDrawColor(renderer, 8, 12, 20, 190);
    SDL_Rect full{0, 0, Constants::SCREEN_WIDTH, Constants::SCREEN_HEIGHT};
    SDL_RenderFillRect(renderer, &full);

    SDL_Rect box{Constants::SCREEN_WIDTH / 2 - 280, 220, 560, 230};
    drawPanel(renderer, box, Constants::COLOR_REACTOR, false, 235);

    drawText(renderer, "遊戲暫停", Constants::SCREEN_WIDTH / 2, 260, Constants::COLOR_WHITE, 3, true);
    drawText(renderer, "[ESC] 繼續戰鬥  ｜  [R] 重新挑戰  ｜  [C] 更換角色  ｜  [M] 返回主選單",
             Constants::SCREEN_WIDTH / 2, 355, Constants::COLOR_TEXT_DIM, 1, true);
}

void UIManager::renderEndScreen(SDL_Renderer* renderer,
                                bool victory,
                                int score,
                                int highScore,
                                bool isNewRecord,
                                int chapterReached,
                                int waveReached,
                                int maxCombo,
                                const ReactionStats& stats) const {
    SDL_SetRenderDrawColor(renderer, 8, 10, 18, 215);
    SDL_Rect full{0, 0, Constants::SCREEN_WIDTH, Constants::SCREEN_HEIGHT};
    SDL_RenderFillRect(renderer, &full);

    SDL_Color titleCol = victory ? Constants::COLOR_ACID : Constants::COLOR_DANGER;
    SDL_Rect panel{Constants::SCREEN_WIDTH / 2 - 420, 100, 840, 480};
    drawPanel(renderer, panel, titleCol, false, 235);

    drawText(renderer, victory ? "★ 全十章完全破關！大勝利 ★" : "反應爐失守｜挑戰失敗",
             Constants::SCREEN_WIDTH / 2, 138, titleCol, 3, true);

    if (isNewRecord) {
        drawText(renderer, "★ 恭喜刷新歷史最高分紀錄！ ★", Constants::SCREEN_WIDTH / 2, 202, Constants::COLOR_ELECTRIC, 2, true);
    }

    std::ostringstream s1, s2, s3, s4;
    s1 << "最終分數：" << score << "   ｜   最高紀錄：" << highScore
       << "   ｜   進度：第" << chapterReached << "章 第" << waveReached << "波";
    s2 << "最高連鎖 COMBO：x" << maxCombo << "   ｜   總觸發化學反應：" << stats.totalReactions << " 次";
    s3 << "感電連鎖：" << stats.electroCount << "   ｜   劇烈爆燃：" << stats.combustionCount << "   ｜   高壓蒸氣：" << stats.steamCount;
    s4 << "超載雷射：" << stats.overloadCount << "   ｜   強酸腐蝕：" << stats.corrosionCount << "   ｜   電解裂變：" << stats.electrolysisCount;

    drawText(renderer, s1.str(), Constants::SCREEN_WIDTH / 2, 262, Constants::COLOR_WHITE, 2, true);
    drawText(renderer, s2.str(), Constants::SCREEN_WIDTH / 2, 316, Constants::COLOR_ELECTRIC, 1, true);
    drawText(renderer, s3.str(), Constants::SCREEN_WIDTH / 2, 360, Constants::COLOR_TEXT_DIM, 1, true);
    drawText(renderer, s4.str(), Constants::SCREEN_WIDTH / 2, 392, Constants::COLOR_TEXT_DIM, 1, true);

    drawText(renderer, "按 [R] 再戰一場   ｜   [C] 更換討伐夥伴   ｜   [M] 返回主選單",
             Constants::SCREEN_WIDTH / 2, 482, Constants::COLOR_REACTOR, 2, true);
}

int UIManager::hitTestCoopNetTab(Vec2 mousePos) const {
    SDL_Rect t0{Constants::SCREEN_WIDTH / 2 - 390, 86, 370, 40};
    SDL_Rect t1{Constants::SCREEN_WIDTH / 2 + 20,  86, 370, 40};
    if (pointInRect(mousePos, t0)) return 0;
    if (pointInRect(mousePos, t1)) return 1;
    return -1;
}

void UIManager::renderCoopSelectScreen(SDL_Renderer* renderer,
                                       const TextureManager& textures,
                                       CharacterId p1Char,
                                       CharacterId p2Char,
                                       bool isHostTab,
                                       bool hardMode,
                                       const std::string& netIpInput,
                                       bool netConnected,
                                       const std::string& netStatus,
                                       const std::vector<DiscoveredRoom>& discoveredRooms,
                                       Vec2 mousePos,
                                       float menuTime) const {
    CozyThemeGuard guard(cozyTheme);
    drawMenuBackdrop(renderer, textures);

    drawText(renderer, "雙人連線合作闖關｜共同守護反應爐", Constants::SCREEN_WIDTH / 2, 22, Constants::COLOR_ACID, 3, true);

    SDL_Rect t0{Constants::SCREEN_WIDTH / 2 - 390, 86, 370, 40};
    SDL_Rect t1{Constants::SCREEN_WIDTH / 2 + 20,  86, 370, 40};
    drawButton(renderer, t0, "區網建房（P1 主機）", isHostTab ? Constants::COLOR_REACTOR : Constants::COLOR_TEXT_DIM,
               isHostTab || pointInRect(mousePos, t0), 1);
    drawButton(renderer, t1, "區網加入（P2 連線）", !isHostTab ? Constants::COLOR_ACID : Constants::COLOR_TEXT_DIM,
               !isHostTab || pointInRect(mousePos, t1), 1);

    SDL_Rect p1Box{48, 138, 566, 396};
    SDL_Rect p2Box{666, 138, 566, 396};
    drawPanel(renderer, p1Box, Constants::COLOR_REACTOR, false, 232);
    drawPanel(renderer, p2Box, Constants::COLOR_ACID, false, 232);

    drawText(renderer, isHostTab ? "P1 主機夥伴｜你（A / D 或滑鼠點選）" : "P1 主機夥伴｜房主（自動同步）",
             p1Box.x + p1Box.w / 2, p1Box.y + 14, Constants::COLOR_REACTOR, 2, true);
    drawText(renderer, !isHostTab ? "P2 連線夥伴｜你（← / → 或滑鼠點選）" : "P2 連線夥伴｜隊友（自動同步）",
             p2Box.x + p2Box.w / 2, p2Box.y + 14, Constants::COLOR_ACID, 2, true);

    constexpr CharacterId ids[4] = {
        CharacterId::CHIIKAWA, CharacterId::HACHIWARE, CharacterId::USAGI, CharacterId::MOMONGA
    };
    for (int i = 0; i < 4; ++i) {
        CharacterProfile cp = getCharacterProfile(ids[i]);
        float bob = std::sin(menuTime * 3.5f + i) * 3.0f;

        bool sel1 = (p1Char == ids[i]);
        SDL_Rect r1{84 + i * 124, 196, 108, 104};
        drawPanel(renderer, r1, sel1 ? Constants::COLOR_REACTOR : Constants::COLOR_TEXT_DIM, sel1, sel1 ? 245 : 170);
        textures.drawSprite(renderer, cp.spriteKey, {static_cast<float>(r1.x + 54), static_cast<float>(r1.y + 46) + (sel1 ? bob : 0.0f)}, 80.0f, 80.0f);
        drawText(renderer, cp.name, r1.x + 54, r1.y + 80, sel1 ? Constants::COLOR_WHITE : Constants::COLOR_TEXT_DIM, 1, true);

        bool sel2 = (p2Char == ids[i]);
        SDL_Rect r2{696 + i * 124, 196, 108, 104};
        drawPanel(renderer, r2, sel2 ? Constants::COLOR_ACID : Constants::COLOR_TEXT_DIM, sel2, sel2 ? 245 : 170);
        textures.drawSprite(renderer, cp.spriteKey, {static_cast<float>(r2.x + 54), static_cast<float>(r2.y + 46) + (sel2 ? bob : 0.0f)}, 80.0f, 80.0f);
        drawText(renderer, cp.name, r2.x + 54, r2.y + 80, sel2 ? Constants::COLOR_WHITE : Constants::COLOR_TEXT_DIM, 1, true);
    }

    CharacterProfile prof1 = getCharacterProfile(p1Char);
    CharacterProfile prof2 = getCharacterProfile(p2Char);
    drawText(renderer, std::string("已選：") + prof1.name + "｜" + prof1.passiveDesc, p1Box.x + 24, 314, prof1.accentColor, 1, false);
    drawText(renderer, std::string("大招：") + prof1.skillDesc, p1Box.x + 24, 338, Constants::COLOR_WHITE, 1, false);
    drawText(renderer, std::string("已選：") + prof2.name + "｜" + prof2.passiveDesc, p2Box.x + 24, 314, prof2.accentColor, 1, false);
    drawText(renderer, std::string("大招：") + prof2.skillDesc, p2Box.x + 24, 338, Constants::COLOR_WHITE, 1, false);

    drawText(renderer, "【雙方完整鍵鼠操控（與單人闖關完全相同）】", p1Box.x + 24, 376, Constants::COLOR_REACTOR, 1, false);
    drawText(renderer, "移動：W A S D   ｜   自由瞄準射擊：滑鼠游標＋左鍵", p1Box.x + 24, 404, Constants::COLOR_WHITE, 1, false);
    drawText(renderer, "切元素：1~4 / 滾輪  ｜  大招：右鍵 / E  ｜  衝刺：空白鍵", p1Box.x + 24, 432, Constants::COLOR_WHITE, 1, false);
    drawText(renderer, "凝時金身：Q  ｜  個人即時商店：B / Tab（不卡隊友、可秒換裝）", p1Box.x + 24, 460, Constants::COLOR_ELECTRIC, 1, false);

    drawText(renderer, "【雙人合作專屬規則】", p2Box.x + 24, 376, Constants::COLOR_ACID, 1, false);
    drawText(renderer, "- 合體反應：一人鋪屬性、一人打引爆可直接觸發六大化學反應！", p2Box.x + 24, 404, Constants::COLOR_WHITE, 1, false);
    drawText(renderer, "- 倒地救援：倒地 10 秒復活，隊友走進救援圈只需 2.5 秒拉起！", p2Box.x + 24, 432, Constants::COLOR_WHITE, 1, false);
    drawText(renderer, "- 共享分潤：尾刀拿 0.75x 金幣、隊友拿 0.50x 金幣（不搶錢！）", p2Box.x + 24, 460, Constants::COLOR_ELECTRIC, 1, false);
    drawText(renderer, std::string("- 當前關卡難度：") + (hardMode ? "困難(紅圈開)" : "普通(無紅圈)"),
             p2Box.x + 24, 488, hardMode ? Constants::COLOR_DANGER : Constants::COLOR_ACID, 1, false);

    SDL_Rect netBar{48, 546, 1184, 64};
    drawPanel(renderer, netBar, netConnected ? Constants::COLOR_ACID : Constants::COLOR_ELECTRIC, false, 225);
    if (isHostTab) {
        drawText(renderer, netStatus, Constants::SCREEN_WIDTH / 2, 566,
                 netConnected ? Constants::COLOR_ACID : Constants::COLOR_ELECTRIC, 2, true);
    } else {
        SDL_Rect ipBox{66, 558, 334, 40};
        drawPanel(renderer, ipBox, Constants::COLOR_REACTOR, true, 240);
        drawText(renderer, "房主 IP：" + netIpInput + "_", ipBox.x + 12, ipBox.y + 10, Constants::COLOR_WHITE, 1, false);

        SDL_Rect connBtn{412, 558, 150, 40};
        drawButton(renderer, connBtn, "連線加入", Constants::COLOR_ACID, pointInRect(mousePos, connBtn), 1);

        if (!discoveredRooms.empty()) {
            for (size_t i = 0; i < discoveredRooms.size() && i < 2; ++i) {
                SDL_Rect roomBtn{580 + static_cast<int>(i) * 320, 558, 304, 40};
                std::string tag = discoveredRooms[i].isCoopRoom ? "[合作]" : "[對決]";
                std::string rLbl = tag + " " + discoveredRooms[i].ip + " [點擊加入]";
                drawButton(renderer, roomBtn, rLbl, Constants::COLOR_ELECTRIC, pointInRect(mousePos, roomBtn), 1);
            }
        } else {
            drawText(renderer, netStatus, 586, 568, netConnected ? Constants::COLOR_ACID : Constants::COLOR_TEXT_DIM, 1, false);
        }
    }

    SDL_Rect startBtn{Constants::SCREEN_WIDTH / 2 - 220, 628, 440, 56};
    std::string startLbl = isHostTab
        ? (netConnected ? "隊友已就緒！開始雙人闖關 [SPACE]" : "等待 P2 隊友連線加入中...")
        : (netConnected ? "已連上房主！等待房主按開始..." : "請點選區網房間或輸入 IP 連線");
    SDL_Color startCol = netConnected ? Constants::COLOR_ACID : Constants::COLOR_TEXT_DIM;
    drawButton(renderer, startBtn, startLbl, startCol, pointInRect(mousePos, startBtn), 2);
    drawText(renderer, "[ESC] 返回主選單  ｜  [T] 切換建房/加入", 48, 646, Constants::COLOR_TEXT_DIM, 1, false);
}

int UIManager::hitTestDuelModeTab(Vec2 mousePos) const {
    for (int i = 0; i < 4; ++i) {
        SDL_Rect tab{48 + i * 302, 86, 286, 40};
        if (pointInRect(mousePos, tab)) return i;
    }
    return -1;
}

bool UIManager::hitTestDuelConnectButton(Vec2 mousePos) const {
    return pointInRect(mousePos, {412, 558, 150, 40});
}

int UIManager::hitTestDuelRoomCard(Vec2 mousePos) const {
    for (int i = 0; i < 2; ++i) {
        SDL_Rect r{580 + i * 320, 558, 304, 40};
        if (pointInRect(mousePos, r)) return i;
    }
    return -1;
}

bool UIManager::hitTestDuelStartButton(Vec2 mousePos) const {
    return pointInRect(mousePos, {Constants::SCREEN_WIDTH / 2 - 220, 628, 440, 56});
}

int UIManager::hitTestDuelP1CharAvatar(Vec2 mousePos) const {
    for (int i = 0; i < 4; ++i) {
        SDL_Rect r{84 + i * 124, 196, 108, 104};
        if (pointInRect(mousePos, r)) return i;
    }
    return -1;
}

int UIManager::hitTestDuelP2CharAvatar(Vec2 mousePos) const {
    for (int i = 0; i < 4; ++i) {
        SDL_Rect r{696 + i * 124, 196, 108, 104};
        if (pointInRect(mousePos, r)) return i;
    }
    return -1;
}

void UIManager::renderDuelSelectScreen(SDL_Renderer* renderer,
                                       const TextureManager& textures,
                                       CharacterId p1Char,
                                       CharacterId p2Char,
                                       DuelMode duelMode,
                                       const std::string& netIpInput,
                                       bool netConnected,
                                       const std::string& netStatus,
                                       const std::vector<DiscoveredRoom>& discoveredRooms,
                                       Vec2 mousePos,
                                       float menuTime) const {
    CozyThemeGuard guard(cozyTheme);
    drawMenuBackdrop(renderer, textures);

    drawText(renderer, "雙人推塔對決｜模式與選角大廳", Constants::SCREEN_WIDTH / 2, 22, {255, 130, 175, 255}, 3, true);

    // 4-Mode Selector Tabs ([T] to cycle or click directly)
    const char* modeLabels[4] = {
        "單人打電腦 AI",
        "同機雙鍵盤對決",
        "區網建房 (藍方主機)",
        "區網加入 (紅方連線)"
    };
    const SDL_Color modeColors[4] = {
        Constants::COLOR_ELECTRIC,
        {255, 115, 155, 255},
        Constants::COLOR_REACTOR,
        Constants::COLOR_ACID
    };
    for (int i = 0; i < 4; ++i) {
        SDL_Rect tab{48 + i * 302, 86, 286, 40};
        bool active = (static_cast<int>(duelMode) == i);
        drawButton(renderer, tab, modeLabels[i], active ? modeColors[i] : Constants::COLOR_TEXT_DIM,
                   active || pointInRect(mousePos, tab), 1);
    }

    const bool p2IsAi = (duelMode == DuelMode::VS_AI);
    const bool isNet  = (duelMode == DuelMode::NET_HOST || duelMode == DuelMode::NET_CLIENT);

    // P1 Blue Panel (Left) & P2 Red Panel (Right)
    SDL_Rect p1Box{48, 138, 566, 396};
    SDL_Rect p2Box{666, 138, 566, 396};
    drawPanel(renderer, p1Box, Constants::COLOR_WATER, false, 232);
    drawPanel(renderer, p2Box, Constants::COLOR_DANGER, false, 232);

    std::string p1Hdr = (duelMode == DuelMode::NET_HOST)
        ? "藍方英雄｜你（房主主機，A/D 或點選）"
        : (duelMode == DuelMode::NET_CLIENT ? "藍方英雄｜遠端房主（自動同步）" : "P1 藍方英雄（按 A / D 或滑鼠點選）");
    std::string p2Hdr = (duelMode == DuelMode::NET_CLIENT)
        ? "紅方英雄｜你（連線加入，←/→ 或點選）"
        : (duelMode == DuelMode::NET_HOST ? "紅方英雄｜遠端玩家（自動同步）"
        : (p2IsAi ? "電腦 AI 英雄（按 ← / → 或滑鼠點選）" : "P2 紅方英雄（按 ← / → 或滑鼠點選）"));

    drawText(renderer, p1Hdr, p1Box.x + p1Box.w / 2, p1Box.y + 14, Constants::COLOR_REACTOR, 2, true);
    drawText(renderer, p2Hdr, p2Box.x + p2Box.w / 2, p2Box.y + 14, {255, 120, 145, 255}, 2, true);

    constexpr CharacterId ids[4] = {
        CharacterId::CHIIKAWA, CharacterId::HACHIWARE, CharacterId::USAGI, CharacterId::MOMONGA
    };

    for (int i = 0; i < 4; ++i) {
        CharacterProfile cp = getCharacterProfile(ids[i]);
        float bob = std::sin(menuTime * 3.5f + i) * 3.0f;

        bool sel1 = (p1Char == ids[i]);
        SDL_Rect r1{84 + i * 124, 196, 108, 104};
        drawPanel(renderer, r1, sel1 ? Constants::COLOR_REACTOR : Constants::COLOR_TEXT_DIM, sel1, sel1 ? 245 : 170);
        textures.drawSprite(renderer, cp.spriteKey, {static_cast<float>(r1.x + 54), static_cast<float>(r1.y + 46) + (sel1 ? bob : 0.0f)}, 80.0f, 80.0f);
        drawText(renderer, cp.name, r1.x + 54, r1.y + 80, sel1 ? Constants::COLOR_WHITE : Constants::COLOR_TEXT_DIM, 1, true);

        bool sel2 = (p2Char == ids[i]);
        SDL_Rect r2{696 + i * 124, 196, 108, 104};
        drawPanel(renderer, r2, sel2 ? Constants::COLOR_DANGER : Constants::COLOR_TEXT_DIM, sel2, sel2 ? 245 : 170);
        textures.drawSprite(renderer, cp.spriteKey, {static_cast<float>(r2.x + 54), static_cast<float>(r2.y + 46) + (sel2 ? bob : 0.0f)}, 80.0f, 80.0f, 0.0, true);
        drawText(renderer, cp.name, r2.x + 54, r2.y + 80, sel2 ? Constants::COLOR_WHITE : Constants::COLOR_TEXT_DIM, 1, true);
    }

    CharacterProfile prof1 = getCharacterProfile(p1Char);
    CharacterProfile prof2 = getCharacterProfile(p2Char);

    drawText(renderer, std::string("已選：") + prof1.name + "｜" + prof1.passiveDesc, p1Box.x + 24, 314, prof1.accentColor, 1, false);
    drawText(renderer, std::string("大招：") + prof1.skillDesc, p1Box.x + 24, 338, Constants::COLOR_WHITE, 1, false);

    drawText(renderer, std::string("已選：") + prof2.name + "｜" + prof2.passiveDesc, p2Box.x + 24, 314, prof2.accentColor, 1, false);
    drawText(renderer, std::string("大招：") + prof2.skillDesc, p2Box.x + 24, 338, Constants::COLOR_WHITE, 1, false);

    if (isNet) {
        drawText(renderer, "【連線完整鍵鼠操控（與單人闖關相同！）】", p1Box.x + 24, 376, Constants::COLOR_REACTOR, 1, false);
        drawText(renderer, "移動：W A S D   ｜   自由瞄準射擊：滑鼠游標＋左鍵", p1Box.x + 24, 404, Constants::COLOR_WHITE, 1, false);
        drawText(renderer, "切元素：1~4 / 滾輪  ｜  大招：右鍵 / E  ｜  衝刺：空白鍵", p1Box.x + 24, 432, Constants::COLOR_WHITE, 1, false);
        drawText(renderer, "凝時金身：Q  ｜  即時商店：B / Tab（支援滑鼠點買或秒賣）", p1Box.x + 24, 460, Constants::COLOR_ELECTRIC, 1, false);

        drawText(renderer, "【雙機區網直連說明】", p2Box.x + 24, 376, Constants::COLOR_ACID, 1, false);
        drawText(renderer, "- 兩台電腦連同一個 Wi-Fi 或手機熱點即可低延遲直連", p2Box.x + 24, 404, Constants::COLOR_WHITE, 1, false);
        drawText(renderer, "- 房主建房後會自動廣播，加入方可直接點選區網房間", p2Box.x + 24, 432, Constants::COLOR_WHITE, 1, false);
        drawText(renderer, "- 也可輸入 127.0.0.1 在同一台電腦雙開測試對戰！", p2Box.x + 24, 460, Constants::COLOR_ELECTRIC, 1, false);
    } else {
        drawText(renderer, "【P1 操控按鍵（左手區）】", p1Box.x + 24, 376, Constants::COLOR_REACTOR, 1, false);
        drawText(renderer, "移動：W A S D   ｜   智慧瞄準射擊：空白鍵 (或 G)", p1Box.x + 24, 404, Constants::COLOR_WHITE, 1, false);
        drawText(renderer, "切換元素：Q     ｜   角色大招：E   ｜   衝刺：左 Shift", p1Box.x + 24, 432, Constants::COLOR_WHITE, 1, false);
        drawText(renderer, "凝時屏障：F     ｜   開關商店：Tab（數字 1~0、- 買 / X 秒賣保命裝）", p1Box.x + 24, 460, Constants::COLOR_ELECTRIC, 1, false);

        drawText(renderer, p2IsAi ? "【電腦 AI 自動操控：會推兵、接元素反應、開大招與買保命裝！】" : "【P2 操控按鍵（右手區）】",
                 p2Box.x + 24, 376, {255, 130, 155, 255}, 1, false);
        drawText(renderer, "移動：↑ ↓ ← →   ｜   智慧瞄準射擊：Enter", p2Box.x + 24, 404, Constants::COLOR_WHITE, 1, false);
        drawText(renderer, "切換元素：/     ｜   角色大招：.   ｜   衝刺：右 Shift", p2Box.x + 24, 432, Constants::COLOR_WHITE, 1, false);
        drawText(renderer, "凝時屏障：,     ｜   開關商店：P（[ ] 選商品 / O 購買 / Delete 秒賣）", p2Box.x + 24, 460, Constants::COLOR_ELECTRIC, 1, false);
    }

    // Network Lobby Strip (y = 546..610)
    if (isNet) {
        SDL_Rect netBar{48, 546, 1184, 64};
        drawPanel(renderer, netBar, netConnected ? Constants::COLOR_ACID : Constants::COLOR_ELECTRIC, false, 225);

        if (duelMode == DuelMode::NET_HOST) {
            drawText(renderer, netStatus, Constants::SCREEN_WIDTH / 2, 566,
                     netConnected ? Constants::COLOR_ACID : Constants::COLOR_ELECTRIC, 2, true);
        } else {
            // Editable IP box + Connect button + Auto-discovered LAN rooms
            SDL_Rect ipBox{66, 558, 334, 40};
            drawPanel(renderer, ipBox, Constants::COLOR_REACTOR, true, 240);
            drawText(renderer, "房主 IP：" + netIpInput + "_", ipBox.x + 12, ipBox.y + 10, Constants::COLOR_WHITE, 1, false);

            SDL_Rect connBtn{412, 558, 150, 40};
            drawButton(renderer, connBtn, "連線加入", Constants::COLOR_ACID, pointInRect(mousePos, connBtn), 1);

            if (!discoveredRooms.empty()) {
                for (size_t i = 0; i < discoveredRooms.size() && i < 2; ++i) {
                    SDL_Rect roomBtn{580 + static_cast<int>(i) * 320, 558, 304, 40};
                    std::string rLbl = "發現房間：" + discoveredRooms[i].ip + " [點擊加入]";
                    drawButton(renderer, roomBtn, rLbl, Constants::COLOR_ELECTRIC, pointInRect(mousePos, roomBtn), 1);
                }
            } else {
                drawText(renderer, netStatus, 586, 568,
                         netConnected ? Constants::COLOR_ACID : Constants::COLOR_TEXT_DIM, 1, false);
            }
        }
    }

    SDL_Rect startDuelBtn{Constants::SCREEN_WIDTH / 2 - 220, 628, 440, 56};
    std::string startLabel = "開始推塔對決！ [SPACE / ENTER]";
    SDL_Color startCol{255, 115, 155, 255};
    if (duelMode == DuelMode::NET_HOST) {
        startLabel = netConnected ? "雙方就緒！開始連線對決 [SPACE]" : "等待紅方玩家連線中...";
        startCol = netConnected ? Constants::COLOR_ACID : Constants::COLOR_TEXT_DIM;
    } else if (duelMode == DuelMode::NET_CLIENT) {
        startLabel = netConnected ? "已連上房主！等待房主開始..." : "請點選區網房間或按連線加入";
        startCol = netConnected ? Constants::COLOR_REACTOR : Constants::COLOR_TEXT_DIM;
    }
    drawButton(renderer, startDuelBtn, startLabel, startCol, pointInRect(mousePos, startDuelBtn), 2);
    drawText(renderer, "[ESC] 返回主選單  ｜  [T] 切換模式", 48, 646, Constants::COLOR_TEXT_DIM, 1, false);
}

void UIManager::renderDuelEndScreen(SDL_Renderer* renderer,
                                    const TextureManager& textures,
                                    bool blueWon,
                                    bool p2WasAi,
                                    CharacterId p1Char,
                                    CharacterId p2Char,
                                    int p1Kills,
                                    int p2Kills,
                                    int p1Minions,
                                    int p2Minions,
                                    float matchSeconds) const {
    SDL_SetRenderDrawColor(renderer, 8, 10, 18, 220);
    SDL_Rect full{0, 0, Constants::SCREEN_WIDTH, Constants::SCREEN_HEIGHT};
    SDL_RenderFillRect(renderer, &full);

    SDL_Color winCol = blueWon ? Constants::COLOR_REACTOR : SDL_Color{255, 105, 135, 255};
    SDL_Rect panel{Constants::SCREEN_WIDTH / 2 - 420, 100, 840, 480};
    drawPanel(renderer, panel, winCol, false, 238);

    std::string winTitle = blueWon
        ? "★ P1 藍方摧毀敵方防禦塔｜獲勝！ ★"
        : (p2WasAi ? "★ 電腦 AI 摧毀藍方防禦塔｜獲勝！ ★" : "★ P2 紅方摧毀敵方防禦塔｜獲勝！ ★");
    drawText(renderer, winTitle, Constants::SCREEN_WIDTH / 2, 138, winCol, 3, true);

    CharacterProfile cp = getCharacterProfile(blueWon ? p1Char : p2Char);
    textures.drawSprite(renderer, cp.spriteKey, {Constants::CENTER_X, 256.0f}, 118.0f, 118.0f, 0.0, !blueWon);

    int mins = static_cast<int>(matchSeconds) / 60;
    int secs = static_cast<int>(matchSeconds) % 60;
    std::ostringstream tLine, s1, s2;
    tLine << "對戰時間：" << mins << " 分 " << secs << " 秒";
    s1 << "P1 藍方（" << getCharacterProfile(p1Char).name << "）｜擊殺英雄：" << p1Kills << " 次｜擊殺小兵：" << p1Minions << " 隻";
    s2 << (p2WasAi ? "AI 紅方（" : "P2 紅方（") << getCharacterProfile(p2Char).name << "）｜擊殺英雄：" << p2Kills << " 次｜擊殺小兵：" << p2Minions << " 隻";

    drawText(renderer, tLine.str(), Constants::SCREEN_WIDTH / 2, 332, Constants::COLOR_ELECTRIC, 2, true);
    drawText(renderer, s1.str(), Constants::SCREEN_WIDTH / 2, 378, Constants::COLOR_REACTOR, 1, true);
    drawText(renderer, s2.str(), Constants::SCREEN_WIDTH / 2, 410, {255, 130, 155, 255}, 1, true);

    drawText(renderer, "按 [R] 原陣容再戰一場   ｜   [C] 重新選角   ｜   [M] 返回主選單",
             Constants::SCREEN_WIDTH / 2, 486, Constants::COLOR_WHITE, 2, true);
}

namespace {
SDL_Rect getCosmeticBackRect() { return {48, 24, 176, 44}; }
SDL_Rect getCosmeticTabRect(int tab) { return {Constants::SCREEN_WIDTH / 2 - 470 + tab * 240, 92, 220, 44}; }
SDL_Rect getCosmeticCharTabRect(int idx) { return {76 + idx * 164, 148, 152, 38}; }
SDL_Rect getCosmeticBulletCardRect(int idx) {
    return {64 + idx * 234, 218, 216, 260};
}
SDL_Rect getCosmeticMonsterCardRect(int idx) {
    int col = idx % 4;
    int row = idx / 4;
    return {78 + col * 286, 168 + row * 240, 266, 224};
}
SDL_Rect getCosmeticSkinCardRect(int idx, int totalCount = 8) {
    if (totalCount > 8) {
        int col = idx % 5;
        int row = idx / 5;
        return {54 + col * 238, 204 + row * 224, 222, 206};
    }
    int col = idx % 4;
    int row = idx / 4;
    return {78 + col * 286, 204 + row * 224, 266, 206};
}
SDL_Rect getCosmeticEmoteSlotRect(int slot) {
    return {140 + slot * 256, 152, 232, 54};
}
SDL_Rect getCosmeticEmoteCardRect(int idx) {
    int col = idx % 4;
    int row = idx / 4;
    return {88 + col * 282, 228 + row * 196, 260, 178};
}
} // namespace

bool UIManager::hitTestCosmeticBackButton(Vec2 mousePos) const {
    return pointInRect(mousePos, getCosmeticBackRect());
}

int UIManager::hitTestCosmeticTab(Vec2 mousePos) const {
    for (int t = 0; t < 4; ++t) {
        if (pointInRect(mousePos, getCosmeticTabRect(t))) return t;
    }
    return -1;
}

int UIManager::hitTestCosmeticCharTab(Vec2 mousePos) const {
    for (int i = 0; i < CHARACTER_COUNT; ++i) {
        if (pointInRect(mousePos, getCosmeticCharTabRect(i))) return i;
    }
    return -1;
}

int UIManager::hitTestCosmeticSkinCard(Vec2 mousePos, int count) const {
    for (int i = 0; i < count; ++i) {
        if (pointInRect(mousePos, getCosmeticSkinCardRect(i, count))) return i;
    }
    return -1;
}

int UIManager::hitTestCosmeticEmoteSlot(Vec2 mousePos) const {
    for (int i = 0; i < Cosmetics::EMOTE_SLOTS; ++i) {
        if (pointInRect(mousePos, getCosmeticEmoteSlotRect(i))) return i;
    }
    return -1;
}

int UIManager::hitTestCosmeticEmoteCard(Vec2 mousePos) const {
    for (int i = 0; i < Cosmetics::TOTAL_EMOTES; ++i) {
        if (pointInRect(mousePos, getCosmeticEmoteCardRect(i))) return i;
    }
    return -1;
}

int UIManager::hitTestCosmeticBulletCard(Vec2 mousePos) const {
    for (int i = 0; i < Cosmetics::TOTAL_BULLET_SKINS; ++i) {
        if (pointInRect(mousePos, getCosmeticBulletCardRect(i))) return i;
    }
    return -1;
}

int UIManager::hitTestCosmeticMonsterCard(Vec2 mousePos) const {
    for (int i = 0; i < Cosmetics::TOTAL_MONSTER_SKINS; ++i) {
        if (pointInRect(mousePos, getCosmeticMonsterCardRect(i))) return i;
    }
    return -1;
}

void UIManager::renderCosmeticShop(SDL_Renderer* renderer,
                                   const TextureManager& textures,
                                   const SaveManager& save,
                                   int activeTab,
                                   CharacterId skinChar,
                                   int selectedEmoteSlot,
                                   const std::string& statusMsg,
                                   Vec2 mousePos,
                                   float menuTime) const {
    CozyThemeGuard guard(cozyTheme);
    drawMenuBackdrop(renderer, textures);

    // Top Header Bar
    SDL_Rect backBtn = getCosmeticBackRect();
    drawButton(renderer, backBtn, "[ESC] 返回", Constants::COLOR_TEXT_DIM, pointInRect(mousePos, backBtn), 1);

    drawText(renderer, "星光造型＆表情商店", Constants::SCREEN_WIDTH / 2, 22, Constants::COLOR_ELECTRIC, 3, true);

    SDL_Rect coinBox{Constants::SCREEN_WIDTH - 300, 22, 252, 48};
    drawPanel(renderer, coinBox, Constants::COLOR_ELECTRIC, false, 230);
    drawText(renderer, "持有星光幣：" + std::to_string(save.getStarCoins()) + " ★G",
             coinBox.x + coinBox.w / 2, coinBox.y + 13, Constants::COLOR_ELECTRIC, 1, true);

    // Main Tabs: [1] 角色造型  |  [2] 快捷表情  |  [3] 個性子彈  |  [4] 怪物造型
    const char* tabNames[4] = {"角色造型商店", "快捷表情 (5~8鍵)", "個性子彈商店", "怪物造型商店"};
    for (int t = 0; t < 4; ++t) {
        SDL_Rect r = getCosmeticTabRect(t);
        bool active = (activeTab == t);
        SDL_Color col = active ? Constants::COLOR_REACTOR : Constants::COLOR_TEXT_DIM;
        drawButton(renderer, r, tabNames[t], col, active || pointInRect(mousePos, r), 1);
    }

    if (activeTab == 0) {
        // Character Filter Sub-Tabs (all 7 characters)
        for (int i = 0; i < CHARACTER_COUNT; ++i) {
            CharacterId cid = static_cast<CharacterId>(i);
            CharacterProfile p = getCharacterProfile(cid);
            SDL_Rect r = getCosmeticCharTabRect(i);
            bool active = (skinChar == cid);
            drawButton(renderer, r, p.name, active ? p.accentColor : Constants::COLOR_TEXT_DIM,
                       active || pointInRect(mousePos, r), 1);
        }

        // Skin Cards Grid (up to 6 cards in 3x2)
        const auto& skins = Cosmetics::getSkinsForCharacter(skinChar);
        int eqSkin = save.getEquippedSkin(skinChar);
        for (int i = 0; i < static_cast<int>(skins.size()); ++i) {
            const SkinInfo& sk = skins[static_cast<size_t>(i)];
            SDL_Rect card = getCosmeticSkinCardRect(i, static_cast<int>(skins.size()));
            bool owned = save.isSkinUnlocked(skinChar, sk.skinId);
            bool equipped = (eqSkin == sk.skinId);
            bool affordable = (save.getStarCoins() >= sk.price);
            bool hover = pointInRect(mousePos, card);
            bool hasArt = (sk.skinId == 0) || textures.has(sk.spriteKey);

            SDL_Color border = equipped ? Constants::COLOR_ACID
                             : (owned ? Constants::COLOR_REACTOR
                             : (affordable ? Constants::COLOR_ELECTRIC : Constants::COLOR_TEXT_DIM));
            drawPanel(renderer, card, border, hover, 232);

            int cx = card.x + card.w / 2;
            float bob = std::sin(menuTime * 3.2f + static_cast<float>(i) * 0.8f) * (hover ? 4.5f : 2.0f);
            Vec2 spPos{static_cast<float>(cx), static_cast<float>(card.y + 72) + bob};

            RenderUtils::drawFilledCircle(renderer, {static_cast<float>(cx), static_cast<float>(card.y + 74)},
                                          48.0f, sk.badgeColor, 36);
            RenderUtils::drawCircleOutline(renderer, {static_cast<float>(cx), static_cast<float>(card.y + 74)},
                                           48.0f, border, 180, 28);

            textures.drawCharacterSprite(renderer, skinChar, sk.skinId, spPos, 96.0f, 96.0f, 0.0, false, hasArt ? 255 : 150);

            if (!hasArt) {
                SDL_Rect tag{cx - 46, card.y + 104, 92, 20};
                SDL_SetRenderDrawColor(renderer, 245, 236, 224, 240);
                SDL_RenderFillRect(renderer, &tag);
                drawText(renderer, "待補圖槽位", cx, card.y + 106, Constants::COLOR_TEXT_DIM, 1, true);
            }

            drawText(renderer, sk.name, cx, card.y + 118, Constants::COLOR_WHITE, 2, true);
            drawText(renderer, sk.bonusDesc, cx, card.y + 144,
                     sk.skinId > 0 ? Constants::COLOR_ACID : Constants::COLOR_TEXT_DIM, 1, true);

            SDL_Rect actBtn{card.x + 36, card.y + 168, card.w - 72, 28};
            if (equipped) {
                drawButton(renderer, actBtn, "★ 使用中", Constants::COLOR_ACID, false, 1);
            } else if (owned) {
                drawButton(renderer, actBtn, "點擊裝備", Constants::COLOR_REACTOR, hover, 1);
            } else {
                drawButton(renderer, actBtn, "購買 " + std::to_string(sk.price) + " ★G",
                           affordable ? Constants::COLOR_ELECTRIC : Constants::COLOR_TEXT_DIM,
                           hover && affordable, 1);
            }
        }
    } else if (activeTab == 1) {
        // Tab 1: Emote Hotkey Slots (5 / 6 / 7 / 8)
        for (int s = 0; s < Cosmetics::EMOTE_SLOTS; ++s) {
            SDL_Rect r = getCosmeticEmoteSlotRect(s);
            int eqId = save.getEquippedEmote(s);
            const EmoteInfo& eqEm = Cosmetics::getEmoteInfo(eqId);
            bool sel = (selectedEmoteSlot == s);
            drawPanel(renderer, r, sel ? Constants::COLOR_ELECTRIC : Constants::COLOR_REACTOR,
                      sel || pointInRect(mousePos, r), 232);
            std::string lbl = "按鍵 [" + std::to_string(5 + s) + "]：" + std::string(eqEm.name);
            drawText(renderer, lbl, r.x + r.w / 2, r.y + 15, sel ? Constants::COLOR_ELECTRIC : Constants::COLOR_WHITE, 1, true);
        }

        // All 8 Emote Cards (4x2)
        const auto& emotes = Cosmetics::getAllEmotes();
        for (int i = 0; i < static_cast<int>(emotes.size()); ++i) {
            const EmoteInfo& em = emotes[static_cast<size_t>(i)];
            SDL_Rect card = getCosmeticEmoteCardRect(i);
            bool owned = save.isEmoteUnlocked(em.emoteId);
            bool affordable = (save.getStarCoins() >= em.price);
            bool hover = pointInRect(mousePos, card);
            int equippedSlot = -1;
            for (int s = 0; s < Cosmetics::EMOTE_SLOTS; ++s) {
                if (save.getEquippedEmote(s) == em.emoteId) { equippedSlot = s; break; }
            }

            SDL_Color border = (equippedSlot >= 0) ? Constants::COLOR_ACID
                             : (owned ? Constants::COLOR_REACTOR
                             : (affordable ? Constants::COLOR_ELECTRIC : Constants::COLOR_TEXT_DIM));
            drawPanel(renderer, card, border, hover, 230);

            int cx = card.x + card.w / 2;
            // Preview sticker frame inside card
            SDL_Rect bub{cx - 42, card.y + 14, 84, 84};
            SDL_SetRenderDrawColor(renderer, 255, 252, 244, 245);
            SDL_RenderFillRect(renderer, &bub);
            SDL_Color bubBorder = remapColorForCozy(em.accentColor);
            SDL_SetRenderDrawColor(renderer, bubBorder.r, bubBorder.g, bubBorder.b, 220);
            SDL_RenderDrawRect(renderer, &bub);

            if (textures.has(em.spriteKey)) {
                textures.drawSprite(renderer, em.spriteKey, {static_cast<float>(cx), static_cast<float>(card.y + 56)}, 76.0f, 76.0f);
            } else {
                drawText(renderer, em.bubbleText, cx, card.y + 44, em.accentColor, 2, true);
            }

            drawText(renderer, em.name, cx, card.y + 104, Constants::COLOR_WHITE, 2, true);

            SDL_Rect actBtn{card.x + 24, card.y + 136, card.w - 48, 30};
            if (!owned) {
                drawButton(renderer, actBtn, "購買 " + std::to_string(em.price) + " ★G",
                           affordable ? Constants::COLOR_ELECTRIC : Constants::COLOR_TEXT_DIM,
                           hover && affordable, 1);
            } else if (equippedSlot >= 0) {
                drawButton(renderer, actBtn, "已裝於 [" + std::to_string(5 + equippedSlot) + "] 鍵",
                           Constants::COLOR_ACID, hover, 1);
            } else {
                drawButton(renderer, actBtn, "裝入 [" + std::to_string(5 + selectedEmoteSlot) + "] 鍵",
                           Constants::COLOR_REACTOR, hover, 1);
            }
        }
    } else if (activeTab == 2) {
        // Tab 2: Custom Bullet Skins (spinning live preview with elemental halo!)
        const auto& bullets = Cosmetics::getAllBulletSkins();
        int eqBullet = save.getEquippedBullet();
        for (int i = 0; i < static_cast<int>(bullets.size()); ++i) {
            const BulletSkinInfo& b = bullets[static_cast<size_t>(i)];
            SDL_Rect card = getCosmeticBulletCardRect(i);
            bool owned = save.isBulletUnlocked(b.bulletId);
            bool equipped = (eqBullet == b.bulletId);
            bool affordable = (save.getStarCoins() >= b.price);
            bool hover = pointInRect(mousePos, card);

            SDL_Color border = equipped ? Constants::COLOR_ACID
                             : (owned ? Constants::COLOR_REACTOR
                             : (affordable ? Constants::COLOR_ELECTRIC : Constants::COLOR_TEXT_DIM));
            drawPanel(renderer, card, border, hover, 234);

            int cx = card.x + card.w / 2;
            Vec2 previewPos{static_cast<float>(cx), static_cast<float>(card.y + 92)};
            RenderUtils::drawFilledCircle(renderer, previewPos, 46.0f, b.accentColor, 48);
            RenderUtils::drawCircleOutline(renderer, previewPos, 46.0f, b.accentColor, 200, 28);

            if (b.bulletId > 0 && textures.has(b.spriteKey)) {
                double spin = static_cast<double>(menuTime * 90.0f);
                textures.drawSprite(renderer, b.spriteKey, previewPos, 76.0f, 76.0f, spin, false, 255);
            } else {
                RenderUtils::drawFilledCircle(renderer, previewPos, 24.0f, Constants::COLOR_REACTOR, 240);
                RenderUtils::drawFilledCircle(renderer, previewPos, 11.0f, Constants::COLOR_WHITE, 235);
            }

            drawText(renderer, b.name, cx, card.y + 156, Constants::COLOR_WHITE, 2, true);
            drawText(renderer, b.bulletId == 0 ? "預設發光元素彈" : "發射時附帶元素光環與旋轉",
                     cx, card.y + 186, Constants::COLOR_TEXT_DIM, 1, true);

            SDL_Rect actBtn{card.x + 20, card.y + 216, card.w - 40, 30};
            if (equipped) {
                drawButton(renderer, actBtn, "★ 使用中", Constants::COLOR_ACID, false, 1);
            } else if (owned) {
                drawButton(renderer, actBtn, "點擊裝備", Constants::COLOR_REACTOR, hover, 1);
            } else {
                drawButton(renderer, actBtn, "購買 " + std::to_string(b.price) + " ★G",
                           affordable ? Constants::COLOR_ELECTRIC : Constants::COLOR_TEXT_DIM,
                           hover && affordable, 1);
            }
        }
    } else if (activeTab == 3) {
        // Monster Skins Grid (8 cards in 4x2)
        const auto& monsters = Cosmetics::getAllMonsterSkins();
        for (int i = 0; i < static_cast<int>(monsters.size()); ++i) {
            const MonsterSkinInfo& ms = monsters[static_cast<size_t>(i)];
            SDL_Rect card = getCosmeticMonsterCardRect(i);
            bool owned = save.isMonsterSkinUnlocked(ms.monsterSkinId);
            bool enabled = save.isMonsterSkinEnabled(ms.monsterSkinId);
            bool hover = pointInRect(mousePos, card);
            bool affordable = (save.getStarCoins() >= ms.price);

            SDL_Color border = enabled ? Constants::COLOR_ACID
                                       : (owned ? ms.accentColor : Constants::COLOR_TEXT_DIM);
            drawPanel(renderer, card, border, hover, 232);

            Vec2 center{static_cast<float>(card.x + card.w / 2), static_cast<float>(card.y + 68)};
            float bob = std::sin(menuTime * 3.0f + static_cast<float>(i) * 0.7f) * 3.5f;
            if (textures.get(ms.spriteKey)) {
                textures.drawSprite(renderer, ms.spriteKey, {center.x, center.y + bob}, 102.0f, 102.0f, 0.0, false, 255);
            } else {
                RenderUtils::drawFilledCircle(renderer, center, 36.0f, ms.accentColor, 200);
            }

            drawText(renderer, ms.name, card.x + card.w / 2, card.y + 124, Constants::COLOR_WHITE, 1, true);
            drawText(renderer, ms.targetDesc, card.x + card.w / 2, card.y + 150, Constants::COLOR_TEXT_DIM, 0, true);

            SDL_Rect actBtn{card.x + 22, card.y + 180, card.w - 44, 30};
            if (enabled) {
                drawButton(renderer, actBtn, "★ 已啟用（點擊關閉）", Constants::COLOR_ACID, hover, 0);
            } else if (owned) {
                drawButton(renderer, actBtn, "已擁有（點擊啟用）", Constants::COLOR_REACTOR, hover, 0);
            } else {
                drawButton(renderer, actBtn, "購買 " + std::to_string(ms.price) + " ★G",
                           affordable ? Constants::COLOR_ELECTRIC : Constants::COLOR_TEXT_DIM,
                           hover && affordable, 1);
            }
        }
    }

    // Bottom Status Bar
    std::string foot = statusMsg.empty()
        ? (activeTab == 0
               ? "破關世界大地圖章節即可賺取永久星光幣 ★G！造型屬性全模式套用"
               : (activeTab == 1
                      ? "先點上方 [5]~[8] 欄位，再點下方表情即可替換！戰鬥中直接按 5 / 6 / 7 / 8 發送表情"
                      : (activeTab == 2
                             ? "個性子彈發射時會自動旋轉並保留火/水/雷/酸外圈光環，完全不影響元素判讀！"
                             : "購買並啟用怪物造型後，戰鬥中對應的史萊姆與 Boss 將變身為討伐怪物！可隨時開關")))
        : statusMsg;
    drawText(renderer, foot, Constants::SCREEN_WIDTH / 2, Constants::SCREEN_HEIGHT - 44,
             statusMsg.empty() ? Constants::COLOR_TEXT_DIM : Constants::COLOR_ELECTRIC, 1, true);
}
