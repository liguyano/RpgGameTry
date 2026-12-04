#pragma once
#include <array>
#include <algorithm>

// Pure C++ equipment rules; also used by the standalone game tests.
// Item IDs 1..16 are kept for compatibility with the existing item atlas.
namespace equipment {
struct Item {
    const char* name;
    int iconColumn,iconRow;
    int slot;        // 0 weapon, 1 shield, 2 helm, 3 armor, 4 boots, 5 accessory
    int attack,defense;
    int heal;        // health restored when consumed; 0 means not a health item
    bool consumable;
};
inline constexpr std::array<Item,22> ITEMS{{
    {"EMPTY",0,0,-1,0,0,0,false},
    {"IRON SWORD",0,0,0,8,0,0,false},
    {"BATTLE AXE",1,0,0,11,0,0,false},
    {"HUNTING BOW",2,0,0,7,0,0,false},
    {"OAK STAFF",3,0,0,6,0,0,false},
    {"ROYAL SHIELD",4,0,1,0,5,0,false},
    {"STEEL HELM",5,0,2,0,3,0,false},
    {"CHAIN ARMOR",0,1,3,0,6,0,false},
    {"LEATHER BOOTS",1,1,4,0,2,0,false},
    {"WORK GLOVES",2,1,5,0,1,0,false},
    {"SILVER RING",3,1,5,1,1,0,false},
    {"RUBY AMULET",4,1,5,2,1,0,false},
    {"HEALTH POTION",5,1,-1,0,0,40,true},
    {"MANA POTION",0,2,-1,0,0,0,true},
    {"HERBS",1,2,-1,0,0,15,true},
    {"BREAD",2,2,-1,0,0,12,true},
    {"APPLE",3,2,-1,0,0,8,true},
    {"FATHER'S CHIPPED SWORD",0,0,0,3,0,0,false}, // weathered starter blade
    {"PLAIN TUNIC",0,1,3,0,1,0,false}, // reuses armor icon
    {"WOOD",4,2,-1,0,0,0,false},
    {"WOOD WALL",0,0,-1,0,0,0,false},
    {"WORKBENCH",0,0,-1,0,0,0,false}
}};
inline constexpr const Item& item(int id){
    return ITEMS[static_cast<size_t>(id>=0 && id<static_cast<int>(ITEMS.size())?id:0)];
}
inline constexpr int BASE_ATTACK=2;
inline constexpr int BASE_DEFENSE=0;
inline constexpr int ENEMY_ATTACK=14;
inline constexpr int ENEMY_DEFENSE=1;
inline constexpr int ENEMY_HEALTH=10;
inline int attack(const std::array<int,6>& worn){
    int result=BASE_ATTACK;
    for(size_t i=0;i<worn.size();i++){
        const auto& data=item(worn[i]);
        if(data.slot==static_cast<int>(i))result+=data.attack;
    }
    return result;
}
inline int defense(const std::array<int,6>& worn){
    int result=BASE_DEFENSE;
    for(size_t i=0;i<worn.size();i++){
        const auto& data=item(worn[i]);
        if(data.slot==static_cast<int>(i))result+=data.defense;
    }
    return result;
}
inline constexpr int hitDamage(int attackValue,int defenseValue){
    // Even a well-armored target takes at least one damage.
    return std::max(1,attackValue-std::max(0,defenseValue));
}
inline bool equip(std::array<int,24>& bag,std::array<int,6>& worn,int bagIndex){
    if(bagIndex<0||bagIndex>=static_cast<int>(bag.size()))return false;
    const int id=bag[static_cast<size_t>(bagIndex)];
    const int slot=item(id).slot;
    if(slot<0||slot>=static_cast<int>(worn.size()))return false;
    std::swap(bag[static_cast<size_t>(bagIndex)],worn[static_cast<size_t>(slot)]);
    return true;
}
inline constexpr int STACK_LIMIT=99;
inline constexpr int WOOD_ID=19;
inline constexpr int WOOD_WALL_ID=20;
inline constexpr int WORKBENCH_ID=21;
inline constexpr int WOOD_WALL_COST=2;
inline constexpr int WORKBENCH_COST=6;
inline constexpr bool stackable(int id){return id==WOOD_ID || id==WOOD_WALL_ID || id==WORKBENCH_ID || (id>0 && id<static_cast<int>(ITEMS.size()) && item(id).consumable);}
inline bool addToBag(std::array<int,24>& bag,std::array<int,24>& counts,int id,int amount=1){
    if(id<=0||id>=static_cast<int>(ITEMS.size())||amount<=0)return false;
    if(stackable(id)){
        for(size_t i=0;i<16;i++)if(bag[i]==id && counts[i]<STACK_LIMIT){
            const int moved=std::min(amount,STACK_LIMIT-counts[i]);counts[i]+=moved;amount-=moved;
            if(amount==0)return true;
        }
    }
    for(size_t i=0;i<16;i++)if(bag[i]==0){
        const int placed=stackable(id)?std::min(amount,STACK_LIMIT):1;
        bag[i]=id;counts[i]=placed;amount-=placed;
        if(amount==0)return true;
        if(!stackable(id))return false;
    }
    return false;
}
// Crafting is an atomic inventory transaction. Inputs can be in either
// backpack or quickbar; failed crafts never discard resources.
enum class CraftResult { CRAFTED, NOT_ENOUGH_WOOD, BAG_FULL, INVALID_RECIPE };
inline int countItem(const std::array<int,24>& bag,
                     const std::array<int,24>& counts,
                     const std::array<int,8>& quick,
                     const std::array<int,8>& quickCounts,int id){
    int amount=0;
    for(size_t i=0;i<16;i++)if(bag[i]==id)amount+=counts[i];
    for(size_t i=0;i<quick.size();i++)if(quick[i]==id)amount+=quickCounts[i];
    return amount;
}
inline CraftResult craftWoodItem(std::array<int,24>& bag,
                                std::array<int,24>& counts,
                                std::array<int,8>& quick,
                                std::array<int,8>& quickCounts,int resultId){
    const int cost=resultId==WOOD_WALL_ID?WOOD_WALL_COST:
                   resultId==WORKBENCH_ID?WORKBENCH_COST:0;
    if(cost==0)return CraftResult::INVALID_RECIPE;
    if(countItem(bag,counts,quick,quickCounts,WOOD_ID)<cost)
        return CraftResult::NOT_ENOUGH_WOOD;
    auto newBag=bag,newCounts=counts;
    auto newQuick=quick,newQuickCounts=quickCounts;
    int needed=cost;
    for(size_t i=0;i<16 && needed>0;i++){
        if(newBag[i]!=WOOD_ID)continue;
        const int taken=std::min(needed,newCounts[i]);
        newCounts[i]-=taken;needed-=taken;
        if(newCounts[i]==0)newBag[i]=0;
    }
    for(size_t i=0;i<newQuick.size() && needed>0;i++){
        if(newQuick[i]!=WOOD_ID)continue;
        const int taken=std::min(needed,newQuickCounts[i]);
        newQuickCounts[i]-=taken;needed-=taken;
        if(newQuickCounts[i]==0)newQuick[i]=0;
    }
    if(!addToBag(newBag,newCounts,resultId,1))
        return CraftResult::BAG_FULL;
    bag=newBag;counts=newCounts;quick=newQuick;quickCounts=newQuickCounts;
    return CraftResult::CRAFTED;
}
inline bool addToBag(std::array<int,24>& bag,int id){
    std::array<int,24> counts{};for(size_t i=0;i<bag.size();++i)counts[i]=bag[i]?1:0;
    return addToBag(bag,counts,id,1);
}
} // namespace equipment
