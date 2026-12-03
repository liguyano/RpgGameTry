#pragma once
#include "game_logic.h"
#include <array>

namespace rpg {

// Shared actor contract. Position and facing use world coordinates.
// Rendering, collision and AI live in dedicated systems, not in this base.
enum class ActorKind { Villager, Monster };
class Actor {
public:
    virtual ~Actor() = default;
    virtual ActorKind kind() const noexcept = 0;
    virtual game::Vec2 location() const noexcept = 0;
};

// Shared data for family members and roaming townspeople.
// Existing motion/pathfinding code can keep using position/facing/moving.
class VillagerActor : public Actor {
public:
    game::Vec2 position{};
    game::Vec2 facing{0.f,1.f};
    bool moving=false;

    ActorKind kind() const noexcept override;
    game::Vec2 location() const noexcept override;
};

// Common damage and health contract for current and future monsters.
class MonsterActor : public Actor {
public:
    game::Vec2 pos{};
    game::Vec2 facing{0.f,1.f};
    int hp=1;
    // Bounded obstacle route reused between AI updates; no per-frame heap work.
    std::array<game::Vec2,32> route{};
    int routeCount=0;
    int routeIndex=0;
    float routeCooldown=0.f;
    game::Vec2 routeTarget{};

    ActorKind kind() const noexcept override;
    game::Vec2 location() const noexcept override;
    bool alive() const noexcept;
    // Returns true only when a living monster was hit.
    virtual bool takeDamage(int amount) noexcept;
};

// Currently one hostile slime is used as a sandbox combat prototype.
// Additional monster types can inherit MonsterActor and implement their AI.
class SlimeActor final : public MonsterActor {
public:
    SlimeActor() noexcept;

    int direction=0;
    float directionTime=0.f;
    float animationTime=0.f;
    float attackCooldown=0.f;
    float attackWindup=0.f;
    float hurtFlash=0.f;
    float damageFloat=0.f;
    float stagger=0.f;
    int lastDamage=0;
    bool attacking=false;
    float bounceTime=0.f;  // advances during repeated contact stomps
    float hopHeight=0.f;   // render-only vertical displacement
    float contactDamageTimer=0.f;

    bool takeDamage(int amount) noexcept override;
};
class ZombieActor final : public MonsterActor {
public:
    ZombieActor() noexcept;
    float animationTime=0.f,attackCooldown=0.f,hurtFlash=0.f,stagger=0.f,damageFloat=0.f;
    int lastDamage=0;
    bool takeDamage(int amount) noexcept override;
};

// Ranged zombie: uses separate walking/aiming rows in zombishooter.png.
class ZombieShooterActor final : public MonsterActor {
public:
    ZombieShooterActor() noexcept;
    float animationTime=0.f;
    float drawTime=0.f;
    float cooldown=0.f;
    float hurtFlash=0.f;
    float damageFloat=0.f;
    float stagger=0.f;
    int lastDamage=0;
    bool aiming=false;
    bool moving=false;
    bool takeDamage(int amount) noexcept override;
};

} // namespace rpg
