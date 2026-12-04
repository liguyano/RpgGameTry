// world_renderer.inc — implementation fragment; included inside main.cpp's anonymous namespace.
// Keep the relative include order when refactoring dependencies.
void color(SDL_Renderer* r,Uint8 red,Uint8 green,Uint8 blue,Uint8 alpha=255){
    SDL_SetRenderDrawColor(r,red,green,blue,alpha);
}
void rect(SDL_Renderer* r,int x,int y,int w,int h,Uint8 red,Uint8 green,Uint8 blue){
    color(r,red,green,blue);
    SDL_FRect q{float(x),float(y),float(w),float(h)}; SDL_RenderFillRect(r,&q);
}
void outline(SDL_Renderer* r,int x,int y,int w,int h,Uint8 red,Uint8 green,Uint8 blue){
    color(r,red,green,blue);
    SDL_FRect q{float(x),float(y),float(w),float(h)}; SDL_RenderRect(r,&q);
}
void line(SDL_Renderer* r,int x1,int y1,int x2,int y2,Uint8 red,Uint8 green,Uint8 blue){
    color(r,red,green,blue); SDL_RenderLine(r,float(x1),float(y1),float(x2),float(y2));
}
uint32_t noise(int x,int y,int salt=0){
    uint32_t n=static_cast<uint32_t>(x*9781+y*6271+salt*3109);
    n^=n>>16; n*=0x7feb352dU; n^=n>>15; n*=0x846ca68bU; return n^(n>>16);
}
bool inHouse(int tx,int ty){
    return (tx>=3 && tx<=8 && ty>=3 && ty<=7) ||
           (tx>=21 && tx<=26 && ty>=3 && ty<=7) ||
           (tx>=4 && tx<=9 && ty>=14 && ty<=17);
}
bool inTree(int tx,int ty){
    if(tx<1 || ty<1 || tx>=COLS-1 || ty>=ROWS-1) return false;
    if(inHouse(tx,ty)) return false;
    if(tx>=12 && tx<=18) return false;
    if(ty>=9 && ty<=11) return false;
    return noise(tx,ty,13)%17==0;
}
bool pathTile(int tx,int ty){
    return (ty>=9 && ty<=11) || (tx>=14 && tx<=16) ||
           (tx>=5 && tx<=7 && ty>=7 && ty<=10) ||
           (tx>=23 && tx<=24 && ty>=7 && ty<=10);
}
bool solidTile(int tx,int ty){
    if(tx<0||ty<0||tx>=COLS||ty>=ROWS) return true;
    return inHouse(tx,ty) || inTree(tx,ty);
}
bool blocked(Vec2 p,float radius){
    for(int y=static_cast<int>(std::floor((p.y-radius)/TILE));
        y<=static_cast<int>(std::floor((p.y+radius)/TILE));++y)
        for(int x=static_cast<int>(std::floor((p.x-radius)/TILE));
            x<=static_cast<int>(std::floor((p.x+radius)/TILE));++x)
            if(solidTile(x,y) && overlaps(p.x-radius,p.y-radius,2*radius,2*radius,
                                         x*TILE,y*TILE,TILE,TILE)) return true;
    return false;
}
void moveBody(Vec2& p,Vec2 velocity,float dt,float radius){
    Vec2 next{p.x+velocity.x*dt,p.y};
    if(!blocked(next,radius)) p.x=next.x;
    next={p.x,p.y+velocity.y*dt};
    if(!blocked(next,radius)) p.y=next.y;
}
#if RPG_HAS_SDL3_TTF
TTF_Font* gUiTextFont=nullptr;
struct UiTextCacheEntry { SDL_Texture* texture=nullptr; int width=0,height=0; };
std::unordered_map<std::string,UiTextCacheEntry> gUiTextCache;
void setUiTextFont(TTF_Font* font){gUiTextFont=font;}
void clearUiTextCache(){
    for(auto& entry:gUiTextCache)if(entry.second.texture)SDL_DestroyTexture(entry.second.texture);
    gUiTextCache.clear();
}
#endif
void fillText(SDL_Renderer* r,const std::string& text,int x,int y,int scale,
              Uint8 red,Uint8 green,Uint8 blue){
#if RPG_HAS_SDL3_TTF
    if(gUiTextFont && !text.empty()){
        const int safeScale=std::clamp(scale,1,5);
        const float sizeFactor=safeScale==1?.58f:safeScale==2?.76f:safeScale==3?1.f:1.22f;
        const std::string key=text+"|"+std::to_string(red)+","+
            std::to_string(green)+","+std::to_string(blue)+","+std::to_string(safeScale);
        auto it=gUiTextCache.find(key);
        if(it==gUiTextCache.end()){
            SDL_Color tint{red,green,blue,255};
            SDL_Surface* surface=TTF_RenderText_Blended_Wrapped(gUiTextFont,text.c_str(),0,tint,1600);
            if(surface){
                UiTextCacheEntry entry;
                entry.width=surface->w;entry.height=surface->h;
                entry.texture=SDL_CreateTextureFromSurface(r,surface);
                SDL_DestroySurface(surface);
                if(entry.texture){
                    SDL_SetTextureBlendMode(entry.texture,SDL_BLENDMODE_BLEND);
                    it=gUiTextCache.emplace(key,entry).first;
                }
            }
        }
        if(it!=gUiTextCache.end() && it->second.texture){
            SDL_FRect dst{float(x),float(y),float(it->second.width)*sizeFactor,
                          float(it->second.height)*sizeFactor};
            SDL_RenderTexture(r,it->second.texture,nullptr,&dst);
            return;
        }
    }
#endif
    static const std::array<std::pair<char,const char*>,72> glyphs{{
        {'A',"010101111101101"},{'B',"110101110101110"},{'C',"011100100100011"},
        {'D',"110101101101110"},{'E',"111100110100111"},{'F',"111100110100100"},
        {'G',"011100101101011"},{'H',"101101111101101"},{'I',"111010010010111"},
        {'J',"001001001101010"},{'K',"101101110101101"},{'L',"100100100100111"},
        {'M',"101111111101101"},{'N',"101111111111101"},{'O',"010101101101010"},
        {'P',"110101110100100"},{'Q',"010101101111011"},{'R',"110101110101101"},
        {'S',"011100010001110"},{'T',"111010010010010"},{'U',"101101101101111"},
        {'V',"101101101101010"},{'W',"101101111111101"},{'X',"101101010101101"},
        {'Y',"101101010010010"},{'Z',"111001010100111"},
        {'0',"111101101101111"},{'1',"010110010010111"},{'2',"110001111100111"},
        {'3',"110001111001110"},{'4',"101101111001001"},{'5',"111100110001110"},
        {'6',"011100110101010"},{'7',"111001010010010"},{'8',"010101010101010"},
        {'9',"010101011001110"},{':',"000010000010000"},{'/',"001001010100100"},
        {'-',"000000111000000"},{'.',"000000000000010"},{'!',"010010010000010"},
        {' ',"000000000000000"},
        {'a',"000011101111101"},{'b',"100110101101110"},{'c',"000011100100011"},
        {'d',"001011101101011"},{'e',"000010101110011"},{'f',"011100110100100"},
        {'g',"000011101011110"},{'h',"100110101101101"},{'i',"010000010010010"},
        {'j',"001000001101010"},{'k',"100101110110101"},{'l',"110010010010011"},
        {'m',"000110111111101"},{'n',"000110101101101"},{'o',"000010101101010"},
        {'p',"000110101110100"},{'q',"000011101011001"},{'r',"000101110100100"},
        {'s',"000011110011110"},{'t',"010111010010011"},{'u',"000101101101011"},
        {'v',"000101101101010"},{'w',"000101111111010"},{'x',"000101010010101"},
        {'y',"000101101011110"},{'z',"000111001010111"},{'?', "111001010000010"},
        {',', "000000000010100"},{'\'', "010010000000000"}
    }};
    int start=x;
    for(char ch:text){
        if(ch=='\n'){y+=scale*7;x=start;continue;}
        const char* bits=nullptr;
        for(const auto& g:glyphs)if(g.first==ch){bits=g.second;break;}
        if(bits)for(int iy=0;iy<5;iy++)for(int ix=0;ix<3;ix++)
            if(bits[iy*3+ix]=='1')rect(r,x+ix*scale,y+iy*scale,scale,scale,red,green,blue);
        x+=scale*4;
    }
}
// First open-world river prototype: a persistent meandering north/south
// channel east of the sandbox entrance. All coordinates are world-space,
// so camera motion and 1024px chunk boundaries cannot move the river.
float sandboxRiverCenter(float worldY){
    return 510.f + 70.f*std::sin(worldY/235.f)
                 + 19.f*std::sin(worldY/73.f + .65f);
}
float sandboxRiverHalfWidth(float worldY){
    return 62.f + 9.f*std::sin(worldY/151.f + 1.3f);
}
bool sandboxRiverNear(float worldX,float worldY,float margin=0.f){
    return std::abs(worldX-sandboxRiverCenter(worldY)) <
           sandboxRiverHalfWidth(worldY)+margin;
}
// Dynamic water is rendered after static cached ground, keeping the costly
// ground chunks cached. The narrow stripes form smooth banks; sparse highlights
// flow downstream using world.time and remain fixed to the river in world space.
void drawSandboxRiver(SDL_Renderer* r,const World& w){
    // Stylized pixel-water river: the terrain stays in cached chunks, but
    // low-resolution moving water patches and reflective ripples are drawn
    // only inside the currently visible river. No additional assets required.
    const float camX=w.hero.pos.x-WIDTH*.5f;
    const float camY=w.hero.pos.y-HEIGHT*.5f;
    constexpr int pixelW=7, pixelH=5;
    const int first=int(std::floor(camY/float(pixelH)))*pixelH-pixelH;
    const int last=int(std::ceil((camY+HEIGHT)/float(pixelH)))*pixelH+pixelH;
    // Keep a continuous waterline with fixed-width banks.
    for(int y=first;y<=last;y+=pixelH){
        const float wy=float(y);
        const float cx=sandboxRiverCenter(wy)-camX;
        const float half=sandboxRiverHalfWidth(wy);
        if(cx+half+12.f<0.f || cx-half-12.f>WIDTH)continue;
        const float sy=wy-camY;
        SDL_FRect bank{cx-half-8.f,sy,half*2.f+16.f,float(pixelH)+.25f};
        SDL_SetRenderDrawColor(r,112,99,73,255);
        SDL_RenderFillRect(r,&bank);
        SDL_FRect shallowBase{cx-half-3.f,sy,half*2.f+6.f,float(pixelH)+.25f};
        SDL_SetRenderDrawColor(r,71,142,153,255);
        SDL_RenderFillRect(r,&shallowBase);
        // Dark-blue riverbed under every dynamic pixel patch.
        SDL_FRect bed{cx-half,sy,half*2.f,float(pixelH)+.25f};
        SDL_SetRenderDrawColor(r,25,97,124,255);
        SDL_RenderFillRect(r,&bed);
        // Fixed world grid makes water pixels stable during camera movement.
        const int x0=int(std::floor((sandboxRiverCenter(wy)-half)/pixelW))*pixelW;
        const int x1=int(std::ceil((sandboxRiverCenter(wy)+half)/pixelW))*pixelW;
        for(int x=x0;x<x1;x+=pixelW){
            const float left=std::max(float(x),sandboxRiverCenter(wy)-half);
            const float right=std::min(float(x+pixelW),sandboxRiverCenter(wy)+half);
            if(right<=left)continue;
            const float wx=float(x)+pixelW*.5f;
            const float distance=std::abs(wx-sandboxRiverCenter(wy))/half;
            const float downstream=wy-w.time*28.f;
            // Crossed, slowly scrolling bands; small world-locked offsets
            // stop the result looking like equally spaced horizontal stripes.
            const float a=std::sin(wx*.064f+downstream*.085f);
            const float b=std::sin(wx*.117f-downstream*.055f+1.7f);
            const float c=std::sin(wx*.032f+downstream*.14f+2.3f);
            const uint32_t n=sandboxNoise(x/pixelW,y/pixelH,w.sandboxSeed^0x57415445U);
            const float grain=float(n&255U)/255.f-.5f;
            const float pattern=a*.48f+b*.30f+c*.22f+grain*.12f;
            const float bankLight=std::clamp((distance-.55f)/.45f,0.f,1.f);
            const float deep=std::sin(wx*.026f+wy*.018f+2.1f)
                             +.48f*std::sin(wx*.053f-wy*.027f);
            float red=34.f+pattern*13.f+bankLight*31.f-deep*4.f;
            float green=123.f+pattern*28.f+bankLight*29.f-deep*9.f;
            float blue=153.f+pattern*25.f+bankLight*15.f-deep*6.f;
            // A few clusters of bright cyan patches resemble specular
            // reflections instead of uniform lines spread everywhere.
            const float glint=std::sin(wx*.13f+downstream*.19f)
                             *std::sin(wx*.074f-downstream*.115f);
            if(glint>.70f && pattern>.03f && distance<.86f){
                const float strength=(glint-.70f)/.30f;
                red+=35.f*strength;
                green+=63.f*strength;
                blue+=43.f*strength;
            }
            SDL_SetRenderDrawColor(r,Uint8(std::clamp(red,0.f,255.f)),
                                    Uint8(std::clamp(green,0.f,255.f)),
                                    Uint8(std::clamp(blue,0.f,255.f)),255);
            SDL_FRect patch{left-camX,sy,right-left,float(pixelH)+.25f};
            SDL_RenderFillRect(r,&patch);
        }
        // Thin translucent-looking turquoise band at each shallow shoreline.
        SDL_SetRenderDrawColor(r,86,169,169,255);
        SDL_FRect edgeL{cx-half,sy,5.f,float(pixelH)+.25f};
        SDL_FRect edgeR{cx+half-5.f,sy,5.f,float(pixelH)+.25f};
        SDL_RenderFillRect(r,&edgeL);
        SDL_RenderFillRect(r,&edgeR);
    }
    // Deterministic short white/cyan foam flecks advect downstream.
    constexpr float spacing=22.f,speed=26.f;
    const float shift=w.time*speed;
    const int start=int(std::floor((camY-shift)/spacing))-1;
    const int stop=int(std::ceil((camY+HEIGHT-shift)/spacing))+1;
    for(int band=start;band<=stop;band++){
        const float wy=band*spacing+shift;
        const float cx=sandboxRiverCenter(wy),half=sandboxRiverHalfWidth(wy);
        for(int k=0;k<2;k++){
            const uint32_t h=sandboxNoise(band,k,w.sandboxSeed^0x57415645U);
            if(h%5U==0U)continue;
            const float side=float(int((h>>9)%171U)-85)/100.f;
            const float x=cx+side*half;
            if(!sandboxRiverNear(x,wy,-9.f))continue;
            const float sx=x-camX,sy=wy-camY;
            const float length=5.f+float((h>>17)%13U);
            SDL_SetRenderDrawColor(r,159,232,227,255);
            SDL_RenderLine(r,sx-length*.5f,sy,sx+length*.5f,sy-1.f);
            if((h&7U)==1U){
                SDL_SetRenderDrawColor(r,204,244,235,255);
                SDL_FRect spark{sx+2.f,sy+4.f,3.f,2.f};
                SDL_RenderFillRect(r,&spark);
            }
        }
    }
    SDL_SetRenderDrawColor(r,255,255,255,255);
}

