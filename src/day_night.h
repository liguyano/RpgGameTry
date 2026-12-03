#pragma once
#include <algorithm>
#include <cmath>

// Smooth lighting cycle for outdoor scenes. All times are game seconds.
// 0-25: day, 25-50: sunset, 50-90: night, 90-120: sunrise.
namespace day_night {
inline constexpr float CYCLE_SECONDS=120.f;
inline constexpr float SUNSET_START=25.f;
inline constexpr float NIGHT_START=50.f;
inline constexpr float SUNRISE_START=90.f;
inline constexpr float SUNRISE_END=120.f;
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
