// world_state.inc — implementation fragment; included inside main.cpp's anonymous namespace.
// Keep the relative include order when refactoring dependencies.
struct Enemy : public rpg::MonsterActor {
    Enemy(){hp=equipment::ENEMY_HEALTH;}
    Enemy(Vec2 at,int health,float cooldown,float phase){
        pos=at;hp=health;attackTimer=cooldown;wobble=phase;
    }
    float attackTimer=0;
    float wobble=0;
    float windup=0.f;
    float stagger=0.f;
    float flash=0.f;
    float floatDamage=0.f;
    int damageNumber=0;
    bool preparing=false;
};
constexpr float BOW_FULL_CHARGE_TIME=1.0f;
// Ranged zombie uses a faster draw than the player, with a brief full-draw hold.
constexpr float ZOMBIE_SHOOTER_DRAW_TIME=.90f;
constexpr float ZOMBIE_SHOOTER_FIRE_TIME=1.00f;
struct Player {
    Vec2 pos{WIDTH/2.f,HEIGHT/2.f};
    int hp=MAX_HEALTH;
    Vec2 facing{0,1};
    float slashTimer=0;
    float slashDuration=combat::SWING_DURATION;
    bool bowCharging=false;
    float bowChargeTimer=0.f;
    bool mouseAimActive=false;
    bool mouseCursorKnown=false;
    Vec2 mouseCursor{};
    float hurtTimer=0;
    float hitStunTimer=0.f;
    float hurtFlashTimer=0.f;
    int kills=0;
    bool moving=false;
    float animationTime=0.f;
};
enum class Scene { HOME, VILLAGE, SHOP, OUTSKIRTS, SANDBOX };
inline constexpr int SANDBOX_TILE=32;
inline constexpr int SANDBOX_CHUNK_TILES=32;
inline constexpr float SANDBOX_CHUNK_SIZE=float(SANDBOX_TILE*SANDBOX_CHUNK_TILES);
uint32_t sandboxNoise(int x,int y,uint32_t seed){
    uint32_t n=uint32_t(x)*0x8da6b343U ^ uint32_t(y)*0xd8163841U ^ seed;
    n^=n>>13;n*=0x85ebca6bU;n^=n>>16;n*=0xc2b2ae35U;return n^(n>>16);
}
struct SandboxChunk { std::array<uint8_t,SANDBOX_CHUNK_TILES*SANDBOX_CHUNK_TILES> tiles{}; };
struct ChunkCoord { int x=0,y=0; bool operator==(const ChunkCoord& o)const{return x==o.x&&y==o.y;} };
struct ChunkCoordHash { size_t operator()(const ChunkCoord& c)const noexcept{
    return (uint64_t(uint32_t(c.x))*0x9e3779b185ebca87ULL)^uint32_t(c.y);
} };
struct ArrowProjectile {
    Vec2 pos{};
    Vec2 velocity{};
    float life=2.f;
    float angle=0.f;
    int damage=6;
    bool embedded=false;    // Wood impacts stay visible until their fade timer ends.
    bool embeddedInDoor=false;
};

// Each relative follows a small safe route within the cottage, with pauses and
// direction changes. The location is authoritative for rendering and E interaction.
struct FamilyMotion : public rpg::VillagerActor {
    int nextWaypoint=0;
    float wait=0.f;
    float walkingTime=0.f;
};
constexpr std::array<std::array<Vec2,3>,3> FAMILY_ROUTES{{
    {{{300,260},{310,290},{255,282}}},  // Mother: between hearth and kitchen
    {{{615,270},{655,299},{610,320}}},  // Father: bookshelf / work area
    {{{460,405},{508,455},{408,470}}}   // Lily: plays around the south rug
}};
inline FamilyMotion initialFamily(int i){
    FamilyMotion f;
    f.position=FAMILY_ROUTES[size_t(i)][0];
    f.nextWaypoint=1;
    f.wait=0.8f+float(i)*0.7f;
    return f;
}
void updateFamilyMotion(std::array<FamilyMotion,3>& family,Vec2 hero,float dt){
    for(int i=0;i<3;i++){
        auto& npc=family[size_t(i)];
        npc.moving=false;
        if(npc.wait>0.f){npc.wait=std::max(0.f,npc.wait-dt);continue;}
        const Vec2 target=FAMILY_ROUTES[size_t(i)][size_t(npc.nextWaypoint)];
        const Vec2 delta{target.x-npc.position.x,target.y-npc.position.y};
        const float distance=std::sqrt(delta.x*delta.x+delta.y*delta.y);
        if(distance<2.5f){
            npc.position=target;
            npc.nextWaypoint=(npc.nextWaypoint+1)%3;
            npc.wait=1.3f+float((i+npc.nextWaypoint)%3)*0.7f;
            continue;
        }
        const Vec2 direction=normalized(delta);
        npc.facing=direction;
        // Never crowd the player, and do not slide into their feet.
        Vec2 step{npc.position.x+direction.x*52.f*dt,
                  npc.position.y+direction.y*52.f*dt};
        if(withinRange(step,hero,29.f)){npc.wait=0.5f;continue;}
        npc.position=step;
        npc.moving=true;
        npc.walkingTime+=dt;
    }
}

