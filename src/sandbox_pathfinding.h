#pragma once
#include "game_logic.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

// Bounded, allocation-free local A* navigation. Obstacle queries are supplied
// by the existing world collision rules, so closed doors, water, trees and
// slopes remain solid. A cached path avoids searching each frame.
namespace sandbox_path {
constexpr int SIDE=23;
constexpr int MID=SIDE/2;
constexpr int CELLS=SIDE*SIDE;
constexpr float STEP=32.f;
inline float distance2(game::Vec2 a,game::Vec2 b){
    const float x=a.x-b.x,y=a.y-b.y;return x*x+y*y;
}
inline game::Vec2 unit(game::Vec2 a){
    return game::normalized(a);
}
inline game::Vec2 cell(game::Vec2 origin,int x,int y){
    return {origin.x+float(x-MID)*STEP,origin.y+float(y-MID)*STEP};
}
// A* with an expansion ceiling; when the target is beyond the window or
// unreachable, return the best reachable frontier point instead of freezing.
// The planner never allows diagonal corner-cutting.
template<class Blocked,class Route>
bool plan(game::Vec2 start,game::Vec2 target,Blocked&& blocked,Route& out){
    std::array<float,CELLS> g{};
    std::array<int,CELLS> parent{};
    std::array<unsigned char,CELLS> state{}; // 0 unseen, 1 open, 2 closed
    g.fill(std::numeric_limits<float>::infinity());
    parent.fill(-1);
    constexpr int startId=MID*SIDE+MID;
    const float dx=std::clamp(target.x-start.x,-float(MID-1)*STEP,float(MID-1)*STEP);
    const float dy=std::clamp(target.y-start.y,-float(MID-1)*STEP,float(MID-1)*STEP);
    const int gx=std::clamp(MID+int(std::round(dx/STEP)),0,SIDE-1);
    const int gy=std::clamp(MID+int(std::round(dy/STEP)),0,SIDE-1);
    const int goalId=gy*SIDE+gx;
    auto h=[&](int id){
        const int x=id%SIDE-MID,y=id/SIDE-MID;
        return std::hypot(float(x-(gx-MID)),float(y-(gy-MID)));
    };
    g[startId]=0.f;state[startId]=1;
    int best=startId;
    float bestH=h(startId);
    // Keep budgets small: several enemies should not spike world rendering.
    for(int expanded=0;expanded<220;++expanded){
        int current=-1;
        float lowest=std::numeric_limits<float>::infinity();
        for(int i=0;i<CELLS;++i)if(state[i]==1){
            const float score=g[i]+h(i);
            if(score<lowest){lowest=score;current=i;}
        }
        if(current<0)break;
        if(h(current)<bestH-.001f){best=current;bestH=h(current);}
        if(current==goalId){best=current;break;}
        state[current]=2;
        const int x=current%SIDE,y=current/SIDE;
        static constexpr int dirs[8][2]={
            {1,0},{-1,0},{0,1},{0,-1},
            {1,1},{1,-1},{-1,1},{-1,-1}
        };
        for(const auto& d:dirs){
            const int nx=x+d[0],ny=y+d[1];
            if(nx<0||nx>=SIDE||ny<0||ny>=SIDE)continue;
            const int ni=ny*SIDE+nx;
            if(state[ni]==2)continue;
            const game::Vec2 a=cell(start,x,y),b=cell(start,nx,ny);
            if(blocked(a,b))continue;
            if(d[0] && d[1] &&
               (blocked(a,cell(start,x+d[0],y)) ||
                blocked(a,cell(start,x,y+d[1]))))continue;
            const float step=(d[0] && d[1])?1.41421356f:1.f;
            if(g[current]+step>=g[ni])continue;
            g[ni]=g[current]+step;
            parent[ni]=current;
            state[ni]=1;
        }
    }
    out.routeCount=0;out.routeIndex=0;
    if(best==startId)return false;
    std::array<int,CELLS> reverse{};
    int count=0;
    for(int id=best;id!=startId && id>=0 && count<CELLS;id=parent[id])
        reverse[count++]=id;
    if(count==0 || count>=CELLS)return false;
    // Keep the nearest waypoints; replan after progressing through this set.
    const int selected=std::min(count,int(out.route.size()));
    for(int i=0;i<selected;++i){
        const int id=reverse[count-1-i];
        out.route[i]=cell(start,id%SIDE,id/SIDE);
    }
    out.routeCount=selected;
    return true;
}
template<class Actor,class Blocked>
game::Vec2 steer(Actor& actor,game::Vec2 desiredDirection,
                 game::Vec2 target,float dt,Blocked&& blocked){
    actor.routeCooldown=std::max(0.f,actor.routeCooldown-dt);
    if(distance2(actor.routeTarget,target)>115.f*115.f){
        actor.routeCount=0;actor.routeIndex=0;actor.routeCooldown=0.f;
    }
    while(actor.routeIndex<actor.routeCount &&
          distance2(actor.pos,actor.route[actor.routeIndex])<17.f*17.f)
        ++actor.routeIndex;
    if(actor.routeIndex>=actor.routeCount){
        actor.routeCount=0;actor.routeIndex=0;
    }
    if(actor.routeCount>0){
        // Dynamic obstacle changes, like a gate closing, invalidate a route.
        const auto next=actor.route[actor.routeIndex];
        if(blocked(actor.pos,next)){
            actor.routeCount=0;actor.routeIndex=0;actor.routeCooldown=0.f;
        }else{
            return unit({next.x-actor.pos.x,next.y-actor.pos.y});
        }
    }
    if(actor.routeCooldown>0.f)return desiredDirection;
    actor.routeCooldown=.65f;
    actor.routeTarget=target;
    const auto ahead=game::Vec2{actor.pos.x+desiredDirection.x*85.f,
                                 actor.pos.y+desiredDirection.y*85.f};
    // A little lookahead prevents obvious collisions before they happen.
    bool obstructed=false;
    game::Vec2 previous=actor.pos;
    for(int i=1;i<=5;++i){
        const float f=float(i)/5.f;
        const game::Vec2 next{actor.pos.x+(ahead.x-actor.pos.x)*f,
                              actor.pos.y+(ahead.y-actor.pos.y)*f};
        if(blocked(previous,next)){obstructed=true;break;}
        previous=next;
    }
    if(!obstructed)return desiredDirection;
    if(plan(actor.pos,target,blocked,actor) && actor.routeCount>0){
        const auto next=actor.route[0];
        return unit({next.x-actor.pos.x,next.y-actor.pos.y});
    }
    return desiredDirection;
}
} // namespace sandbox_path
