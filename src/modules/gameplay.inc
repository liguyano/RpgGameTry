// gameplay.inc — implementation fragment; included inside main.cpp's anonymous namespace.
// Keep the relative include order when refactoring dependencies.
void reset(World& w){
    w=World{};
    w.hero.pos={480,470};
    // Bow is available in the first quick slot immediately for combat testing.
    w.quickSlots[0]=3;
    w.quickCount[0]=1;
    w.quickSlots[1]=2;
    w.quickCount[1]=1;
    showDialogue(w,"NARRATOR","ASHVALE. A QUIET MORNING.\nTHE FIRE IS WARM AND HOME IS SAFE.");
    /* The old encounter is saved until the story reaches the road. */
    w.enemies={
        {{345,271},3,0,0},{{625,277},3,0,1},{{717,427},3,0,2},
        {{305,430},3,0,3},{{787,365},3,0,4},{{140,345},3,0,5},
        {{580,560},3,0,6},{{806,545},3,0,7}
    };
    // Move any accidentally obstructed spawn to the central clearing.
    w.enemies.clear();
    for(size_t i=0;i<w.enemies.size();++i)
        if(blocked(w.enemies[i].pos,12))
            w.enemies[i].pos={345.f+static_cast<float>(i%4)*72.f,
                               335.f+static_cast<float>(i/4)*62.f};
}
void goVillage(World& w);
void goOutskirts(World& w);
void exitShop(World& w);
void enterHome(World& w);
void returnToVillage(World& w);
void enterSandbox(World& w);

void faceHeroToScreen(World& w,float screenX,float screenY){
    w.hero.mouseCursor={screenX,screenY};
    w.hero.mouseCursorKnown=true;
    w.hero.mouseAimActive=true;
    Vec2 heroScreen=w.hero.pos;
    if(w.scene==Scene::VILLAGE && w.largeVillage){
        const Vec2 camera=village::camera(w.hero.pos);
        heroScreen.x-=camera.x;heroScreen.y-=camera.y;
    }else if(w.scene==Scene::SANDBOX){
        // Sandbox camera follows the hero and keeps them at screen center.
        // Convert the hero's world position to that same screen-space origin
        // before comparing it with the mouse cursor.
        heroScreen.x=WIDTH/2.f;
        heroScreen.y=HEIGHT/2.f;
    }
    const Vec2 toward{screenX-heroScreen.x,screenY-heroScreen.y};
    if(game::distanceSquared({0.f,0.f},toward)>16.f)
        w.hero.facing=normalized(toward);
}
// Shared combat handler: each slime receives damage independently.
bool damageSandboxSlime(World& w,rpg::SlimeActor& slime,int amount){
    if(w.scene!=Scene::SANDBOX || !slime.alive() || amount<=0)return false;
    slime.takeDamage(amount);
    if(!slime.alive())++w.hero.kills;
    return true;
}
bool damageSandboxZombie(World& w,rpg::ZombieActor& zombie,int amount){
    if(w.scene!=Scene::SANDBOX || !zombie.alive() || amount<=0)return false;
    zombie.takeDamage(amount);
    if(!zombie.alive())++w.hero.kills;
    return true;
}
bool damageSandboxShooter(World& w,rpg::ZombieShooterActor& shooter,int amount){
    if(w.scene!=Scene::SANDBOX || !shooter.alive() || amount<=0)return false;
    shooter.takeDamage(amount);
    if(!shooter.alive())++w.hero.kills;
    return true;
}
// One common collision test for slime pathing, based on the current map.
bool sandboxSlimeWorldBlocked(World& w,Vec2 from,Vec2 p){
    // Never apply an invisible north-gate patrol rectangle here.
    // Monsters can explore the same open world as the player; only
    // physical scenery (walls, rivers, trees and cliffs) blocks movement.
    if(sandboxWallBlocked(w,p,17.f) ||
       sandboxTreeBlocked(w,p,17.f) ||
       sandboxHillBlocked(from,p,17.f) ||
       sandboxRiverNear(p.x,p.y,25.f))return true;
    if(sandboxVillageContains(p)){
        const Vec2 local=sandboxVillageLocal(p);
        for(const auto& shape:village::obstacles())
            if(village::inPolygon(local,shape,17.f))return true;
        if(village::fountainBlocked(local,17.f))return true;
    }
    return false;
}
// Experimental wooden-wall building: P toggles mode; left-click places
// one wall on a 32px outdoor grid, consuming one wood from inventory.
bool canPlaceWoodWall(World& w,int cellX,int cellY){
    if(w.scene!=Scene::SANDBOX)return false;
    constexpr float CELL=32.f;
    const Vec2 center{(float(cellX)+.5f)*CELL,
                      (float(cellY)+.5f)*CELL};
    if(w.builtWoodWalls.count(woodWallKey(cellX,cellY)))return false;
    // Village construction is allowed on unoccupied ground too.
    if(game::distanceSquared(center,w.hero.pos)>220.f*220.f)return false;
    // Don't trap the player in a newly created block.
    if(std::abs(center.x-w.hero.pos.x)<27.f &&
       std::abs(center.y-w.hero.pos.y)<27.f)return false;
    // Placement must ignore neighboring *built* walls: adjacent grid
    // cells are meant to connect seamlessly. Character movement still uses
    // sandboxWallBlocked(), which includes all constructed wall collisions.
    auto terrainBlocked=[&](Vec2 p,float radius){
        if(sandboxEnclosureBlocked(w,p,radius) ||
           sandboxTreeBlocked(w,p,radius) ||
           sandboxHillBlocked(center,p,radius) ||
           sandboxRiverNear(p.x,p.y,radius+5.f))return true;
        if(sandboxVillageContains(p)){
            const Vec2 local=sandboxVillageLocal(p);
            for(const auto& shape:village::obstacles())
                if(village::inPolygon(local,shape,radius))return true;
            if(village::fountainBlocked(local,radius))return true;
        }
        return false;
    };
    if(terrainBlocked(center,10.f))return false;
    // Sample inside the target cell, not across adjacent cells. This
    // avoids falsely marking a valid connecting wall placement as blocked.
    for(const Vec2 sample : {Vec2{-12.f,-12.f},Vec2{12.f,-12.f},
                             Vec2{-12.f,12.f},Vec2{12.f,12.f}}){
        if(terrainBlocked({center.x+sample.x,center.y+sample.y},3.f))
            return false;
    }
    for(const auto& e:w.slimes)
        if(e.alive() && std::abs(e.pos.x-center.x)<29.f &&
           std::abs(e.pos.y-center.y)<29.f)return false;
    for(const auto& e:w.zombies)
        if(e.alive() && std::abs(e.pos.x-center.x)<29.f &&
           std::abs(e.pos.y-center.y)<29.f)return false;
    for(const auto& e:w.shooters)
        if(e.alive() && std::abs(e.pos.x-center.x)<29.f &&
           std::abs(e.pos.y-center.y)<29.f)return false;
    return true;
}
int woodInBag(const World& w){
    return equipment::countItem(w.bag,w.bagCount,w.quickSlots,
                                w.quickCount,equipment::WOOD_ID);
}
int woodWallsAvailable(const World& w){
    return equipment::countItem(w.bag,w.bagCount,w.quickSlots,
                                w.quickCount,equipment::WOOD_WALL_ID);
}
bool placeWoodWall(World& w,Vec2 screen){
    if(w.scene!=Scene::SANDBOX || !w.buildingWoodWall)return false;
    const Vec2 camera{w.hero.pos.x-WIDTH*.5f,
                      w.hero.pos.y-HEIGHT*.5f};
    const int cellX=int(std::floor((screen.x+camera.x)/32.f));
    const int cellY=int(std::floor((screen.y+camera.y)/32.f));
    if(!canPlaceWoodWall(w,cellX,cellY)){
        w.sandboxActionMessage="CANNOT BUILD HERE";
        w.sandboxActionMessageTimer=1.6f;
        return false;
    }
    if(woodWallsAvailable(w)<=0){
        w.sandboxActionMessage="CRAFT A WOOD WALL IN BACKPACK";
        w.sandboxActionMessageTimer=1.8f;
        return false;
    }
    // Spend one crafted wall, not one raw piece of wood.
    bool spent=false;
    for(size_t i=0;i<16;i++){
        if(w.bag[i]!=equipment::WOOD_WALL_ID || w.bagCount[i]<=0)continue;
        if(--w.bagCount[i]==0)w.bag[i]=0;
        spent=true;break;
    }
    if(!spent)for(size_t i=0;i<w.quickSlots.size();i++){
        if(w.quickSlots[i]!=equipment::WOOD_WALL_ID || w.quickCount[i]<=0)continue;
        if(--w.quickCount[i]==0)w.quickSlots[i]=0;
        spent=true;break;
    }
    if(!spent)return false;
    w.builtWoodWalls.insert(woodWallKey(cellX,cellY));
    w.sandboxActionMessage="WOOD WALL BUILT";
    w.sandboxActionMessageTimer=1.4f;
    return true;
}
// Declared below after the terrain helper definitions.
void updateSandboxCamera(World& w);

