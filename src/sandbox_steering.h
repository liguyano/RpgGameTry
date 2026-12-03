#pragma once
#include "game_logic.h"
#include <algorithm>
#include <cmath>
#include <cstddef>

// Steering-behavior-inspired enemy formation.
// Seek + personal approach slots + neighbor separation.
// This is an original, small implementation for SDL3 game world coordinates;
// it intentionally has no dependency on renderer, SDL, or 3rd party library.
namespace sandbox_ai {
constexpr float PI=3.14159265358979323846f;
constexpr float TAU=2.f*PI;
inline game::Vec2 add(game::Vec2 a,game::Vec2 b){return {a.x+b.x,a.y+b.y};}
inline game::Vec2 sub(game::Vec2 a,game::Vec2 b){return {a.x-b.x,a.y-b.y};}
inline game::Vec2 scale(game::Vec2 a,float n){return {a.x*n,a.y*n};}
inline float length(game::Vec2 a){return std::sqrt(a.x*a.x+a.y*a.y);}
inline game::Vec2 unit(game::Vec2 a){return game::normalized(a);}

// Different enemies approach a target from different angles, not the same
// instantaneous point. Separate rings keep fast slimes and slower zombies
// from collapsing into a column at the same side of the hero.
inline game::Vec2 approachSlot(game::Vec2 hero,std::size_t index,
                               std::size_t count,float radius,float phase=0.f){
    const float countF=float(std::max<std::size_t>(count,1u));
    const float angle=phase+TAU*(float(index)+.5f)/countF;
    return add(hero,{std::cos(angle)*radius,std::sin(angle)*radius});
}

// Soft repulsion, only calculated for locally close monsters.
// For a zero distance, add a deterministic sideways nudge so two enemies
// never stay permanently glued together.
template<class MonsterList>
game::Vec2 separation(const MonsterList& monsters,std::size_t index,float spacing){
    game::Vec2 push{};
    const auto& me=monsters[index];
    for(std::size_t j=0;j<monsters.size();++j){
        if(j==index || !monsters[j].alive())continue;
        game::Vec2 difference=sub(me.pos,monsters[j].pos);
        float distance=length(difference);
        if(distance>=spacing)continue;
        if(distance<.01f){
            const float sign=index<j?-1.f:1.f;
            difference={sign,.4f*sign};distance=length(difference);
        }
        push=add(push,scale(difference,(spacing-distance)/(spacing*distance)));
    }
    return push;
}

// From far away: approach each individual flank position.
// Near the hero: slimes take their last few steps directly to contact;
// zombies remain in their ring until in melee range.
template<class MonsterList>
game::Vec2 heading(const MonsterList& monsters,std::size_t index,
                   game::Vec2 hero,float ringRadius,float spacing,
                   float contactRadius,float phase=0.f){
    const auto& monster=monsters[index];
    const float heroDistance=length(sub(hero,monster.pos));
    const game::Vec2 target=heroDistance<=contactRadius
        ?hero:approachSlot(hero,index,monsters.size(),ringRadius,phase);
    const game::Vec2 sought=sub(target,monster.pos);
    // Do not force an entity away from its damage target when already touching.
    const float separateWeight=heroDistance<=contactRadius?.12f:1.7f;
    const game::Vec2 avoid=scale(separation(monsters,index,spacing),
                                 spacing*separateWeight);
    return unit(add(sought,avoid));
}
} // namespace sandbox_ai