// Test courtyard west of the sandbox entrance. These world positions are
// shared by rendering, vegetation avoidance and player collision.
constexpr float SANDBOX_VILLAGE_X=-2790.f;
constexpr float SANDBOX_VILLAGE_Y=-800.f;
constexpr float WALL_LEFT=SANDBOX_VILLAGE_X-65.f;
constexpr float WALL_RIGHT=SANDBOX_VILLAGE_X+village::WORLD_W+65.f;
constexpr float WALL_TOP=SANDBOX_VILLAGE_Y-65.f;
constexpr float WALL_BOTTOM=SANDBOX_VILLAGE_Y+village::WORLD_H+65.f;
bool sandboxVillageContains(Vec2 world,float margin=0.f){
    return world.x>=SANDBOX_VILLAGE_X-margin &&
           world.x<SANDBOX_VILLAGE_X+village::WORLD_W+margin &&
           world.y>=SANDBOX_VILLAGE_Y-margin &&
           world.y<SANDBOX_VILLAGE_Y+village::WORLD_H+margin;
}
Vec2 sandboxVillageLocal(Vec2 world){
    return {world.x-SANDBOX_VILLAGE_X,world.y-SANDBOX_VILLAGE_Y};
}
Vec2 sandboxVillageWorld(Vec2 local){
    return {local.x+SANDBOX_VILLAGE_X,local.y+SANDBOX_VILLAGE_Y};
}
// Experimental two-level hill north of the sandbox spawn. The raised top
// and the walking ramp share a precise footprint with movement collision.
constexpr float HILL_LEFT=116.f,HILL_RIGHT=385.f;
constexpr float HILL_NORTH=-382.f,HILL_SOUTH=-116.f;
constexpr float HILL_RAMP_LEFT=216.f,HILL_RAMP_RIGHT=286.f;
constexpr float HILL_RAMP_END=22.f;
bool sandboxHillOnTop(Vec2 p){
    return p.x>=HILL_LEFT && p.x<=HILL_RIGHT &&
           p.y>=HILL_NORTH && p.y<=HILL_SOUTH;
}
bool sandboxHillArea(Vec2 p,float margin=0.f){
    return (p.x>=HILL_LEFT-margin && p.x<=HILL_RIGHT+margin &&
            p.y>=HILL_NORTH-margin && p.y<=HILL_SOUTH+50.f+margin) ||
           (p.x>=HILL_RAMP_LEFT-margin && p.x<=HILL_RAMP_RIGHT+margin &&
            p.y>=HILL_SOUTH && p.y<=HILL_RAMP_END+margin);
}
bool sandboxHillBlocked(Vec2 from,Vec2 to,float radius){
    const bool onTop=sandboxHillOnTop(from);
    const bool nextTop=sandboxHillOnTop(to);
    // The south-facing earthen ramp is the only route between levels.
    const bool onRamp=to.x>=HILL_RAMP_LEFT+radius &&
                      to.x<=HILL_RAMP_RIGHT-radius &&
                      from.x>=HILL_RAMP_LEFT+radius &&
                      from.x<=HILL_RAMP_RIGHT-radius &&
                      from.y>=HILL_SOUTH-radius-8.f &&
                      to.y>=HILL_SOUTH-radius-8.f;
    if(onTop!=nextTop && !onRamp)return true;
    // Keep the body away from cliff edges, except at the ramp opening.
    if(nextTop && !onRamp &&
       (to.x<HILL_LEFT+radius || to.x>HILL_RIGHT-radius ||
        to.y<HILL_NORTH+radius || to.y>HILL_SOUTH-radius))
        return true;
    return false;
}
// Top surface and ramp are laid over the normal procedural terrain. The
// steep rocky south face is depth-sorted against the hero separately.
void drawSandboxHill(SDL_Renderer* r,const World& w,bool foreground){
    const float camX=w.hero.pos.x-WIDTH*.5f,camY=w.hero.pos.y-HEIGHT*.5f;
    if(HILL_RIGHT+50.f<camX || HILL_LEFT-40.f>camX+WIDTH ||
       HILL_RAMP_END+35.f<camY || HILL_NORTH-35.f>camY+HEIGHT)return;
    constexpr int pixel=8;
    auto tile=[&](float x,float y,float width,float height,
                  Uint8 red,Uint8 green,Uint8 blue){
        SDL_SetRenderDrawColor(r,red,green,blue,255);
        SDL_FRect dst{x-camX,y-camY,width,height};
        SDL_RenderFillRect(r,&dst);
    };
    if(!foreground){
        // Soft dark outline suggests the raised earth on all three sides.
        tile(HILL_LEFT-8.f,HILL_NORTH-8.f,HILL_RIGHT-HILL_LEFT+16.f,
             HILL_SOUTH-HILL_NORTH+18.f,53,91,35);
        // Upper grass uses the same 8px mottled pixel-art vocabulary as
        // the generated meadow, but with warmer/drier highland shades.
        for(int y=int(HILL_NORTH);y<int(HILL_SOUTH);y+=pixel)
            for(int x=int(HILL_LEFT);x<int(HILL_RIGHT);x+=pixel){
                const uint32_t n=sandboxNoise(x/8,y/8,w.sandboxSeed^0x7A11U);
                const int shade=int(n%31U)-15;
                tile(float(x),float(y),8.f,8.f,
                     Uint8(std::clamp(94+shade/3,0,255)),
                     Uint8(std::clamp(155+shade,0,255)),
                     Uint8(std::clamp(59+shade/3,0,255)));
                if((n&15U)==0U)
                    tile(float(x+2),float(y+2),2.f,3.f,67,121,46);
            }
        // Exposed rock strata and a shadow at the foot of the escarpment.
        for(int x=int(HILL_LEFT);x<int(HILL_RIGHT);x+=pixel){
            if(x>=int(HILL_RAMP_LEFT) && x<int(HILL_RAMP_RIGHT))continue;
            const int shade=int(sandboxNoise(x/8,-7,w.sandboxSeed)%31U)-15;
            tile(float(x),HILL_SOUTH,8.f,9.f,
                 Uint8(157+shade/3),Uint8(137+shade/3),Uint8(101+shade/3));
            tile(float(x),HILL_SOUTH+9.f,8.f,17.f,
                 Uint8(116+shade/3),Uint8(103+shade/3),Uint8(83+shade/3));
            tile(float(x),HILL_SOUTH+26.f,8.f,13.f,
                 Uint8(78+shade/3),Uint8(77+shade/3),Uint8(64+shade/3));
            if((x/8)%3==0)tile(float(x+2),HILL_SOUTH+12.f,2.f,13.f,89,84,67);
            tile(float(x),HILL_SOUTH+39.f,8.f,5.f,51,85,37);
        }
        // A visible climbable graded ramp, edged with small stones.
        for(int y=int(HILL_SOUTH);y<int(HILL_RAMP_END);y+=pixel)
            for(int x=int(HILL_RAMP_LEFT);x<int(HILL_RAMP_RIGHT);x+=pixel){
                const uint32_t n=sandboxNoise(x/8,y/8,w.sandboxSeed^0xEA71U);
                const int shade=int(n%25U)-12;
                tile(float(x),float(y),8.f,8.f,
                     Uint8(146+shade),Uint8(124+shade),Uint8(88+shade/2));
                if((n&3U)==0U)tile(float(x+1),float(y+2),5.f,2.f,178,157,113);
            }
        for(int y=int(HILL_SOUTH);y<int(HILL_RAMP_END);y+=16){
            tile(HILL_RAMP_LEFT-7.f,float(y),6.f,9.f,108,106,81);
            tile(HILL_RAMP_RIGHT+1.f,float(y),6.f,9.f,108,106,81);
        }
        tile(HILL_RAMP_LEFT,HILL_SOUTH-4.f,HILL_RAMP_RIGHT-HILL_RAMP_LEFT,4.f,179,161,115);
    }else if(w.hero.pos.y<=HILL_SOUTH+35.f){
        // Raised foreground lip occludes the lower part of a character
        // standing near the cliff on top, not a character below it.
        for(int x=int(HILL_LEFT);x<int(HILL_RIGHT);x+=pixel){
            if(x>=int(HILL_RAMP_LEFT) && x<int(HILL_RAMP_RIGHT))continue;
            tile(float(x),HILL_SOUTH,8.f,8.f,155,140,102);
            tile(float(x),HILL_SOUTH+8.f,8.f,17.f,111,100,79);
        }
    }
}
bool sandboxWallTestArea(float x,float y,float padding=0.f){
    return x>=WALL_LEFT-padding && x<=WALL_RIGHT+padding &&
           y>=WALL_TOP-padding && y<=WALL_BOTTOM+padding;
}
// The test courtyard has two independent gates: animated north (horizontal
// side) and a simple temporarily invisible east (vertical side).
constexpr float GATE_X=(WALL_LEFT+WALL_RIGHT)*.5f;
constexpr float GATE_Y=(WALL_TOP+WALL_BOTTOM)*.5f;
constexpr float H_GATE_WIDTH=82.f,V_GATE_HEIGHT=92.f;
bool sandboxHorizontalGateOpen(const World& w){
    return w.time < w.horizontalGateUntil &&
           (w.time-w.horizontalGateOpenedAt)>=.44f;
}
bool sandboxVerticalGateOpen(const World& w){
    return w.time < w.verticalGateUntil;
}
// Building cells are 32x32 world tiles, shared by placement, renderer,
// hero and monster collision. Pack signed grid coordinates without UB.
uint64_t woodWallKey(int cellX,int cellY){
    return (uint64_t(uint32_t(cellX))<<32)|uint32_t(cellY);
}
bool woodWallHit(const World& w,Vec2 p,float radius){
    constexpr float CELL=32.f;
    const int minX=int(std::floor((p.x-radius)/CELL));
    const int maxX=int(std::floor((p.x+radius)/CELL));
    const int minY=int(std::floor((p.y-radius)/CELL));
    const int maxY=int(std::floor((p.y+radius)/CELL));
    for(int y=minY;y<=maxY;++y)for(int x=minX;x<=maxX;++x)
        if((w.builtWoodWalls.count(woodWallKey(x,y)) ||
            w.builtWorkbenches.count(woodWallKey(x,y))) &&
           p.x+radius>float(x)*CELL && p.x-radius<float(x+1)*CELL &&
           p.y+radius>float(y)*CELL && p.y-radius<float(y+1)*CELL)
            return true;
    return false;
}
bool sandboxEnclosureBlocked(const World& w,Vec2 p,float radius){
    auto hit=[&](float l,float t,float rr,float b){
        return p.x+radius>l && p.x-radius<rr &&
               p.y+radius>t && p.y-radius<b;
    };
    const bool northGate=sandboxHorizontalGateOpen(w);
    const bool eastGate=sandboxVerticalGateOpen(w);
    constexpr float thick=20.f;
    const bool north=(northGate
        ?hit(WALL_LEFT-10.f,WALL_TOP-10.f,GATE_X-H_GATE_WIDTH*.5f,WALL_TOP+10.f) ||
         hit(GATE_X+H_GATE_WIDTH*.5f,WALL_TOP-10.f,WALL_RIGHT+10.f,WALL_TOP+10.f)
        :hit(WALL_LEFT-10.f,WALL_TOP-10.f,WALL_RIGHT+10.f,WALL_TOP+10.f));
    const bool east=(eastGate
        ?hit(WALL_RIGHT-10.f,WALL_TOP,WALL_RIGHT+10.f,GATE_Y-V_GATE_HEIGHT*.5f) ||
         hit(WALL_RIGHT-10.f,GATE_Y+V_GATE_HEIGHT*.5f,WALL_RIGHT+10.f,WALL_BOTTOM)
        :hit(WALL_RIGHT-10.f,WALL_TOP,WALL_RIGHT+10.f,WALL_BOTTOM));
    return north ||
           hit(WALL_LEFT-10.f,WALL_BOTTOM-10.f,WALL_RIGHT+10.f,WALL_BOTTOM+10.f) ||
           hit(WALL_LEFT-10.f,WALL_TOP,WALL_LEFT+10.f,WALL_BOTTOM) || east;
}
bool sandboxWallBlocked(const World& w,Vec2 p,float radius){
    return woodWallHit(w,p,radius) || sandboxEnclosureBlocked(w,p,radius);
}
bool interactSandboxGate(World& w){
    if(w.scene!=Scene::SANDBOX)return false;
    const Vec2 p=w.hero.pos;
    // Can activate from either side, with no need to point the hero at it.
    if(std::abs(p.x-GATE_X)<H_GATE_WIDTH*.5f+33.f &&
       std::abs(p.y-WALL_TOP)<75.f){
        w.horizontalGateOpenedAt=w.time;
        w.horizontalGateUntil=w.time+5.6f;
        return true;
    }
    if(std::abs(p.y-GATE_Y)<V_GATE_HEIGHT*.5f+31.f &&
       std::abs(p.x-WALL_RIGHT)<76.f){
        w.verticalGateUntil=w.time+5.0f;
        return true;
    }
    return false;
}
// Match the wooden building blocks' near-front 3D projection. Stone walls
// use real roof/south/east quads rather than stretching one flat sprite.
struct StoneWallVertex3 {float x,y,z;};
SDL_FPoint projectStoneWall(StoneWallVertex3 p,Vec2 camera){
    return {p.x-camera.x,p.y-.71875f*p.z-camera.y};
}
void drawStoneWallFace(SDL_Renderer* r,SDL_Texture* texture,Vec2 camera,
                       StoneWallVertex3 a,StoneWallVertex3 b,
                       StoneWallVertex3 c,StoneWallVertex3 d,int face){
    if(!texture)return;
    // stone_wall.png is a 2172x724 THREE-VIEW atlas (top/front/right),
    // just like wall.png. Crop each panel individually; sampling across
    // panels turns every repeated cube into a striped column.
    // Use the same inner-panel UV layout as drawWoodWall3DMaterial.
    struct FaceCrop {float left,right,top,bottom;};
    constexpr FaceCrop regions[3]={
        {100.f/2172.f,624.f/2172.f,126.f/724.f,642.f/724.f},  // top
        {822.f/2172.f,1350.f/2172.f,126.f/724.f,642.f/724.f}, // front
        {1550.f/2172.f,2072.f/2172.f,126.f/724.f,642.f/724.f}// right (unused)
    };
    const FaceCrop crop=regions[std::clamp(face,0,2)];
    const float shade=face==0?1.f:face==1?.94f:.78f;
    const StoneWallVertex3 corners[4]={a,b,c,d};
    const SDL_FPoint uv[4]={{crop.left,crop.top},{crop.right,crop.top},
                            {crop.right,crop.bottom},{crop.left,crop.bottom}};
    SDL_Vertex vertices[4]{};
    for(int i=0;i<4;++i){
        vertices[i].position=projectStoneWall(corners[i],camera);
        vertices[i].tex_coord=uv[i];
        vertices[i].color={shade,shade,shade,1.f};
    }
    constexpr int triangles[6]={0,1,2,0,2,3};
    SDL_RenderGeometry(r,texture,vertices,4,triangles,6);
}
// Adjacent segments share an exact edge; only exterior faces are emitted.
// South and east faces are culled on internal joins, just like wooden cubes.
void drawStoneWallPrism(SDL_Renderer* r,SDL_Texture* texture,Vec2 camera,
                        float x0,float y0,float x1,float y1,float height,
                        bool showSouth,bool showEast){
    if(!texture||x1<=x0||y1<=y0)return;
    const float px=x0-camera.x,py=y0-camera.y;
    if(px>WIDTH+85.f||py>HEIGHT+85.f||
       x1-camera.x<-85.f||y1-camera.y<-85.f)return;
    // Front-only orthographic rendering: never draw the right-hand face.
    // Horizontal/vertical roof tiles meet without a perspective side strip.
    (void)showEast;
    if(showSouth)
        drawStoneWallFace(r,texture,camera,
            {x0,y1,height},{x1,y1,height},{x1,y1,0.f},{x0,y1,0.f},1);
    drawStoneWallFace(r,texture,camera,
        {x0,y0,height},{x1,y0,height},{x1,y1,height},{x0,y1,height},0);
}
void drawSandboxWallEnclosure(SDL_Renderer* r,const World& w,
                              const ArtAssets& art,bool foreground){
    if(!art.sandboxWall)return;
    const Vec2 camera{w.hero.pos.x-WIDTH*.5f,w.hero.pos.y-HEIGHT*.5f};
    // 32x32 footprint and 32px world height, viewed straight-on.
    // The roof is continuous; the front appears at exposed southern edges.
    constexpr float cell=32.f;
    constexpr float cubeHeight=cell;
    auto horizontalRun=[&](float left,float right,float centerY){
        if(right<=left)return;
        // Individual roof samples share exact edges (no stretched run UVs).
        // A south/front face is drawn along the visible lower boundary.
        for(float x=left;x<right-.01f;){
            const float next=std::min(x+cell,right);
            drawStoneWallPrism(r,art.sandboxWall,camera,
                x,centerY-cell*.5f,next,centerY+cell*.5f,
                cubeHeight,true,next>=right-.01f);
            x=next;
        }
    };
    auto verticalRun=[&](float centerX,float top,float bottom){
        if(bottom<=top)return;
        for(float y=top;y<bottom-.01f;){
            const float next=std::min(y+cell,bottom);
            drawStoneWallPrism(r,art.sandboxWall,camera,
                centerX-cell*.5f,y,centerX+cell*.5f,next,
                cubeHeight,next>=bottom-.01f,true);
            y=next;
        }
    };
    auto post=[&](float x,float y){
        // Corners use the same cubic unit, not taller rectangular pillars.
        drawStoneWallPrism(r,art.sandboxWall,camera,
            x-cell*.5f,y-cell*.5f,
            x+cell*.5f,y+cell*.5f,cubeHeight,true,true);
    };
    auto drawDoor=[&](const SDL_FRect& src,
                      float x,float y,float width,float height){
        if(!art.sandboxDoor||width<=0.f||height<=0.f)return;
        const SDL_FRect dst{x-camera.x,y-camera.y,width,height};
        if(dst.x>WIDTH||dst.y>HEIGHT||
           dst.x+dst.w<0.f||dst.y+dst.h<0.f)return;
        SDL_RenderTexture(r,art.sandboxDoor,&src,&dst);
    };
    // East-facing wall has a permanent opening for the vertical door.
    // Keep the existing E interaction, collision logic and door animation.
    if((WALL_BOTTOM>w.hero.pos.y)==foreground){
        verticalRun(WALL_LEFT,WALL_TOP,WALL_BOTTOM);
        verticalRun(WALL_RIGHT,WALL_TOP,GATE_Y-V_GATE_HEIGHT*.5f);
        verticalRun(WALL_RIGHT,GATE_Y+V_GATE_HEIGHT*.5f,WALL_BOTTOM);
        if(!sandboxVerticalGateOpen(w)){
            if(art.sandboxDoor){
                float dw=0.f,dh=0.f;
                if(SDL_GetTextureSize(art.sandboxDoor,&dw,&dh) &&
                   dw>0.f&&dh>0.f){
                    const SDL_FRect closedSide{168.f*dw/2172.f,
                                               350.f*dh/724.f,
                                               66.f*dw/2172.f,
                                               230.f*dh/724.f};
                    drawDoor(closedSide,WALL_RIGHT-17.f,
                             GATE_Y-V_GATE_HEIGHT*.5f,
                             34.f,V_GATE_HEIGHT);
                }
            }else{
                verticalRun(WALL_RIGHT,GATE_Y-V_GATE_HEIGHT*.5f,
                            GATE_Y+V_GATE_HEIGHT*.5f);
            }
        }
    }
    for(float y : {WALL_TOP,WALL_BOTTOM}){
        if((y>w.hero.pos.y)!=foreground)continue;
        if(y==WALL_TOP){
            horizontalRun(WALL_LEFT,GATE_X-H_GATE_WIDTH*.5f,y);
            horizontalRun(GATE_X+H_GATE_WIDTH*.5f,WALL_RIGHT,y);
            if(art.sandboxDoor){
                float dw=0.f,dh=0.f;
                if(SDL_GetTextureSize(art.sandboxDoor,&dw,&dh)&&
                   dw>0.f&&dh>0.f){
                    constexpr int frames=8;
                    const float elapsed=w.time-w.horizontalGateOpenedAt;
                    int frame=0;
                    if(w.time<w.horizontalGateUntil)
                        frame=std::clamp(int(elapsed/.085f),0,frames-1);
                    constexpr float starts[frames]={60.f,367.f,662.f,950.f,
                                                     1184.f,1424.f,1640.f,1875.f};
                    constexpr float widths[frames]={285.f,282.f,278.f,250.f,
                                                     250.f,228.f,232.f,253.f};
                    const SDL_FRect source{starts[frame]*dw/2172.f,
                                            54.f*dh/724.f,
                                            widths[frame]*dw/2172.f,
                                            193.f*dh/724.f};
                    drawDoor(source,GATE_X-H_GATE_WIDTH*.5f,
                             y-cubeHeight-6.f,H_GATE_WIDTH,cubeHeight+7.f);
                }
            }
        }else{
            horizontalRun(WALL_LEFT,WALL_RIGHT,y);
        }
        // 3D corner pillars cap the long surfaces, instead of flat sprites.
        post(WALL_LEFT,y);
        post(WALL_RIGHT,y);
    }
}
// Deterministic procedural oak placement for streamed sandbox terrain.
bool sandboxTreePosition(World& w,int cellX,int cellY,Vec2& base){
    const uint32_t h=sandboxNoise(cellX,cellY,w.sandboxSeed^0x71EEA11U);
    if(h%100U>=46U)return false;
    const int tx=cellX*7+1+int((h>>8)%5U);
    const int ty=cellY*7+1+int((h>>16)%5U);
    if(sandboxTileAt(w,tx,ty)!=0)return false;
    base={float(tx*SANDBOX_TILE+SANDBOX_TILE/2),float(ty*SANDBOX_TILE+SANDBOX_TILE/2)};
    if(sandboxRiverNear(base.x,base.y-60.f,90.f))return false;
    if(sandboxWallTestArea(base.x,base.y-50.f,94.f))return false;
    if(sandboxHillArea(base,120.f))return false;
    return true;
}
uint64_t sandboxTreeKey(int cellX,int cellY){
    return (uint64_t(uint32_t(cellX))<<32)|uint64_t(uint32_t(cellY));
}
SandboxTreeState& sandboxTreeState(World& w,int cellX,int cellY){
    return w.sandboxTreeStates[sandboxTreeKey(cellX,cellY)];
}
bool sandboxTreeRemoved(const World& w,int cellX,int cellY){
    const auto it=w.sandboxTreeStates.find(sandboxTreeKey(cellX,cellY));
    return it!=w.sandboxTreeStates.end() && it->second.felled &&
           it->second.shakeTimer<=0.f;
}
bool sandboxTreeBlocked(World& w,Vec2 p,float radius){
    const int tx=int(std::floor(p.x/float(SANDBOX_TILE)));
    const int ty=int(std::floor(p.y/float(SANDBOX_TILE)));
    const int cx=int(std::floor(double(tx)/7.0)),cy=int(std::floor(double(ty)/7.0));
    for(int y=cy-1;y<=cy+1;y++)for(int x=cx-1;x<=cx+1;x++){
        Vec2 base;if(!sandboxTreePosition(w,x,y,base)||sandboxTreeRemoved(w,x,y))continue;
        const float dx=p.x-base.x,dy=p.y-(base.y-15.f),limit=radius+13.f;
        if(dx*dx+dy*dy<limit*limit)return true;
    }
    return false;
}
// Reject decorative grass whose drawn rectangle would overlap a standing oak.
// Check real sprite bounds, not only the tree's collision circle. Felled trees
// no longer exclude grass. The 7-tile tree grid keeps this local and cheap.
bool sandboxGrassOverlapsTree(World& w,float left,float top,float width,float height){
    const float centerX=left+width*.5f;
    const float centerY=top+height*.5f;
    const int tileX=int(std::floor(centerX/float(SANDBOX_TILE)));
    const int tileY=int(std::floor(centerY/float(SANDBOX_TILE)));
    const int cellX=int(std::floor(double(tileX)/7.0));
    const int cellY=int(std::floor(double(tileY)/7.0));
    constexpr float oakHalfWidth=75.f,oakHeight=150.f;
    for(int cy=cellY-2;cy<=cellY+2;cy++)
        for(int cx=cellX-2;cx<=cellX+2;cx++){
            Vec2 base;
            if(!sandboxTreePosition(w,cx,cy,base) || sandboxTreeRemoved(w,cx,cy))continue;
            // Allow an extra 8px horizontally for the tree's hit animation sway.
            const float treeLeft=base.x-oakHalfWidth-8.f;
            const float treeRight=base.x+oakHalfWidth+8.f;
            const float treeTop=base.y-oakHeight;
            const float treeBottom=base.y;
            if(left<treeRight && left+width>treeLeft &&
               top<treeBottom && top+height>treeTop)return true;
        }
    return false;
}
// The supplied slam.png is an eight-FRAME horizontal bounce strip, not an
// eight-ROW directional atlas. The slime can travel in all 8 directions;
// until directional art exists each direction uses the same bounce frames.
void drawSandboxSlime(SDL_Renderer* r,const World& w,const ArtAssets& art,bool foreground){
    if(!art.slimeAtlas)return;
    float width=0.f,height=0.f;
    if(!SDL_GetTextureSize(art.slimeAtlas,&width,&height) ||
       width<8.f || height<1.f)return;
    const float camX=w.hero.pos.x-WIDTH*.5f;
    const float camY=w.hero.pos.y-HEIGHT*.5f;
    constexpr int FRAMES=8;
    const float cellWidth=width/float(FRAMES);
    for(const auto& slime:w.slimes){
        if(!slime.alive())continue;
        // During a stomp, the slime jumps over the hero rather than
        // disappearing behind the hero's body at equal foot depth.
        const bool overlapping=slime.attacking &&
            game::distanceSquared(slime.pos,w.hero.pos)<38.f*38.f;
        const bool drawInFront=overlapping || slime.pos.y>w.hero.pos.y;
        if(drawInFront!=foreground)continue;
        const float x=slime.pos.x-camX,y=slime.pos.y-camY;
        if(x<-70.f || x>WIDTH+70.f || y<-100.f || y>HEIGHT+75.f)continue;
        const int frame=int(slime.animationTime*10.f)%FRAMES;
        const SDL_FRect source{float(frame)*cellWidth,height*.36f,
                               cellWidth,height*.31f};
        // Previously 74x76; now about half-size to match small enemies.
        const SDL_FRect dest{x-21.f,y-42.f-slime.hopHeight,42.f,43.f};
        SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r,20,49,24,90);
        const SDL_FRect shadow{x-15.f,y-4.f,30.f,5.f};
        SDL_RenderFillRect(r,&shadow);
        SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_NONE);
        if(slime.hurtFlash>0.f)
            SDL_SetTextureColorMod(art.slimeAtlas,255,125,125);
        SDL_RenderTexture(r,art.slimeAtlas,&source,&dest);
        SDL_SetTextureColorMod(art.slimeAtlas,255,255,255);
        SDL_SetRenderDrawColor(r,37,44,31,255);
        const SDL_FRect hpBack{x-21.f,y-48.f-slime.hopHeight,42.f,5.f};
        SDL_RenderFillRect(r,&hpBack);
        SDL_SetRenderDrawColor(r,104,208,79,255);
        const SDL_FRect hpFill{x-20.f,y-47.f-slime.hopHeight,
                               40.f*float(slime.hp)/45.f,3.f};
        SDL_RenderFillRect(r,&hpFill);
        if(slime.damageFloat>0.f)
            fillText(r,std::to_string(slime.lastDamage),int(x)-8,
                     int(y)-71-int((.65f-slime.damageFloat)*20.f),
                     1,255,229,144);
    }
}
// zombi.png: 4x4 frames, rows are down, left, right, up.
void drawSandboxZombies(SDL_Renderer* r,const World& w,const ArtAssets& art,bool foreground){
    if(!art.zombieAtlas)return;
    float width=0.f,height=0.f;
    if(!SDL_GetTextureSize(art.zombieAtlas,&width,&height) ||
       width<4.f || height<4.f)return;
    const float cw=width*.25f,ch=height*.25f;
    const float camX=w.hero.pos.x-WIDTH*.5f,camY=w.hero.pos.y-HEIGHT*.5f;
    for(const auto& zombie:w.zombies){
        if(!zombie.alive())continue;
        if((zombie.pos.y>w.hero.pos.y)!=foreground)continue;
        const float x=zombie.pos.x-camX,y=zombie.pos.y-camY;
        if(x<-80.f || x>WIDTH+80.f || y<-90.f || y>HEIGHT+80.f)continue;
        const Vec2 d=zombie.facing;
        const int row=std::abs(d.x)>std::abs(d.y)?(d.x<0.f?1:2):(d.y<0.f?3:0);
        const int frame=int(zombie.animationTime*6.f)%4;
        const SDL_FRect src{float(frame)*cw,float(row)*ch,cw,ch};
        const SDL_FRect dst{x-26.f,y-62.f,52.f,64.f};
        if(zombie.hurtFlash>0.f)
            SDL_SetTextureColorMod(art.zombieAtlas,255,135,135);
        SDL_RenderTexture(r,art.zombieAtlas,&src,&dst);
        SDL_SetTextureColorMod(art.zombieAtlas,255,255,255);
        SDL_SetRenderDrawColor(r,38,42,37,255);
        const SDL_FRect bg{x-24.f,y-68.f,48.f,5.f};
        SDL_RenderFillRect(r,&bg);
        SDL_SetRenderDrawColor(r,190,68,68,255);
        const SDL_FRect hp{x-23.f,y-67.f,46.f*float(zombie.hp)/65.f,3.f};
        SDL_RenderFillRect(r,&hp);
        if(zombie.damageFloat>0.f)
            fillText(r,std::to_string(zombie.lastDamage),int(x)-8,int(y)-85,
                     1,255,236,160);
    }
}
// zombishooter.png: 4 columns x 8 rows; walking down/left/right/up,
// then aiming down/left/right/up. Never interpolate between direction rows.
void drawSandboxShooters(SDL_Renderer* r,const World& w,const ArtAssets& art,
                         bool foreground){
    if(!art.zombieShooterAtlas)return;
    float sheetW=0.f,sheetH=0.f;
    if(!SDL_GetTextureSize(art.zombieShooterAtlas,&sheetW,&sheetH) ||
       sheetW<4.f || sheetH<8.f)return;
    const float cellW=sheetW/4.f,cellH=sheetH/8.f;
    const float camX=w.hero.pos.x-WIDTH*.5f;
    const float camY=w.hero.pos.y-HEIGHT*.5f;
    for(const auto& shooter:w.shooters){
        if(!shooter.alive())continue;
        if((shooter.pos.y>w.hero.pos.y)!=foreground)continue;
        const float x=shooter.pos.x-camX,y=shooter.pos.y-camY;
        if(x<-80.f || x>WIDTH+80.f || y<-90.f || y>HEIGHT+85.f)continue;
        const Vec2 d=shooter.facing;
        const int dir=std::abs(d.x)>std::abs(d.y)?
            (d.x<0.f?1:2):(d.y<0.f?3:0);
        const int row=dir+(shooter.aiming?4:0);
        const int frame=shooter.aiming
            ?(shooter.drawTime>=ZOMBIE_SHOOTER_DRAW_TIME?3:
              std::clamp(int(shooter.drawTime/ZOMBIE_SHOOTER_DRAW_TIME*3.f),0,2))
            :(shooter.moving?int(shooter.animationTime*6.f)%4:0);
        const SDL_FRect src{float(frame)*cellW,float(row)*cellH,cellW,cellH};
        const SDL_FRect dst{x-27.f,y-62.f,54.f,64.f};
        if(shooter.hurtFlash>0.f)
            SDL_SetTextureColorMod(art.zombieShooterAtlas,255,133,133);
        SDL_RenderTexture(r,art.zombieShooterAtlas,&src,&dst);
        SDL_SetTextureColorMod(art.zombieShooterAtlas,255,255,255);
        SDL_SetRenderDrawColor(r,38,42,37,255);
        const SDL_FRect bg{x-24.f,y-69.f,48.f,5.f};
        SDL_RenderFillRect(r,&bg);
        SDL_SetRenderDrawColor(r,192,132,57,255);
        const SDL_FRect hp{x-23.f,y-68.f,46.f*float(shooter.hp)/55.f,3.f};
        SDL_RenderFillRect(r,&hp);
        if(shooter.aiming){
            SDL_SetRenderDrawColor(r,234,181,76,255);
            const SDL_FRect gauge{x-23.f,y-73.f,
                46.f*std::min(shooter.drawTime/ZOMBIE_SHOOTER_DRAW_TIME,1.f),2.f};
            SDL_RenderFillRect(r,&gauge);
        }
        if(shooter.damageFloat>0.f)
            fillText(r,std::to_string(shooter.lastDamage),int(x)-8,
                     int(y)-86,1,255,236,160);
    }
}
void drawSandboxTrees(SDL_Renderer* r,World& w,const ArtAssets& art,bool foreground){
    if(!art.oakTree)return;
    const float camX=w.hero.pos.x-WIDTH/2.f,camY=w.hero.pos.y-HEIGHT/2.f;
    const int minX=int(std::floor(camX/float(SANDBOX_TILE)))-2;
    const int minY=int(std::floor(camY/float(SANDBOX_TILE)))-2;
    const int maxX=int(std::floor((camX+WIDTH)/float(SANDBOX_TILE)))+2;
    const int maxY=int(std::floor((camY+HEIGHT)/float(SANDBOX_TILE)))+2;
    const int c0x=int(std::floor(double(minX)/7.0)),c0y=int(std::floor(double(minY)/7.0));
    const int c1x=int(std::floor(double(maxX)/7.0)),c1y=int(std::floor(double(maxY)/7.0));
    constexpr float tw=150.f,th=137.f;
    float shakeW=0.f,shakeH=0.f;
    if(art.oakTreeShake)SDL_GetTextureSize(art.oakTreeShake,&shakeW,&shakeH);
    constexpr int shakeFrames=8;
    const float shakeCellW=shakeW/float(shakeFrames);
    for(int cy=c0y;cy<=c1y;cy++)for(int cx=c0x;cx<=c1x;cx++){
        Vec2 base;
        if(!sandboxTreePosition(w,cx,cy,base))continue;
        const auto it=w.sandboxTreeStates.find(sandboxTreeKey(cx,cy));
        const SandboxTreeState* state=it==w.sandboxTreeStates.end()?nullptr:&it->second;
        if(state && state->felled && state->shakeTimer<=0.f)continue;
        const bool shaking=state && state->shakeTimer>0.f && art.oakTreeShake && shakeCellW>0.f;
        const bool treeInFront=(base.y-12.f)>w.hero.pos.y;

        // Ground grass/base is scenery beneath the hero; canopy and trunk
        // still use foot-Y sorting. Splitting the same source texture avoids
        // changing tree shape, its shadow, or the shake animation.
        float swayX=0.f;
        if(shaking){
            const float elapsed=1.f-state->shakeTimer;
            swayX=std::sin(elapsed*34.f)*std::max(0.f,state->shakeTimer)*8.f;
        }
        SDL_Texture* texture=shaking?art.oakTreeShake:art.oakTree;
        SDL_FRect dst{base.x-tw*.5f-camX+swayX,base.y-th-camY,tw,th};
        SDL_FRect source{};
        float sourceW=0.f,sourceH=0.f;
        if(!SDL_GetTextureSize(texture,&sourceW,&sourceH) || sourceW<=0.f || sourceH<=0.f)
            continue;
        if(shaking){
            const int frame=std::clamp(int((1.f-state->shakeTimer)*8.f),0,7);
            const float left=std::floor(float(frame)*shakeW/8.f);
            const float right=std::floor(float(frame+1)*shakeW/8.f);
            constexpr float cropTop=292.f,cropHeight=270.f;
            source={left,cropTop,right-left,std::min(cropHeight,shakeH-cropTop)};
            const float shakeSize=150.f;
            dst={base.x-shakeSize*.5f-camX+swayX,
                 base.y-shakeSize-camY,shakeSize,shakeSize};
        }else{
            source={0.f,0.f,sourceW,sourceH};
        }
        if(dst.x>WIDTH||dst.y>HEIGHT||dst.x+dst.w<0||dst.y+dst.h<0)continue;
        // Last 18% of the sprite is its grassy ground footprint.
        // That bottom strip ALWAYS renders in the pre-hero pass.
        constexpr float groundFraction=.18f;
        const float upperRatio=1.f-groundFraction;
        SDL_FRect upperSrc=source,groundSrc=source;
        upperSrc.h=source.h*upperRatio;
        groundSrc.y=source.y+upperSrc.h;
        groundSrc.h=source.h-upperSrc.h;
        SDL_FRect upperDst=dst,groundDst=dst;
        upperDst.h=dst.h*upperRatio;
        groundDst.y=dst.y+upperDst.h;
        groundDst.h=dst.h-upperDst.h;
        if(!foreground){
            SDL_RenderTexture(r,texture,&groundSrc,&groundDst);
            if(!treeInFront)SDL_RenderTexture(r,texture,&upperSrc,&upperDst);
        }else if(treeInFront){
            SDL_RenderTexture(r,texture,&upperSrc,&upperDst);
        }
    }
}
void drawAxeSwing(SDL_Renderer* r,const ArtAssets& art,const World& w,Vec2 heroScreen){
    if(!art.axeSwing || !w.axeHoldActive)return;
    float textureW=0.f,textureH=0.f;
    if(!SDL_GetTextureSize(art.axeSwing,&textureW,&textureH)||textureW<=0.f||textureH<=0.f)return;

    // Current axe_wave.png is a six-column, one-row sheet. Use equal grid
    // cells derived from the actual loaded texture dimensions; the old
    // per-frame crop coordinates belonged to the previous sprite sheet.
    constexpr int frames=6;
    const int frame=std::clamp(int(std::clamp(w.axeChargeTimer/2.f,0.f,1.f)*frames),0,frames-1);
    const float left=std::floor(float(frame)*textureW/frames);
    const float right=std::floor(float(frame+1)*textureW/frames);
    const SDL_FRect src{left+2.f,0.f,std::max(1.f,right-left-4.f),textureH};
    constexpr float drawH=126.f;
    const float drawW=drawH*(src.w/src.h);
    const bool faceLeft=w.hero.facing.x<0.f;
    const SDL_FRect dst{heroScreen.x+(faceLeft?-24.f:24.f)-drawW*.5f,
                        heroScreen.y-78.f,drawW,drawH};
    SDL_RenderTextureRotated(r,art.axeSwing,&src,&dst,0.0,nullptr,
                             faceLeft?SDL_FLIP_HORIZONTAL:SDL_FLIP_NONE);
}
void drawWoodDrops(SDL_Renderer* r,const ArtAssets& art,const World& w,Vec2 camera){
    if(!art.wood)return;
    for(const auto& drop:w.woodDrops){
        const SDL_FRect dst{drop.pos.x-camera.x-13.f,drop.pos.y-camera.y-13.f,26.f,26.f};
        SDL_RenderTexture(r,art.wood,nullptr,&dst);
        if(drop.amount>1)
            fillText(r,std::to_string(drop.amount),int(dst.x+17.f),int(dst.y-5.f),1,255,244,204);
    }
}
void drawAxeChargeHud(SDL_Renderer* r,const World& w){
    constexpr float width=180.f,height=9.f,x=390.f,y=492.f;
    fillText(r,"CHOP CHARGE  "+std::to_string(std::min(2,int(w.axeChargeTimer)))+"/2s",
             int(x),int(y-22.f),2,246,224,174);
    rect(r,int(x),int(y),int(width),int(height),35,30,24);
    rect(r,int(x+1),int(y+1),int((width-2.f)*std::clamp(w.axeChargeTimer/2.f,0.f,1.f)),
         int(height-2.f),203,151,66);
}