// Eight additional citizens follow small deterministic routes near their spawn.
// World-space anchors are in the 1536x1024 village image.
constexpr int VILLAGER_COUNT=8;
struct VillagerMotion : public rpg::VillagerActor {
    Vec2 home{};
    Vec2 destination{};
    float pause=0.f;
    float walkingTime=0.f;
    int step=0;
};
constexpr std::array<Vec2,VILLAGER_COUNT> EXTRA_VILLAGER_START{{
    {540.f,608.f},{322.f,418.f},{980.f,561.f},{514.f,755.f},
    {850.f,784.f},{690.f,425.f},{918.f,728.f},{400.f,722.f}
}};
inline std::array<VillagerMotion,VILLAGER_COUNT> initialVillagers(){
    std::array<VillagerMotion,VILLAGER_COUNT> result{};
    for(int i=0;i<VILLAGER_COUNT;i++){
        const Vec2 home=village::pos(EXTRA_VILLAGER_START[size_t(i)].x,
                                     EXTRA_VILLAGER_START[size_t(i)].y);
        result[size_t(i)].home=home;
        result[size_t(i)].position=home;
        result[size_t(i)].destination=home;
        result[size_t(i)].pause=0.5f+float(i%4)*0.6f;
    }
    return result;
}
void updateVillagerMotion(std::array<VillagerMotion,VILLAGER_COUNT>& npcs,Vec2 hero,float dt){
    for(int i=0;i<VILLAGER_COUNT;i++){
        auto& npc=npcs[size_t(i)];
        npc.moving=false;
        if(npc.pause>0.f){npc.pause=std::max(0.f,npc.pause-dt);continue;}
        if(withinRange(npc.position,npc.destination,3.f)){
            npc.step++;
            const float angle=float((npc.step*3+i*5)%16)*0.39269908f;
            const float distance=float(22+(npc.step+i)%3*13)*village::SCALE;
            const Vec2 wanted{npc.home.x+std::cos(angle)*distance,
                              npc.home.y+std::sin(angle)*distance};
            npc.destination=village::blocked(wanted,11.f)?npc.home:wanted;
            npc.pause=0.6f+float((npc.step+i)%4)*0.45f;
            continue;
        }
        const Vec2 delta{npc.destination.x-npc.position.x,
                         npc.destination.y-npc.position.y};
        const Vec2 direction=normalized(delta);
        const float speed=39.f;
        const Vec2 candidate{npc.position.x+direction.x*speed*dt,
                             npc.position.y+direction.y*speed*dt};
        if(village::blocked(candidate,11.f)||withinRange(candidate,hero,28.f)){
            npc.pause=0.9f;
            npc.destination=npc.home;
            continue;
        }
        npc.position=candidate;
        npc.facing=direction;
        npc.walkingTime+=dt;
        npc.moving=true;
    }
}

struct SandboxTreeState {
    int hits=0;
    float shakeTimer=0.f;
    bool felled=false;
};
struct WoodDrop { Vec2 pos{}; int amount=1; };
struct World {
    Scene scene=Scene::HOME;
    uint32_t sandboxSeed=0x51A7B00FU;
    std::unordered_map<ChunkCoord,SandboxChunk,ChunkCoordHash> sandboxChunks;
    std::unordered_map<uint64_t,SandboxTreeState> sandboxTreeStates;
    std::vector<WoodDrop> woodDrops;
    std::unordered_set<uint64_t> builtWoodWalls;
    std::unordered_set<uint64_t> builtWorkbenches;
    // Each slime owns independent health, bounce phase, AI and attack timers.
    std::vector<rpg::SlimeActor> slimes;
    std::vector<rpg::ZombieActor> zombies;
    std::vector<rpg::ZombieShooterActor> shooters;
    Vec2 sandboxCamera{};
    bool returnToIntegratedVillage=false;
    float horizontalGateOpenedAt=-1000.f;
    float horizontalGateUntil=-1000.f;
    float verticalGateUntil=-1000.f;
    bool axeHoldActive=false;
    bool axeHitThisHold=false;
    bool axeHasTarget=false;
    int axeTargetCellX=0,axeTargetCellY=0;
    float axeChargeTimer=0.f;
    float axeSwingTimer=0.f;
    std::string sandboxActionMessage;
    float sandboxActionMessageTimer=0.f;
    int story=0;
    std::string dialogue;
    std::string speaker;
    float dialogueAge=0.f;
    bool justArrived=true;
    bool largeVillage=false;
    bool showCollision=false;
    bool skeletalMode=false; // Keep original hero animation by default; F4 previews experimental bones
    float noticeAge=0.f; // real-time fade clock for chapter and control tips
    bool inventoryOpen=false;
    bool craftingOpen=false;
    int craftingSelection=0;
    bool shopMenu=false;
    int shopSelection=0;
    std::string shopFeedback;
    int inventorySelection=0;
    std::string craftingFeedback;
    int inventoryDragSource=-1;
    int inventoryDragQuickSource=-1;
    bool inventoryMouseHeld=false;
    float inventoryMouseX=0.f,inventoryMouseY=0.f;
    bool fatherSwordReceived=false; // father gives his old sword only once
    // A new adventurer owns ordinary food, not a collection of rare gear.
    std::array<int,24> bag{{15,16,19,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}};
    std::array<int,24> bagCount{{1,1,12,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}};
    std::array<int,6> equipped{{0,0,0,18,0,0}}; // simple tunic: DEF +1
    std::array<int,8> quickSlots{{0,0,0,0,0,0,0,0}};
    std::array<int,8> quickCount{{0,0,0,0,0,0,0,0}};
    int quickSelected=0;
    int gold=18;
    Player hero;
    footsteps::Emitter steps;
    std::array<FamilyMotion,3> family{initialFamily(0),initialFamily(1),initialFamily(2)};
    std::array<VillagerMotion,VILLAGER_COUNT> villagers=initialVillagers();
    std::vector<Enemy> enemies;
    std::vector<ArrowProjectile> arrows;
    std::vector<ArrowProjectile> enemyArrows;
    bool won=false, lost=false;
    float time=0;
    float spawnTimer=0; // next world-time monster spawn, not a per-frame timer
    uint32_t spawnSerial=0;
    bool spawnInitialized=false;
    bool spawnNight=false;
    int wave=0;
};

