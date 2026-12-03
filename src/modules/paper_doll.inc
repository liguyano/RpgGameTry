// Full-body sprite-sheet switcher.
// hero.png is the unarmored sheet; hero_simple_armo.png is the matching
// armored sheet. Select one complete sheet from the equipped chest slot.
namespace paper_doll {
constexpr int DIRECTIONS=8;
constexpr int POSES=10;
constexpr float FPS=12.f;
// Game direction order: down, down-left, left, up-left, up,
//                       up-right, right, down-right.
// Art row order: up, up-right, right, down-right, down,
//                down-left, left, up-left.
constexpr int SHEET_ROW[DIRECTIONS]={4,5,6,7,0,1,2,3};
struct Band {float top,bottom;};
constexpr Band HERO_ROWS[DIRECTIONS]={
    {8.f,158.f},{163.f,309.f},{315.f,461.f},{469.f,606.f},
    {609.f,747.f},{748.f,878.f},{882.f,1017.f},{1020.f,1166.f}
};
constexpr float HERO_CENTER[POSES]={
    172.f,305.f,427.f,554.f,678.f,803.f,927.f,1050.f,1169.f,1284.f
};
// Measured from hero_simple_armo.png (1341x1173); excludes the left labels.
constexpr float ARMOR_REF_W=1341.f, ARMOR_REF_H=1173.f;
constexpr Band ARMOR_ROWS[DIRECTIONS]={
    {8.f,158.f},{163.f,309.f},{310.f,460.f},{467.f,609.f},
    {610.f,750.f},{747.f,887.f},{890.f,1020.f},{1020.f,1160.f}
};
constexpr float ARMOR_CENTER[POSES]={
    173.f,304.f,430.f,554.f,679.f,801.f,924.f,1046.f,1164.f,1279.f
};
inline SDL_FRect source(int direction,int pose,float width,float height,bool armored){
    const int row=SHEET_ROW[static_cast<size_t>(direction)];
    const float refW=armored?ARMOR_REF_W:1330.f;
    const float refH=armored?ARMOR_REF_H:1182.f;
    const Band band=armored?ARMOR_ROWS[row]:HERO_ROWS[row];
    const float center=armored?ARMOR_CENTER[pose]:HERO_CENTER[pose];
    constexpr float cropW=110.f;
    const float sx=width/refW,sy=height/refH;
    const float left=std::max(0.f,center-cropW*.5f);
    return {left*sx,band.top*sy,
            std::min(cropW,refW-left)*sx,(band.bottom-band.top)*sy};
}
inline bool draw(SDL_Renderer* renderer,SDL_Texture* unarmoredHero,
                 SDL_Texture* armoredHero,game::Vec2 position,game::Vec2 facing,
                 bool moving,float animationTime,bool wearingArmor){
    SDL_Texture* sheet=(wearingArmor&&armoredHero)?armoredHero:unarmoredHero;
    if(!sheet)return false;
    float sheetW=0.f,sheetH=0.f;
    if(!SDL_GetTextureSize(sheet,&sheetW,&sheetH)||sheetW<=0.f||sheetH<=0.f)
        return false;
    const int direction=hero_anim::direction(facing);
    const int pose=moving?
        int(std::floor(std::max(0.f,animationTime)*FPS))%POSES:0;
    const bool useArmor=(sheet==armoredHero);
    const SDL_FRect src=source(direction,pose,sheetW,sheetH,useArmor);
    constexpr float scale=.82f; // Reduce hero visual size; keep the same foot anchor.
    constexpr float footOffset=14.f;
    const SDL_FRect dst{
        position.x-28.f*scale,
        position.y+footOffset-78.f*scale,
        56.f*scale,78.f*scale
    };
    SDL_RenderTexture(renderer,sheet,&src,&dst);
    return true;
}
} // namespace paper_doll
