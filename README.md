# NIGHT LASH

A flip-screen action platformer for **CS-1002 Programming Fundamentals (Fall 2026)**, built in C++ with SFML 2.6.
A detective with a laser whip, a .44 Magnum and grenades fights through 3 stages, a bonus stage, and a final horror stage, *The Hollow Ward*. Every stage after the first ends in a sealed boss arena: **El Toro de Fuego** (stage 2), the **Skull Reaper** (stage 3), the **Iron Warden** (bonus) and **THE HOLLOW MIND** (final), a boss that learns.
- **It studies you:** it records how you play in every stage.
- **It adapts mid-fight:** Q-learning updates its choices while you fight it.
- **It practises between fights:** it dreams against a model of you after every level and every fight.
- **It remembers:** its brain is saved in `Data/brain.txt`, so each new generation is harder to beat.

The visuals have a 2.5D finish: volume-shaded sprites, extruded 3D tiles, three-layer parallax, contact shadows, fog and dynamic lighting.

Quinn Hart, the detective, is free from the start. You can unlock four more fighters with **coins** (CHARACTERS on the title menu): Liger 150, Brillante 300, Mepisto 500 and the premium warlord Cao Cao 800. Every fighter has his own **special** on E / X (see below).

**Where everything comes from** (full list in [CREDITS.md](CREDITS.md)):

- **Original art:** Quinn Hart, every standard enemy, the Iron Warden, the Hollow Mind, the tiles, backgrounds, UI, font, slash and special effects, the 15 level objects, and the level layouts.
- **IGS arcade sprite sheets** from The Spriters Resource: Liger, Brillante and Mepisto (*Cute Fighter*), Cao Cao and El Toro de Fuego (*Knights of Valour 2*) and the Skull Reaper (*Superior Soldiers*). The project owner supplied them and they are credited. They are used only for this non-commercial course project.
- **CC0 audio:** the music (OpenGameArt) and most sound effects (Kenney), re-mastered for this game. The remaining effects are original syntheses.

## Lives, game over and CONTINUE

- You start each stage with **3 lives**. When the last one is gone, the GAME OVER card offers **CONTINUE FROM** that stage (the default) or **QUIT TO TITLE**. This works on every stage: 1, 2, 3, the bonus stage and the final stage.
- **Continue** restarts the same stage with 3 fresh lives, full HP, the stage's ammo and grenades, and the score you had when the stage began. Your coins are kept. Each continue is counted, and the clear, victory and ending cards show "CONTINUES n". The 5000-point no-death bonus for stage 3 is lost once you have died, so it is also lost after a continue.
- **High-score initials** are asked once per run, only when the run really ends: QUIT TO TITLE from game over, FINISH HERE on the victory card, or the ending.
- **Coming back later:** your run (its stage, stage-start score and continues) is saved in `Data/save.txt` when each stage starts. Quitting from the pause menu or closing the window keeps it. The title menu then shows **CONTINUE - STAGE n** first and **NEW GAME** second. With no run in progress but stages already cleared, CONTINUE starts a new run from the furthest stage you have unlocked. NEW GAME and finishing the game clear the saved run. LEVEL SELECT starts any unlocked stage with 3 lives.

## Coins and fighters

- **Earning coins:** each kill drops coins worth its points / 50 (at least 1). Coins placed on a map are worth 3 each. Clearing a stage pays 15 / 20 / 25 / 40 / 60 (stage 1 / 2 / 3 / bonus / final), and the bosses pay 25 (Bull), 35 (Reaper), 60 (Warden) and 100 (Mind).
- **Keeping them:** coins live in `Data/save.txt`, so they survive a game over.
- **Fighters:** Liger is fast and jumps high but has 85 HP. Brillante hits 1.5× harder and takes less damage, with a shorter reach. Mepisto starts each stage with 5 extra Magnum rounds and gets cheaper double jumps. Cao Cao (110 HP) swings a long blue blade and his Magnum fires small blue sword-waves. All of them use the same three weapons; melee shows each fighter's own attack and slash arc.
- **Specials (E / X), one per fighter, with a cooldown shown in the HUD's SPECIAL slot** (it glows and shows **E** when ready):
  - Quinn, **Shock Lash** (7 s): an electric ring of about 220 px that stuns nearby enemies for 1.5 s (sparks orbit their heads).
  - Liger, **Wild Pounce** (5 s): a fast, low, invulnerable leap-dash with claw-streak after-images.
  - Brillante, **Quake Stomp** (7 s): slams the ground, sending shockwaves left and right.
  - Mepisto, **Shadow Step** (6 s): teleports and leaves a violet shadow decoy for 2.5 s.
  - Cao Cao, **Warlord's Wave** (8 s): hold for 0.4 s, then release a huge piercing blue crescent.

## How to clear each level

**Areas.** Every screen of a stage is an *area* with its own share of the hostile quota: at most two enemy types, in the spec's order. Hostiles appear only while you are on that screen, and they **enter**:
- walkers walk or leap in from the screen edge
- flyers swoop in
- fish leap out of the water
- shooters drop onto their stations