// Unified damage reaction for any hostile attack. Successful damage applies
// the 0.2s i-frames, 0.1s action stun, a brief red flash and gentle knockback.
// Move only through valid scenery; an enemy never pushes the hero through walls.
bool damageHero(World& w,int rawDamage,Vec2 source){
    if(w.hero.hurtTimer>0.f || w.lost || w.won)return false;
    const int dealt=equipment::hitDamage(rawDamage,equipment::defense(w.equipped));
    w.hero.hp=game::damage(w.hero.hp,dealt);
    w.hero.hurtTimer=combat::HERO_INVULNERABILITY;
    w.hero.hitStunTimer=combat::HERO_HIT_STUN;
    w.hero.hurtFlashTimer=combat::HERO_HURT_FLASH;
    // Interrupted shots must not release a charged arrow after the hit.
    w.hero.bowCharging=false;
    w.hero.bowChargeTimer=0.f;
    w.hero.mouseAimActive=false;
    w.axeHoldActive=false;
    w.axeChargeTimer=0.f;
    w.hero.slashTimer=0.f;
    Vec2 dir=normalized({w.hero.pos.x-source.x,w.hero.pos.y-source.y});
    if(dir.x==0.f && dir.y==0.f)dir=normalized(w.hero.facing);
    for(int step=0;step<6;++step){
        const Vec2 next{w.hero.pos.x+dir.x*combat::HERO_KNOCKBACK/6.f,
                        w.hero.pos.y+dir.y*combat::HERO_KNOCKBACK/6.f};
        bool blocked=false;
        if(w.scene==Scene::SANDBOX)
            blocked=sandboxSlimeWorldBlocked(w,w.hero.pos,next);
        else if(w.scene==Scene::OUTSKIRTS)
            blocked=east_map::blocked(next);
        if(blocked)break;
        w.hero.pos=next;
    }
    if(w.scene==Scene::SANDBOX)updateSandboxCamera(w);
    if(w.hero.hp<=0)w.lost=true;
    return true;
}
bool beginAxeChop(World& w,float screenX,float screenY){
    if(w.hero.hitStunTimer>0.f)return false;
    if((w.scene!=Scene::SANDBOX && w.scene!=Scene::VILLAGE) ||
       w.quickSlots[size_t(w.quickSelected)]!=2)return false;
    const float camX=w.hero.pos.x-WIDTH/2.f,camY=w.hero.pos.y-HEIGHT/2.f;
    const Vec2 click{screenX+camX,screenY+camY};
    w.axeHoldActive=true;
    w.axeHitThisHold=false;
    w.axeHasTarget=false;
    w.axeChargeTimer=0.f;

    // Find the closest tree to the cursor, but tolerate imprecise clicks.
    // Only trees within a generous interaction radius of the hero are eligible.
    float best=1.0e30f;
    const int tileX=int(std::floor(click.x/float(SANDBOX_TILE)));
    const int tileY=int(std::floor(click.y/float(SANDBOX_TILE)));
    const int cellX=int(std::floor(double(tileX)/7.0));
    const int cellY=int(std::floor(double(tileY)/7.0));
    for(int cy=cellY-5;cy<=cellY+5;cy++)for(int cx=cellX-5;cx<=cellX+5;cx++){
        Vec2 base;
        if(!sandboxTreePosition(w,cx,cy,base)||sandboxTreeRemoved(w,cx,cy))continue;
        if(game::distanceSquared(w.hero.pos,base)>320.f*320.f)continue;
        // Compare against the visible tree canopy and trunk, not just its feet.
        const float dx=click.x-base.x;
        const float dy=click.y-(base.y-75.f);
        const float distance=dx*dx+dy*dy;
        if(distance>230.f*230.f)continue;
        if(distance<best){
            best=distance;
            w.axeTargetCellX=cx;
            w.axeTargetCellY=cy;
            w.axeHasTarget=true;
        }
    }
    if(w.axeHasTarget){
        Vec2 base;
        if(sandboxTreePosition(w,w.axeTargetCellX,w.axeTargetCellY,base))
            w.hero.facing=normalized({base.x-w.hero.pos.x,base.y-w.hero.pos.y});
    }else{
        faceHeroToScreen(w,screenX,screenY);
    }
    w.sandboxActionMessage.clear();
    w.sandboxActionMessageTimer=0.f;
    return true;
}
void releaseAxeChop(World& w){
    w.axeHoldActive=false;
    w.axeHitThisHold=false;
    w.axeHasTarget=false;
    w.axeChargeTimer=0.f;
}
void attack(World& w){
    // In the sandbox, the axe is controlled only by click-and-hold on a tree.
    // Never fall through to the generic sword slash (including Space key).
    if(w.quickSlots[size_t(w.quickSelected)]==2)return;
    if(!w.dialogue.empty() || w.inventoryOpen || w.shopMenu ||
       w.hero.hitStunTimer>0.f || w.won || w.lost)return;
    const int activeItem=w.quickSlots[size_t(w.quickSelected)];
    if(activeItem==3){
        if(!w.hero.bowCharging){
            w.hero.bowCharging=true;
            w.hero.bowChargeTimer=0.f;
        }
        return;
    }
    if(w.hero.slashTimer>0.f)return;
    w.hero.slashTimer=combat::SWING_DURATION;
    if(w.scene==Scene::SANDBOX){
        auto loadout=w.equipped;
        loadout[0]=(activeItem>0 && equipment::item(activeItem).slot==0)
            ?activeItem:0;
        const int dealt=equipment::hitDamage(
            equipment::attack(loadout),equipment::ENEMY_DEFENSE);
        for(auto& slime:w.slimes)
            if(slime.alive() &&
               combat::swordHits(w.hero.pos,w.hero.facing,slime.pos))
                damageSandboxSlime(w,slime,dealt);
        for(auto& zombie:w.zombies)
            if(zombie.alive() &&
               combat::swordHits(w.hero.pos,w.hero.facing,zombie.pos))
                damageSandboxZombie(w,zombie,dealt);
        for(auto& shooter:w.shooters)
            if(shooter.alive() &&
               combat::swordHits(w.hero.pos,w.hero.facing,shooter.pos))
                damageSandboxShooter(w,shooter,dealt);
        return;
    }
    if(w.scene!=Scene::OUTSKIRTS || w.story<9)return;
    for(auto& e:w.enemies){
        if(e.hp<=0 || !combat::swordHits(w.hero.pos,w.hero.facing,e.pos))continue;
        auto activeLoadout=w.equipped;
        activeLoadout[0]=(activeItem>0 && equipment::item(activeItem).slot==0)
            ?activeItem:0;
        const int dealt=equipment::hitDamage(equipment::attack(activeLoadout),
                                            equipment::ENEMY_DEFENSE);
        e.takeDamage(dealt);
        e.damageNumber=dealt;
        e.floatDamage=.58f;
        e.flash=.24f;
        e.stagger=combat::ENEMY_STAGGER;
        e.preparing=false;
        e.windup=0.f;
        e.attackTimer=std::max(e.attackTimer,.35f);
        const Vec2 push=combat::toward(w.hero.pos,e.pos);
        east_map::move(e.pos,{push.x*75.f,push.y*75.f},.26f,10.f);
        if(e.hp==0)++w.hero.kills;
    }
    if(w.hero.kills>=8)w.won=true;
}
void releaseAttack(World& w){
    if(!w.hero.bowCharging)return;
    // Releasing before the bow is fully drawn cancels the shot.
    const bool fullyDrawn=w.hero.bowChargeTimer>=BOW_FULL_CHARGE_TIME;
    w.hero.bowCharging=false;
    w.hero.bowChargeTimer=0.f;
    w.hero.mouseAimActive=false;
    if(!fullyDrawn)return;
    const Vec2 direction=normalized(w.hero.facing);
    ArrowProjectile arrow;
    arrow.pos={w.hero.pos.x+direction.x*28.f,
               w.hero.pos.y-22.f+direction.y*28.f};
    arrow.velocity={direction.x*500.f,
                    direction.y*500.f};
    arrow.life=1.9f;
    arrow.angle=std::atan2(direction.y,direction.x);
    auto loadout=w.equipped;
    loadout[0]=3;
    arrow.damage=equipment::hitDamage(equipment::attack(loadout),
                                      equipment::ENEMY_DEFENSE);
    w.arrows.push_back(arrow);
}
bool arrowBlockedByWorld(World& w,Vec2 p){
    constexpr float radius=2.5f;
    switch(w.scene){
        case Scene::HOME:
            // Match the walkable interior bounds used by the player controller.
            return p.x<88.f+radius || p.x>float(WIDTH-90)-radius ||
                   p.y<112.f+radius || p.y>float(HEIGHT-86)-radius;
        case Scene::VILLAGE:
            if(w.largeVillage)return village::blocked(p,radius);
            // The compact village scene has no polygon obstacle map; keep
            // projectiles inside the same playable viewport as the hero.
            return p.x<12.f+radius || p.x>float(WIDTH-12)-radius ||
                   p.y<12.f+radius || p.y>float(HEIGHT-12)-radius;
        case Scene::SHOP:
            return shop::collides(p,radius);
        case Scene::OUTSKIRTS:
            return east_map::blocked(p,radius);
        case Scene::SANDBOX: {
            // Use the same solid geometry as the player, with a smaller
            // projectile footprint. Open gates are automatically respected.
            if(sandboxWallBlocked(w,p,radius))return true;
            if(sandboxTreeBlocked(w,p,radius))return true;
            // The river is intentionally impassable for arrows in this
            // top-down game (no projectile height/ballistics model yet).
            const float riverHalf=sandboxRiverHalfWidth(p.y);
            if(p.x+radius>sandboxRiverCenter(p.y)-riverHalf &&
               p.x-radius<sandboxRiverCenter(p.y)+riverHalf)return true;
            // Only visible objects block village arrows. Never use the
            // removed legacy background's river/cliff terrain polygons.
            if(sandboxVillageContains(p)){
                const Vec2 local=sandboxVillageLocal(p);
                for(const auto& obstacle:village::obstacles())
                    if(village::inPolygon(local,obstacle,radius))return true;
                if(village::fountainBlocked(local,radius))return true;
            }
            return false;
        }
    }
    return true;
}
// Only tree trunks and closed wooden gate panels keep arrows embedded.
// Stone walls, houses, the fountain and river still destroy them on impact.
bool arrowWoodImpact(World& w,Vec2 p,bool& isDoor){
    isDoor=false;
    if(w.scene!=Scene::SANDBOX)return false;
    constexpr float arrowRadius=2.5f;
    if(sandboxTreeBlocked(w,p,arrowRadius))return true;
    if(sandboxVillageContains(p)){
        const Vec2 local=sandboxVillageLocal(p);
        const auto& obstacles=village::obstacles();
        // Village trees are the last six entries of the shared prop map.
        for(size_t i=6;i<obstacles.size();++i)
            if(village::inPolygon(local,obstacles[i],arrowRadius))return true;
    }
    if(!sandboxHorizontalGateOpen(w) &&
       std::abs(p.x-GATE_X)<H_GATE_WIDTH*.5f &&
       std::abs(p.y-WALL_TOP)<12.f){
        isDoor=true;return true;
    }
    if(!sandboxVerticalGateOpen(w) &&
       std::abs(p.y-GATE_Y)<V_GATE_HEIGHT*.5f &&
       std::abs(p.x-WALL_RIGHT)<12.f){
        isDoor=true;return true;
    }
    return false;
}
void updateArrows(World& w,float dt){
    for(auto it=w.arrows.begin();it!=w.arrows.end();){
        it->life-=dt;
        bool remove=it->life<=0.f;
        if(it->embedded){
            // A door swings open / disappears: attached arrows are removed
            // instead of hovering in an empty doorway.
            if(it->embeddedInDoor && w.scene==Scene::SANDBOX &&
               ((std::abs(it->pos.y-WALL_TOP)<12.f && sandboxHorizontalGateOpen(w)) ||
                (std::abs(it->pos.x-WALL_RIGHT)<12.f && sandboxVerticalGateOpen(w))))
                remove=true;
            if(remove)it=w.arrows.erase(it);
            else ++it;
            continue;
        }
        bool hitEnemy=false;
        // Sub-step the projectile path so a fast arrow cannot tunnel through
        // thin walls, furniture, rocks, or an enemy between rendered frames.
        const float travel=std::sqrt(it->velocity.x*it->velocity.x+
                                     it->velocity.y*it->velocity.y)*dt;
        const int steps=std::max(1,int(std::ceil(travel/3.f)));
        const float stepDt=dt/float(steps);
        for(int step=0;step<steps && !remove;step++){
            const Vec2 next{it->pos.x+it->velocity.x*stepDt,
                            it->pos.y+it->velocity.y*stepDt};
            // Arrows also collide with a cliff edge, unless they travel
            // along the same accessible slope as the player.
            if((w.scene==Scene::SANDBOX &&
                sandboxHillBlocked(it->pos,next,2.5f)) ||
               arrowBlockedByWorld(w,next)){
                bool inDoor=false;
                if(arrowWoodImpact(w,next,inDoor)){
                    // Stop at the impact point, facing in the arrival direction.
                    // Retain the sprite for 2.8s, fading over the final 1.2s.
                    const float speed=std::sqrt(it->velocity.x*it->velocity.x+
                                                it->velocity.y*it->velocity.y);
                    const float ux=speed>0.f?it->velocity.x/speed:0.f;
                    const float uy=speed>0.f?it->velocity.y/speed:0.f;
                    it->pos={next.x-ux*4.f,next.y-uy*4.f};
                    it->velocity={0.f,0.f};
                    it->embedded=true;
                    it->embeddedInDoor=inDoor;
                    it->life=2.8f;
                }else remove=true;
                break;
            }
            it->pos=next;
            if(w.scene==Scene::SANDBOX){
                for(auto& slime:w.slimes){
                    if(!slime.alive() ||
                       game::distanceSquared(it->pos,slime.pos)>=20.f*20.f)
                        continue;
                    damageSandboxSlime(w,slime,it->damage);
                    hitEnemy=true;
                    remove=true;
                    break;
                }
                if(!remove)for(auto& zombie:w.zombies){
                    if(!zombie.alive() ||
                       game::distanceSquared(it->pos,zombie.pos)>=25.f*25.f)
                        continue;
                    damageSandboxZombie(w,zombie,it->damage);
                    hitEnemy=true;remove=true;break;
                }
                if(!remove)for(auto& shooter:w.shooters){
                    if(!shooter.alive() ||
                       game::distanceSquared(it->pos,shooter.pos)>=25.f*25.f)
                        continue;
                    damageSandboxShooter(w,shooter,it->damage);
                    hitEnemy=true;remove=true;break;
                }
                if(remove)break;
            }
            if(w.scene==Scene::OUTSKIRTS){
                for(auto& enemy:w.enemies){
                    if(enemy.hp<=0 ||
                       game::distanceSquared(it->pos,enemy.pos)>24.f*24.f)continue;
                    enemy.takeDamage(it->damage);
                    enemy.damageNumber=it->damage;
                    enemy.floatDamage=.58f;
                    enemy.flash=.24f;
                    enemy.stagger=combat::ENEMY_STAGGER;
                    enemy.preparing=false;
                    enemy.windup=0.f;
                    enemy.attackTimer=std::max(enemy.attackTimer,.35f);
                    if(enemy.hp==0)++w.hero.kills;
                    hitEnemy=true;
                    remove=true;
                    break;
                }
            }
        }
        if(remove || hitEnemy)it=w.arrows.erase(it);
        else ++it;
    }
    if(w.hero.kills>=8 && w.scene==Scene::OUTSKIRTS && !w.enemies.empty())w.won=true;
}
SandboxChunk& ensureSandboxChunk(World& w,int cx,int cy){
    ChunkCoord key{cx,cy};
    auto it=w.sandboxChunks.find(key);
    if(it!=w.sandboxChunks.end())return it->second;
    SandboxChunk chunk;
    auto smooth01=[](float t){return t*t*(3.f-2.f*t);};
    auto valueNoise=[&](float fx,float fy)->float{
        const int ix=int(std::floor(fx)),iy=int(std::floor(fy));
        const float tx=smooth01(fx-float(ix)),ty=smooth01(fy-float(iy));
        auto sample=[&](int x,int y){
            return float(sandboxNoise(x,y,w.sandboxSeed^0xA53U))/float(0xffffffffU);
        };
        const float a=sample(ix,iy),b=sample(ix+1,iy);
        const float c=sample(ix,iy+1),d=sample(ix+1,iy+1);
        const float top=a+(b-a)*tx,bot=c+(d-c)*tx;
        return top+(bot-top)*ty;
    };
    auto terrainField=[&](int wx,int wy)->float{
        // Domain warping bends the large-scale terrain contours before
        // evaluating the material field. Offsets are sampled in world space,
        // so neighbouring chunks produce exactly matching border values.
        const float x=float(wx),y=float(wy);
        // Stronger, multi-frequency domain warp. The previous +/-2.2 tile
        // displacement was too subtle at a 16px grid, so this test allows
        // contours to drift by up to roughly 4.5 tiles in both axes.
        const float warpX=valueNoise(x/7.5f+47.f,y/7.5f-29.f)-.5f;
        const float warpY=valueNoise(x/7.5f-61.f,y/7.5f+37.f)-.5f;
        const float warpedX=x+warpX*9.f;
        const float warpedY=y+warpY*9.f;
        // Stronger medium/fine components create visible bays, lobes and
        // smaller edge scallops instead of broad, almost-rectangular blobs.
        const float broad=valueNoise(warpedX/17.f,warpedY/17.f);
        const float detail=valueNoise(warpedX/6.5f+31.f,warpedY/6.5f-17.f);
        const float fine=valueNoise(warpedX/3.0f-13.f,warpedY/3.0f+23.f);
        return broad*.55f+detail*.31f+fine*.14f;
    };
    auto rawTerrain=[&](int wx,int wy)->uint8_t{
        const float v=terrainField(wx,wy);
        if(v<.105f)return 2;       // sand
        if(v<.31f)return 1;        // dirt
        return 0;                  // grass
    };
    for(int y=0;y<SANDBOX_CHUNK_TILES;y++)for(int x=0;x<SANDBOX_CHUNK_TILES;x++){
        const int wx=cx*SANDBOX_CHUNK_TILES+x,wy=cy*SANDBOX_CHUNK_TILES+y;
        // Majority filtering rounds jagged one-cell noise without creating
        // visible straight chunk seams; neighbours use world coordinates.
        int votes[3]={0,0,0};
        for(int oy=-1;oy<=1;oy++)for(int ox=-1;ox<=1;ox++){
            const uint8_t t=rawTerrain(wx+ox,wy+oy);
            votes[t]+=(ox==0&&oy==0)?2:1;
        }
        uint8_t tile=0;
        if(votes[1]>votes[tile])tile=1;
        if(votes[2]>votes[tile])tile=2;
        chunk.tiles[size_t(y*SANDBOX_CHUNK_TILES+x)]=tile;
    }
    return w.sandboxChunks.emplace(key,std::move(chunk)).first->second;
}
uint8_t sandboxTileAt(World& w,int tx,int ty){
    const int cx=int(std::floor(double(tx)/SANDBOX_CHUNK_TILES));
    const int cy=int(std::floor(double(ty)/SANDBOX_CHUNK_TILES));
    const int lx=tx-cx*SANDBOX_CHUNK_TILES,ly=ty-cy*SANDBOX_CHUNK_TILES;
    return ensureSandboxChunk(w,cx,cy).tiles[size_t(ly*SANDBOX_CHUNK_TILES+lx)];
}
void updateSandboxCamera(World& w){
    w.sandboxCamera={w.hero.pos.x-WIDTH/2.f,w.hero.pos.y-HEIGHT/2.f};
}
// Terrain chunks are deterministic and cheap to recreate. Drop distant
// 1024px gameplay chunks periodically so long exploration does not retain
// the entire world's soil/sand/grass classification in RAM. Tree/chop state
// and dropped wood are stored separately and are never discarded here.
void pruneSandboxTerrainData(World& w){
    constexpr size_t MAX_DATA_CHUNKS=96;
    if(w.sandboxChunks.size()<=MAX_DATA_CHUNKS)return;
    const int centerX=int(std::floor(double(w.hero.pos.x)/SANDBOX_CHUNK_SIZE));
    const int centerY=int(std::floor(double(w.hero.pos.y)/SANDBOX_CHUNK_SIZE));
    // Prefer removing the farthest chunks, but never the immediate view.
    while(w.sandboxChunks.size()>MAX_DATA_CHUNKS){
        auto victim=w.sandboxChunks.end();
        int farthest=3;
        for(auto it=w.sandboxChunks.begin();it!=w.sandboxChunks.end();++it){
            const int dx=std::abs(it->first.x-centerX);
            const int dy=std::abs(it->first.y-centerY);
            const int distance=std::max(dx,dy);
            if(distance>farthest){farthest=distance;victim=it;}
        }
        if(victim==w.sandboxChunks.end())break;
        w.sandboxChunks.erase(victim);
    }
}

