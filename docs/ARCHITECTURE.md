# Medieval RPG — code architecture

## Current entry points
- `src/main.cpp`: minimal SDL entry point that constructs `GameApplication`.
- `src/game_app.h/.cpp`: application class, SDL lifetime, main loop and frame orchestration.
- `src/actors.h/.cpp`: separately compiled actor interfaces and shared entity state.

## Inheritance (used by actual game objects)

```text
rpg::Actor (abstract)
├── rpg::VillagerActor
│   ├── FamilyMotion       (family AI in world_state.inc)
│   └── VillagerMotion     (village route AI in world_state.inc)
└── rpg::MonsterActor
    ├── Enemy              (existing goblin AI and combat)
    └── rpg::SlimeActor    (sandbox slime combat + animation state)
```

`Actor` provides a shared virtual interface for position and kind.
`VillagerActor` owns movement/facing state; individual NPC types own their
routes and interaction data. `MonsterActor` owns position/facing/HP,
`alive()`, and polymorphic `takeDamage()`. The slime overrides
`takeDamage()` for its knockback/flash/attack interruption state.

## What remains transitional
The following tightly coupled legacy fragments are included **once** by
`game_app.cpp`. CMake lists them as header-only for IDE navigation;
do not add them as independently compiled sources yet:

- `world_state.inc`: remaining World structs, NPC routes and state
- `asset_pipeline.inc`: sprite loading, atlases and cleanup
- `world_renderer.inc`: terrain, entities and layers
- `gameplay.inc`: input, combat, entity behavior and physics
- `characters_scenes.inc`, `scene_transitions.inc`: NPC visual/scene behavior
- `hud_dialogue.inc`, `game_over.inc`, `inventory_shop_ui.inc`: UI

This transition preserves SDL3/MinGW behavior. Splitting each fragment into
its own `.cpp` requires extracting explicit interfaces and removing
cross-module anonymous-namespace dependencies first.

## Suggested follow-up migration order
1. Extract `World` / entity data into `world.h` with fixed ownership.
2. Extract `WorldRenderer`, `Map` and `CollisionWorld` interfaces.
3. Move NPC/monster state machines to individual `update()` strategies.
4. Extract `CombatSystem` and `ProjectileSystem`; reuse actor collision.
5. Extract `AssetManager` with RAII texture lifetime, then `UISystem`.
6. Replace the remaining implementation fragments and remove them from CMake.

## Build / test
```powershell
cmake -S . -B build
cmake --build build -j 4
ctest --test-dir build --output-on-failure
.\build\medieval_rpg.exe
```

The actor hierarchy is linked into both `medieval_rpg` and `game_tests`.
