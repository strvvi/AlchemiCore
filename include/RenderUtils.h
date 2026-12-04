#pragma once

#include "Vec2.h"
#include <SDL.h>
#include <vector>

namespace RenderUtils {

void setColor(SDL_Renderer* renderer, SDL_Color color, Uint8 alphaOverride = 255, bool useOverride = false);

// Filled circle via horizontal scanlines (fast, zero texture dependencies)
void drawFilledCircle(SDL_Renderer* renderer, Vec2 center, float radius, SDL_Color color, Uint8 alpha = 255);

// Smooth anti-aliased-looking outline circle via line segments
void drawCircleOutline(SDL_Renderer* renderer, Vec2 center, float radius, SDL_Color color, Uint8 alpha = 255, int segments = 32);

// Regular polygon outline & filled (e.g. hexagon for TankSlime, triangle for FastSlime)
void drawFilledPolygon(SDL_Renderer* renderer, const std::vector<Vec2>& pts, SDL_Color color, Uint8 alpha = 255);
void drawPolygonOutline(SDL_Renderer* renderer, const std::vector<Vec2>& pts, SDL_Color color, Uint8 alpha = 255);

// Thick line rendered as parallel offsets
void drawLineThick(SDL_Renderer* renderer, Vec2 a, Vec2 b, float thickness, SDL_Color color, Uint8 alpha = 255);

// Jagged lightning bolt between two points (deterministic seed for crisp flicker)
void drawLightning(SDL_Renderer* renderer, Vec2 a, Vec2 b, SDL_Color color, Uint8 alpha = 255, int segments = 6, unsigned int seed = 1);

// Subtle tactical lab grid background
void drawBackgroundGrid(SDL_Renderer* renderer, int width, int height, int cellSize = 64);

} // namespace RenderUtils