void drawTree(SDL_Renderer* r,int x,int y,uint32_t seed){
    rect(r,x+13,y+17,7,14,77,51,30);
    rect(r,x+4,y+8,24,16,29,73,48);
    rect(r,x+8,y+2,17,24,43,96,54);
    rect(r,x+3,y+12,13,10,36,105,53);
    rect(r,x+16,y+9,12,12,46,110,62);
    if(seed%3==0)rect(r,x+10,y+6,4,4,76,138,66);
}
void drawHouse(SDL_Renderer* r,int x,int y,int w,int h,bool tavern){
    rect(r,x+4,y+17,w-8,h-17,165,131,84);
    rect(r,x,y+13,w,h-25,91,64,44);
    rect(r,x+7,y+20,w-14,h-35,168,138,92);
    rect(r,x-7,y+4,w+14,19,62,65,74);
    rect(r,x-2,y-2,w+4,13,82,85,95);
    for(int i=0;i<w/22;i++) line(r,x+i*22,y+2,x+i*22-10,y+16,112,109,107);
    rect(r,x+w/2-12,y+h-40,24,35,71,47,33);
    rect(r,x+w/2-9,y+h-36,18,29,91,58,39);
    rect(r,x+16,y+37,20,22,52,43,34);
    rect(r,x+19,y+40,14,16,213,168,86);
    rect(r,x+w-36,y+37,20,22,52,43,34);
    rect(r,x+w-33,y+40,14,16,213,168,86);
    if(tavern){
        rect(r,x+w/2-17,y+24,34,13,96,57,40);
        fillText(r,"INN",x+w/2-12,y+27,2,242,212,132);
    }
}
void renderSandboxChunk(SDL_Renderer* r,World& w,int chunkX,int chunkY,int offsetX=0,int offsetY=0){
    // Render in stable chunk-local coordinates so the result can be cached.

    auto smooth=[](float t){return t*t*(3.f-2.f*t);};
    auto valueNoise=[&](float gx,float gy,uint32_t salt)->float{
        const int ix=int(std::floor(gx)),iy=int(std::floor(gy));
        const float fx=smooth(gx-float(ix)),fy=smooth(gy-float(iy));
        auto sample=[&](int x,int y){
            return float(sandboxNoise(x,y,w.sandboxSeed^salt)&0xffffU)/65535.f;
        };
        const float a=sample(ix,iy),b=sample(ix+1,iy);
        const float c0=sample(ix,iy+1),d=sample(ix+1,iy+1);
        const float top=a+(b-a)*fx,bot=c0+(d-c0)*fx;
        return top+(bot-top)*fy;
    };

    // Render 8x8 terrain tiles per cached texture (256px), not a full
    // 32x32-tile gameplay chunk. Terrain sampling still uses world tile
    // coordinates and keeps its existing deterministic generation.
    constexpr int RENDER_CHUNK_TILES=8;
    const int minX=chunkX*RENDER_CHUNK_TILES;
    const int minY=chunkY*RENDER_CHUNK_TILES;
    const int maxX=minX+RENDER_CHUNK_TILES-1;
    const int maxY=minY+RENDER_CHUNK_TILES-1;
    for(int ty=minY;ty<=maxY;ty++)for(int tx=minX;tx<=maxX;tx++){
        // Keep the integrated village floor uniformly meadow-green,
        // using exactly the open world's procedural grass shader/detail.
        const float tileWorldX=float(tx*SANDBOX_TILE+SANDBOX_TILE/2);
        const float tileWorldY=float(ty*SANDBOX_TILE+SANDBOX_TILE/2);
        const uint8_t type=sandboxVillageContains({tileWorldX,tileWorldY})
            ?uint8_t(0):sandboxTileAt(w,tx,ty);
        const int px=(tx-minX)*SANDBOX_TILE+offsetX;
        const int py=(ty-minY)*SANDBOX_TILE+offsetY;

        // Paint each terrain from colour fields and deterministic noise.
        // 8px patches keep the look pixel-art-like without loading any PNG.
        constexpr int PATCH=8;
        for(int oy=0;oy<SANDBOX_TILE;oy+=PATCH){
            for(int ox=0;ox<SANDBOX_TILE;ox+=PATCH){
                const float wx=float(tx*SANDBOX_TILE+ox+PATCH/2);
                const float wy=float(ty*SANDBOX_TILE+oy+PATCH/2);
                const float broad=valueNoise(wx/150.f,wy/150.f,0x713U);
                const float medium=valueNoise(wx/43.f,wy/43.f,0x927U);
                const float fine=valueNoise(wx/13.f,wy/13.f,0xA41U);
                const float v=broad*.58f+medium*.30f+fine*.12f;
                int rr=0,gg=0,bb=0;
                if(type==0){ // grass: dense small-scale pixel mottling
                    const float broad2=valueNoise(wx/220.f+11.f,wy/220.f-7.f,0x811U);
                    const float mid2=valueNoise(wx/72.f-17.f,wy/72.f+23.f,0x812U);
                    const float fine2=valueNoise(wx/18.f+31.f,wy/18.f-19.f,0x813U);
                    const float fine3=valueNoise(wx/9.f-13.f,wy/9.f+27.f,0x814U);
                    const float meadow=broad*.18f+medium*.14f+fine*.08f
                                      +broad2*.20f+mid2*.18f+fine2*.14f+fine3*.08f;
                    rr=82;gg=145;bb=50;
                    const int delta=int((meadow-.5f)*96.f);
                    rr+=delta/3;gg+=delta;bb+=delta/4;
                    const float warm=valueNoise(wx/145.f-41.f,wy/145.f+13.f,0x815U);
                    if(warm>.56f){rr+=9;gg+=10;bb-=3;}
                    const int grain=int((fine2-.5f)*24.f);
                    rr+=grain/3;gg+=grain;bb+=grain/4;
                    const int sparkle=int((fine3-.5f)*18.f);
                    rr+=sparkle/4;gg+=sparkle/2;bb+=sparkle/5;
                }else if(type==1){ // dirt: warm brown with darker soil mottling
                    rr=133;gg=78;bb=45;
                    const int delta=int((v-.5f)*66.f);
                    rr+=delta;gg+=delta*3/5;bb+=delta/3;
                }else{ // sand: pale gold with subtle warm ripples
                    rr=218;gg=190;bb=126;
                    const int delta=int((v-.5f)*48.f);
                    rr+=delta/2;gg+=delta/2;bb+=delta/3;
                }
                rect(r,px+ox,py+oy,std::min(PATCH,SANDBOX_TILE-ox),
                     std::min(PATCH,SANDBOX_TILE-oy),
                     Uint8(std::clamp(rr,0,255)),Uint8(std::clamp(gg,0,255)),
                     Uint8(std::clamp(bb,0,255)));
            }
        }

        // Curved grass/soil boundary: retain the full dirt/sand base,
        // then paint an irregular grass edge in 2px strips. The edge depth
        // varies smoothly along the border, creating rounded lobes rather
        // than straight tile-sized steps. World-coordinate hashes keep it
        // deterministic across camera movement and chunk boundaries.
        if(type!=0){
            const int sub=2;
            auto edgeDepth=[&](int along,int side,uint32_t salt)->int{
                const float a=float(along)/7.f;
                const float n1=valueNoise(float((side==0||side==2)?tx*SANDBOX_TILE+along:ty*SANDBOX_TILE+along)/8.f,
                                          float((side==0||side==2)?ty*SANDBOX_TILE:tx*SANDBOX_TILE)/8.f,
                                          salt);
                const float n2=valueNoise(float(tx*SANDBOX_TILE+along)/3.5f,
                                          float(ty*SANDBOX_TILE+along)/3.5f,salt^0x5A5AU);
                (void)a;
                return 3+int(n1*5.f+n2*3.f);
            };
            auto paintEdge=[&](int side,uint8_t neighbour,uint32_t salt){
                if(neighbour!=0)return;
                for(int along=0;along<SANDBOX_TILE;along+=sub){
                    const int depth=edgeDepth(along,side,salt);
                    for(int inward=0;inward<depth;inward+=sub){
                        int sx=px,sy=py;
                        if(side==0){sx+=along;sy+=inward;}
                        else if(side==1){sx+=SANDBOX_TILE-sub-inward;sy+=along;}
                        else if(side==2){sx+=along;sy+=SANDBOX_TILE-sub-inward;}
                        else {sx+=inward;sy+=along;}
                        const float wx=float(tx*SANDBOX_TILE+(sx-px)+1);
                        const float wy=float(ty*SANDBOX_TILE+(sy-py)+1);
                        const float shade=valueNoise(wx/24.f,wy/24.f,0x713U);
                        const int rr=78+int((shade-.5f)*24.f);
                        const int gg=143+int((shade-.5f)*38.f);
                        const int bb=48+int((shade-.5f)*12.f);
                        rect(r,sx,sy,sub,sub,Uint8(std::clamp(rr,0,255)),
                             Uint8(std::clamp(gg,0,255)),Uint8(std::clamp(bb,0,255)));
                    }
                }
            };
            paintEdge(0,sandboxTileAt(w,tx,ty-1),0xE101U);
            paintEdge(1,sandboxTileAt(w,tx+1,ty),0xE202U);
            paintEdge(2,sandboxTileAt(w,tx,ty+1),0xE303U);
            paintEdge(3,sandboxTileAt(w,tx-1,ty),0xE404U);
        }

        const uint32_t decor=sandboxNoise(tx,ty,w.sandboxSeed^0xB31U);
        if(type==0){
            // Dense meadow surface: many tiny pixel marks, occasional blades,
            // and flower clusters. All placement is deterministic per world tile.
            auto place=[&](uint32_t h,int margin,int size){
                return margin+int((h>>8)%uint32_t(std::max(1,SANDBOX_TILE-2*margin-size)));
            };
            const float wx=float(tx*SANDBOX_TILE+SANDBOX_TILE/2);
            const float wy=float(ty*SANDBOX_TILE+SANDBOX_TILE/2);
            const float grassDensity=valueNoise(wx/78.f,wy/78.f,0xA701U);
            const float tuftDensity=valueNoise(wx/44.f,wy/44.f,0xA702U);
            const float flowerDensity=valueNoise(wx/112.f+17.f,wy/112.f-11.f,0xA703U);
            const float flowerType=valueNoise(wx/155.f-23.f,wy/155.f+31.f,0xA704U);

            // Dense tiny grass texture: short strokes blend into the ground.
            for(int i=0;i<18;i++){
                const uint32_t h=sandboxNoise(tx*53+i*17,ty*47-i*11,w.sandboxSeed^0xB100U);
                if(h%100U>unsigned(45.f+grassDensity*34.f))continue;
                const int gx=px+int((h>>8)%uint32_t(SANDBOX_TILE-2))+1;
                const int gy=py+int((h>>16)%uint32_t(SANDBOX_TILE-3))+1;
                const int len=1+int((h>>22)%3U);
                const int lean=int((h>>24)%3U)-1;
                rect(r,gx,gy,1,len+1,64,118,45);
                rect(r,gx+1+lean,gy-1,1,len+2,82,146,58);
                if((h&3U)==0U)rect(r,gx+2+lean,gy,1,len,52,102,38);
                if((h&15U)==0U)rect(r,gx+1+lean,gy-1,1,1,170,201,94);
            }

            // Medium-sized grass blades are accents rather than dense dark clumps.
            const int tufts=1+int(tuftDensity*2.f);
            for(int i=0;i<tufts;i++){
                const uint32_t h=sandboxNoise(tx*31+i*19+3,ty*23-i*13+7,w.sandboxSeed^0xB200U);
                if(h%100U>unsigned(18.f+grassDensity*16.f))continue;
                const int gx=px+place(h,3,11),gy=py+place(h>>4,3,10);
                rect(r,gx+1,gy+6,2,3,58,112,40);
                rect(r,gx+3,gy+3,2,5,74,136,50);
                rect(r,gx+5,gy+1,2,7,96,160,60);
                rect(r,gx+7,gy+3,2,5,78,141,52);
                rect(r,gx+9,gy+6,2,3,58,112,40);
                if((h&7U)==0U)rect(r,gx+5,gy,1,2,180,206,102);
            }

            // Small irregular flower patches, not evenly scattered single dots.
            if(flowerDensity>.48f){
                const int groups=1+int((flowerDensity-.48f)*5.f);
                for(int k=0;k<groups;k++){
                    const uint32_t h=sandboxNoise(tx*29+k*13+5,ty*31-k*7+9,w.sandboxSeed^0xF10AU);
                    if(h%100U>unsigned(24.f+flowerDensity*32.f))continue;
                    const int fx=px+place(h,4,9),fy=py+place(h>>5,4,9);
                    const bool yellow=flowerType>.56f||(((h>>24)&3U)==0U);
                    const Uint8 pr=yellow?244:246,pg=yellow?220:241,pb=yellow?104:228;
                    const Uint8 cr=yellow?190:226,cg=yellow?145:190,cb=yellow?54:91;
                    rect(r,fx+2,fy,2,2,pr,pg,pb);
                    rect(r,fx,fy+2,2,2,pr,pg,pb);
                    rect(r,fx+4,fy+2,2,2,pr,pg,pb);
                    rect(r,fx+2,fy+4,2,2,pr,pg,pb);
                    rect(r,fx+2,fy+2,2,2,cr,cg,cb);
                    if((h&1U)==0U){
                        rect(r,fx+7,fy+1,2,2,pr,pg,pb);
                        rect(r,fx+8,fy+3,1,1,cr,cg,cb);
                    }
                    if((h&4U)==0U){
                        rect(r,fx-2,fy+6,2,2,pr,pg,pb);
                        rect(r,fx-1,fy+7,1,1,cr,cg,cb);
                    }
                }
            }

            // Fine pollen-like highlights only appear in flower-rich areas.
            if(flowerDensity>.38f){
                for(int i=0;i<8;i++){
                    const uint32_t h=sandboxNoise(tx*71+i*23,ty*73-i*19,w.sandboxSeed^0xC310U);
                    if(h%100U>unsigned(10.f+flowerDensity*14.f))continue;
                    const int sx=px+int((h>>8)%uint32_t(SANDBOX_TILE));
                    const int sy=py+int((h>>16)%uint32_t(SANDBOX_TILE));
                    if(((h>>24)&1U)==0U)rect(r,sx,sy,1,1,245,228,116);
                    else rect(r,sx,sy,1,1,248,246,231);
                }
            }
        }else if(type==1){
            // A few small, subdued pebbles embedded in the soil.
            if(decor%7U==0U){
                const int sx=px+4+int((decor>>8)%uint32_t(std::max(1,SANDBOX_TILE-10)));
                const int sy=py+4+int((decor>>16)%uint32_t(std::max(1,SANDBOX_TILE-8)));
                rect(r,sx,sy,4,2,157,130,105);
                rect(r,sx+1,sy+2,3,1,103,75,58);
            }
        }else{
            // Fine sand grains and short wind streaks.
            for(int k=0;k<3;k++){
                const uint32_t h=sandboxNoise(tx*7+k,ty*11-k,w.sandboxSeed^0xC52U);
                const int sx=px+int(h%uint32_t(SANDBOX_TILE));
                const int sy=py+int((h>>12)%uint32_t(SANDBOX_TILE));
                rect(r,sx,sy,2,1,238,218,164);
            }
        }

        // The test road only exists near the sandbox origin. Avoid running
        // its distance calculations for every tile in the infinite world.
        if(tx>=1 && tx<=12 && ty>=1 && ty<=7){
            // Temporary stone path test near the sandbox entrance.
            // The centreline is a short cubic curve in world coordinates; sampling
            // in world space keeps the paving continuous across tile/chunk edges.
            auto roadDistance=[&](float x,float y){
                const Vec2 p0{70.f,100.f},p1{142.f,63.f},p2{245.f,206.f},p3{350.f,145.f};
                float best=1.0e9f;
                Vec2 previous=p0;
                for(int s=1;s<=28;s++){
                    const float t=float(s)/28.f,u=1.f-t;
                    const Vec2 current{
                        u*u*u*p0.x+3.f*u*u*t*p1.x+3.f*u*t*t*p2.x+t*t*t*p3.x,
                        u*u*u*p0.y+3.f*u*u*t*p1.y+3.f*u*t*t*p2.y+t*t*t*p3.y
                    };
                    const float dx=current.x-previous.x,dy=current.y-previous.y;
                    const float denom=dx*dx+dy*dy;
                    const float q=denom>0.f?std::clamp(((x-previous.x)*dx+(y-previous.y)*dy)/denom,0.f,1.f):0.f;
                    const float ex=x-(previous.x+q*dx),ey=y-(previous.y+q*dy);
                    best=std::min(best,ex*ex+ey*ey);
                    previous=current;
                }
                return std::sqrt(best);
            };
            // Lay a muted mortar bed first, then individual irregular cobbles.
            for(int oy=0;oy<SANDBOX_TILE;oy+=4)for(int ox=0;ox<SANDBOX_TILE;ox+=4){
                const float wx=float(tx*SANDBOX_TILE+ox+2);
                const float wy=float(ty*SANDBOX_TILE+oy+2);
                if(roadDistance(wx,wy)<24.f)
                    rect(r,px+ox,py+oy,4,4,105,91,72);
            }
            for(int oy=0;oy<SANDBOX_TILE;oy+=8)for(int ox=0;ox<SANDBOX_TILE;ox+=8){
                const int wx=tx*SANDBOX_TILE+ox,wy=ty*SANDBOX_TILE+oy;
                const uint32_t stone=sandboxNoise(wx/8,wy/8,w.sandboxSeed^0x57A0EU);
                const int jx=int(stone%3U)-1,jy=int((stone>>5)%3U)-1;
                const float cx=float(wx+4+jx),cy=float(wy+4+jy);
                if(roadDistance(cx,cy)>22.f)continue;
                const int shade=int((stone>>10)%25U)-12;
                const Uint8 sr=Uint8(std::clamp(177+shade,0,255));
                const Uint8 sg=Uint8(std::clamp(157+shade,0,255));
                const Uint8 sb=Uint8(std::clamp(125+shade,0,255));
                rect(r,px+ox+1+jx,py+oy+1+jy,6,6,75,65,54);
                rect(r,px+ox+1+jx,py+oy+jy,6,6,sr,sg,sb);
                rect(r,px+ox+2+jx,py+oy+1+jy,4,1,
                     Uint8(std::min(255,int(sr)+18)),
                     Uint8(std::min(255,int(sg)+18)),
                     Uint8(std::min(255,int(sb)+18)));
            }
        }
    }
}
// Village cobblestone paths are world-space decorations placed on top of
// procedural grass, not a replacement for the cached ground. All points
// below are in the original 1536x1024 village illustration coordinates.
// Routes branch between six house entrances and keep clear of the fountain.
float sandboxVillageRoadDistance(Vec2 world){
    if(!sandboxVillageContains(world,35.f))return 1.0e8f;
    const Vec2 local=sandboxVillageLocal(world);
    const float ix=local.x/village::SCALE,iy=local.y/village::SCALE;
    struct Segment {float ax,ay,bx,by;};
    static constexpr Segment paths[]{
        {405,344,405,377},    // cottage entrance
        {405,377,670,377},    // northern street
        {670,349,670,377},    // farmhouse entrance
        // Detour west of the fountain (750,515): no pavement crosses its basin.
        {670,377,600,390},
        {600,390,600,600},
        {600,600,665,630},
        {665,630,850,630},    // southern junction
        {965,399,965,477},    // tavern entrance
        {965,477,975,600},    // eastern bypass of the fountain
        {975,600,850,630},
        {427,695,427,740},    // stone house entrance
        {427,740,561,740},
        {561,740,620,650},
        {620,650,665,630},
        {717,880,717,922},    // blue-roof house entrance
        {717,922,885,884},
        {885,884,978,765},
        {978,765,850,630},
        {1104,719,1104,759}, // shop entrance
        {1104,759,978,765}
    };
    float best=1.0e8f;
    for(const auto& path:paths){
        const float dx=path.bx-path.ax,dy=path.by-path.ay;
        const float denom=dx*dx+dy*dy;
        const float t=denom>0.f?std::clamp(((ix-path.ax)*dx+(iy-path.ay)*dy)/denom,0.f,1.f):0.f;
        const float ex=ix-(path.ax+dx*t),ey=iy-(path.ay+dy*t);
        best=std::min(best,ex*ex+ey*ey);
    }
    return std::sqrt(best)*village::SCALE;
}
void drawSandboxVillageRoads(SDL_Renderer* r,const World& w){
    if(!w.largeVillage)return;
    const float camX=w.hero.pos.x-WIDTH*.5f,camY=w.hero.pos.y-HEIGHT*.5f;
    const float left=std::max(camX,SANDBOX_VILLAGE_X);
    const float right=std::min(camX+WIDTH,SANDBOX_VILLAGE_X+village::WORLD_W);
    const float top=std::max(camY,SANDBOX_VILLAGE_Y);
    const float bottom=std::min(camY+HEIGHT,SANDBOX_VILLAGE_Y+village::WORLD_H);
    if(left>=right||top>=bottom)return;
    constexpr int stoneSize=8;
    const int x0=int(std::floor(left/stoneSize))*stoneSize;
    const int x1=int(std::ceil(right/stoneSize))*stoneSize;
    const int y0=int(std::floor(top/stoneSize))*stoneSize;
    const int y1=int(std::ceil(bottom/stoneSize))*stoneSize;
    for(int y=y0;y<y1;y+=stoneSize)for(int x=x0;x<x1;x+=stoneSize){
        const uint32_t h=sandboxNoise(x/stoneSize,y/stoneSize,w.sandboxSeed^0xC0BB1EU);
        const float jitterX=float(int(h&3U)-1),jitterY=float(int((h>>5)&3U)-1);
        const float wx=float(x)+4.f+jitterX,wy=float(y)+4.f+jitterY;
        // Never paint on top of the fountain footprint, even at road joins.
        // The extra padding keeps an exposed grassy ring around the basin.
        const Vec2 local=sandboxVillageLocal({wx,wy});
        const Vec2 fountain=village::fountainCenter();
        const float fdx=local.x-fountain.x,fdy=local.y-fountain.y;
        if(fdx*fdx+fdy*fdy<115.f*115.f)continue;
        const float distance=sandboxVillageRoadDistance({wx,wy});
        const float edgeJitter=float(int((h>>11)%7U)-3)*.75f;
        const float sx=float(x)-camX,sy=float(y)-camY;
        // Thin compacted-earth margin gives the irregular edge definition.
        if(distance<24.f+edgeJitter){
            SDL_FRect gravel{sx,sy,8.1f,8.1f};
            SDL_SetRenderDrawColor(r,110,97,73,255);
            SDL_RenderFillRect(r,&gravel);
        }
        if(distance>19.f+edgeJitter)continue;
        // A mostly complete but varied cobblestone surface. Tiny mortar
        // gaps prevent the road from appearing as a solid gray rectangle.
        const int shade=int((h>>17)%37U)-18;
        SDL_SetRenderDrawColor(r,76,69,60,255);
        SDL_FRect mortar{sx+1.f,sy+1.f,7.f,6.f};
        SDL_RenderFillRect(r,&mortar);
        SDL_SetRenderDrawColor(r,Uint8(std::clamp(151+shade,0,255)),
                               Uint8(std::clamp(141+shade,0,255)),
                               Uint8(std::clamp(123+shade,0,255)),255);
        SDL_FRect stone{sx+1.f+float((h>>9)&1U),sy+float((h>>10)&1U),6.f,5.f};
        SDL_RenderFillRect(r,&stone);
        SDL_SetRenderDrawColor(r,186,174,151,255);
        SDL_FRect highlight{stone.x+1.f,stone.y,stone.w-2.f,1.f};
        SDL_RenderFillRect(r,&highlight);
    }
}
void drawSandboxGrassTufts(SDL_Renderer* r,const World& w,const ArtAssets& art);
void drawSandbox(SDL_Renderer* r,World& w,const ArtAssets& art){
    // Terrain is GPU-cached in 256px render tiles. Visible tiles have priority
    // over prefetch; loading happens under a strict per-frame time budget.
    constexpr float TILE_PIXELS=256.f;
    constexpr size_t MAX_CACHED_TILES=96;
    constexpr int MAX_BUILDS_PER_FRAME=2;
    constexpr Uint64 MAX_BUILD_TICKS_PER_FRAME_MS=3;
    struct CachedTile {SDL_Texture* texture=nullptr;uint64_t lastUsed=0;};
    static std::unordered_map<uint64_t,CachedTile> cache;
    static SDL_Renderer* cacheRenderer=nullptr;
    static uint64_t frameCounter=0;
    ++frameCounter;
    if(cacheRenderer!=r){
        for(auto& entry:cache)if(entry.second.texture)SDL_DestroyTexture(entry.second.texture);
        cache.clear();
        cacheRenderer=r;
    }
    auto cacheKey=[&](int cx,int cy){
        uint64_t h=uint64_t(w.sandboxSeed)*0x9e3779b185ebca87ULL;
        h^=uint64_t(uint32_t(cx))*0xc2b2ae3d27d4eb4fULL;
        h^=uint64_t(uint32_t(cy))*0x165667b19e3779f9ULL;
        h^=h>>29;return h;
    };
    const float camX=w.hero.pos.x-WIDTH/2.f,camY=w.hero.pos.y-HEIGHT/2.f;
    const int minX=int(std::floor(camX/TILE_PIXELS));
    const int minY=int(std::floor(camY/TILE_PIXELS));
    const int maxX=int(std::floor((camX+WIDTH-1.f)/TILE_PIXELS));
    const int maxY=int(std::floor((camY+HEIGHT-1.f)/TILE_PIXELS));
    const float fx=(camX+WIDTH*.5f)/TILE_PIXELS;
    const float fy=(camY+HEIGHT*.5f)/TILE_PIXELS;
    const Uint64 frequency=SDL_GetPerformanceFrequency();
    const Uint64 beginTicks=SDL_GetPerformanceCounter();
    const Uint64 budgetTicks=frequency*MAX_BUILD_TICKS_PER_FRAME_MS/1000U;
    int builds=0;
    bool buildFailed=false;
    auto build=[&](int cx,int cy){
        if(builds>=MAX_BUILDS_PER_FRAME || buildFailed)return;
        if(SDL_GetPerformanceCounter()-beginTicks>=budgetTicks)return;
        const uint64_t key=cacheKey(cx,cy);
        if(cache.find(key)!=cache.end())return;
        SDL_Texture* texture=SDL_CreateTexture(r,SDL_PIXELFORMAT_RGBA8888,
                                               SDL_TEXTUREACCESS_TARGET,256,256);
        if(!texture){buildFailed=true;return;}
        SDL_SetTextureBlendMode(texture,SDL_BLENDMODE_NONE);
        if(!SDL_SetRenderTarget(r,texture)){
            SDL_DestroyTexture(texture);
            buildFailed=true;
            return;
        }
        SDL_SetRenderDrawColor(r,83,145,53,255);
        SDL_RenderClear(r);
        renderSandboxChunk(r,w,cx,cy);
        SDL_SetRenderTarget(r,nullptr);
        cache.emplace(key,CachedTile{texture,frameCounter});
        ++builds;
    };
    // Build visible missing tiles nearest to the hero first; prioritize
    // partial rows entering the view instead of always beginning top-left.
    struct TileRequest{int x,y;float priority;};
    std::vector<TileRequest> requests;
    for(int cy=minY;cy<=maxY;cy++)for(int cx=minX;cx<=maxX;cx++){
        if(cache.find(cacheKey(cx,cy))!=cache.end())continue;
        const float dx=float(cx)+.5f-fx,dy=float(cy)+.5f-fy;
        requests.push_back({cx,cy,dx*dx+dy*dy});
    }
    std::sort(requests.begin(),requests.end(),[](const TileRequest& lhs,const TileRequest& rhs){
        return lhs.priority<rhs.priority;
    });
    for(const auto& req:requests)build(req.x,req.y);
    // Draw existing tiles immediately. Unbuilt areas receive a matching
    // meadow shade until their render tile is generated.
    for(int cy=minY;cy<=maxY;cy++)for(int cx=minX;cx<=maxX;cx++){
        SDL_FRect dst{float(cx)*TILE_PIXELS-camX,float(cy)*TILE_PIXELS-camY,
                      TILE_PIXELS,TILE_PIXELS};
        auto it=cache.find(cacheKey(cx,cy));
        if(it!=cache.end()){
            it->second.lastUsed=frameCounter;
            SDL_RenderTexture(r,it->second.texture,nullptr,&dst);
        }else{
            SDL_SetRenderDrawColor(r,83,145,53,255);
            SDL_RenderFillRect(r,&dst);
        }
    }
    // Spend any remaining budget on an extra tile row around the viewport,
    // favoring the direction of motion. Prefetch happens before it is visible.
    if(builds<MAX_BUILDS_PER_FRAME && !buildFailed){
        std::vector<TileRequest> ahead;
        const float leadX=w.hero.facing.x*.70f,leadY=w.hero.facing.y*.70f;
        for(int cy=minY-1;cy<=maxY+1;cy++)for(int cx=minX-1;cx<=maxX+1;cx++){
            if(cx>=minX && cx<=maxX && cy>=minY && cy<=maxY)continue;
            if(cache.find(cacheKey(cx,cy))!=cache.end())continue;
            const float dx=float(cx)+.5f-fx-leadX;
            const float dy=float(cy)+.5f-fy-leadY;
            ahead.push_back({cx,cy,dx*dx+dy*dy});
        }
        std::sort(ahead.begin(),ahead.end(),[](const TileRequest& lhs,const TileRequest& rhs){
            return lhs.priority<rhs.priority;
        });
        for(const auto& req:ahead)build(req.x,req.y);
    }
    // LRU rather than unordered_map begin() eviction. This preserves tiles
    // currently used on screen and avoids regenerating them at boundaries.
    while(cache.size()>MAX_CACHED_TILES){
        auto victim=cache.end();
        for(auto it=cache.begin();it!=cache.end();++it)
            if(it->second.lastUsed!=frameCounter &&
               (victim==cache.end() || it->second.lastUsed<victim->second.lastUsed))
                victim=it;
        if(victim==cache.end())break;
        SDL_DestroyTexture(victim->second.texture);
        cache.erase(victim);
    }
    drawSandboxGrassTufts(r,w,art);
}

