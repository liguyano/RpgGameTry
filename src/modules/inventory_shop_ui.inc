// inventory_shop_ui.inc — implementation fragment; included inside main.cpp's anonymous namespace.
// Keep the relative include order when refactoring dependencies.
// First-playable inventory: item ids are fixed positions on items.png.
// Inventory, shop and combat share one authoritative definition per item.
inline const equipment::Item& itemView(int id){return equipment::item(id);}
void useInventoryItem(World& world,int index){
    if(index<0||index>=int(world.bag.size()))return;
    const int id=world.bag[size_t(index)];
    if(id<=0)return;
    const auto& def=itemView(id);
    if(def.consumable){
        // Mana regeneration will be added when a mana system exists; do not
        // consume a mana potion for no effect.
        if(def.heal==0 || world.hero.hp>=MAX_HEALTH)return;
        world.hero.hp=std::min(MAX_HEALTH,world.hero.hp+def.heal);
        if(world.bagCount[size_t(index)]>1) --world.bagCount[size_t(index)];
        else {world.bag[size_t(index)]=0;world.bagCount[size_t(index)]=0;}
    }else if(def.slot>0){
        // Armor, shield, helmet, boots and accessories remain equippable.
        const int old=world.equipped[size_t(def.slot)];
        if(equipment::equip(world.bag,world.equipped,index)){
            world.bagCount[size_t(index)]=old>0?1:0;
        }
    } // Weapons are assigned to the quick bar instead of an equipment slot.
}
bool useQuickSlot(World& world,int slot){
    if(slot<0||slot>=int(world.quickSlots.size()))return false;
    world.quickSelected=slot;
    const int id=world.quickSlots[size_t(slot)];
    if(!id)return false;
    if(itemView(id).consumable){
        const auto& def=itemView(id);
        if(def.heal<=0 || world.hero.hp>=MAX_HEALTH)return false;
        world.hero.hp=std::min(MAX_HEALTH,world.hero.hp+def.heal);
        if(world.quickCount[size_t(slot)]>1)--world.quickCount[size_t(slot)];
        else {world.quickSlots[size_t(slot)]=0;world.quickCount[size_t(slot)]=0;}
        return true;
    }
    return false;
}
void assignInventoryToQuickSlot(World& world,int slot,int sourceIndex){
    if(slot<0||slot>=int(world.quickSlots.size()) ||
       sourceIndex<0||sourceIndex>=int(world.bag.size()))return;
    const int id=world.bag[size_t(sourceIndex)];
    if(id>0){
        if(world.quickSlots[size_t(slot)]==id && equipment::stackable(id) &&
           world.quickCount[size_t(slot)]<equipment::STACK_LIMIT){
            const int moved=std::min(world.bagCount[size_t(sourceIndex)],
                                     equipment::STACK_LIMIT-world.quickCount[size_t(slot)]);
            world.quickCount[size_t(slot)]+=moved;
            world.bagCount[size_t(sourceIndex)]-=moved;
            if(world.bagCount[size_t(sourceIndex)]==0)world.bag[size_t(sourceIndex)]=0;
        }else{
            std::swap(world.quickSlots[size_t(slot)],world.bag[size_t(sourceIndex)]);
            std::swap(world.quickCount[size_t(slot)],world.bagCount[size_t(sourceIndex)]);
        }
        world.quickSelected=slot;
        world.inventorySelection=sourceIndex;
    }
}
void swapBagCells(World& world,int a,int b){
    if(a<0||a>=16||b<0||b>=16||a==b)return;
    std::swap(world.bag[size_t(a)],world.bag[size_t(b)]);
    std::swap(world.bagCount[size_t(a)],world.bagCount[size_t(b)]);
    world.inventorySelection=b;
}
void swapQuickSlots(World& world,int a,int b){
    if(a<0||a>=8||b<0||b>=8||a==b)return;
    std::swap(world.quickSlots[size_t(a)],world.quickSlots[size_t(b)]);
    std::swap(world.quickCount[size_t(a)],world.quickCount[size_t(b)]);
    world.quickSelected=b;
}
void moveQuickToBag(World& world,int quick,int bag){
    if(quick<0||quick>=8||bag<0||bag>=16)return;
    if(world.quickSlots[size_t(quick)]==world.bag[size_t(bag)] &&
       equipment::stackable(world.bag[size_t(bag)]) &&
       world.bagCount[size_t(bag)]<equipment::STACK_LIMIT){
        const int moved=std::min(world.quickCount[size_t(quick)],
                                 equipment::STACK_LIMIT-world.bagCount[size_t(bag)]);
        world.bagCount[size_t(bag)]+=moved;world.quickCount[size_t(quick)]-=moved;
        if(world.quickCount[size_t(quick)]==0)world.quickSlots[size_t(quick)]=0;
    }else{
        std::swap(world.quickSlots[size_t(quick)],world.bag[size_t(bag)]);
        std::swap(world.quickCount[size_t(quick)],world.bagCount[size_t(bag)]);
    }
    world.inventorySelection=bag;
    world.quickSelected=quick;
}
void moveBagToQuick(World& world,int bag,int quick){
    if(bag<0||bag>=16||quick<0||quick>=8)return;
    if(world.bag[size_t(bag)]==world.quickSlots[size_t(quick)] &&
       equipment::stackable(world.bag[size_t(bag)]) &&
       world.quickCount[size_t(quick)]<equipment::STACK_LIMIT){
        const int moved=std::min(world.bagCount[size_t(bag)],
                                 equipment::STACK_LIMIT-world.quickCount[size_t(quick)]);
        world.quickCount[size_t(quick)]+=moved;world.bagCount[size_t(bag)]-=moved;
        if(world.bagCount[size_t(bag)]==0)world.bag[size_t(bag)]=0;
    }else{
        std::swap(world.bag[size_t(bag)],world.quickSlots[size_t(quick)]);
        std::swap(world.bagCount[size_t(bag)],world.quickCount[size_t(quick)]);
    }
    world.inventorySelection=bag;
    world.quickSelected=quick;
}
// Backpack crafting: two recipes, clicked directly in the inventory UI.
void craftInventoryRecipe(World& world,int resultId){
    const auto status=equipment::craftWoodItem(
        world.bag,world.bagCount,world.quickSlots,world.quickCount,resultId);
    switch(status){
        case equipment::CraftResult::CRAFTED:
            world.craftingFeedback=resultId==equipment::WOOD_WALL_ID
                ?"CRAFTED: WOOD WALL":"CRAFTED: WORKBENCH";break;
        case equipment::CraftResult::NOT_ENOUGH_WOOD:
            world.craftingFeedback="NOT ENOUGH WOOD";break;
        case equipment::CraftResult::BAG_FULL:
            world.craftingFeedback="BACKPACK FULL";break;
        default: world.craftingFeedback="UNKNOWN RECIPE";break;
    }
    world.inventoryDragSource=-1;
    world.inventoryDragQuickSource=-1;
}
void clickInventory(World& world,float x,float y){
    // Open a separate, expandable crafting window instead of crafting
    // straight from the backpack. No inventory drag begins on this click.
    if(x>=83.f && x<529.f && y>=435.f && y<480.f){
        world.craftingOpen=true;
        world.craftingFeedback.clear();
        world.inventoryDragSource=-1;
        world.inventoryDragQuickSource=-1;
        return;
    }
    constexpr float gridX=80.f,gridY=230.f,step=58.f;
    // Backpack rows: clicking a second cell swaps the two items.
    if(x>=gridX&&x<gridX+8*step&&y>=gridY&&y<gridY+2*step){
        const int col=int((x-gridX)/step),row=int((y-gridY)/step);
        const int cell=row*8+col;
        if(world.inventoryDragQuickSource>=0){
            moveQuickToBag(world,world.inventoryDragQuickSource,cell);
            world.inventoryDragQuickSource=-1;
            world.inventoryDragSource=-1;
        }else if(world.inventoryDragSource>=0 &&
                 world.inventoryDragSource<16 &&
                 world.inventoryDragSource!=cell){
            swapBagCells(world,world.inventoryDragSource,cell);
            world.inventoryDragSource=-1;
        }else{
            world.inventorySelection=cell;
            world.inventoryDragSource=cell;
            world.inventoryDragQuickSource=-1;
        }
        return;
    }
    // Bottom row is the quickbar. Clicking a second quick slot swaps items.
    if(x>=gridX&&x<gridX+8*step&&y>=gridY+2*step&&y<gridY+3*step){
        const int slot=std::clamp(int((x-gridX)/step),0,7);
        if(world.inventoryDragSource>=0 && world.inventoryDragSource<16){
            moveBagToQuick(world,world.inventoryDragSource,slot);
            world.inventoryDragSource=-1;
            world.inventoryDragQuickSource=-1;
        }else if(world.inventoryDragQuickSource>=0 &&
                 world.inventoryDragQuickSource!=slot){
            swapQuickSlots(world,world.inventoryDragQuickSource,slot);
            world.inventoryDragQuickSource=-1;
        }else{
            world.quickSelected=slot;
            world.inventoryDragQuickSource=slot;
            world.inventoryDragSource=-1;
        }
        return;
    }
    // Armor and accessories remain equippable; weapon slot is removed.
    constexpr std::array<SDL_FPoint,5> gearPos{{
        {615.f,235.f},{704.f,174.f},{814.f,235.f},
        {814.f,315.f},{704.f,395.f}
    }};
    constexpr int gearIndex[5]={1,2,3,4,5};
    for(int i=0;i<5;i++){
        const float gx=gearPos[size_t(i)].x,gy=gearPos[size_t(i)].y;
        if(x>=gx&&x<gx+58.f&&y>=gy&&y<gy+58.f){
            const int slot=gearIndex[i];
            if(world.equipped[size_t(slot)]){
                for(int j=0;j<16;j++)if(world.bag[size_t(j)]==0){
                    world.bag[size_t(j)]=world.equipped[size_t(slot)];
                    world.bagCount[size_t(j)]=1;
                    world.equipped[size_t(slot)]=0;
                    break;
                }
            }
            return;
        }
    }
}
void finishInventoryDrag(World& world,float x,float y){
    constexpr float gridX=80.f,gridY=230.f,step=58.f;
    const bool inGrid=x>=gridX&&x<gridX+8*step;
    if(!inGrid)return;
    if(world.inventoryDragSource>=0 && world.inventoryDragSource<16){
        if(y>=gridY&&y<gridY+2*step){
            const int col=std::clamp(int((x-gridX)/step),0,7);
            const int row=std::clamp(int((y-gridY)/step),0,1);
            swapBagCells(world,world.inventoryDragSource,row*8+col);
            world.inventoryDragSource=-1;
        }else if(y>=gridY+2*step&&y<gridY+3*step){
            const int slot=std::clamp(int((x-gridX)/step),0,7);
            moveBagToQuick(world,world.inventoryDragSource,slot);
            world.inventoryDragSource=-1;
        }
    }else if(world.inventoryDragQuickSource>=0){
        const int slot=world.inventoryDragQuickSource;
        if(y>=gridY&&y<gridY+2*step){
            const int col=std::clamp(int((x-gridX)/step),0,7);
            const int row=std::clamp(int((y-gridY)/step),0,1);
            moveQuickToBag(world,slot,row*8+col);
            world.inventoryDragQuickSource=-1;
        }else if(y>=gridY+2*step&&y<gridY+3*step){
            const int target=std::clamp(int((x-gridX)/step),0,7);
            swapQuickSlots(world,slot,target);
            world.inventoryDragQuickSource=-1;
        }
    }
}
void atlasImage(SDL_Renderer* renderer,SDL_Texture* texture,
                float sx,float sy,float sw,float sh,
                float x,float y,float w,float h,float refW,float refH){
    if(!texture)return;
    float tw=0.f,th=0.f;
    if(!SDL_GetTextureSize(texture,&tw,&th)||tw<=0||th<=0)return;
    const SDL_FRect source{sx*tw/refW,sy*th/refH,sw*tw/refW,sh*th/refH};
    const SDL_FRect destination{x,y,w,h};
    SDL_RenderTexture(renderer,texture,&source,&destination);
}
void itemIcon(SDL_Renderer* renderer,const ArtAssets& art,int id,float x,float y,float size){
    if(id<=0)return;
    // Wood is a world resource with its own standalone sprite, not an icon
    // in the original equipment atlas. Use the exact same wood.png in drops
    // and backpack slots so collected wood is always visibly identifiable.
    if(id==equipment::WOOD_ID){
        if(art.wood){
            const SDL_FRect dst{x,y,size,size};
            SDL_RenderTexture(renderer,art.wood,nullptr,&dst);
        }else if(art.itemsAtlas){
            const SDL_FRect dst{x,y,size,size};
            SDL_RenderTexture(renderer,art.itemsAtlas,nullptr,&dst);
        }
        return;
    }
    if(id==equipment::WOOD_WALL_ID){
        // Use the center of the front panel from the wall three-view atlas.
        atlasImage(renderer,art.woodWall,822.f,126.f,528.f,516.f,
                   x,y,size,size,2172.f,724.f);
        return;
    }
    if(id==equipment::WORKBENCH_ID){
        if(art.workbench){
            const SDL_FRect dst{x,y,size,size};
            SDL_RenderTexture(renderer,art.workbench,nullptr,&dst);
        }
        return;
    }
    if(!art.itemsAtlas)return;
    const auto& info=itemView(id);
    // First three rows of items.png have six centered icons per row.
    // Crop well inside each tile to exclude neighbouring art.
    constexpr float centersX[6]={141.f,365.f,586.f,810.f,1037.f,1253.f};
    constexpr float centersY[3]={109.f,278.f,447.f};
    // The starter blade shares the iron-sword atlas cell, but its faded
    // rusty tint keeps it visually distinct without a new texture asset.
    if(id==17)SDL_SetTextureColorMod(art.itemsAtlas,170,130,94);
    atlasImage(renderer,art.itemsAtlas,
               centersX[info.iconColumn]-77.f,centersY[info.iconRow]-73.f,154.f,146.f,
               x,y,size,size,1408.f,1024.f);
    if(id==17)SDL_SetTextureColorMod(art.itemsAtlas,255,255,255);
}
void uiBox(SDL_Renderer* renderer,float x,float y,float w,float h,
           bool bright=false){
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
    // Lighten inventory panels only; keep the separate shop and HUD styles.
    SDL_SetRenderDrawColor(renderer,bright?61:19,bright?69:25,
                           bright?78:36,bright?246:242);
    SDL_FRect fill{x,y,w,h};
    SDL_RenderFillRect(renderer,&fill);
    SDL_SetRenderDrawColor(renderer,bright?233:197,bright?201:159,
                           bright?145:91,255);
    SDL_RenderRect(renderer,&fill);
    SDL_FRect inner{x+4.f,y+4.f,w-8.f,h-8.f};
    SDL_SetRenderDrawColor(renderer,bright?158:104,bright?145:87,
                           bright?121:67,245);
    SDL_RenderRect(renderer,&inner);
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
}
void drawQuickbar(SDL_Renderer* renderer,const World& w,const ArtAssets& art){
    // Draw during play as well as in the inventory screen.
    uiBox(renderer,271.f,528.f,418.f,76.f);
    for(int i=0;i<8;i++){
        const float x=281.f+50.f*i,y=541.f;
        uiBox(renderer,x,y,46.f,51.f);
        itemIcon(renderer,art,w.quickSlots[size_t(i)],x+6.f,y+3.f,34.f);
        if(i==w.quickSelected){
            color(renderer,240,211,116);
            SDL_FRect selected{x-2.f,y-2.f,50.f,55.f};
            SDL_RenderRect(renderer,&selected);
        }
        fillText(renderer,std::to_string(i+1),int(x+18),int(y+40),1,240,207,147);
    }
}
// Both mouse hit testing and rendering share the same item row rectangles.
int shopItemAt(float x,float y){
    constexpr float left=204.f,right=730.f,top=192.f,stride=45.f;
    if(x<left||x>=right||y<top)return -1;
    const int row=int((y-top)/stride);
    if(row<0||row>=int(SHOP_GOODS.size()))return -1;
    return y<top+float(row)*stride+43.f?row:-1;
}
bool shopCloseAt(float x,float y){
    return x>=715.f&&x<=765.f&&y>=119.f&&y<=165.f;
}
void purchaseShopSelection(World& world){
    const PurchaseResult outcome=buyShopItem(world,world.shopSelection);
    world.shopFeedback=outcome==PurchaseResult::BOUGHT?"PURCHASE COMPLETE":
        outcome==PurchaseResult::NO_GOLD?"NOT ENOUGH GOLD":
        outcome==PurchaseResult::BAG_FULL?"BACKPACK IS FULL":"CANNOT BUY ITEM";
}
void handleShopClick(World& world,float x,float y){
    if(shopCloseAt(x,y)){world.shopMenu=false;return;}
    const int selected=shopItemAt(x,y);
    if(selected>=0){
        world.shopSelection=selected;
        purchaseShopSelection(world);
    }
}

