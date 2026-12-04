#include "RenderUtils.h"
#include "Constants.h"

#include <algorithm>
#include <cmath>

namespace RenderUtils {

namespace {
constexpr float PI = 3.14159265358979323846f;
}

void setColor(SDL_Renderer* renderer, SDL_Color color, Uint8 alphaOverride, bool useOverride) {
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, useOverride ? alphaOverride : color.a);
}

void drawFilledCircle(SDL_Renderer* renderer, Vec2 center, float radius, SDL_Color color, Uint8 alpha) {
    if (radius <= 0.5f) {
        return;
    }
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, alpha);
    const int cx = static_cast<int>(std::round(center.x));
    const int cy = static_cast<int>(std::round(center.y));
    const int r = static_cast<int>(std::round(radius));
    const int rSq = r * r;

    for (int dy = -r; dy <= r; ++dy) {
        int dx = static_cast<int>(std::sqrt(static_cast<float>(rSq - dy * dy)));
        SDL_RenderDrawLine(renderer, cx - dx, cy + dy, cx + dx, cy + dy);
    }
}

void drawCircleOutline(SDL_Renderer* renderer, Vec2 center, float radius, SDL_Color color, Uint8 alpha, int segments) {
    if (radius <= 0.5f || segments < 3) {
        return;
    }
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, alpha);
    const float step = (2.0f * PI) / static_cast<float>(segments);

    float prevX = center.x + radius;
    float prevY = center.y;
    for (int i = 1; i <= segments; ++i) {
        float angle = step * static_cast<float>(i);
        float nextX = center.x + std::cos(angle) * radius;
        float nextY = center.y + std::sin(angle) * radius;
        SDL_RenderDrawLineF(renderer, prevX, prevY, nextX, nextY);
        prevX = nextX;
        prevY = nextY;
    }
}

void drawFilledPolygon(SDL_Renderer* renderer, const std::vector<Vec2>& pts, SDL_Color color, Uint8 alpha) {
    if (pts.size() < 3) {
        return;
    }
    // Use SDL_RenderGeometry (SDL 2.0.18+) via triangle fan from centroid
    Vec2 centroid{0.0f, 0.0f};
    for (const auto& p : pts) {
        centroid += p;
    }
    centroid = centroid / static_cast<float>(pts.size());

    SDL_Color c{color.r, color.g, color.b, alpha};
    std::vector<SDL_Vertex> verts;
    verts.reserve(pts.size() + 1);

    SDL_Vertex centerV{};
    centerV.position = {centroid.x, centroid.y};
    centerV.color = c;
    verts.push_back(centerV);

    for (const auto& p : pts) {
        SDL_Vertex v{};
        v.position = {p.x, p.y};
        v.color = c;
        verts.push_back(v);
    }

    std::vector<int> indices;
    indices.reserve(pts.size() * 3);
    const int n = static_cast<int>(pts.size());
    for (int i = 0; i < n; ++i) {
        indices.push_back(0);
        indices.push_back(i + 1);
        indices.push_back((i + 1) % n + 1);
    }

    SDL_RenderGeometry(renderer, nullptr,
                       verts.data(), static_cast<int>(verts.size()),
                       indices.data(), static_cast<int>(indices.size()));
}

void drawPolygonOutline(SDL_Renderer* renderer, const std::vector<Vec2>& pts, SDL_Color color, Uint8 alpha) {
    if (pts.size() < 2) {
        return;
    }
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, alpha);
    for (size_t i = 0; i < pts.size(); ++i) {
        const Vec2& a = pts[i];
        const Vec2& b = pts[(i + 1) % pts.size()];
        SDL_RenderDrawLineF(renderer, a.x, a.y, b.x, b.y);
    }
}

void drawLineThick(SDL_Renderer* renderer, Vec2 a, Vec2 b, float thickness, SDL_Color color, Uint8 alpha) {
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, alpha);
    Vec2 diff = b - a;
    float len = diff.length();
    if (len <= 1e-4f) {
        return;
    }
    Vec2 perp{-diff.y / len, diff.x / len};
    int steps = std::max(1, static_cast<int>(std::round(thickness)));
    float half = (steps - 1) * 0.5f;

    for (int i = 0; i < steps; ++i) {
        float offset = static_cast<float>(i) - half;
        Vec2 p1 = a + perp * offset;
        Vec2 p2 = b + perp * offset;
        SDL_RenderDrawLineF(renderer, p1.x, p1.y, p2.x, p2.y);
    }
}

void drawLightning(SDL_Renderer* renderer, Vec2 a, Vec2 b, SDL_Color color, Uint8 alpha, int segments, unsigned int seed) {
    if (segments < 1) {
        segments = 1;
    }
    Vec2 diff = b - a;
    float len = diff.length();
    if (len <= 1e-4f) {
        return;
    }
    Vec2 perp{-diff.y / len, diff.x / len};
    float maxJitter = std::min(18.0f, len * 0.14f);

    std::vector<Vec2> points;
    points.reserve(static_cast<size_t>(segments) + 1);
    points.push_back(a);

    unsigned int s = seed * 1664525u + 1013904223u;
    for (int i = 1; i < segments; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(segments);
        s = s * 1664525u + 1013904223u;
        float rnd = (static_cast<float>((s >> 16) & 0xFFFF) / 32767.5f) - 1.0f; // [-1, 1]
        Vec2 base = a + diff * t;
        points.push_back(base + perp * (rnd * maxJitter));
    }
    points.push_back(b);

    // Outer glow
    for (size_t i = 0; i + 1 < points.size(); ++i) {
        drawLineThick(renderer, points[i], points[i + 1], 4.0f, color, static_cast<Uint8>(alpha / 3));
    }
    // Bright core
    for (size_t i = 0; i + 1 < points.size(); ++i) {
        drawLineThick(renderer, points[i], points[i + 1], 2.0f, Constants::COLOR_WHITE, alpha);
    }
}

void drawBackgroundGrid(SDL_Renderer* renderer, int width, int height, int cellSize) {
    SDL_SetRenderDrawColor(renderer,
        Constants::COLOR_GRID.r,
        Constants::COLOR_GRID.g,
        Constants::COLOR_GRID.b,
        140);
    for (int x = 0; x <= width; x += cellSize) {
        SDL_RenderDrawLine(renderer, x, 0, x, height);
    }
    for (int y = 0; y <= height; y += cellSize) {
        SDL_RenderDrawLine(renderer, 0, y, width, y);
    }

    // Subtle arena boundary border
    SDL_Rect border{
        static_cast<int>(Constants::PLAYFIELD_MIN_X - 16),
        static_cast<int>(Constants::PLAYFIELD_MIN_Y - 16),
        static_cast<int>(Constants::PLAYFIELD_MAX_X - Constants::PLAYFIELD_MIN_X + 32),
        static_cast<int>(Constants::PLAYFIELD_MAX_Y - Constants::PLAYFIELD_MIN_Y + 32)
    };
    SDL_SetRenderDrawColor(renderer, 45, 70, 105, 180);
    SDL_RenderDrawRect(renderer, &border);
}

} // namespace RenderUtils
