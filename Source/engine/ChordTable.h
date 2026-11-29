// Paula's Revenge - the CHORD knob's shapes (ROM, RAVE, MORPH): semitones from the key played.
// (PR-AUD-010 follow-up) a constant table - initialised at compile time, so the audio thread never builds it, and
// iterating it never allocates (it used to be a function-local static array of std::vectors).
#pragma once

#include <algorithm>
#include <array>

namespace prv
{
struct ChordShape
{
    int n;
    std::array<int, 4> st;
    int size() const noexcept { return n; }
    const int* begin() const noexcept { return st.data(); }
    const int* end() const noexcept { return st.data() + n; }
};

inline constexpr std::array<ChordShape, 8> kChordShapes { {
    { 1, { 0 } }, { 3, { 0, 3, 7 } }, { 3, { 0, 4, 7 } }, { 4, { 0, 3, 7, 10 } }, { 4, { 0, 4, 7, 11 } },
    { 3, { 0, 7, 12 } }, { 3, { 0, 5, 7 } }, { 2, { 0, 12 } } } };

inline const ChordShape& chordShape (int c) noexcept { return kChordShapes[(size_t) std::clamp (c, 0, 7)]; }
} // namespace prv