void drawShopMenu(SDL_Renderer* r,const World& w,const ArtAssets& art){
    SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r,4,9,16,205);
    SDL_FRect dim{0.f,0.f,float(WIDTH),float(HEIGHT)};
    SDL_RenderFillRect(r,&dim);
    SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_NONE);
    uiBox(r,176.f,102.f,608.f,460.f);
    fillText(r,"GENERAL STORE",225,131,4,246,207,138);
    uiBox(r,717.f,120.f,46.f,43.f);
    fillText(r,"X",732,129,3,246,207,138);
    fillText(r,"GOLD: "+std::to_string(w.gold),565,143,2,244,211,143);
    for(int i=0;i<int(SHOP_GOODS.size());i++){
        const int id=SHOP_GOODS[size_t(i)];
        const int x=217,y=200+45*i;
        if(i==w.shopSelection){
            uiBox(r,float(x-13),float(y-8),526.f,43.f);
        }
        itemIcon(r,art,id,float(x),float(y-3),34.f);
        fillText(r,itemView(id).name,x+68,y+4,2,239,218,183);
        fillText(r,std::to_string(SHOP_PRICES[size_t(i)])+" G",x+425,y+4,2,243,198,107);
    }
    fillText(r,w.shopFeedback.empty()?"MOUSE: CLICK TO BUY   X: CLOSE   UP/DOWN + E: BUY":w.shopFeedback,
             218,528,2,241,204,151);
}