// Building queries are implemented later in gameplay.inc but drawn earlier.
int selectedBuildingId(const World& w);
bool canPlaceStructure(World& w,int cellX,int cellY);
bool placeSelectedStructure(World& w,Vec2 screen);
bool canPlaceWoodWall(World& w,int cellX,int cellY);
int woodInBag(const World& w);
int woodWallsAvailable(const World& w);
// Declared here because world_renderer.inc is included before gameplay.inc.
uint8_t sandboxTileAt(World& w,int tx,int ty);

void showDialogue(World& w,const char* speaker,const char* words);

struct ArtAssets {
    SDL_Texture* home=nullptr;
    SDL_Texture* village=nullptr;
    bool expandedVillage=false;
    SDL_Texture* outskirts=nullptr;
    SDL_Texture* oakTree=nullptr;
    SDL_Texture* oakTreeShake=nullptr;
    SDL_Texture* axeSwing=nullptr;
    SDL_Texture* wood=nullptr;
    SDL_Texture* woodWall=nullptr;
    SDL_Texture* workbench=nullptr;
    std::vector<SDL_Texture*> grassTufts;
    SDL_Texture* highGrass=nullptr;
    SDL_Texture* sandboxWall=nullptr;
    SDL_Texture* sandboxDoor=nullptr;
    SDL_Texture* slimeAtlas=nullptr;
    SDL_Texture* zombieAtlas=nullptr;
    SDL_Texture* zombieShooterAtlas=nullptr; // slam.png: eight animation frames in one row
    SDL_Texture* hero=nullptr;
    SDL_Texture* father=nullptr;
    SDL_Texture* mother=nullptr;
    SDL_Texture* lily=nullptr;
    std::array<SDL_Texture*,54> familyFrames{};
    std::array<SDL_Texture*,hero_anim::DIRECTIONS*hero_anim::FRAMES> heroFrames{};
    std::array<skeletal::Atlas,hero_anim::DIRECTIONS> skeletalAtlases{};
    std::array<SDL_Texture*,12> villageProps{};
    std::array<SDL_Texture*,12> fountainFrames{}; // legacy spring.png fallback (first frame only)
    SDL_Texture* fountainBase=nullptr;
    SDL_Texture* fountainWater=nullptr;
    SDL_Texture* fountainAnimation=nullptr;
    SDL_Texture* uiAtlas=nullptr;
    SDL_Texture* heartAtlas=nullptr;
    SDL_Texture* itemsAtlas=nullptr;
    SDL_Texture* shopBackground=nullptr;
    SDL_Texture* goblinAtlas=nullptr;
    SDL_Texture* swordAtlas=nullptr;
    SDL_Texture* bowAtlas=nullptr;
    SDL_Texture* sandboxTileset=nullptr; // legacy atlas; no longer used for grass/dirt
    SDL_Texture* sandboxGrass=nullptr;
    SDL_Texture* sandboxDirt=nullptr;
    SDL_Texture* sandboxSand=nullptr;
    SDL_Texture* tunicAtlas=nullptr;
    SDL_Texture* heroParts=nullptr;
    SDL_Texture* heroArmor=nullptr;
    SDL_Texture* heroBase=nullptr;
    std::array<SDL_Texture*,shop::furniture.size()> shopFurniture{};
    std::array<SDL_Texture*,8*4*4> villagerFrames{};
};
