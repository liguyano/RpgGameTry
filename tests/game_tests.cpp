#include "game_logic.h"
#include "actors.h"
#include "village_map.h"
#include "shop_map.h"
#include "equipment.h"
#include "hero_animation.h"
#include "combat.h"
#include "enemy_tactics.h"
#include "sandbox_steering.h"
#include "sandbox_pathfinding.h"
#include "east_battle_map.h"
#include "footstep_particles.h"
#include "day_night.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <vector>

int main() {
    using namespace game;
    // Twelve minutes of day and night, 24-minute seamless cycle.
    assert(day_night::CYCLE_SECONDS==1440.f);
    assert(day_night::darkness(0.f)==0.f);
    assert(day_night::darkness(660.f)==0.f);
    assert(day_night::darkness(720.f)==1.f);
    assert(day_night::darkness(1380.f)==1.f);
    assert(day_night::darkness(1440.f)==0.f);
    assert(day_night::darkness(690.f)>.45f);
    assert(day_night::darkness(690.f)<.55f);
    assert(day_night::darkness(1410.f)>.45f);
    assert(day_night::darkness(1410.f)<.55f);
    assert(day_night::darkness(1440.f+30.f)==0.f);
    assert(day_night::isNight(0.f)==false);
    assert(day_night::isNight(719.9f)==false);
    assert(day_night::isNight(720.f)==true);
    assert(day_night::isNight(1380.f)==true);
    assert(day_night::isNight(1439.9f)==true);
    assert(day_night::isNight(1440.f)==false);
    assert(day_night::isNight(1440.f+720.f)==true);
        // Shared polymorphic actor interface: villagers and monsters can be
    // handled through Actor while preserving their own movement/AI state.
    rpg::VillagerActor citizen;
    citizen.position={12.f,34.f};
    const rpg::Actor& villagerActor=citizen;
    assert(villagerActor.kind()==rpg::ActorKind::Villager);
    assert(villagerActor.location().x==12.f);

    rpg::SlimeActor slime;
    rpg::MonsterActor& monster=slime;
    const rpg::Actor& monsterActor=slime;
    assert(monsterActor.kind()==rpg::ActorKind::Monster);
    assert(monster.alive() && monster.hp==45);
    assert(monster.takeDamage(7) && monster.hp==38);
    assert(slime.lastDamage==7 && slime.hurtFlash>0.f);
    assert(monster.takeDamage(100) && !monster.alive());
    assert(!monster.takeDamage(1));
    // Individual approach slots and separation must prevent a single-file mob.
    std::vector<rpg::SlimeActor> pack(4);
    pack[0].pos={-75.f,-40.f};
    pack[1].pos={-80.f,-42.f};
    pack[2].pos={80.f,40.f};
    pack[3].pos={90.f,55.f};
    const Vec2 slotA=sandbox_ai::approachSlot({0.f,0.f},0,4,45.f);
    const Vec2 slotB=sandbox_ai::approachSlot({0.f,0.f},1,4,45.f);
    assert(distanceSquared(slotA,slotB)>30.f*30.f);
    const Vec2 avoid=sandbox_ai::separation(pack,0,40.f);
    assert(sandbox_ai::length(avoid)>.001f);
    const Vec2 steerA=sandbox_ai::heading(pack,0,{0.f,0.f},45.f,40.f,25.f);
    const Vec2 steerB=sandbox_ai::heading(pack,1,{0.f,0.f},45.f,40.f,25.f);
    assert(sandbox_ai::length(steerA)>.8f);
    assert(distanceSquared(steerA,steerB)>.001f);

    // A* finds a route around an obstacle instead of walking into it.
    rpg::ZombieActor navigator;
    navigator.pos={0.f,0.f};
    auto blockWall=[](Vec2 /*from*/,Vec2 next){
        return next.x>=45.f && next.x<=115.f &&
               next.y>=-65.f && next.y<=65.f;
    };
    const bool routed=sandbox_path::plan(navigator.pos,{225.f,0.f},
                                         blockWall,navigator);
    assert(routed && navigator.routeCount>0);
    for(int k=0;k<navigator.routeCount;++k)
        assert(!blockWall(navigator.pos,navigator.route[k]));
    const auto routedHeading=sandbox_path::steer(
        navigator,{1.f,0.f},{225.f,0.f},.016f,blockWall);
    assert(sandbox_path::distance2({0.f,0.f},routedHeading)>.5f);

    rpg::ZombieShooterActor archer;
    const rpg::MonsterActor& archerBase=archer;
    assert(archerBase.kind()==rpg::ActorKind::Monster);
    assert(archer.hp==55 && archer.alive());
    assert(archer.takeDamage(11) && archer.hp==44);
    assert(archer.lastDamage==11 && archer.hurtFlash>0.f);
    assert(archer.takeDamage(99) && !archer.alive());
    assert(!archer.takeDamage(1));

    rpg::ZombieActor zombie;
    const rpg::MonsterActor& zombieAsMonster=zombie;
    assert(zombieAsMonster.kind()==rpg::ActorKind::Monster);
    assert(zombie.alive() && zombie.hp==65);
    assert(zombie.takeDamage(12) && zombie.hp==53);
    assert(zombie.lastDamage==12 && zombie.hurtFlash>0.f);
    assert(zombie.takeDamage(100) && !zombie.alive());

    assert(distanceSquared({0,0},{3,4}) == 25);
    assert(withinRange({0,0},{3,4},5));
    assert(!withinRange({0,0},{3,4},4));
    assert(clamp(8.f,0.f,5.f)==5.f);
    assert(overlaps(0,0,10,10,9,9,5,5));
    assert(!overlaps(0,0,10,10,10,10,2,2));
    assert(damage(10,4)==6 && damage(2,5)==0 && damage(10,-5)==10);
    auto n=normalized({3,4});
    assert(std::fabs(n.x-0.6f)<0.0001f && std::fabs(n.y-0.8f)<0.0001f);
    auto z=normalized({0,0});
    assert(z.x==0 && z.y==0);
    // The village's collision overlay (F3) must match these world-space zones.
    assert(village::blocked(village::pos(403,304))); // lower half of cottage
    assert(village::blocked(village::pos(1260,620))); // river
    assert(!village::blocked(village::pos(110,850))); // old oversized cliff air wall removed
    // All obsolete market/fountain/wall rectangles must now be walkable.
    assert(village::blocked(village::pos(770,490))); // new fountain basin
    assert(village::blocked(village::fountainCenter())); // center of pool
    // Main water silhouette must be fixed; only particle motion moves downward.
    for(int tick=0;tick<40;tick++)
        assert(village::fountainWaterFrame(float(tick)/6.f)==4);
    assert(village::blocked(village::pos(750,540))); // original lower footprint preserved
    assert(village::blocked(village::pos(750,465))); // expanded upward edge
    assert(!village::blocked(village::pos(750,445))); // beyond the expanded edge and player radius
    assert(!village::blocked(village::pos(750,450))); // formerly blocked position is now free
    assert(!village::blocked(village::pos(700,540))); // plaza still accessible
    assert(!village::blocked(village::pos(620,490))); // old west market stand
    assert(!village::blocked(village::pos(1080,470))); // old east market stand
    assert(!village::blocked(village::pos(900,640))); // old street obstruction
    assert(!village::blocked(village::pos(120,560))); // old decorative wall
    assert(!village::blocked(village::pos(100,150))); // old northwest forest polygon
    assert(!village::blocked(village::pos(1490,150))); // old northeast forest polygon
    // The oak was moved away from the buildings. Test its current footprint
    // rather than the previous tree's obsolete collision coordinates.
    assert(village::blocked(village::pos(1195,465))); // relocated oak trunk
    assert(!village::blocked(village::pos(872,440))); // old tree footprint cleared
    assert(!village::blocked(village::pos(405,210))); // roof is passable / occluded visually
    assert(!village::blocked(village::pos(850,360))); // upper crown is passable
    assert(village::blocked(village::pos(400,260))); // house's lower half is solid
    assert(!village::blocked(village::pos(400,190))); // upper roof remains passable
    assert(!village::blocked(village::pos(1250,375))); // upper bridge center
    // Continuous footpath across the east bridge, including both landings.
    for(int x=1175;x<=1375;x+=10)
        assert(!village::blocked(village::pos(float(x),375.f),8.f));
    auto crossing=village::pos(1175.f,375.f);
    village::move(crossing,{220.f*village::SCALE,0.f},1.f,8.f);
    assert(crossing.x>village::pos(1360.f,375.f).x);
    // The lower east/mill bridge must also have a usable corridor.
    for(int x=1200;x<=1375;x+=10)
        assert(!village::blocked(village::pos(float(x),750.f),8.f));

    assert(!village::blocked(village::pos(700,565))); // village street
    assert(!village::blocked(village::pos(545,755))); // spawn
    assert(!village::blocked(village::pos(774,565))); // elder interaction
    assert(!village::blocked(village::pos(670,564))); // merchant interaction
    assert(!village::blocked(village::pos(971,767))); // guard interaction
    auto from=village::pos(700,565);
    village::move(from,{2000,0},0.4f);
    assert(!village::blocked(from)); // no high-speed tunnelling
    auto camera=village::camera({village::WORLD_W,village::WORLD_H});
    assert(camera.x == village::WORLD_W-WIDTH);
    assert(camera.y == village::WORLD_H-HEIGHT);
    // 9 authentic poses per direction, without an artificial 10th pose.
    assert(hero_anim::DIRECTIONS==8 && hero_anim::FRAMES==9);
    assert(hero_anim::direction({0.f,1.f})==0);
    assert(hero_anim::direction({-0.707f,0.707f})==1);
    assert(hero_anim::direction({-1.f,0.f})==2);
    assert(hero_anim::direction({-0.707f,-0.707f})==3);
    assert(hero_anim::direction({0.f,-1.f})==4);
    assert(hero_anim::direction({0.707f,-0.707f})==5);
    assert(hero_anim::direction({1.f,0.f})==6);
    assert(hero_anim::direction({0.707f,0.707f})==7);
    assert(hero_anim::frame(0.f,true,0)==0);
    assert(hero_anim::frame(1.f,false,6)==0);
    assert(hero_anim::frame(float(hero_anim::FRAMES)/12.f,true,0)==0);
    assert(hero_anim::frame(float(hero_anim::FRAMES)/12.f,true,6)==0);
    assert(hero_anim::frame(.5f,true,0)==hero_anim::frame(.5f,true,6));
    assert(hero_anim::frame(.1f,true,0)==1);
    assert(hero_anim::frame(.1f,true,6)==1);
    assert(hero_anim::GRID_W==1152 && hero_anim::GRID_H==1024);
    assert(hero_anim::SHEET_W==1402 && hero_anim::SHEET_H==1122);
    assert(hero_anim::ROWS[0].last==158);
    assert(hero_anim::ROWS[7].last==1086);
    assert(hero_anim::COLUMNS[0].first==40);
    assert(hero_anim::COLUMNS[8].last==1378);
    for(int direction=0;direction<hero_anim::DIRECTIONS;direction++)
        for(int pose=0;pose<hero_anim::FRAMES;pose++){
            const auto crop=hero_anim::crop(direction,pose);
            assert(crop.x>=0.f && crop.y>=0.f);
            assert(crop.w>0.f && crop.h>0.f);
            assert(crop.x+crop.w<=float(hero_anim::SHEET_W));
            assert(crop.y+crop.h<=float(hero_anim::SHEET_H));
            assert(crop.w<=hero_anim::CANVAS_W);
            assert(crop.h<=hero_anim::CANVAS_H);
            const auto cell=hero_anim::gridCrop(direction,pose);
            assert(cell.x==float(pose*128));
            assert(cell.y==float(direction*128));
            assert(cell.w==128.f && cell.h==128.f);
            assert(cell.x+cell.w<=float(hero_anim::GRID_W));
            assert(cell.y+cell.h<=float(hero_anim::GRID_H));
            assert(hero_anim::visualScale(direction)==1.f);
        }
    // Sword hits only within a shorter 70-degree cone in front of the hero.
    assert(combat::swordHits({0.f,0.f},{1.f,0.f},{40.f,0.f}));
    assert(combat::swordHits({0.f,0.f},{1.f,0.f},{45.f,20.f}));
    assert(!combat::swordHits({0.f,0.f},{1.f,0.f},{35.f,30.f}));
    assert(combat::swordHits({0.f,0.f},{1.f,0.f},{60.f,0.f}));
    assert(!combat::swordHits({0.f,0.f},{1.f,0.f},{61.f,0.f}));
    assert(!combat::swordHits({0.f,0.f},{1.f,0.f},{0.f,0.f}));
    assert(!combat::swordHits({0.f,0.f},{1.f,0.f},{-40.f,0.f}));
    assert(!combat::swordHits({0.f,0.f},{1.f,0.f},{0.f,45.f}));
    assert(!combat::swordHits({0.f,0.f},{1.f,0.f},{90.f,0.f}));
    assert(combat::slashFrame(combat::SWING_DURATION,4)==0);
    assert(combat::slashFrame(0.f,4)==3);
    assert(combat::ENEMY_WINDUP>.3f);
    assert(combat::ENEMY_RECOVERY>combat::ENEMY_WINDUP);
    assert(combat::ENEMY_STAGGER>0.f);
    assert(std::fabs(combat::HERO_INVULNERABILITY-.20f)<.00001f);
    assert(std::fabs(combat::HERO_HIT_STUN-.10f)<.00001f);
    assert(combat::HERO_KNOCKBACK>0.f);
    assert(combat::HERO_HURT_FLASH>=combat::HERO_HIT_STUN);
    // Eastern battle map: the left wooden crossing is actually traversable.
    assert(!east_map::blocked(east_map::ENTRY));
    assert(!east_map::blocked(east_map::CAMP_TRIGGER));
    assert(east_map::blocked({120.f,275.f})); // river outside bridge
    assert(east_map::blocked({442.f,392.f})); // central boulder
    assert(east_map::blocked({610.f,510.f})); // bottom rocks
    assert(!east_map::blocked({610.f,290.f})); // combat clearing
    for(int x=35;x<=195;x+=5)
        assert(!east_map::blocked({float(x),381.f}));
    game::Vec2 crossingBattle{194.f,381.f};
    east_map::move(crossingBattle,{-155.f,0.f},1.f,10.f);
    assert(east_map::atVillageExit(crossingBattle));
    for(const game::Vec2 spawn:{
        game::Vec2{430.f,450.f},game::Vec2{740.f,319.f},
        game::Vec2{600.f,291.f},game::Vec2{750.f,450.f},
        game::Vec2{705.f,500.f},game::Vec2{645.f,420.f},
        game::Vec2{860.f,390.f},game::Vec2{867.f,475.f},
        game::Vec2{550.f,510.f}})
        assert(!east_map::blocked(spawn));
    // Colliding with the boulder blocks the movement without tunnelling.
    game::Vec2 battleWalker{350.f,390.f};
    east_map::move(battleWalker,{160.f,0.f},1.f);
    assert(!east_map::blocked(battleWalker));
    assert(battleWalker.x<400.f);

    // Walking particles follow the feet, have a bounded pool, and decay.
    footsteps::Emitter emitter{};
    assert(footsteps::activeCount(emitter)==0);
    footsteps::update(emitter,1,{200.f,300.f},{200.f,300.f},.03f);
    assert(footsteps::activeCount(emitter)==0);
    footsteps::update(emitter,1,{200.f,300.f},{225.f,300.f},.03f);
    assert(footsteps::activeCount(emitter)==3);
    for(const auto& particle:emitter.particles)
        if(particle.life>0.f)
            assert(particle.surface==footsteps::Surface::Grass);
    assert(emitter.particles[0].position.x>190.f);
    // Same scene + no displacement: no new emission, but existing dust fades.
    const int previous=footsteps::activeCount(emitter);
    footsteps::update(emitter,1,{225.f,300.f},{225.f,300.f},.04f);
    assert(footsteps::activeCount(emitter)==previous);
    for(int i=0;i<40;i++)
        footsteps::update(emitter,1,{225.f,300.f},{225.f,300.f},.03f);
    assert(footsteps::activeCount(emitter)==0);
    footsteps::update(emitter,0,{200.f,300.f},{240.f,300.f},.03f);
    assert(footsteps::activeCount(emitter)==0); // indoor floor is clean
    for(int i=0;i<90;i++)
        footsteps::update(emitter,2,{250.f,300.f},
                          {275.f,300.f},.03f);
    assert(footsteps::activeCount(emitter)<=footsteps::CAPACITY);
    // Large teleports, such as changing scenes, must not create smoke clouds.
    footsteps::reset(emitter,3);
    footsteps::update(emitter,3,{100.f,100.f},{122.f,100.f},
                      .03f,true,footsteps::Surface::Stone);
    assert(footsteps::activeCount(emitter)==2);
    for(const auto& particle:emitter.particles)
        if(particle.life>0.f)
            assert(particle.surface==footsteps::Surface::Stone);
    footsteps::reset(emitter,3);
    footsteps::update(emitter,3,{100.f,100.f},{122.f,100.f},
                      .03f,true,footsteps::Surface::Dirt);
    assert(footsteps::activeCount(emitter)==3);
    for(const auto& particle:emitter.particles)
        if(particle.life>0.f)
            assert(particle.surface==footsteps::Surface::Dirt);
    footsteps::reset(emitter,2);
    footsteps::update(emitter,2,{0.f,0.f},{400.f,400.f},.03f);
    assert(footsteps::activeCount(emitter)==0);
    // Tactical goblins must take distinct roles and surround instead of pile.
    assert(enemy_ai::role(0)==enemy_ai::Role::Vanguard);
    assert(enemy_ai::role(1)==enemy_ai::Role::FlankLeft);
    assert(enemy_ai::role(2)==enemy_ai::Role::FlankRight);
    assert(enemy_ai::role(3)==enemy_ai::Role::Harasser);
    const Vec2 fighter{480.f,370.f};
    const Vec2 look{1.f,0.f};
    const Vec2 front=enemy_ai::slot(fighter,look,0);
    const Vec2 left=enemy_ai::slot(fighter,look,1);
    const Vec2 right=enemy_ai::slot(fighter,look,2);
    const Vec2 rear=enemy_ai::slot(fighter,look,3);
    assert(front.x>fighter.x);
    assert(left.y<fighter.y && right.y>fighter.y);
    assert(rear.x<fighter.x);
    for(size_t index=0;index<8;index++)
        for(size_t other=index+1;other<8;other++)
            assert(game::distanceSquared(
                enemy_ai::slot(fighter,look,index),
                enemy_ai::slot(fighter,look,other))>20.f*20.f);
    struct DummyEnemy{Vec2 pos;int hp;};
    const std::array<DummyEnemy,3> opponents{{{{100.f,100.f},3},
                                               {{110.f,100.f},3},
                                               {{200.f,100.f},3}}};
    const Vec2 separation=enemy_ai::separation(opponents,0);
    assert(separation.x<0.f);
    assert(enemy_ai::length(separation)>0.f);
    const Vec2 detour=enemy_ai::steer(opponents,0,{180.f,100.f},look);
    assert(enemy_ai::length(detour)>.1f);
    assert(enemy_ai::canWindup(30.f,0.f,false,0));
    assert(!enemy_ai::canWindup(30.f,0.f,false,2));
    assert(!enemy_ai::canWindup(45.f,0.f,false,0));
    assert(!enemy_ai::canWindup(30.f,.5f,false,0));
    // Starter gear should be weak and ordinary, and swapping gear must
    // immediately affect both incoming and outgoing combat damage.
    std::array<int,6> equipped{{0,0,0,18,0,0}};
    std::array<int,24> bag{};
    bag[0]=17; // worn sword from father
    assert(equipment::attack(equipped)==2);
    assert(equipment::defense(equipped)==1);
    assert(equipment::hitDamage(equipment::ENEMY_ATTACK,equipment::defense(equipped))==13);
    assert(equipment::equip(bag,equipped,0));
    assert(equipped[0]==17 && bag[0]==0);
    assert(equipment::attack(equipped)==5);
    assert(equipment::hitDamage(equipment::attack(equipped),equipment::ENEMY_DEFENSE)==4);
    bag[1]=1; // iron sword replaces the worn sword
    assert(equipment::equip(bag,equipped,1));
    assert(equipped[0]==1 && bag[1]==17);
    assert(equipment::attack(equipped)==10);
    bag[2]=7; // chain armor replaces the tunic
    assert(equipment::equip(bag,equipped,2));
    assert(equipped[3]==7 && bag[2]==18);
    assert(equipment::defense(equipped)==6);
    assert(equipment::hitDamage(equipment::ENEMY_ATTACK,equipment::defense(equipped))==8);
    assert(equipment::hitDamage(2,100)==1); // minimum 1 damage
    assert(!equipment::equip(bag,equipped,23)); // no equipping empty slots
    assert(equipment::addToBag(bag,12));
    assert(!equipment::addToBag(bag,0));
    assert(equipment::item(17).attack==3 && equipment::item(18).defense==1);
    assert(std::string(equipment::item(17).name)=="FATHER'S CHIPPED SWORD");
    assert(equipment::item(17).slot==0);
    assert(equipment::item(17).attack<equipment::item(1).attack);
    // The one-time starter sword can be equipped without occupying bag space.
    std::array<int,24> freshBag{};
    std::array<int,6> freshEquipment{};
    freshEquipment[0]=17;
    assert(equipment::attack(freshEquipment)==equipment::BASE_ATTACK+3);
    assert(freshBag[0]==0);
    // Backpack crafting: two wood-based recipes and atomic failure behavior.
    std::array<int,24> craftingBag{};
    std::array<int,24> craftingCounts{};
    std::array<int,8> craftingQuick{};
    std::array<int,8> craftingQuickCounts{};
    craftingBag[0]=equipment::WOOD_ID;craftingCounts[0]=8;
    assert(equipment::craftWoodItem(craftingBag,craftingCounts,
        craftingQuick,craftingQuickCounts,equipment::WOOD_WALL_ID)
        ==equipment::CraftResult::CRAFTED);
    assert(equipment::countItem(craftingBag,craftingCounts,craftingQuick,
        craftingQuickCounts,equipment::WOOD_ID)==6);
    assert(equipment::countItem(craftingBag,craftingCounts,craftingQuick,
        craftingQuickCounts,equipment::WOOD_WALL_ID)==1);
    assert(equipment::craftWoodItem(craftingBag,craftingCounts,
        craftingQuick,craftingQuickCounts,equipment::WORKBENCH_ID)
        ==equipment::CraftResult::CRAFTED);
    assert(equipment::countItem(craftingBag,craftingCounts,craftingQuick,
        craftingQuickCounts,equipment::WORKBENCH_ID)==1);
    const auto afterCraftBag=craftingBag;
    const auto afterCraftCounts=craftingCounts;
    assert(equipment::craftWoodItem(craftingBag,craftingCounts,
        craftingQuick,craftingQuickCounts,equipment::WOOD_WALL_ID)
        ==equipment::CraftResult::NOT_ENOUGH_WOOD);
    assert(craftingBag==afterCraftBag && craftingCounts==afterCraftCounts);
    // Quickbar wood is a valid source, but output must fit into backpack.
    craftingQuick[0]=equipment::WOOD_ID;craftingQuickCounts[0]=2;
    assert(equipment::craftWoodItem(craftingBag,craftingCounts,
        craftingQuick,craftingQuickCounts,equipment::WOOD_WALL_ID)
        ==equipment::CraftResult::CRAFTED);
    assert(craftingQuick[0]==0 && craftingQuickCounts[0]==0);
    std::array<int,24> fullBag{},fullCounts{};
    std::array<int,8> emptyQuick{},emptyQuickCounts{};
    fullBag.fill(1);fullCounts.fill(1);
    fullBag[0]=equipment::WOOD_ID;fullCounts[0]=3;
    const auto savedBag=fullBag,savedCounts=fullCounts;
    assert(equipment::craftWoodItem(fullBag,fullCounts,emptyQuick,
        emptyQuickCounts,equipment::WORKBENCH_ID)
        ==equipment::CraftResult::NOT_ENOUGH_WOOD);
    assert(fullBag==savedBag && fullCounts==savedCounts);
    // A crafted output cannot silently overwrite other items in a full bag.
    fullCounts[0]=6;
    const auto savedFullBag=fullBag,savedFullCounts=fullCounts;
    assert(equipment::craftWoodItem(fullBag,fullCounts,emptyQuick,
        emptyQuickCounts,equipment::WORKBENCH_ID)
        ==equipment::CraftResult::CRAFTED); // consuming all wood frees one slot
    fullBag=savedFullBag;fullCounts=savedFullCounts;
    fullBag[0]=1;fullCounts[0]=1;
    emptyQuick[0]=equipment::WOOD_ID;emptyQuickCounts[0]=6;
    const auto savedFullBagWithoutWood=fullBag;
    const auto savedQuick=emptyQuick,savedQuickCounts=emptyQuickCounts;
    assert(equipment::craftWoodItem(fullBag,fullCounts,emptyQuick,
        emptyQuickCounts,equipment::WORKBENCH_ID)
        ==equipment::CraftResult::BAG_FULL);
    assert(fullBag==savedFullBagWithoutWood && fullCounts==savedFullCounts);
    assert(emptyQuick==savedQuick && emptyQuickCounts==savedQuickCounts);
    // General store entrance, walkable aisle, walls, and furniture collisions.
    assert(!shop::collides(shop::ARRIVAL));
    assert(shop::nearDoor(shop::ENTRANCE));
    assert(!shop::nearDoor(shop::ARRIVAL));
    assert(shop::nearMerchant({480.f,369.f}));
    assert(shop::collides({480.f,315.f})); // sales counter
    assert(shop::collides({140.f,281.f})); // shelving
    assert(shop::collides({30.f,320.f})); // room perimeter
    // Formerly the top two thirds of barrels and cabinets were walk-through.
    assert(shop::collides({129.f,337.f})); // left barrel: upper body
    assert(shop::collides({843.f,343.f})); // right barrel: upper body
    assert(shop::collides({798.f,488.f})); // crate above the ground line
    assert(shop::collides({280.f,167.f})); // tall bookcase front
    assert(!shop::collides({480.f,480.f})); // clear walkway below counter
    assert(!shop::collides({480.f,535.f})); // entry spawn stays clear
    assert(shop::furniture[7].solid==false); // rug has no air wall
    const auto barrelFootprint=shop::footprint(8);
    assert(barrelFootprint.y<350.f);
    assert(shop::sortY(8)>barrelFootprint.y);
    assert(!shop::collides({480.f,410.f})); // central aisle
    Vec2 shopWalker{480.f,410.f};
    shop::move(shopWalker,{0.f,-150.f},1.f/5.f);
    assert(!shop::collides(shopWalker));
    std::cout << "All game, village and shop collision tests passed!\n";
}