void drawInventory(SDL_Renderer* renderer,const World& w,const ArtAssets& art){
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer,18,22,30,138);
    SDL_FRect shade{0.f,0.f,float(WIDTH),float(HEIGHT)};
    SDL_RenderFillRect(renderer,&shade);
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    uiBox(renderer,54.f,112.f,513.f,407.f,true);
    uiBox(renderer,599.f,112.f,305.f,407.f,true);
    atlasImage(renderer,art.uiAtlas,95,0,370,142,114,120,390,91,1408,1024);
    atlasImage(renderer,art.uiAtlas,610,0,250,145,633,122,242,92,1408,1024);
    fillText(renderer,"BACKPACK",87,183,3,255,238,187);
    fillText(renderer,"CHARACTER",675,151,2,255,238,187);
    // Two backpack rows.
    for(int i=0;i<16;i++){
        const int col=i%8,row=i/8;
        const float x=80.f+float(col)*58.f,y=230.f+float(row)*58.f;
        uiBox(renderer,x,y,52.f,52.f,true);
        itemIcon(renderer,art,w.bag[size_t(i)],x+5.f,y+5.f,42.f);
        if(w.bagCount[size_t(i)]>1)fillText(renderer,std::to_string(w.bagCount[size_t(i)]),
            int(x+31.f),int(y+37.f),1,255,255,255);
        if(i==w.inventorySelection){
            color(renderer,(w.inventoryDragSource==i)?255:253,
                             (w.inventoryDragSource==i)?170:222,
                             (w.inventoryDragSource==i)?70:112);
            SDL_FRect chosen{x-2.f,y-2.f,56.f,56.f};
            SDL_RenderRect(renderer,&chosen);
        }
    }
    // Bottom row of the same grid is the only quickbar.
    fillText(renderer,"QUICK BAR",87,407,1,240,207,147);
    for(int i=0;i<8;i++){
        const float x=80.f+float(i)*58.f,y=346.f;
        uiBox(renderer,x,y,52.f,52.f,true);
        itemIcon(renderer,art,w.quickSlots[size_t(i)],x+5.f,y+4.f,42.f);
        if(w.quickCount[size_t(i)]>1)fillText(renderer,std::to_string(w.quickCount[size_t(i)]),
            int(x+31.f),int(y+37.f),1,255,255,255);
        fillText(renderer,std::to_string(i+1),int(x+39.f),int(y+39.f),1,240,207,147);
        if(i==w.quickSelected){
            color(renderer,240,211,116);
            SDL_FRect chosen{x-2.f,y-2.f,56.f,56.f};
            SDL_RenderRect(renderer,&chosen);
        }
    }
    if(w.inventoryMouseHeld){
        int draggedId=0;
        if(w.inventoryDragSource>=0 && w.inventoryDragSource<16)
            draggedId=w.bag[size_t(w.inventoryDragSource)];
        else if(w.inventoryDragQuickSource>=0 &&
                w.inventoryDragQuickSource<int(w.quickSlots.size()))
            draggedId=w.quickSlots[size_t(w.inventoryDragQuickSource)];
        if(draggedId>0){
            SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
            SDL_SetTextureAlphaMod(art.itemsAtlas,190);
            itemIcon(renderer,art,draggedId,w.inventoryMouseX-22.f,
                     w.inventoryMouseY-22.f,44.f);
            SDL_SetTextureAlphaMod(art.itemsAtlas,255);
            SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
            color(renderer,255,220,120);
            SDL_FRect cursorOutline{w.inventoryMouseX-24.f,w.inventoryMouseY-24.f,48.f,48.f};
            SDL_RenderRect(renderer,&cursorOutline);
        }
    }
    paper_doll::draw(renderer,art.heroParts,art.heroArmor,
                     Vec2{756.f,303.f},Vec2{0.f,1.f},false,0.f,
                     w.equipped[3]!=0);
    constexpr std::array<const char*,5> labels{{"SHIELD","HELM","ARMOR","BOOTS","OTHER"}};
    constexpr std::array<SDL_FPoint,5> gearPos{{
        {615.f,235.f},{704.f,174.f},{814.f,235.f},
        {814.f,315.f},{704.f,395.f}
    }};
    constexpr int gearIndex[5]={1,2,3,4,5};
    for(int i=0;i<5;i++){
        const float x=gearPos[size_t(i)].x,y=gearPos[size_t(i)].y;
        uiBox(renderer,x,y,58.f,58.f,true);
        itemIcon(renderer,art,w.equipped[size_t(gearIndex[i])],x+6.f,y+4.f,46.f);
        fillText(renderer,labels[size_t(i)],int(x-2),int(y+60),1,201,180,127);
    }
    // One entry point. Future recipes belong in the crafting window.
    uiBox(renderer,83.f,435.f,446.f,45.f,true);
    fillText(renderer,"CRAFTING  -  OPEN RECIPES",120,450,2,244,219,175);
    fillText(renderer,"DRAG ITEMS TO QUICK BAR TO EQUIP BUILDINGS",86,488,1,240,204,147);
}