// Tall grass is an independent, world-anchored sprite. Render in two passes
// around the hero so blades in front of the hero cover the body naturally.
// No chunk texture regeneration or collisions are needed.
void drawSandboxHighGrass(SDL_Renderer* r,World& w,const ArtAssets& art,bool foreground){
    if(!art.highGrass)return;
    float imageW=0.f,imageH=0.f;
    if(!SDL_GetTextureSize(art.highGrass,&imageW,&imageH) || imageW<=0.f || imageH<=0.f)return;
    const float aspect=std::clamp(imageW/imageH,.45f,1.7f);
    const float camX=w.hero.pos.x-WIDTH/2.f,camY=w.hero.pos.y-HEIGHT/2.f;
    const int minX=int(std::floor(camX/float(SANDBOX_TILE)))-3;
    const int minY=int(std::floor(camY/float(SANDBOX_TILE)))-4;
    const int maxX=int(std::floor((camX+WIDTH)/float(SANDBOX_TILE)))+3;
    const int maxY=int(std::floor((camY+HEIGHT)/float(SANDBOX_TILE)))+3;
    for(int ty=minY;ty<=maxY;ty++)for(int tx=minX;tx<=maxX;tx++){
        // Patch-scale hash groups several nearby plants together.
        const int patchX=int(std::floor(double(tx)/4.0));
        const int patchY=int(std::floor(double(ty)/4.0));
        const uint32_t patch=sandboxNoise(patchX,patchY,w.sandboxSeed^0xABCD7123U);
        if(patch%100U>=24U)continue;
        const uint32_t h=sandboxNoise(tx,ty,w.sandboxSeed^0x51AB916BU);
        if(h%100U>=17U || sandboxTileAt(w,tx,ty)!=0)continue;
        const float baseX=float(tx*SANDBOX_TILE+7+int((h>>9)%19U));
        const float baseY=float(ty*SANDBOX_TILE+13+int((h>>17)%15U));
        if(sandboxRiverNear(baseX,baseY-45.f,67.f))continue;
        if(sandboxWallTestArea(baseX,baseY-45.f,65.f))continue;
        if((baseY>w.hero.pos.y)!=foreground)continue;
        // Tall, broad cover instead of thin decorative meadow blades.
        const float height=100.f+float((h>>23)%33U);
        const float width=height*aspect*1.3f;
        if(sandboxGrassOverlapsTree(w,baseX-width*.5f,baseY-height,width,height))
            continue;
        const SDL_FRect dst{baseX-camX-width*.5f,baseY-camY-height,width,height};
        if(dst.x>WIDTH||dst.y>HEIGHT||dst.x+dst.w<0||dst.y+dst.h<0)continue;
        SDL_RenderTexture(r,art.highGrass,nullptr,&dst);
    }
}

