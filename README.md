# RpgGameTry

A work-in-progress **2D top-down medieval fantasy RPG** built with **C++17 and SDL3**.

The game combines story-driven exploration and character interactions with an expanding sandbox world. Players begin in a small village, venture into the wilderness, fight monsters, gather resources, and gradually build a place of their own.

## Gameplay

- **Explore:** Travel between the village, nearby regions, and a procedurally generated open world.
- **Fight:** Use swords, bows, and axes against goblins, slimes, zombies, and other enemies.
- **Gather and craft:** Collect wood, manage inventory and equipment, and craft structures using a recipe-based interface.
- **Build:** Place wooden walls and workbenches from the quickbar to develop your own base.
- **Experience the world:** Talk to family members and villagers, follow story events, and survive a changing day–night cycle.

## Project Structure

The project uses **C++17, SDL3, SDL3_image, SDL3_ttf, and CMake**.

```text
src/
  main.cpp                Application entry point
  game_app.cpp            Game loop, input, and rendering
  actors.cpp / actors.h   Enemy and actor systems
  modules/                World state, gameplay, maps, assets, UI, and scenes
  *.h                     Shared game logic and supporting systems
assets/                   Pixel art, sprites, and textures
tests/                    Game logic tests
```

The codebase is being developed incrementally, with gameplay systems separated into modules.

## Build

Requires a C++17 compiler, CMake, and SDL3. PNG artwork uses SDL3_image; SDL3_ttf provides text rendering when available.

```bash
cmake -S . -B build
cmake --build build -j 4
ctest --test-dir build --output-on-failure
```

On Windows with MinGW, configure with `-G "MinGW Makefiles"` if needed. Run the resulting `medieval_rpg` executable from the build directory.

---

**Status:** Early playable prototype. Features, artwork, and game systems are still evolving.
