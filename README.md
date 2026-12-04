# AlchemiCore 2.0: Elemental Defense

A C++17 + SDL2 top-down elemental arena defense game featuring 3 playable Alchemists, all 6 elemental pair reactions, polymorphic enemies with a 2-phase Boss, Roguelike 8-card upgrade drafting, collectible PowerUps, floating combat text, screen shake, high score persistence, and procedural 8-bit audio.

## Controls

| Input | Action |
| :--- | :--- |
| `W / A / S / D` or Arrow Keys | Move Alchemist (8-directional) |
| Mouse Cursor | Aim |
| Left Mouse Button (click or hold) | Fire active element projectile |
| Right Mouse Button or `E` | Cast Alchemist Active Skill |
| `SPACE` or `Left Shift` | Elemental Dash (with afterimages) |
| `1` / `2` / `3` / `4` or Mouse Wheel | Switch Element (`FIRE`, `WATER`, `ELECTRIC`, `ACID`) |
| `ESC` | Pause / Resume (or Back in Character Select) |
| `1 / 2 / 3` or Click | Select Alchemist / Roguelike Upgrade Card |
| `R` / `C` / `M` | Restart / Change Alchemist / Main Menu |

## Playable Alchemists
- **Pyro Alchemist**: `+20%` All Damage | **Thermal Nova [RMB]**: AoE fire blast + knockback + applies `FIRE`
- **Volt Engineer**: `+20%` Fire Rate, `+2` Electro Chain Jumps | **Plasma Blink [RMB]**: Teleport + lightning strike along path
- **Aegis Guardian**: `+30` Reactor Max HP, `+25%` Reaction Radius | **Cryo Barrier [RMB]**: `3.5s` Reactor Shield + Steam Slow cloud

## All 6 Elemental Reactions

| Combination | Reaction | Effect |
| :--- | :--- | :--- |
| **WATER + ELECTRIC** | **Electro-Charge** | `1.5x` primary damage + chain lightning up to `3+` nearby enemies |
| **FIRE + ACID** | **Combustion** | AoE explosion + radial knockback (`320` px/s) + heavy screen shake |
| **WATER + FIRE** | **Steam Blast** | Immediate AoE damage + persistent `3.5s` `55%` slow cloud |
| **ELECTRIC + FIRE** | **Overload** | Piercing thermal laser beam dealing `50` damage along the beam |
| **WATER + ACID** | **Corrosion** | AoE splash applying `4s` corrosive DoT (`14/s`) & `+30%` vulnerability |
| **ELECTRIC + ACID** | **Electrolysis** | AoE burst applying `3.5s` `+30%` vulnerability & `2s` slow |

## Build & Run

```bash
export PATH="$HOME/Library/Python/3.9/bin:$PATH"
cmake -G Ninja -B build
cmake --build build
```

### Play the Game
```bash
./build/alchemicore
```

### Automated Headless Smoke Test
```bash
./build/alchemicore --smoke-test --headless
```