void drawSandboxGrassTufts(SDL_Renderer* r,const World& w,const ArtAssets& art){
    if(art.grassTufts.empty())return;
    const float camX=w.hero.pos.x-WIDTH/2.f,camY=w.hero.pos.y-HEIGHT/2.f;
    const int minX=int(std::floor(camX/float(SANDBOX_TILE)))-1;
    const int minY=int(std::floor(camY/float(SANDBOX_TILE)))-1;
    const int maxX=int(std::floor((camX+WIDTH)/float(SANDBOX_TILE)))+1;
    const int maxY=int(std::floor((camY+HEIGHT)/float(SANDBOX_TILE)))+1;
    for(int ty=minY;ty<=maxY;ty++)for(int tx=minX;tx<=maxX;tx++){
        if(sandboxTileAt(const_cast<World&>(w),tx,ty)!=0)continue;
        const uint32_t h=sandboxNoise(tx,ty,w.sandboxSeed^0x6A455U);
        if(h%100U>=12U)continue;
        const size_t variant=size_t((h>>8)%uint32_t(art.grassTufts.size()));
        SDL_Texture* texture=art.grassTufts[variant];
        if(!texture)continue;
        float sourceW=0.f,sourceH=0.f;
        if(!SDL_GetTextureSize(texture,&sourceW,&sourceH)||sourceW<=0.f||sourceH<=0.f)continue;
        const float drawH=17.f+float((h>>16)%12U);
        const float drawW=drawH*(sourceW/sourceH);
        const float worldX=float(tx*SANDBOX_TILE+5+int((h>>20)%22U));
        const float worldY=float(ty*SANDBOX_TILE+7+int((h>>25)%18U));
        if(sandboxRiverNear(worldX,worldY-13.f,22.f))continue;
        if(sandboxWallTestArea(worldX,worldY-13.f,23.f))continue;
        if(sandboxGrassOverlapsTree(const_cast<World&>(w),
                                      worldX-drawW*.5f,worldY-drawH,drawW,drawH))
            continue;
        const SDL_FRect dst{worldX-camX-drawW*.5f,worldY-camY-drawH,drawW,drawH};
        if(dst.x>WIDTH||dst.y>HEIGHT||dst.x+dst.w<0||dst.y+dst.h<0)continue;
        SDL_RenderTexture(r,texture,nullptr,&dst);
    }
}
void drawMap(SDL_Renderer* r,float time){
    rect(r,0,0,WIDTH,HEIGHT,55,102,67);
    for(int y=0;y<ROWS;y++)for(int x=0;x<COLS;x++){
        uint32_t n=noise(x,y);
        int px=x*TILE,py=y*TILE;
        if(pathTile(x,y)){
            int variation=static_cast<int>(n%18);
            rect(r,px,py,TILE,TILE,133+variation,112+variation,78+variation/2);
            if(n%3==0) rect(r,px+5+(n%17),py+8,5,3,105,89,69);
        }else{
            int variation=static_cast<int>(n%20);
            rect(r,px,py,TILE,TILE,48+variation,100+variation,62+variation/3);
            if(!solidTile(x,y)){
                if(n%4==0)rect(r,px+6+(n%18),py+11,2,5,100,146,80);
                if(n%11==0){
                    rect(r,px+15,py+18,3,3,231,199,104);
                    rect(r,px+19,py+17,3,3,230,228,175);
                }
            }
        }
    }
    // Stream, bridges, stone well and village decorations.
    for(int y=0;y<HEIGHT;y+=12){
        int xx=WIDTH-34+static_cast<int>(8*std::sin(y*0.03));
        rect(r,xx,y,34,12,45,96,126);
        line(r,xx+5,y+5,xx+19,y+5,77,146,173);
    }
    for(int y=0;y<ROWS;y++)for(int x=0;x<COLS;x++)
        if(inTree(x,y)) drawTree(r,x*TILE,y*TILE,noise(x,y));
    drawHouse(r,3*TILE,3*TILE,6*TILE,5*TILE,true);
    drawHouse(r,21*TILE,3*TILE,6*TILE,5*TILE,false);
    drawHouse(r,4*TILE,14*TILE,6*TILE,4*TILE,false);
    rect(r,19*TILE,13*TILE,64,9,92,77,56);
    rect(r,19*TILE+8,13*TILE-21,48,24,127,119,104);
    rect(r,19*TILE+16,13*TILE-16,32,17,48,65,74);
    rect(r,19*TILE+26,13*TILE-13,12,10,57,121,150);
    for(int i=0;i<7;i++){
        int x=11*TILE+i*32;
        rect(r,x,2*TILE,4,22,95,69,45);
        rect(r,x,2*TILE,31,4,134,108,71);
    }
    (void)time;
}
void drawKnight(SDL_Renderer* r,Vec2 p,Vec2 facing,float slash,bool hurt){
    int x=static_cast<int>(p.x), y=static_cast<int>(p.y);
    rect(r,x-13,y+12,27,6,39,66,48);
    rect(r,x-9,y+3,7,13,48,47,57);
    rect(r,x+3,y+3,7,13,48,47,57);
    rect(r,x-11,y-14,22,24,hurt?207:49,hurt?83:88,hurt?73:135);
    rect(r,x-7,y-13,14,9,133,144,163);
    rect(r,x-9,y-27,18,16,147,154,165);
    rect(r,x-6,y-24,12,5,64,74,88);
    rect(r,x-10,y-28,20,4,204,199,154);
    rect(r,x-15,y-11,5,17,135,145,160);
    rect(r,x+11,y-11,5,17,135,145,160);
    // Red cape and crest.
    rect(r,x-3,y-13,7,17,153,49,48);
    rect(r,x-1,y-13,3,12,220,177,78);
    // Sword and attack trail.
    int sx=x+static_cast<int>(facing.x*25)+12;
    int sy=y+static_cast<int>(facing.y*25)-9;
    line(r,x+12,y-5,sx,sy,201,206,216);
    rect(r,sx-3,sy-3,7,4,224,210,160);
    if(slash>0){
        color(r,243,216,126);
        for(int i=-2;i<=2;i++){
            int ax=x+static_cast<int>(facing.x*42-facing.y*i*9);
            int ay=y+static_cast<int>(facing.y*42+facing.x*i*9);
            SDL_RenderPoint(r,float(ax),float(ay));
            rect(r,ax-2,ay-2,4,4,244,213,132);
        }
    }
}
void drawEnemy(SDL_Renderer* r,const Enemy& e){
    int x=static_cast<int>(e.pos.x),y=static_cast<int>(e.pos.y+std::sin(e.wobble)*2);
    rect(r,x-12,y+12,24,5,36,66,47);
    rect(r,x-10,y-12,20,25,94,65,45);
    rect(r,x-13,y-23,26,16,94,112,65);
    rect(r,x-8,y-20,5,4,239,93,65);
    rect(r,x+3,y-20,5,4,239,93,65);
    rect(r,x-13,y-27,9,10,71,89,52);
    rect(r,x+5,y-27,9,10,71,89,52);
    rect(r,x-15,y-3,5,18,74,66,56);
    rect(r,x+11,y-3,5,18,74,66,56);
    rect(r,x-12,y-33,24,3,62,42,35);
    rect(r,x-12,y-33,static_cast<int>(24.f*std::max(0,e.hp)/float(equipment::ENEMY_HEALTH)),3,188,66,57);
}
// Sprite atlas: 8 columns (walk/attack) x 4 directions.
// If goblin.png is missing, keep the existing procedural silhouette.
void drawCombatGoblin(SDL_Renderer* r,const ArtAssets& art,const Enemy& e){
    if(!art.goblinAtlas){drawEnemy(r,e);return;}
    float atlasW=0.f,atlasH=0.f;
    if(!SDL_GetTextureSize(art.goblinAtlas,&atlasW,&atlasH))return;
    int row=0;
    if(std::abs(e.facing.x)>std::abs(e.facing.y))
        row=e.facing.x<0.f?1:2;
    else if(e.facing.y<0.f)row=3;
    const int pose=e.preparing?4+(int(e.windup*8.f)%3):
                    e.stagger>0.f?7:(int(e.wobble*1.4f)%4);
    const float cw=atlasW/8.f,ch=atlasH/4.f;
    const SDL_FRect src{cw*float(pose)+cw*.04f,
                       ch*float(row)+ch*.04f,cw*.92f,ch*.92f};
    const float size=64.f;
    const SDL_FRect dst{e.pos.x-size/2.f,e.pos.y-59.f,size,73.f};
    if(e.flash>0.f)SDL_SetTextureColorMod(art.goblinAtlas,255,112,102);
    SDL_RenderTexture(r,art.goblinAtlas,&src,&dst);
    if(e.flash>0.f)SDL_SetTextureColorMod(art.goblinAtlas,255,255,255);
    // HP bar and enemy attack warning are rendered over the actual sprite.
    rect(r,int(e.pos.x)-20,int(e.pos.y)-66,40,5,55,31,31);
    rect(r,int(e.pos.x)-20,int(e.pos.y)-66,
         int(40.f*std::max(0,e.hp)/float(equipment::ENEMY_HEALTH)),
         5,198,69,66);
    if(e.preparing){
        // Readable windup cue, including when the atlas does not depict it.
        const int radius=int(20+8.f*(1.f-e.windup/combat::ENEMY_WINDUP));
        color(r,248,96,65);
        for(int i=0;i<28;i++){
            const float a=2.f*combat::PI*float(i)/28.f;
            SDL_RenderPoint(r,e.pos.x+float(radius)*std::cos(a),
                             e.pos.y+float(radius)*std::sin(a));
        }
        fillText(r,"!",int(e.pos.x)-4,int(e.pos.y)-80,3,247,113,82);
    }
    if(e.floatDamage>0.f){
        const int rise=int((.58f-e.floatDamage)*36.f);
        fillText(r,std::to_string(e.damageNumber),
                 int(e.pos.x)-7,int(e.pos.y)-92-rise,2,255,213,123);
    }
}
void drawBowCharge(SDL_Renderer* r,const ArtAssets& art,
                    Vec2 hero,Vec2 facing,float charge){
    if(!art.bowAtlas || charge<=0.f)return;
    float width=0.f,height=0.f;
    if(!SDL_GetTextureSize(art.bowAtlas,&width,&height) || width<4.f || height<2.f)return;
    const float cellW=width/4.f,cellH=height/2.f;
    // Reserve the fully drawn final frame for the moment the arrow can
    // actually be released. The first three frames fill the 1s wind-up.
    const int frame=charge>=BOW_FULL_CHARGE_TIME
        ?3:std::clamp(int((charge/BOW_FULL_CHARGE_TIME)*3.f),0,2);
    const SDL_FRect src{float(frame)*cellW,0.f,cellW,cellH};
    const float angle=std::atan2(facing.y,facing.x)*180.f/combat::PI;
    const Vec2 center{hero.x+facing.x*27.f,hero.y-25.f+facing.y*27.f};
    const SDL_FRect dst{center.x-31.f,center.y-31.f,62.f,62.f};
    SDL_RenderTextureRotated(r,art.bowAtlas,&src,&dst,double(angle),nullptr,SDL_FLIP_NONE);
}
void drawArrowProjectiles(SDL_Renderer* r,const ArtAssets& art,
                          const std::vector<ArrowProjectile>& arrows,Vec2 camera){
    if(!art.bowAtlas)return;
    float width=0.f,height=0.f;
    if(!SDL_GetTextureSize(art.bowAtlas,&width,&height))return;
    const SDL_FRect src{width*.365f,height*.715f,width*.275f,height*.155f};
    for(const auto& arrow:arrows){
        const float x=arrow.pos.x-camera.x,y=arrow.pos.y-camera.y;
        const SDL_FRect dst{x-25.f,y-8.f,50.f,16.f};
        // Embedded arrows hold still, then fade out smoothly.
        const Uint8 alpha=arrow.embedded
            ?Uint8(std::clamp(255.f*std::min(1.f,arrow.life/1.2f),0.f,255.f))
            :Uint8(255);
        SDL_SetTextureAlphaMod(art.bowAtlas,alpha);
        SDL_RenderTextureRotated(r,art.bowAtlas,&src,&dst,
                                 double(arrow.angle*180.f/combat::PI),
                                 nullptr,SDL_FLIP_NONE);
    }
    SDL_SetTextureAlphaMod(art.bowAtlas,255);
}
// Render an animated sword sweep in the facing direction, after the hero.
void drawSwordSwing(SDL_Renderer* r,const ArtAssets& art,
                    Vec2 hero,Vec2 facing,float remaining,int weaponId){
    if(remaining<=0.f)return;
    const float angle=std::atan2(facing.y,facing.x);
    // A lightweight procedural slash is always visible even if the supplied
    // sword sprite sheet is missing or has a different animation layout.
    SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
    color(r,249,218,137,220);
    for(int i=0;i<20;i++){
        const float offset=(-combat::ATTACK_HALF_ANGLE+
                            2.f*combat::ATTACK_HALF_ANGLE*float(i)/19.f)+angle;
        const float range=38.f+float(i%3);
        SDL_RenderPoint(r,hero.x+std::cos(offset)*range,
                         hero.y-15.f+std::sin(offset)*range);
    }
    SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_NONE);
    if(!art.swordAtlas)return;
    float w=0.f,h=0.f;
    if(!SDL_GetTextureSize(art.swordAtlas,&w,&h))return;
    const int pose=combat::slashFrame(remaining,4);
    const SDL_FRect src{w*float(pose)/4.f,0.f,w/4.f,h/2.f};
    // The source's right-facing sweep is rotated toward the attack vector.
    const SDL_FRect dst{hero.x+facing.x*28.f-29.f,
                        hero.y+facing.y*28.f-45.f,58.f,58.f};
    if(weaponId==17)SDL_SetTextureColorMod(art.swordAtlas,170,129,94);
    SDL_RenderTextureRotated(r,art.swordAtlas,&src,&dst,
                             double(angle*180.f/combat::PI),
                             nullptr,SDL_FLIP_NONE);
    if(weaponId==17)SDL_SetTextureColorMod(art.swordAtlas,255,255,255);
}

