// Paula's Revenge - find slice points in a sample (plain C++, unit tested)
#pragma once

#include <cstdint>
#include <vector>

namespace prv
{
// Start points of hits (drum hits, notes) found by a jump in loudness.
// sensitivity 0..1 (higher finds quieter hits). The first point is always 0.
std::vector<int> detectSlices (const std::vector<int16_t>& left, const std::vector<int16_t>& right,
                               double sampleRate, float sensitivity, int maxSlices = 64);
// (DSP-Lab round 15 candidate, PB-008 slice points; not called by the app) detectSlices can place a point inside the hit
// it starts (its 2.5 ms frames and 1 dB walk-back stop early on a two-stage rise). This moves each such point back to
// the start of its rise: the end of the last 0.25 ms block, at most 20 ms back (never closer than 2.5 ms to the point
// before), more than 20 dB below the hit's loudest block in the 10 ms after the point; then to the nearest zero
// crossing at or before it. A point with no such block, or already at its rise, stays. For NEW automatic slicing only:
// saved slice points are never moved.
void refineSliceOnsets (const std::vector<int16_t>& left, const std::vector<int16_t>& right, double sampleRate, std::vector<int>& points);

// `count` equal slices
std::vector<int> evenSlices (int length, int count);

// Keep slice points sorted, unique, inside the sample, starting at 0
void tidySlices (std::vector<int>& slices, int length);
} // namespace prv
