# AlchemiCore: Elemental Defense — Specification

- **Language**: C++17 (`-std=c++17 -Wall -Wextra`), CMake >= 3.16
- **Dependencies**: SDL2, SDL2_ttf, SDL2_mixer
- **Logical Resolution**: `1280 x 720` (HiDPI aware)
- **CLI Flags**:
  - `--smoke-test`: Runs 180 fixed-timestep frames (`dt = 1/60`), prints telemetry summary, exits `0`.
  - `--headless`: Uses SDL dummy video & audio drivers (`SDL_HINT_VIDEODRIVER=dummy`, `SDL_HINT_AUDIODRIVER=dummy`).

## Elemental Reactions
1. **WATER + ELECTRIC -> ELECTRO_CHARGE**: `1.5x` primary damage + chain lightning up to 3 enemies within `180px` (`28` dmg each).
2. **FIRE + ACID -> COMBUSTION**: AoE explosion (`120px`), `55` dmg + radial knockback (`320` px/s).
3. **WATER + FIRE -> STEAM_BLAST**: Immediate `25` AoE dmg + persistent `3.5s` steam cloud (`140px`) slowing enemies by `55%`.

## 5-Wave Progression
- Waves 1–4: Timed waves with `FastSlime` and `TankSlime`, followed by a 3-choice Upgrade screen (`1/2/3` or click).
- Wave 5: `BossSlime` (spawns `FastSlime` minions every `6s`) + periodic minions. Defeat all to win.
