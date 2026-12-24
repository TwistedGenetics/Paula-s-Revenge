// Paula's Revenge - (PW.6, AUDIO-01) one scale and one fall for the level meters: the mixer's strips and the top bar's L / R
#pragma once
#include <algorithm>

namespace prv::ui
{
// where a level sits on a meter, 0 .. 1: -60 dB the bottom, -30 dB a quarter up, 0 dB at 0.875, +6 dB the top (the faders' travel)
inline float meterDbToPos (float db)
{
    if (db <= -59.9f) return 0.0f;
    if (db < -30.0f) return 0.25f * (db + 60.0f) / 30.0f;
    return std::min (1.0f, 0.25f + 0.75f * (db + 30.0f) / 36.0f);
}
// one frame (60 a second): the level up at once and falling, its peak held and then falling
inline void meterFall (float in, float& level, float& hold, int& count)
{
    level = std::max (in, level * 0.906f);
    if (in >= hold) { hold = in; count = 80; }
    else if (count > 0) --count;
    else hold *= 0.949f;
}
} // namespace prv::ui