// Pick a free off-player position using bounded deterministic candidates.
// Each attempt uses actual tree/river/wall/village collision, not a random
// unchecked position. No global scans or extra objects are allocated.
bool sandboxSpawnPosition(World& w,Vec2& out){
    const unsigned serial=++w.spawnSerial;
    const uint32_t seed=sandboxNoise(int(std::floor(w.hero.pos.x/32.f))+int(serial)*17,
                                      int(std::floor(w.hero.pos.y/32.f))-int(serial)*13,
                                      w.sandboxSeed^0xA117U);
    for(int attempt=0;attempt<28;++attempt){
        const float radians=6.28318530718f*
            float((seed+uint32_t(attempt)*2654435761U)%65536U)/65536.f;
        const float distance=235.f+float(((seed>>9)+uint32_t(attempt)*97U)%165U);
        const Vec2 pos{w.hero.pos.x+std::cos(radians)*distance,
                       w.hero.pos.y+std::sin(radians)*distance};
        if(sandboxSlimeWorldBlocked(w,pos,pos))continue;
        // The whole walled village (including roads and empty ground) plus
        // a safety buffer is a no-spawn zone for every enemy type.
        if(sandboxVillageContains(pos,100.f))continue;
        bool occupied=false;
        for(const auto& e:w.slimes)
            if(e.alive() && game::distanceSquared(e.pos,pos)<65.f*65.f)
                occupied=true;
        for(const auto& e:w.zombies)
            if(e.alive() && game::distanceSquared(e.pos,pos)<65.f*65.f)
                occupied=true;
        for(const auto& e:w.shooters)
            if(e.alive() && game::distanceSquared(e.pos,pos)<65.f*65.f)
                occupied=true;
        if(occupied)continue;
        out=pos;
        return true;
    }
    return false;
}
bool spawnOutdoorSlime(World& w){
    Vec2 pos{};
    if(!sandboxSpawnPosition(w,pos))return false;
    rpg::SlimeActor slime;
    slime.pos=pos;
    slime.direction=int(w.spawnSerial%8U);
    slime.animationTime=float(w.spawnSerial%7U)*.11f;
    w.slimes.push_back(slime);
    return true;
}
void updateSandboxSlime(World& w,float dt){
    if(w.scene!=Scene::SANDBOX)return;
    static constexpr Vec2 headings[8]={
        {0.f,-1.f},{.7071068f,-.7071068f},{1.f,0.f},
        {.7071068f,.7071068f},{0.f,1.f},
        {-.7071068f,.7071068f},{-1.f,0.f},
        {-.7071068f,-.7071068f}
    };
    for(size_t index=0;index<w.slimes.size();++index){
        auto& slime=w.slimes[index];
        if(!slime.alive())continue;
        slime.animationTime+=dt;
        slime.attackCooldown=std::max(0.f,slime.attackCooldown-dt);
        slime.hurtFlash=std::max(0.f,slime.hurtFlash-dt);
        slime.damageFloat=std::max(0.f,slime.damageFloat-dt);
        slime.stagger=std::max(0.f,slime.stagger-dt);
        slime.contactDamageTimer=std::max(0.f,slime.contactDamageTimer-dt);
        const float distance=std::sqrt(game::distanceSquared(slime.pos,w.hero.pos));
        const bool alert=distance<520.f;
        const Vec2 toward=combat::toward(slime.pos,w.hero.pos);
        if(slime.stagger>0.f){
            slime.hopHeight=0.f;
            continue;
        }
        // A slime physically overlaps the hero, then stomps repeatedly.
        // The jump is visual only; horizontal movement still obeys walls,
        // trees, river banks, cliffs and village prop collision.
        if(distance<38.f){
            // First contact inflicts damage without forcing a wind-up stop.
            if(!slime.attacking){
                slime.attacking=true;
                slime.bounceTime=0.f;
                damageHero(w,7,slime.pos);
                slime.contactDamageTimer=.55f;
            }
            slime.bounceTime+=dt;
            constexpr float JUMP_PERIOD=.64f;
            const float phase=std::fmod(slime.bounceTime,JUMP_PERIOD)/JUMP_PERIOD;
            slime.hopHeight=std::sin(phase*3.14159265f)*26.f;
            // Damage at each landing, not every frame of overlap.
            if(phase>.75f && slime.contactDamageTimer<=0.f &&
               w.hero.hurtTimer<=0.f){
                damageHero(w,7,slime.pos);
                slime.contactDamageTimer=JUMP_PERIOD;
            }
            // Do not stop horizontal movement while stomping:
            // the first collision hits and the slime keeps bouncing through
            // the player instead of freezing in place.
        }else{
            slime.attacking=false;
            slime.bounceTime=0.f;
            slime.hopHeight=0.f;
        }
        Vec2 direction{};
        if(alert){
            // Staggered surround: each slime selects an individual approach
            // arc while a touching slime can still press onto the player.
            direction=sandbox_ai::heading(w.slimes,index,w.hero.pos,
                                           42.f,35.f,58.f,-.35f);
        }else{
            slime.directionTime+=dt;
            while(slime.directionTime>=.95f){
                slime.directionTime-=.95f;
                slime.direction=(slime.direction+1)%8;
            }
            direction=headings[slime.direction];
        }
        if(direction.x==0.f && direction.y==0.f)continue;
        if(alert){
            // Route to the individual's flank slot, not the same hero pixel.
            // A* is triggered only when an approaching obstacle is detected.
            const Vec2 target=distance<58.f?w.hero.pos:
                sandbox_ai::approachSlot(w.hero.pos,index,w.slimes.size(),
                                         42.f,-.35f);
            direction=sandbox_path::steer(slime,direction,target,dt,
                [&](Vec2 from,Vec2 next){
                    return sandboxSlimeWorldBlocked(w,from,next);
                });
        }else{
            slime.routeCount=0;slime.routeIndex=0;
        }
        const float speed=alert?77.f:39.f;
        auto tryMove=[&](Vec2 heading){
            if(heading.x==0.f && heading.y==0.f)return false;
            const Vec2 next{slime.pos.x+heading.x*speed*dt,
                            slime.pos.y+heading.y*speed*dt};
            if(sandboxSlimeWorldBlocked(w,slime.pos,next))return false;
            // Separation is handled by a soft steering force. A rigid
            // neighbor collision check created a permanent traffic jam
            // when several slimes tried to pass around a tree.
            // Physical scenery is still solid; allies may slide past.
            slime.pos=next;
            return true;
        };
        if(!tryMove(direction)){
            // A corner or tree may block the straight line; attempt
            // both axis slides and gentle perpendicular detours.
            const Vec2 side{-direction.y,direction.x};
            if(!tryMove({direction.x,0.f}) &&
               !tryMove({0.f,direction.y}) &&
               !tryMove(normalized({direction.x+side.x*.7f,
                                    direction.y+side.y*.7f})))
                tryMove(normalized({direction.x-side.x*.7f,
                                    direction.y-side.y*.7f}));
        }
        const float angle=std::atan2(direction.y,direction.x);
        slime.direction=(int(std::lround((angle+1.5707963f)/
                           .78539816f))+8)%8;
    }
}
// Zombies appear at night, one at a time, instead of a large entrance pack.
bool spawnOutdoorZombie(World& w){
    Vec2 pos{};
    if(!sandboxSpawnPosition(w,pos))return false;
    rpg::ZombieActor zombie;
    zombie.pos=pos;
    w.zombies.push_back(zombie);
    return true;
}
void updateSandboxZombies(World& w,float dt){
    if(w.scene!=Scene::SANDBOX)return;
    for(size_t index=0;index<w.zombies.size();++index){
        auto& zombie=w.zombies[index];
        if(!zombie.alive())continue;
        zombie.animationTime+=dt;
        zombie.attackCooldown=std::max(0.f,zombie.attackCooldown-dt);
        zombie.hurtFlash=std::max(0.f,zombie.hurtFlash-dt);
        zombie.damageFloat=std::max(0.f,zombie.damageFloat-dt);
        zombie.stagger=std::max(0.f,zombie.stagger-dt);
        if(zombie.stagger>0.f)continue;
        const Vec2 toward=combat::toward(zombie.pos,w.hero.pos);
        const float distance=std::sqrt(game::distanceSquared(zombie.pos,w.hero.pos));
        if(distance<42.f && zombie.attackCooldown<=0.f &&
           w.hero.hurtTimer<=0.f &&
           !sandboxWallBlocked(w,{(zombie.pos.x+w.hero.pos.x)*.5f,
                                  (zombie.pos.y+w.hero.pos.y)*.5f},5.f)){
            damageHero(w,11,zombie.pos);
            zombie.attackCooldown=1.35f;
        }
        if(distance>520.f || distance<30.f)continue;
        // Zombies hold wider left/right approach slots than slimes.
        // They still turn their sprite to face the actual travel direction.
        const Vec2 preferred=sandbox_ai::heading(w.zombies,index,w.hero.pos,
                                                  58.f,50.f,63.f,1.10f);
        if(sandbox_ai::length(preferred)<.01f)continue;
        const Vec2 target=distance<63.f?w.hero.pos:
            sandbox_ai::approachSlot(w.hero.pos,index,w.zombies.size(),
                                     58.f,1.10f);
        const Vec2 navigated=sandbox_path::steer(zombie,preferred,target,dt,
            [&](Vec2 from,Vec2 next){
                return sandboxSlimeWorldBlocked(w,from,next);
            });
        zombie.facing=navigated;
        const float speed=48.f;
        auto advance=[&](Vec2 dir){
            if(dir.x==0.f && dir.y==0.f)return false;
            const Vec2 next{zombie.pos.x+dir.x*speed*dt,
                            zombie.pos.y+dir.y*speed*dt};
            if(sandboxSlimeWorldBlocked(w,zombie.pos,next))return false;
            zombie.pos=next;return true;
        };
        if(!advance(navigated)){
            const Vec2 side{-navigated.y,navigated.x};
            if(!advance({navigated.x,0.f}) &&
               !advance({0.f,navigated.y}) &&
               !advance(normalized({navigated.x+side.x*.75f,
                                    navigated.y+side.y*.75f})))
                advance(normalized({navigated.x-side.x*.75f,
                                    navigated.y-side.y*.75f}));
        }
    }
}
// Ranged undead share night spawning but keep independent archer AI.
bool spawnOutdoorShooter(World& w){
    Vec2 pos{};
    if(!sandboxSpawnPosition(w,pos))return false;
    rpg::ZombieShooterActor shooter;
    shooter.pos=pos;
    w.shooters.push_back(shooter);
    return true;
}
void resetOutdoorEncounters(World& w){
    w.slimes.clear();
    w.zombies.clear();
    w.shooters.clear();
    w.enemyArrows.clear();
    w.spawnInitialized=false;
    w.spawnSerial=0;
    w.spawnTimer=0.f;
}
void updateOutdoorSpawns(World& w){
    if(w.scene!=Scene::SANDBOX)return;
    // Town is a safe encounter zone: while the hero is in or next to
    // the village walls, do not start new encounters, day or night.
    // Delay the next attempt instead of accumulating missed spawns.
    if(sandboxVillageContains(w.hero.pos,85.f)){
        w.spawnTimer=std::max(w.spawnTimer,w.time+20.f);
        return;
    }
    const bool night=day_night::isNight(w.time);
    if(!w.spawnInitialized || night!=w.spawnNight){
        w.spawnInitialized=true;
        w.spawnNight=night;
        // Do not leave undead active in daylight or daytime slimes at night.
        // Clearing hostile projectiles also prevents lingering arrows at dawn.
        if(night){
            w.slimes.clear();
            spawnOutdoorZombie(w);
            spawnOutdoorShooter(w);
        }else{
            w.zombies.clear();
            w.shooters.clear();
            w.enemyArrows.clear();
            spawnOutdoorSlime(w);
        }
        w.spawnTimer=w.time+(night?38.f:52.f);
        return;
    }
    if(w.time<w.spawnTimer)return;
    // Remove defeated enemies only at spawn checks, not on every frame.
    // Prevent long play sessions from growing the actor vectors indefinitely.
    auto discardDead=[](auto& group){
        group.erase(std::remove_if(group.begin(),group.end(),
                                  [](const auto& monster){return !monster.alive();}),
                    group.end());
    };
    discardDead(w.slimes);
    discardDead(w.zombies);
    discardDead(w.shooters);
    // Hash-based variation makes arrivals occasional rather than synchronized.
    const uint32_t roll=sandboxNoise(int(w.time/10.f),
                                      int(w.spawnSerial),w.sandboxSeed^0xDADAU);
    w.spawnTimer=w.time+(night?35.f:48.f)+float(roll%24U);
    auto alive=[](const auto& group){
        int count=0;
        for(const auto& monster:group)if(monster.alive())++count;
        return count;
    };
    if(night){
        // Up to three melee and two ranged zombies; alternate arrival types.
        if((roll&1U)==0U){
            if(alive(w.zombies)<3)spawnOutdoorZombie(w);
            else if(alive(w.shooters)<2)spawnOutdoorShooter(w);
        }else{
            if(alive(w.shooters)<2)spawnOutdoorShooter(w);
            else if(alive(w.zombies)<3)spawnOutdoorZombie(w);
        }
    }else if(alive(w.slimes)<2){
        spawnOutdoorSlime(w);
    }
}
// Test the entire sightline before beginning to draw the bow.
// Arrows will also perform this test during flight if anything changes.
bool sandboxShooterClearShot(World& w,Vec2 origin,Vec2 target){
    const Vec2 delta{target.x-origin.x,target.y-origin.y};
    const float distance=std::sqrt(delta.x*delta.x+delta.y*delta.y);
    const int steps=std::max(1,int(std::ceil(distance/12.f)));
    for(int i=1;i<steps;i++){
        const float t=float(i)/float(steps);
        const Vec2 p{origin.x+delta.x*t,origin.y+delta.y*t};
        if(arrowBlockedByWorld(w,p) ||
           sandboxHillBlocked(origin,p,2.5f))return false;
    }
    return true;
}
void updateSandboxShooters(World& w,float dt){
    if(w.scene!=Scene::SANDBOX)return;
    // Shared timing keeps shooter animation and firing in sync.
    for(size_t i=0;i<w.shooters.size();++i){
        auto& shooter=w.shooters[i];
        if(!shooter.alive())continue;
        shooter.cooldown=std::max(0.f,shooter.cooldown-dt);
        shooter.hurtFlash=std::max(0.f,shooter.hurtFlash-dt);
        shooter.damageFloat=std::max(0.f,shooter.damageFloat-dt);
        shooter.stagger=std::max(0.f,shooter.stagger-dt);
        const Vec2 toward=combat::toward(shooter.pos,w.hero.pos);
        const float distance=std::sqrt(game::distanceSquared(shooter.pos,w.hero.pos));
        shooter.moving=false;
        if(shooter.stagger>0.f){shooter.aiming=false;shooter.drawTime=0.f;continue;}
        if(distance>550.f){
            shooter.aiming=false;shooter.drawTime=0.f;continue;
        }
        // Face the target while preparing the arrow.
        if(distance>1.f)shooter.facing=toward;
        const bool inRange=distance>=120.f && distance<=315.f;
        const bool clear=inRange && sandboxShooterClearShot(w,shooter.pos,w.hero.pos);
        if(shooter.aiming){
            if(!clear){
                shooter.aiming=false;
                shooter.drawTime=0.f;
                continue;
            }
            shooter.drawTime=std::min(ZOMBIE_SHOOTER_FIRE_TIME,shooter.drawTime+dt);
            if(shooter.drawTime>=ZOMBIE_SHOOTER_FIRE_TIME){
                const Vec2 arrowDirection=combat::toward(shooter.pos,w.hero.pos);
                ArrowProjectile arrow;
                arrow.pos={shooter.pos.x+arrowDirection.x*24.f,
                           shooter.pos.y+arrowDirection.y*24.f};
                arrow.velocity={arrowDirection.x*310.f,arrowDirection.y*310.f};
                arrow.life=1.75f;
                arrow.angle=std::atan2(arrowDirection.y,arrowDirection.x);
                arrow.damage=9;
                w.enemyArrows.push_back(arrow);
                shooter.aiming=false;
                shooter.drawTime=0.f;
                shooter.cooldown=1.35f;
            }
            continue;
        }
        if(clear && shooter.cooldown<=0.f){
            shooter.aiming=true;
            shooter.drawTime=0.f;
            continue;
        }
        // Keep some range. Retreat if approached; otherwise advance only
        // until there is an unobstructed firing position.
        Vec2 movement{};
        if(distance<135.f)movement={-toward.x,-toward.y};
        else if(distance>295.f || (!clear && shooter.cooldown<=0.f)){
            const Vec2 slot=sandbox_ai::approachSlot(w.hero.pos,i,w.shooters.size(),
                                                     215.f,.65f);
            movement=normalized({slot.x-shooter.pos.x,slot.y-shooter.pos.y});
        }
        if((movement.x==0.f && movement.y==0.f) || (clear && distance>=135.f)){
            shooter.routeCount=0;shooter.routeIndex=0;
            continue;
        }
        const Vec2 target=distance<135.f?
            Vec2{shooter.pos.x+movement.x*190.f,shooter.pos.y+movement.y*190.f}:
            sandbox_ai::approachSlot(w.hero.pos,i,w.shooters.size(),215.f,.65f);
        movement=sandbox_path::steer(shooter,movement,target,dt,
            [&](Vec2 from,Vec2 next){
                return sandboxSlimeWorldBlocked(w,from,next);
            });
        const float speed=46.f;
        auto advance=[&](Vec2 dir){
            if(dir.x==0.f && dir.y==0.f)return false;
            const Vec2 next{shooter.pos.x+dir.x*speed*dt,
                            shooter.pos.y+dir.y*speed*dt};
            if(sandboxSlimeWorldBlocked(w,shooter.pos,next))return false;
            shooter.pos=next;shooter.moving=true;return true;
        };
        if(!advance(movement)){
            const Vec2 side{-movement.y,movement.x};
            if(!advance({movement.x,0.f}) && !advance({0.f,movement.y}) &&
               !advance(normalized({movement.x+side.x*.8f,movement.y+side.y*.8f})))
                advance(normalized({movement.x-side.x*.8f,movement.y-side.y*.8f}));
        }
        if(shooter.moving)shooter.animationTime+=dt;
    }
}
void updateEnemyArrows(World& w,float dt){
    if(w.scene!=Scene::SANDBOX){w.enemyArrows.clear();return;}
    for(auto it=w.enemyArrows.begin();it!=w.enemyArrows.end();){
        it->life-=dt;
        bool remove=it->life<=0.f;
        if(!remove){
            const float speed=std::sqrt(it->velocity.x*it->velocity.x+
                                        it->velocity.y*it->velocity.y);
            const int steps=std::max(1,int(std::ceil(speed*dt/4.f)));
            for(int step=0;step<steps && !remove;++step){
                const Vec2 next{it->pos.x+it->velocity.x*dt/float(steps),
                                it->pos.y+it->velocity.y*dt/float(steps)};
                if(arrowBlockedByWorld(w,next) ||
                   sandboxHillBlocked(it->pos,next,2.5f)){
                    remove=true;break;
                }
                it->pos=next;
                if(game::distanceSquared(it->pos,w.hero.pos)<16.f*16.f){
                    damageHero(w,it->damage,it->pos);
                    remove=true;break;
                }
            }
        }
        if(remove)it=w.enemyArrows.erase(it);
        else ++it;
    }
}
void update(World& w,const bool* keys,float dt){
    if(w.won||w.lost) return;
    w.time+=dt;
    updateOutdoorSpawns(w);
    updateSandboxSlime(w,dt);
    updateSandboxZombies(w,dt);
    updateSandboxShooters(w,dt);
    updateEnemyArrows(w,dt);
    // Cap stale gameplay terrain without doing a map scan every frame.
    // A scene reset leaves all persistent tree and drop state untouched.
    if(w.scene==Scene::SANDBOX){
        static unsigned terrainPruneTicker=0;
        if(++terrainPruneTicker>=120U){
            terrainPruneTicker=0;
            pruneSandboxTerrainData(w);
        }
    }
    // Never shut a timed gate on the hero while crossing its opening.
    if(w.scene==Scene::SANDBOX){
        const Vec2 p=w.hero.pos;
        if(w.horizontalGateUntil>w.time-.2f &&
           std::abs(p.x-GATE_X)<H_GATE_WIDTH*.5f+8.f &&
           std::abs(p.y-WALL_TOP)<20.f)
            w.horizontalGateUntil=std::max(w.horizontalGateUntil,w.time+1.f);
        if(w.verticalGateUntil>w.time-.2f &&
           std::abs(p.y-GATE_Y)<V_GATE_HEIGHT*.5f+8.f &&
           std::abs(p.x-WALL_RIGHT)<20.f)
            w.verticalGateUntil=std::max(w.verticalGateUntil,w.time+1.f);
    }
    for(auto& entry:w.sandboxTreeStates)
        entry.second.shakeTimer=std::max(0.f,entry.second.shakeTimer-dt);
    w.axeSwingTimer=std::max(0.f,w.axeSwingTimer-dt);
    w.sandboxActionMessageTimer=std::max(0.f,w.sandboxActionMessageTimer-dt);
    if(w.axeHoldActive && !w.axeHitThisHold &&
       (w.scene==Scene::SANDBOX || w.scene==Scene::VILLAGE)){
        w.axeChargeTimer=std::min(2.f,w.axeChargeTimer+dt);
        if(w.axeChargeTimer>=2.f){
            // One fully charged swing can damage one tree, but swinging itself
            // never requires a tree target.
            w.axeHitThisHold=true;
            bool landed=false;
            // A fully charged axe swing also hurts a slime in its forward arc.
            if(w.scene==Scene::SANDBOX){
                auto loadout=w.equipped;
                loadout[0]=2;
                const int dealt=equipment::hitDamage(
                    equipment::attack(loadout),equipment::ENEMY_DEFENSE);
                for(auto& slime:w.slimes)
                    if(slime.alive() &&
                       game::distanceSquared(w.hero.pos,slime.pos)<75.f*75.f &&
                       combat::swordHits(w.hero.pos,w.hero.facing,slime.pos))
                        landed=damageSandboxSlime(w,slime,dealt) || landed;
                for(auto& zombie:w.zombies)
                    if(zombie.alive() &&
                       game::distanceSquared(w.hero.pos,zombie.pos)<75.f*75.f &&
                       combat::swordHits(w.hero.pos,w.hero.facing,zombie.pos))
                        landed=damageSandboxZombie(w,zombie,dealt) || landed;
                for(auto& shooter:w.shooters)
                    if(shooter.alive() &&
                       game::distanceSquared(w.hero.pos,shooter.pos)<75.f*75.f &&
                       combat::swordHits(w.hero.pos,w.hero.facing,shooter.pos))
                        landed=damageSandboxShooter(w,shooter,dealt) || landed;
            }
            if(w.axeHasTarget && w.scene==Scene::SANDBOX){
                Vec2 base{};
                if(sandboxTreePosition(w,w.axeTargetCellX,w.axeTargetCellY,base) &&
                   game::distanceSquared(w.hero.pos,base)<=320.f*320.f){
                    auto& tree=sandboxTreeState(w,w.axeTargetCellX,w.axeTargetCellY);
                    if(!tree.felled && tree.hits<3){
                        ++tree.hits;
                        tree.shakeTimer=1.0f;
                        landed=true;
                        if(tree.hits>=3){
                            tree.felled=true;
                            w.woodDrops.push_back({{base.x-20.f,base.y+8.f},1});
                            w.woodDrops.push_back({{base.x,base.y+14.f},1});
                            w.woodDrops.push_back({{base.x+20.f,base.y+8.f},1});
                        }
                        w.sandboxActionMessage=tree.hits>=3?std::string("TREE FELLED  +3 WOOD"):(std::string("TREE HIT  ")+std::to_string(tree.hits)+"/3");
                        w.sandboxActionMessageTimer=1.8f;
                    }
                }
            }
            if(!landed && w.sandboxActionMessage.empty()){
                w.sandboxActionMessage="SWING READY - NO TREE IN REACH";
                w.sandboxActionMessageTimer=1.2f;
            }
        }
    }
    // Wood is collected automatically when the player walks close to it.
    for(auto it=w.woodDrops.begin();it!=w.woodDrops.end();){
        if(game::distanceSquared(w.hero.pos,it->pos)<=48.f*48.f){
            const int remaining=it->amount;
            if(equipment::addToBag(w.bag,w.bagCount,equipment::WOOD_ID,remaining)){
                w.sandboxActionMessage="WOOD +" + std::to_string(remaining) + "  (BACKPACK)";
                w.sandboxActionMessageTimer=1.6f;
                it=w.woodDrops.erase(it);
            }else{
                w.sandboxActionMessage="BACKPACK FULL";
                w.sandboxActionMessageTimer=1.6f;
                ++it;
            }
        }else ++it;
    }
    if(!w.dialogue.empty()){
        // The opening narrator text should not force an E/Space press before
        // the player can simply walk out of the house.
        const bool walking=keys[SDL_SCANCODE_W]||keys[SDL_SCANCODE_A]||
                           keys[SDL_SCANCODE_S]||keys[SDL_SCANCODE_D];
        if(w.speaker=="NARRATOR" && walking)w.dialogue.clear();
        else {w.dialogueAge+=dt;return;}
    }
    if(w.scene==Scene::HOME)updateFamilyMotion(w.family,w.hero.pos,dt);
    if(w.largeVillage && (w.scene==Scene::VILLAGE ||
       (w.scene==Scene::SANDBOX && sandboxVillageContains(w.hero.pos,180.f)))){
        const Vec2 player=w.scene==Scene::SANDBOX
            ?sandboxVillageLocal(w.hero.pos):w.hero.pos;
        updateVillagerMotion(w.villagers,player,dt);
    }
    w.hero.slashTimer=std::max(0.f,w.hero.slashTimer-dt);
    if(w.hero.bowCharging)
        w.hero.bowChargeTimer=std::min(BOW_FULL_CHARGE_TIME,w.hero.bowChargeTimer+dt);
    updateArrows(w,dt);
    w.hero.moving=false;
    w.hero.hurtTimer=std::max(0.f,w.hero.hurtTimer-dt);
    w.hero.hitStunTimer=std::max(0.f,w.hero.hitStunTimer-dt);
    w.hero.hurtFlashTimer=std::max(0.f,w.hero.hurtFlashTimer-dt);
    Vec2 input{static_cast<float>(int(keys[SDL_SCANCODE_D])-int(keys[SDL_SCANCODE_A])),
               static_cast<float>(int(keys[SDL_SCANCODE_S])-int(keys[SDL_SCANCODE_W]))};
    auto dir=normalized(input);
    if(w.hero.hitStunTimer>0.f)dir={0.f,0.f};
    if(dir.x!=0 || dir.y!=0){
        if(!(w.hero.bowCharging && w.hero.mouseAimActive))
            w.hero.facing=dir;
        w.hero.moving=true;
        w.hero.animationTime+=dt;
    }else{
        w.hero.animationTime=0.f;
    }
    const Vec2 previousFeet=w.hero.pos;
    if(dir.x!=0 || dir.y!=0){
        if(w.scene==Scene::HOME){
            w.hero.pos.x=clamp(w.hero.pos.x+dir.x*PLAYER_SPEED*dt,88.f,float(WIDTH-90));
            w.hero.pos.y=clamp(w.hero.pos.y+dir.y*PLAYER_SPEED*dt,112.f,float(HEIGHT-86));
        }else if(w.scene==Scene::SHOP){
            shop::move(w.hero.pos,{dir.x*PLAYER_SPEED,dir.y*PLAYER_SPEED},dt);
        }else if(w.scene==Scene::OUTSKIRTS){
            east_map::move(w.hero.pos,{dir.x*PLAYER_SPEED,dir.y*PLAYER_SPEED},
                           dt,10.f);
        }else if(w.scene==Scene::SANDBOX){
            // River and tree collision are checked separately on both axes,
            // allowing the hero to slide along curved banks and obstacles.
            // Check the hero's foot footprint instead of the visible sprite.
            auto riverBlocked=[](Vec2 feet)->bool{
                constexpr float bodyRadius=9.f;
                for(float dy : {-bodyRadius,0.f,bodyRadius}){
                    const float yy=feet.y+dy;
                    const float center=sandboxRiverCenter(yy);
                    const float half=sandboxRiverHalfWidth(yy);
                    if(feet.x+bodyRadius>center-half &&
                       feet.x-bodyRadius<center+half)return true;
                }
                return false;
            };
            // The original village background (and painted river/cliffs)
            // has been removed. Preserve collisions only for visible houses,
            // trees and fountain. Do not use village::blocked() here: it also
            // includes old terrain polygons and hard map boundaries.
            auto visibleVillageObstacle=[](Vec2 worldFeet)->bool{
                if(!sandboxVillageContains(worldFeet))return false;
                const Vec2 local=sandboxVillageLocal(worldFeet);
                constexpr float bodyRadius=11.f;
                for(const auto& shape:village::obstacles())
                    if(village::inPolygon(local,shape,bodyRadius))return true;
                return village::fountainBlocked(local,bodyRadius);
            };
            auto blocked=[&](Vec2 next)->bool{
                return sandboxTreeBlocked(w,next,11.f) ||
                       riverBlocked(next) ||
                       sandboxWallBlocked(w,next,11.f) ||
                       sandboxHillBlocked(w.hero.pos,next,11.f) ||
                       // Slime overlaps are intentional: contact stomps.
                       visibleVillageObstacle(next);
            };
            Vec2 next{w.hero.pos.x+dir.x*PLAYER_SPEED*dt,w.hero.pos.y};
            if(!blocked(next))w.hero.pos.x=next.x;
            next={w.hero.pos.x,w.hero.pos.y+dir.y*PLAYER_SPEED*dt};
            if(!blocked(next))w.hero.pos.y=next.y;
            updateSandboxCamera(w);
        }else{
            if(w.largeVillage)village::move(w.hero.pos,{dir.x*PLAYER_SPEED,dir.y*PLAYER_SPEED},dt,8);
            else moveBody(w.hero.pos,{dir.x*PLAYER_SPEED,dir.y*PLAYER_SPEED},dt,11);
        }
    }
    // Pick the surface under the feet. Cobblestones are rendered over grass,
    // so evaluate painted village/demo roads before the underlying terrain.
    footsteps::Surface footSurface=footsteps::Surface::Grass;
    const int particleScene=w.scene==Scene::VILLAGE?1:
                            w.scene==Scene::OUTSKIRTS?2:
                            w.scene==Scene::SANDBOX?3:0;
    if(w.scene==Scene::SANDBOX){
        const Vec2 feet=w.hero.pos;
        bool onStone=false;
        if(w.largeVillage && sandboxVillageContains(feet,35.f)){
            const Vec2 local=sandboxVillageLocal(feet);
            const Vec2 fountain=village::fountainCenter();
            const float dx=local.x-fountain.x,dy=local.y-fountain.y;
            onStone=dx*dx+dy*dy>=115.f*115.f &&
                    sandboxVillageRoadDistance(feet)<19.f;
        }
        // The short curved cobblestone test road near sandbox (70,100).
        if(!onStone && feet.x>=45.f && feet.x<=380.f &&
           feet.y>=55.f && feet.y<=235.f){
            const Vec2 points[4]={{70.f,100.f},{142.f,63.f},
                                  {245.f,206.f},{350.f,145.f}};
            float best=1.0e9f;
            Vec2 previous=points[0];
            for(int segment=1;segment<=28;++segment){
                const float t=float(segment)/28.f,u=1.f-t;
                const Vec2 current{
                    u*u*u*points[0].x+3.f*u*u*t*points[1].x+
                    3.f*u*t*t*points[2].x+t*t*t*points[3].x,
                    u*u*u*points[0].y+3.f*u*u*t*points[1].y+
                    3.f*u*t*t*points[2].y+t*t*t*points[3].y
                };
                const float dx=current.x-previous.x,dy=current.y-previous.y;
                const float denom=dx*dx+dy*dy;
                const float q=denom>0.f
                    ?std::clamp(((feet.x-previous.x)*dx+
                                 (feet.y-previous.y)*dy)/denom,0.f,1.f):0.f;
                const float ex=feet.x-(previous.x+q*dx);
                const float ey=feet.y-(previous.y+q*dy);
                best=std::min(best,ex*ex+ey*ey);
                previous=current;
            }
            onStone=best<22.f*22.f;
        }
        if(onStone)footSurface=footsteps::Surface::Stone;
        else if(!sandboxVillageContains(feet)){
            const int tileX=int(std::floor(feet.x/float(SANDBOX_TILE)));
            const int tileY=int(std::floor(feet.y/float(SANDBOX_TILE)));
            const uint8_t terrain=sandboxTileAt(w,tileX,tileY);
            footSurface=terrain==1?footsteps::Surface::Dirt:
                        terrain==2?footsteps::Surface::Sand:
                        footsteps::Surface::Grass;
        }
    }else if(w.scene==Scene::VILLAGE){
        const int x=int(std::floor(w.hero.pos.x/float(TILE)));
        const int y=int(std::floor(w.hero.pos.y/float(TILE)));
        if(pathTile(x,y))footSurface=footsteps::Surface::Stone;
    }else if(w.scene==Scene::OUTSKIRTS){
        footSurface=footsteps::Surface::Dirt;
    }
    // Existing fixed-size emitter only advances after real movement.
    footsteps::update(w.steps,particleScene,previousFeet,w.hero.pos,dt,
                      true,footSurface);
    // Walk through doorways without pressing E or finishing an NPC dialogue.
    // Directional triggers prevent bouncing straight back on scene entry.
    if(dir.x!=0.f || dir.y!=0.f){
        if(w.scene==Scene::HOME && dir.y>0.25f &&
           w.hero.pos.y>=HEIGHT-97.f &&
           w.hero.pos.x>418.f && w.hero.pos.x<550.f){
            w.story=std::max(w.story,4);
            goVillage(w);
            return;
        }
        if(w.scene==Scene::VILLAGE){
            const Vec2 door=w.largeVillage?village::pos(405.f,362.f):Vec2{400.f,275.f};
            if(dir.y<-.30f && withinRange(w.hero.pos,door,44.f)){
                enterHome(w);
                return;
            }
            // The village's eastern bridge/exit now leads directly into the
            // endless block world instead of the old fixed combat clearing.
            const Vec2 exit=w.largeVillage?village::pos(1395.f,751.f):Vec2{832.f,345.f};
            if(dir.x>0.3f && withinRange(w.hero.pos,exit,70.f)){
                enterSandbox(w);
                return;
            }
            // Also allow leaving from the far-right edge of the expanded map.
            if(w.largeVillage && dir.x>0.3f &&
               w.hero.pos.x>=village::WORLD_W-48.f){
                enterSandbox(w);
                return;
            }
        }
        if(w.scene==Scene::SANDBOX && w.largeVillage && dir.y<-.30f &&
           withinRange(w.hero.pos,
                       sandboxVillageWorld(village::pos(405.f,362.f)),44.f)){
            enterHome(w);return;
        }
        if(w.scene==Scene::SHOP && dir.y>0.30f && shop::nearDoor(w.hero.pos)){
            exitShop(w);
            return;
        }
        // Left bridge connects back to the village even after the battle
        // has begun, rather than trapping the player in the clearing.
        if(w.scene==Scene::OUTSKIRTS && dir.x<-.30f &&
           east_map::atVillageExit(w.hero.pos)){
            returnToVillage(w);
            return;
        }
    }
    if(w.scene==Scene::SANDBOX)return;
    if(w.scene!=Scene::OUTSKIRTS)return;
    // Each goblin has a persistent role/slot relative to the hero, so the
    // pack separates into a front threat, flankers and rear harassers.
    // Only a couple attack at once; others circle for an opening.
    int preparingCount=0;
    for(const auto& enemy:w.enemies)
        if(enemy.hp>0 && enemy.preparing)++preparingCount;
    for(size_t i=0;i<w.enemies.size();++i){
        Enemy& e=w.enemies[i];
        if(e.hp<=0)continue;
        e.wobble+=dt*5.f;
        e.attackTimer=std::max(0.f,e.attackTimer-dt);
        e.stagger=std::max(0.f,e.stagger-dt);
        e.flash=std::max(0.f,e.flash-dt);
        e.floatDamage=std::max(0.f,e.floatDamage-dt);
        const Vec2 toHero=combat::toward(e.pos,w.hero.pos);
        const float distance=std::sqrt(game::distanceSquared(e.pos,w.hero.pos));
        if(distance>1.f)e.facing=toHero;
        if(e.stagger>0.f)continue;
        if(e.preparing){
            e.windup-=dt;
            if(e.windup<=0.f){
                e.preparing=false;
                --preparingCount;
                e.attackTimer=combat::ENEMY_RECOVERY+
                              float(i%3)*.19f;
                // The player can still evade the committed swing by moving
                // out of range during its visible windup.
                if(distance<combat::ENEMY_ATTACK_RANGE && w.hero.hurtTimer<=0.f)
                    damageHero(w,equipment::ENEMY_ATTACK,e.pos);
            }
            continue;
        }
        if(enemy_ai::canWindup(distance,e.attackTimer,false,preparingCount)){
            e.preparing=true;
            e.windup=combat::ENEMY_WINDUP;
            ++preparingCount;
            continue;
        }
        if(distance>=combat::ENEMY_NOTICE_DISTANCE)continue;
        // Each role charges briefly at a different time, then returns to
        // its sector. This creates pressure without one solid enemy pile.
        const float phase=std::fmod(w.time+float(i)*.58f,3.8f);
        const bool engage=phase<1.4f && e.attackTimer<.44f &&
                          preparingCount<enemy_ai::MAX_ATTACKERS;
        const Vec2 heading=enemy_ai::steer(w.enemies,i,w.hero.pos,
                                          w.hero.facing,engage);
        if(enemy_ai::length(heading)<.05f)continue;
        const float speed=ENEMY_SPEED*enemy_ai::speedFactor(i);
        // Test a few small steering variations if a rock blocks the direct
        // route. Use the best valid advance rather than getting stuck.
        const Vec2 sideways=enemy_ai::perpendicular(heading);
        const Vec2 candidates[]{heading,
            enemy_ai::normalizedOr(enemy_ai::add(heading,
                                                enemy_ai::mul(sideways,.95f))),
            enemy_ai::normalizedOr(enemy_ai::sub(heading,
                                                enemy_ai::mul(sideways,.95f)))};
        Vec2 chosen=e.pos;
        float bestScore=-.01f;
        for(const Vec2 candidate:candidates){
            Vec2 destination=e.pos;
            east_map::move(destination,{candidate.x*speed,candidate.y*speed},
                           dt,10.f);
            const Vec2 actual=enemy_ai::sub(destination,e.pos);
            const float score=enemy_ai::dot(actual,heading);
            if(score>bestScore){bestScore=score;chosen=destination;}
        }
        e.pos=chosen;
    }
}
