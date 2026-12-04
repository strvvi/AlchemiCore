#pragma once

#include <SDL.h>
#include <cstdint>

namespace Constants {

// Logical canvas dimensions (16:9, scaled cleanly on HiDPI/Retina displays)
constexpr int SCREEN_WIDTH = 1280;
constexpr int SCREEN_HEIGHT = 720;
constexpr float CENTER_X = SCREEN_WIDTH * 0.5f;
constexpr float CENTER_Y = SCREEN_HEIGHT * 0.5f;

// Timing
constexpr int TARGET_FPS = 60;
constexpr float FIXED_DT = 1.0f / static_cast<float>(TARGET_FPS);
constexpr float MAX_DT = 0.05f;

// Playfield bounds for player clamping
constexpr float PLAYFIELD_MIN_X = 30.0f;
constexpr float PLAYFIELD_MAX_X = 1250.0f;
constexpr float PLAYFIELD_MIN_Y = 30.0f;
constexpr float PLAYFIELD_MAX_Y = 690.0f;

// ReactorCore
constexpr float REACTOR_RADIUS = 42.0f;
constexpr float REACTOR_MAX_HP = 100.0f;
constexpr float REACTOR_DAMAGE_FLASH_DURATION = 0.25f;

// Player
constexpr float PLAYER_RADIUS = 16.0f;
constexpr float PLAYER_BASE_SPEED = 260.0f;
constexpr float PLAYER_BASE_FIRE_COOLDOWN = 0.22f;
constexpr float PLAYER_SPAWN_X = CENTER_X;
constexpr float PLAYER_SPAWN_Y = 440.0f;

// Projectile
constexpr float PROJECTILE_RADIUS = 7.0f;
constexpr float PROJECTILE_SPEED = 620.0f;
constexpr float PROJECTILE_LIFETIME = 1.8f;
constexpr float PROJECTILE_BASE_DAMAGE = 20.0f;

// Status & Reactions
constexpr float STATUS_DURATION = 4.0f;
constexpr float ELECTRO_CHAIN_RADIUS = 180.0f;
constexpr int ELECTRO_MAX_JUMPS = 3;
constexpr float ELECTRO_CHAIN_DAMAGE = 28.0f;
constexpr float COMBUSTION_RADIUS = 120.0f;
constexpr float COMBUSTION_DAMAGE = 55.0f;
constexpr float COMBUSTION_KNOCKBACK = 320.0f;
constexpr float STEAM_RADIUS = 140.0f;
constexpr float STEAM_DURATION = 3.5f;
constexpr float STEAM_DAMAGE = 25.0f;
constexpr float STEAM_SLOW_FACTOR = 0.45f; // 55% speed reduction -> 45% remaining speed

// Palette
constexpr SDL_Color COLOR_BG          = { 14,  18,  28, 255 };
constexpr SDL_Color COLOR_GRID        = { 24,  32,  48, 255 };
constexpr SDL_Color COLOR_FIRE        = { 255, 87,  51, 255 };
constexpr SDL_Color COLOR_WATER       = { 52, 152, 219, 255 };
constexpr SDL_Color COLOR_ELECTRIC    = { 241, 196, 15, 255 };
constexpr SDL_Color COLOR_ACID        = { 46, 204, 113, 255 };
constexpr SDL_Color COLOR_REACTOR     = {  0, 229, 255, 255 };
constexpr SDL_Color COLOR_WHITE       = { 240, 244, 248, 255 };
constexpr SDL_Color COLOR_TEXT_DIM    = { 150, 165, 185, 255 };
constexpr SDL_Color COLOR_DANGER      = { 235, 64,  52, 255 };

} // namespace Constants