// A few small translucent pixels near the boots. Particles are spawned in
// world coordinates, then shifted with the village camera during rendering.
// Add a transparent midnight-blue veil over the completed world frame.
// No render target or per-frame texture is created. UI is drawn afterwards.
void drawNightTint(SDL_Renderer* renderer,float worldTime){
    const float dark=day_night::darkness(worldTime);
    if(dark<=.001f)return;
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
    // Blue-black instead of pure black retains outdoor forms at night.
    SDL_SetRenderDrawColor(renderer,10,16,34,
        Uint8(std::clamp(dark*207.f,0.f,255.f)));
    const SDL_FRect fullScreen{0.f,0.f,float(WIDTH),float(HEIGHT)};
    SDL_RenderFillRect(renderer,&fullScreen);
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
}
// Draw before the hero so the feet always remain in the foreground.
void drawFootstepParticles(SDL_Renderer* renderer,
                           const footsteps::Emitter& emitter,Vec2 camera){
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
    for(const auto& particle:emitter.particles){
        if(particle.life<=0.f || particle.lifetime<=0.f)continue;
        const float ratio=particle.life/particle.lifetime;
        const float x=particle.position.x-camera.x;
        const float y=particle.position.y-camera.y;
        if(x<-10.f || x>WIDTH+10.f || y<-10.f || y>HEIGHT+10.f)continue;
        const Uint8 alpha=Uint8(std::clamp(185.f*ratio,0.f,255.f));
        Uint8 red=135,green=177,blue=80;
        switch(particle.surface){
            case footsteps::Surface::Grass:
                red=particle.variant==0?89:particle.variant==1?135:167;
                green=particle.variant==0?153:particle.variant==1?184:196;
                blue=particle.variant==0?53:particle.variant==1?73:91;
                break;
            case footsteps::Surface::Dirt:
                red=particle.variant==0?117:particle.variant==1?155:185;
                green=particle.variant==0?70:particle.variant==1?91:122;
                blue=particle.variant==0?45:particle.variant==1?57:78;
                break;
            case footsteps::Surface::Stone:
                red=particle.variant==0?140:particle.variant==1?177:206;
                green=particle.variant==0?136:particle.variant==1?171:198;
                blue=particle.variant==0?126:particle.variant==1?159:179;
                break;
            case footsteps::Surface::Sand:
                red=particle.variant==0?204:particle.variant==1?225:243;
                green=particle.variant==0?172:particle.variant==1?195:218;
                blue=particle.variant==0?112:particle.variant==1?137:170;
                break;
        }
        SDL_SetRenderDrawColor(renderer,red,green,blue,alpha);
        const float diameter=particle.size*(1.1f+.45f*(1.f-ratio));
        // Blade-shaped green fragments, tiny drifting stone dust, and
        // square brown clumps deliberately read as distinct surfaces.
        const float height=particle.surface==footsteps::Surface::Grass
            ?diameter*.45f:particle.surface==footsteps::Surface::Stone
            ?diameter*.75f:diameter;
        const SDL_FRect fragment{x-diameter*.5f,y-height*.5f,diameter,height};
        SDL_RenderFillRect(renderer,&fragment);
    }
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
}
// Render each 32px-grid wooden cube using a cropped transparent wall.png.
// The feet align with the grid cell; front pieces are rendered after hero.
// Polygon-clipped cube faces: rectangular SDL_RenderTexture source crops
// cut the sloping top edge flat, leaving a row of visible "boxes".
// These two masks follow the cube perspective instead of a rectangle.
// A neighbor below covers the front face, a neighbor on the right covers
// the right-side face. UVs are sampled from the ORIGINAL full crop, so the
// remaining top texture does not stretch when two walls touch.
// New wall.png is front-facing (no visible right-side face).  One wall
// occupies exactly one 32px cell horizontally, so adjacent pieces share
// an edge instead of overlapping their wooden faces.  The taller 55px
// image is drawn back-to-front; the next row naturally covers the lower
// portion of the preceding row, including the sloped top/front seam.
// Three-view wall.png: top, front and right-side materials.
// Adjacent blocks are recomposed as continuous SURFACE RUNS, not individual
// cuboids. Only the perimeter of each connected structure has vertical faces.
// Quads are stretched over each contiguous run to avoid repeating borders
// between cells; no GPU readback or extra render target is required.
// Center-cut square samples from the three faces in wall.png.
// Original artwork includes black/transparent padding and a dark frame:
// UVs below keep just the inner wooden square (about 374x374 source pixels).
// Use the exact same sampling for the placement ghost and cached wall mesh.
struct WoodWallUV { float u0,v0,u1,v1; };
constexpr WoodWallUV woodWallUV(int face){
    constexpr WoodWallUV samples[3]={
        {.107f,.216f,.291f,.706f}, // TOP, horizontal planks
        {.435f,.216f,.619f,.706f}, // FRONT, upright planks
        {.766f,.216f,.950f,.706f}  // RIGHT, upright planks
    };
    return samples[face<0?0:face>2?2:face];
}
// Temporary all-code wooden wall style. No wall.png or atlas UVs are needed.
// These are solid colored surfaces with horizontal plank seams like the
// reference image. Adjacent cells omit internal side/front surfaces.
// Oblique orthographic projection of a true 3D wooden wall cube.
// The floor X/Y footprint stays on the existing 32x32 world grid; height Z
// projects 12px to the left and 23px upward. Unlike a manually attached side
// strip, the roof, south face and east face share the same 3D vertices.
struct WoodWallPoint3 {float x,y,z;};
constexpr float WOOD_WALL_CELL=32.f;
constexpr float WOOD_WALL_HEIGHT=22.f; // shorter wall, about 16px visible front
SDL_FPoint projectWoodWall(WoodWallPoint3 p,Vec2 camera){
    // Straight-on projection: only the roof and the south/front face appear.
    // No horizontal Z-offset means no visible right side or slanted roof edge.
    return {p.x-camera.x,p.y-.71875f*p.z-camera.y};
}
void drawWoodWall3DQuad(SDL_Renderer* r,Vec2 camera,
                        WoodWallPoint3 a,WoodWallPoint3 b,
                        WoodWallPoint3 c,WoodWallPoint3 d,
                        Uint8 red,Uint8 green,Uint8 blue,Uint8 alpha){
    SDL_Vertex vertices[4]{};
    const WoodWallPoint3 points[4]={a,b,c,d};
    const SDL_FColor tint{float(red)/255.f,float(green)/255.f,
                          float(blue)/255.f,float(alpha)/255.f};
    for(int k=0;k<4;++k){
        vertices[k].position=projectWoodWall(points[k],camera);
        vertices[k].color=tint;
    }
    constexpr int indices[6]={0,1,2,0,2,3};
    SDL_RenderGeometry(r,nullptr,vertices,4,indices,6);
}
// Crop the CENTER of the left/top panel of the 3-view wall.png.
// The outer dark frame and transparent gutters are deliberately excluded.
// The 4 vertex UVs are mapped onto the projected roof directly, so the
// wooden planks follow the existing 3D geometry without changing its angle.
// Three-view wall.png (2172x724): top, front and right side.
// Crop just inside the dark fringes/transparent gutters of each panel.
// Keep these UVs centralized so the same face material is used for real
// blocks and placement previews, with no changes to the 3D projection.
void drawWoodWall3DMaterial(SDL_Renderer* r,SDL_Texture* texture,Vec2 camera,
                            WoodWallPoint3 a,WoodWallPoint3 b,
                            WoodWallPoint3 c,WoodWallPoint3 d,
                            int material,Uint8 alpha,bool valid){
    if(!texture)return;
    struct FaceCrop {float left,right,top,bottom;};
    constexpr FaceCrop regions[3]={
        {100.f/2172.f,624.f/2172.f,126.f/724.f,642.f/724.f}, // top
        {822.f/2172.f,1350.f/2172.f,126.f/724.f,642.f/724.f},// front
        {1550.f/2172.f,2072.f/2172.f,126.f/724.f,642.f/724.f}// side
    };
    const FaceCrop uv=regions[std::clamp(material,0,2)];
    const WoodWallPoint3 points[4]={a,b,c,d};
    const SDL_FPoint texCoord[4]={
        {uv.left,uv.top},{uv.right,uv.top},
        {uv.right,uv.bottom},{uv.left,uv.bottom}
    };
    // The source image already has distinct light/top and dark/side tones.
    const float shade=material==0?1.f:material==1?.94f:.86f;
    const SDL_FColor tint=valid
        ?SDL_FColor{shade,shade,shade,float(alpha)/255.f}
        :SDL_FColor{1.f,.42f,.42f,float(alpha)/255.f};
    SDL_Vertex vertices[4]{};
    for(int i=0;i<4;++i){
        vertices[i].position=projectWoodWall(points[i],camera);
        vertices[i].tex_coord=texCoord[i];
        vertices[i].color=tint;
    }
    constexpr int indices[6]={0,1,2,0,2,3};
    SDL_RenderGeometry(r,texture,vertices,4,indices,6);
}
void drawWoodWall3DLine(SDL_Renderer* r,Vec2 camera,
                        WoodWallPoint3 a,WoodWallPoint3 b,Uint8 alpha){
    const SDL_FPoint pa=projectWoodWall(a,camera);
    const SDL_FPoint pb=projectWoodWall(b,camera);
    SDL_SetRenderDrawColor(r,100,62,43,alpha);
    SDL_RenderLine(r,pa.x,pa.y,pb.x,pb.y);
}
// Each wall is a 3D prism. The east/south faces are generated ONLY at the
// outer perimeter of all the placed cells (the equivalent of face culling).
void drawWoodWallCube3D(SDL_Renderer* r,SDL_Texture* wallTexture,
                        Vec2 camera,int cx,int cy,
                        bool southNeighbor,bool eastNeighbor,
                        Uint8 alpha=255,bool valid=true){
    const float x=float(cx)*WOOD_WALL_CELL,y=float(cy)*WOOD_WALL_CELL;
    const float x1=x+WOOD_WALL_CELL,y1=y+WOOD_WALL_CELL;
    constexpr float z=WOOD_WALL_HEIGHT;
    const Uint8 topR=valid?193:225,topG=valid?142:81,topB=valid?95:81;
    const Uint8 frontR=valid?167:191,frontG=valid?112:69,frontB=valid?76:69;
    const Uint8 sideR=valid?138:169,sideG=valid?90:57,sideB=valid?61:57;
    SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
    // Draw no east face, even at exposed ends. All blocks share the same
    // top/front projection, so connected roofs have no sideways overhang.
    (void)eastNeighbor;
    // South/front face is visible only on the southern exterior.
    if(!southNeighbor){
        if(wallTexture){
            drawWoodWall3DMaterial(r,wallTexture,camera,
                {x,y1,z},{x1,y1,z},{x1,y1,0.f},{x,y1,0.f},
                1,alpha,valid);
        }else{
            drawWoodWall3DQuad(r,camera,{x,y1,z},{x1,y1,z},
                {x1,y1,0.f},{x,y1,0.f},frontR,frontG,frontB,alpha);
            for(float v:{.25f,.50f,.75f}){
                const float xx=x+v*WOOD_WALL_CELL;
                drawWoodWall3DLine(r,camera,{xx,y1,z},{xx,y1,0.f},alpha);
            }
        }
    }
    // Top material uses a clean center crop of the user's wall.png.
    // Keep the colored procedural roof as a safe fallback if it is missing.
    if(wallTexture){
        drawWoodWall3DMaterial(r,wallTexture,camera,
            {x,y,z},{x1,y,z},{x1,y1,z},{x,y1,z},0,alpha,valid);
    }else{
        drawWoodWall3DQuad(r,camera,{x,y,z},{x1,y,z},
            {x1,y1,z},{x,y1,z},topR,topG,topB,alpha);
        for(float v:{.25f,.50f,.75f}){
            const float yy=y+v*WOOD_WALL_CELL;
            drawWoodWall3DLine(r,camera,{x,yy,z},{x1,yy,z},alpha);
        }
    }
    SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_NONE);
}
struct WoodWall3DCell {
    int x=0,y=0;
    bool hasSouth=false,hasEast=false;
};
struct WoodWall3DCache {
    std::unordered_set<uint64_t> snapshot;
    std::vector<WoodWall3DCell> cells;
};
void rebuildWoodWall3DCache(WoodWall3DCache& cache,const World& w){
    cache.snapshot=w.builtWoodWalls;
    cache.cells.clear();
    cache.cells.reserve(w.builtWoodWalls.size());
    for(uint64_t key:w.builtWoodWalls){
        const int x=int(int32_t(uint32_t(key>>32)));
        const int y=int(int32_t(uint32_t(key)));
        cache.cells.push_back({x,y,
            w.builtWoodWalls.count(woodWallKey(x,y+1))!=0,
            w.builtWoodWalls.count(woodWallKey(x+1,y))!=0});
    }
    std::sort(cache.cells.begin(),cache.cells.end(),
        [](const WoodWall3DCell& a,const WoodWall3DCell& b){
            return a.y==b.y?a.x<b.x:a.y<b.y;
        });
}
void drawBuiltWoodWalls(SDL_Renderer* r,const World& w,
                        const ArtAssets& art,bool foreground){
    if(w.scene!=Scene::SANDBOX)return;
    static WoodWall3DCache cache;
    if(cache.snapshot!=w.builtWoodWalls)rebuildWoodWall3DCache(cache,w);
    const Vec2 camera{w.hero.pos.x-WIDTH*.5f,w.hero.pos.y-HEIGHT*.5f};
    for(const auto& cell:cache.cells){
        const float feetY=float(cell.y+1)*WOOD_WALL_CELL;
        if((feetY>w.hero.pos.y)!=foreground)continue;
        const float px=float(cell.x)*WOOD_WALL_CELL-camera.x;
        const float py=float(cell.y)*WOOD_WALL_CELL-camera.y;
        if(px<-70.f||px>WIDTH+70.f||py<-100.f||py>HEIGHT+90.f)continue;
        drawWoodWallCube3D(r,art.woodWall,camera,cell.x,cell.y,
                           cell.hasSouth,cell.hasEast);
    }
}
// Workbenches are placed on the same grid as wooden walls, and are
// depth-sorted into the same foreground/background rendering passes.
void drawBuiltWorkbenches(SDL_Renderer* r,const World& w,
                          const ArtAssets& art,bool foreground){
    if(w.scene!=Scene::SANDBOX || !art.workbench)return;
    const Vec2 camera{w.hero.pos.x-WIDTH*.5f,w.hero.pos.y-HEIGHT*.5f};
    for(uint64_t key:w.builtWorkbenches){
        const int cx=int(int32_t(uint32_t(key>>32)));
        const int cy=int(int32_t(uint32_t(key)));
        const float feetY=float(cy+1)*32.f;
        if((feetY>w.hero.pos.y)!=foreground)continue;
        // 1.5x larger workbench, centered on its original 32px tile.
        // Keep its feet fixed at the tile's bottom so it sits on the ground.
        const SDL_FRect dst{float(cx)*32.f-camera.x-8.f,
                            float(cy)*32.f-camera.y-40.f,48.f,72.f};
        if(dst.x>WIDTH||dst.y>HEIGHT||dst.x+dst.w<0.f||dst.y+dst.h<0.f)
            continue;
        SDL_RenderTexture(r,art.workbench,nullptr,&dst);
    }
}
void drawWoodWallPlacementPreview(SDL_Renderer* r,World& w,
                                  const ArtAssets& art){
    const int id=selectedBuildingId(w);
    if(w.scene!=Scene::SANDBOX || id==0)return;
    const Vec2 camera{w.hero.pos.x-WIDTH*.5f,w.hero.pos.y-HEIGHT*.5f};
    const int cx=int(std::floor((w.inventoryMouseX+camera.x)/WOOD_WALL_CELL));
    const int cy=int(std::floor((w.inventoryMouseY+camera.y)/WOOD_WALL_CELL));
    const bool valid=canPlaceStructure(w,cx,cy);
    if(id==equipment::WOOD_WALL_ID){
        drawWoodWallCube3D(r,art.woodWall,camera,cx,cy,
            w.builtWoodWalls.count(woodWallKey(cx,cy+1))!=0,
            w.builtWoodWalls.count(woodWallKey(cx+1,cy))!=0,
            170,valid);
    }else if(art.workbench){
        SDL_SetTextureAlphaMod(art.workbench,170);
        // 1.5x larger workbench, centered on its original 32px tile.
        // Keep its feet fixed at the tile's bottom so it sits on the ground.
        const SDL_FRect dst{float(cx)*32.f-camera.x-8.f,
                            float(cy)*32.f-camera.y-40.f,48.f,72.f};
        SDL_RenderTexture(r,art.workbench,nullptr,&dst);
        SDL_SetTextureAlphaMod(art.workbench,255);
    }
    SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r,valid?75:231,valid?219:65,valid?87:65,220);
    const SDL_FRect rectangle{float(cx)*WOOD_WALL_CELL-camera.x,
                              float(cy)*WOOD_WALL_CELL-camera.y,
                              WOOD_WALL_CELL,WOOD_WALL_CELL};
    SDL_RenderRect(r,&rectangle);
    SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_NONE);
}
void drawHud(SDL_Renderer* r,const World& w){
    // Persistent health bar is drawn separately in all scenes.
    fillText(r,"KNIGHT OF ASHVALE",23,14,2,231,202,135);
    rect(r,WIDTH-225,10,213,54,22,32,38);
    outline(r,WIDTH-225,10,213,54,189,153,88);
    fillText(r,"GOBLINS: "+std::to_string(w.hero.kills)+"/8",WIDTH-213,21,2,233,199,133);
    fillText(r,"ATK "+std::to_string(equipment::attack(w.equipped))+
             "   DEF "+std::to_string(equipment::defense(w.equipped)),
             WIDTH-213,46,2,235,213,181);
    rect(r,9,HEIGHT-35,WIDTH-18,25,22,32,38);
    outline(r,9,HEIGHT-35,WIDTH-18,25,189,153,88);
    fillText(r,"WASD MOVE   LEFT CLICK ATTACK   SPACE ATTACK   ESC MENU",23,HEIGHT-28,2,231,209,168);
}