They can't hurt you while they are entering. A cleared area stays clear: nothing respawns and nothing is recycled. The HUD shows one pip per area under the stage name:
- green tick: cleared
- pulsing amber: active
- grey: still waiting
- dim: empty
- skull: the boss arena

A caret marks the screen you're on. If you stand on a cleared screen while hostiles remain elsewhere, an arrow at the screen edge points to the nearest unfinished area, with `n LEFT`. Clearing an area shows a quiet `AREA CLEAR`. Clearing the last one shows `ALL CLEAR - EXIT OPEN!` (or wakes the boss).

### Stage 1: The Construction Site (6 screens)
Defeat the quota of 15 hostiles (crawlers, jumpers, insects), then reach the exit gate on the last screen. Crumbling girders fall a moment after you step on them, so keep moving. There is no boss.

### Stage 2: The Port (7 screens)
Defeat 22 hostiles. The whip beats the warriors' shields, and you can jump the shooters' low bolts. Then walk into the sealed arena on screen 7 and beat **El Toro de Fuego**:
- When it lowers its head, a charge is coming. Jump over its back.
- Hit it while it is stunned against a wall.

### Stage 3: Cliffs, Waterfalls & Jungle (9 screens)
Defeat 40 hostiles. Whip the thorn vines and swing across on the hanging vines. Then face the **Skull Reaper** in the arena on the last screen:
- Jump its low dash slide.
- Dodge the skull bolts, and step off the line of red-tipped ground marks before the spikes erupt.
- Its guard blocks hits from the front, so hit it from behind (jump over it).

### Bonus: The Neon Foundry (6 screens)
This stage gives you the Phase Dash and Arc Lash. Get past the live floors, lasers and acid gel, defeat the drones and slimes, then beat the **Iron Warden**. Jump its head-down charge, then punish it while it is stunned.

### Final: The Hollow Ward (8 screens)
It is dark: your flashlight, the candles and the lamps light the way. Look up for lurkers and expect wraiths behind you. **The Hollow Mind** waits at the end. It learns how you play, so vary your weapons and range.

Your HUD's objective line always says what the stage wants next: `HOSTILES n` (the sum over all areas), `EXIT OPEN!`, `BOSS AHEAD`, `BOSS FIGHT` or `BOSS DOWN`.

## Build and run (Ubuntu, the course setup)

```bash
sudo apt-get install g++ libsfml-dev        # once
g++ -c vice_project_doom.cpp
g++ vice_project_doom.o -o vice-project-doom -lsfml-graphics -lsfml-audio -lsfml-window -lsfml-system
./vice-project-doom                         # run from this folder
```

**Windows:** install MSYS2 UCRT64 with SFML, then double-click `build_and_run_windows.bat`.

## Controls

| Action | Keys |
|---|---|
| Move | ← → / A D |
| Jump | Space / K (↑ / W also jump when not on a ladder) |
| Duck / crouch-walk | ↓ / S (hold and move) |
| Drop through platform | ↓ + Jump |
| Climb ladder | ↑ ↓ on a ladder |
| Swing on vine | Jump into it, ↑ ↓ to climb, Jump to let go |
| Attack | J / Z / Left Ctrl |
| Switch weapon | Q / Tab, or 1 2 3 |
| Phase Dash (bonus stage) | L / Shift |
| Arc Lash (bonus stage) | Hold Attack with the whip, then release |
| Fighter special | E / X (each fighter's own; see CHARACTERS) |
| Pause | P / Enter / Esc |

## What's inside

| Path | Contents |
|---|---|
| `vice_project_doom.cpp` | `main()`: window, assets, audio, game loop (owns all state) |
| `src/core.h` | enums (named constants), helpers |
| `src/level.h` | level loading (`char**`), tile rules, themed tiles, spawn quotas |
| `src/physics.h` | AABB vs tile-grid collision, one-way platforms, lifts |
| `src/player.h` | movement, ladders, rope swing, dash, weapons |
| `src/enemies.h` | AI for the standard enemies and the four bosses (Bull, Reaper, Warden, Mind) |
| `src/projectiles.h`, `src/combat.h`, `src/effects.h` | shots, damage, drops, effects |
| `src/world.h` | hazards, items, spawn director, checkpoints, gate, one simulation step |
| `src/render.h`, `src/menus.h` | drawing, HUD, menus (title, characters, level select, stage cards, …), flow, save file |
| `src/brain.h` | the Hollow Mind's learning AI (telemetry, Q-learning, Dyna-Q dreaming, save/load) |
| `Data/` | sprites, backgrounds, audio and levels (`.txt`). The game creates `save.txt` (settings, high scores, coins, fighters, run progress) and `brain.txt` (the Hollow Mind's memory) here on first launch. |

## Rule compliance

- **No global variables.** Constants are `enum`s and all state is local to `main()`. `nm` confirms there are no data symbols.
- **Only the allowed SFML functions** from *allowed SFML.pdf*, plus the calls the starter code itself uses.
- **Arrays, functions and pointers only.** There are no structs, classes or STL containers.
