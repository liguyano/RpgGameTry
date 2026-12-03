#pragma once
#include "game_logic.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

// Short-lived, allocation-free world-space particles drawn under the hero.
// No particles are emitted when the feet cannot move (e.g. blocked by a wall).
namespace footsteps {
constexpr int CAPACITY=96;
enum class Surface : std::uint8_t { Grass, Dirt, Stone, Sand };
constexpr float STEP_DISTANCE=18.f;
constexpr float MAX_SPAWN_DISTANCE=48.f;
struct Particle {
    game::Vec2 position{};
    game::Vec2 velocity{};
    float life=0.f;
    float lifetime=.45f;
    float size=2.f;
    Surface surface=Surface::Grass;
    std::uint8_t variant=0;
};
struct Emitter {
    std::array<Particle,CAPACITY> particles{};
    int next=0;
    float travelled=0.f;
    std::uint32_t seed=0x7d91c423u;
    int scene=-1; // 1 village, 2 wilderness; indoor scenes emit nothing
};
inline float random01(Emitter& e){
    e.seed=e.seed*1664525u+1013904223u;
    return float((e.seed>>8)&0xffffu)/65535.f;
}
inline int activeCount(const Emitter& e){
    int n=0;
    for(const auto& p:e.particles)if(p.life>0.f)++n;
    return n;
}
inline void reset(Emitter& e,int scene){
    e.particles={};
    e.next=0;
    e.travelled=0.f;
    e.scene=scene;
}
inline void emit(Emitter& e,game::Vec2 foot,game::Vec2 direction,Surface surface){
    const game::Vec2 tangent{-direction.y,direction.x};
    // Grass sheds leaf bits, soil kicks up brown crumbs, stone raises fine
    // gray dust with rare gravel flecks. Fixed pool keeps it inexpensive.
    const int count=surface==Surface::Stone?2:3;
    for(int i=0;i<count;i++){
        const float offset=(i%2==0?-1.f:1.f)*(3.f+random01(e)*4.f);
        Particle& p=e.particles[static_cast<size_t>(e.next)];
        e.next=(e.next+1)%CAPACITY;
        p.position={foot.x+tangent.x*offset-direction.x*7.f,
                    foot.y+tangent.y*offset-direction.y*7.f+7.f};
        const float spread=surface==Surface::Stone?11.f:20.f;
        p.velocity={tangent.x*(random01(e)*spread-spread*.5f)-direction.x*7.f,
                    -(surface==Surface::Stone?4.f:10.f)-random01(e)*15.f};
        p.lifetime=(surface==Surface::Stone?.20f:.32f)+random01(e)*.19f;
        p.life=p.lifetime;
        p.size=surface==Surface::Grass?1.5f+random01(e)*1.8f:
               surface==Surface::Stone?1.1f+random01(e)*1.3f:
               2.2f+random01(e)*1.8f;
        p.surface=surface;
        p.variant=std::uint8_t(random01(e)*3.f);
    }
}
// Scenes 1, 2, and 3 are outdoors; positions use original world coords.
inline void update(Emitter& e,int scene,game::Vec2 before,game::Vec2 after,
                   float dt,bool allowed=true,
                   Surface surface=Surface::Grass){
    if(e.scene!=scene)reset(e,scene);
    dt=std::clamp(dt,0.f,.05f);
    for(auto& p:e.particles){
        if(p.life<=0.f)continue;
        p.life=std::max(0.f,p.life-dt);
        p.position.x+=p.velocity.x*dt;
        p.position.y+=p.velocity.y*dt;
        p.velocity.y+=29.f*dt;
    }
    const float dx=after.x-before.x,dy=after.y-before.y;
    const float distance=std::sqrt(dx*dx+dy*dy);
    if(!allowed || (scene!=1 && scene!=2 && scene!=3) || distance<.2f)return;
    // Frame spikes or teleports must not fill the entire particle pool.
    if(distance>MAX_SPAWN_DISTANCE){e.travelled=0.f;return;}
    const game::Vec2 direction{dx/distance,dy/distance};
    e.travelled+=distance;
    while(e.travelled>=STEP_DISTANCE){
        const float ratio=std::clamp(1.f-(e.travelled-STEP_DISTANCE)/distance,0.f,1.f);
        const game::Vec2 position{before.x+dx*ratio,before.y+dy*ratio};
        emit(e,position,direction,surface);
        e.travelled-=STEP_DISTANCE;
    }
}
} // namespace footsteps