// Recipe catalog: more entries can be appended without changing backpack
// hitboxes or layout. All recipe IDs are handled by equipment::craftWoodItem.
constexpr std::array<int,2> BACKPACK_RECIPES{{
    equipment::WOOD_WALL_ID,equipment::WORKBENCH_ID
}};
void clickCrafting(World& w,float x,float y){
    if(x>=805.f && x<853.f && y>=114.f && y<160.f){
        w.craftingOpen=false;return;
    }
    if(x>=111.f && x<505.f && y>=208.f &&
       y<208.f+float(BACKPACK_RECIPES.size())*66.f){
        const int index=int((y-208.f)/66.f);
        w.craftingSelection=std::clamp(index,0,int(BACKPACK_RECIPES.size())-1);
        w.craftingFeedback.clear();
        return;
    }
    if(x>=590.f && x<818.f && y>=424.f && y<478.f){
        craftInventoryRecipe(w,BACKPACK_RECIPES[size_t(
            std::clamp(w.craftingSelection,0,int(BACKPACK_RECIPES.size())-1))]);
    }
}
void drawCrafting(SDL_Renderer* r,const World& w,const ArtAssets& art){
    SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r,6,10,17,211);
    const SDL_FRect shade{0.f,0.f,float(WIDTH),float(HEIGHT)};
    SDL_RenderFillRect(r,&shade);
    SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_NONE);
    uiBox(r,84.f,96.f,792.f,425.f,true);
    fillText(r,"CRAFTING",118,124,3,255,232,177);
    uiBox(r,805.f,114.f,48.f,46.f,true);
    fillText(r,"X",821,127,2,255,232,177);
    fillText(r,"RECIPES",118,181,2,241,209,161);
    const int wood=equipment::countItem(w.bag,w.bagCount,w.quickSlots,
                                         w.quickCount,equipment::WOOD_ID);
    for(size_t i=0;i<BACKPACK_RECIPES.size();++i){
        const float y=208.f+float(i)*66.f;
        const int id=BACKPACK_RECIPES[i];
        const int cost=id==equipment::WOOD_WALL_ID?
            equipment::WOOD_WALL_COST:equipment::WORKBENCH_COST;
        uiBox(r,111.f,y,394.f,61.f,int(i)==w.craftingSelection);
        itemIcon(r,art,id,122.f,y+10.f,43.f);
        fillText(r,itemView(id).name,180,int(y+10.f),2,248,221,175);
        fillText(r,"WOOD x"+std::to_string(cost),181,int(y+38.f),1,
                 wood>=cost?157:231,wood>=cost?225:116,147);
    }
    uiBox(r,541.f,195.f,293.f,296.f,true);
    const int id=BACKPACK_RECIPES[size_t(
        std::clamp(w.craftingSelection,0,int(BACKPACK_RECIPES.size())-1))];
    const int cost=id==equipment::WOOD_WALL_ID?
        equipment::WOOD_WALL_COST:equipment::WORKBENCH_COST;
    itemIcon(r,art,id,633.f,218.f,106.f);
    fillText(r,itemView(id).name,573,342,2,245,215,166);
    fillText(r,"WOOD: "+std::to_string(wood)+"/"+std::to_string(cost),
             574,378,2,wood>=cost?156:232,wood>=cost?225:109,142);
    uiBox(r,590.f,424.f,228.f,54.f,wood>=cost);
    fillText(r,"CRAFT",652,438,2,245,214,159);
    if(!w.craftingFeedback.empty())
        fillText(r,w.craftingFeedback,120,485,1,244,210,153);
    else fillText(r,"SELECT RECIPE  /  CLICK CRAFT  /  ESC BACK",
                  120,485,1,232,206,168);
}
