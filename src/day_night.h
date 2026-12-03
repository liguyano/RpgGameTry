#pragma once
#include <algorithm>
#include <cmath>

// Smooth outdoor lighting cycle; all values are game seconds.
// Day lasts 12 minutes, night lasts 12 minutes (24 minutes total).
// Sunset is the final minute of day; dawn is the final minute of night.
namespace day_night {
inline constexpr float DAY_SECONDS=12.f*60.f;
inline constexpr float NIGHT_SECONDS=12.f*60.f;
inline constexpr float CYCLE_SECONDS=DAY_SECONDS+NIGHT_SECONDS;
inline constexpr float SUNSET_START=DAY_SECONDS-60.f;
inline constexpr float NIGHT_START=DAY_SECONDS;
inline constexpr float SUNRISE_START=CYCLE_SECONDS-60.f;
inline constexpr float SUNRISE_END=CYCLE_SECONDS;
// Monsters use the same clock as lighting: hostile undead only begin
// spawning once full night arrives, and stop when the next day begins.
inline bool isNight(float seconds){
    const float t=std::fmod(std::max(0.f,seconds),CYCLE_SECONDS);
    return t>=NIGHT_START;
}
inline float smooth(float t){
    t=std::clamp(t,0.f,1.f);
    return t*t*(3.f-2.f*t);
}
inline float darkness(float seconds){
    float t=std::fmod(std::max(0.f,seconds),CYCLE_SECONDS);
    if(t<SUNSET_START)return 0.f;
    if(t<NIGHT_START)return smooth((t-SUNSET_START)/(NIGHT_START-SUNSET_START));
    if(t<SUNRISE_START)return 1.f;
    return 1.f-smooth((t-SUNRISE_START)/(SUNRISE_END-SUNRISE_START));
}
} // namespace day_night
