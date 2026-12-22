#pragma once

#include "Satellite.h"

#include <vector>

namespace gnss {

enum class SortMode {
    Default = 0,  // used first, then C/N0 desc, then constellation/SVID
    Cn0 = 1,
    Elevation = 2,
    Svid = 3,
};

struct ViewFilter {
    // Bit i enables constellation i. Default: all known constellations.
    unsigned constellationMask = 0xFFu;
    bool usedOnly = false;
    SortMode sort = SortMode::Default;
};

// Drops observations that cannot identify a satellite. Does not invent
// frequencies or geometry.
std::vector<SatelliteSignal> sanitizeObservations(const std::vector<SatelliteSignal>& input);

// Groups by (constellation, svid). Unique-satellite counts use this grouping.
// If the platform does not provide a carrier frequency, observations stay
// separate records inside the satellite; no band name is guessed.
std::vector<Satellite> aggregateSatellites(const std::vector<SatelliteSignal>& observations);

void sortSatellites(std::vector<Satellite>& satellites, SortMode mode);

std::vector<Satellite> filterSatellites(const std::vector<Satellite>& satellites,
                                        const ViewFilter& filter);

int countUsed(const std::vector<Satellite>& satellites);

}  // namespace gnss
