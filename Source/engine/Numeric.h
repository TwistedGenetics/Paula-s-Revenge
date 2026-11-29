// Paula's Revenge - numerical containment (PR-AUD-015, NEW-003)
//
// One NaN or Inf sample used to poison most effects for good: their filters and delay lines keep it circulating (the
// DSP lab measured 19 of 25 built-in effects never recovering). Audio is checked where it crosses a boundary - into
// and out of each insert effect, and on its way to the device - and anything non-finite becomes silence.
//
// The test looks at the float's bits (all exponent bits set = Inf or NaN), so it holds under any floating-point
// optimisation flags, and costs a compare per sample.
#pragma once

#include <cstdint>
#include <cstring>

namespace prv
{
inline bool isFiniteBits (float x) noexcept
{
    uint32_t u; std::memcpy (&u, &x, sizeof u);
    return (u & 0x7f800000u) != 0x7f800000u;
}

// replaces non-finite samples with 0; returns how many there were
inline int containNonFinite (float* x, int n) noexcept
{
    int bad = 0;
    for (int i = 0; i < n; ++i)
        if (! isFiniteBits (x[i])) { x[i] = 0.0f; ++bad; }
    return bad;
}
inline int containNonFinite (float* l, float* r, int n) noexcept { return containNonFinite (l, n) + (r != l ? containNonFinite (r, n) : 0); }
} // namespace prv
