#include "actors.h"
#include <algorithm>

namespace rpg {

ActorKind VillagerActor::kind() const noexcept { return ActorKind::Villager; }
game::Vec2 VillagerActor::location() const noexcept { return position; }

ActorKind MonsterActor::kind() const noexcept { return ActorKind::Monster; }
game::Vec2 MonsterActor::location() const noexcept { return pos; }
bool MonsterActor::alive() const noexcept { return hp>0; }
bool MonsterActor::takeDamage(int amount) noexcept {
    if(!alive() || amount<=0)return false;
    hp=std::max(0,hp-amount);
    return true;
}

SlimeActor::SlimeActor() noexcept {
    pos={-1603.f,-943.f}; // North gate, outside the village wall.
    hp=45;
}
bool SlimeActor::takeDamage(int amount) noexcept {
    if(!MonsterActor::takeDamage(amount))return false;
    lastDamage=amount;
    hurtFlash=.24f;
    damageFloat=.65f;
    stagger=.25f;
    attacking=false;
    attackWindup=0.f;
    attackCooldown=std::max(attackCooldown,.45f);
    bounceTime=0.f;
    hopHeight=0.f;
    return true;
}

ZombieActor::ZombieActor() noexcept { hp=65; }
bool ZombieActor::takeDamage(int amount) noexcept {
    if(!MonsterActor::takeDamage(amount))return false;
    lastDamage=amount;hurtFlash=.24f;damageFloat=.65f;stagger=.22f;
    return true;
}
ZombieShooterActor::ZombieShooterActor() noexcept { hp=55; }
bool ZombieShooterActor::takeDamage(int amount) noexcept {
    if(!MonsterActor::takeDamage(amount))return false;
    lastDamage=amount;
    hurtFlash=.24f;
    damageFloat=.65f;
    stagger=.22f;
    aiming=false;
    drawTime=0.f;
    return true;
}
} // namespace rpg
