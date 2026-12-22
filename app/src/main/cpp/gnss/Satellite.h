#pragma once

#include "GnssTypes.h"

#include <vector>

namespace gnss {

// Unique physical satellite aggregated from one or more signal observations.
// Representative geometry and C/N0 come from the valid observation with the
// highest C/N0. usedInFix is true if any signal of this satellite is used.
struct Satellite {
    SatelliteKey key;
    float azimuthDeg = NAN;
    float elevationDeg = NAN;
    float cn0DbHz = NAN;
    std::optional<double> carrierFrequencyHz;
    bool usedInFix = false;
    bool hasEphemeris = false;
    bool hasAlmanac = false;
    bool geometryValid = false;
    bool cn0Valid = false;
    float skyX = 0.0f;  // normalized, +east, radius 1 at horizon
    float skyY = 0.0f;  // normalized, +south (screen y grows downward after UI scale)
    std::vector<SatelliteSignal> signals;
};

}  // namespace gnss
