#pragma once

#include <cmath>
#include <cstdint>
#include <optional>
#include <vector>

namespace gnss {

// Values match android.location.GnssStatus constellation constants.
enum Constellation : int {
    kUnknown = 0,
    kGps = 1,
    kSbas = 2,
    kGlonass = 3,
    kQzss = 4,
    kBeiDou = 5,
    kGalileo = 6,
    kNavIc = 7,
};

inline constexpr int kMaxObservations = 512;
inline constexpr int64_t kHistoryWindowNs = 120LL * 1000LL * 1000LL * 1000LL;
inline constexpr int64_t kLocationStaleNs = 10LL * 1000LL * 1000LL * 1000LL;
inline constexpr int64_t kHistoryGapNs = 2500LL * 1000LL * 1000LL;

// Bit flags shared with the JNI batch format.
inline constexpr int kFlagUsedInFix = 1 << 0;
inline constexpr int kFlagHasEphemeris = 1 << 1;
inline constexpr int kFlagHasAlmanac = 1 << 2;
inline constexpr int kFlagHasCarrierFrequency = 1 << 3;

struct SatelliteKey {
    int constellation = kUnknown;
    int svid = 0;

    bool operator==(const SatelliteKey& other) const {
        return constellation == other.constellation && svid == other.svid;
    }
    bool operator!=(const SatelliteKey& other) const { return !(*this == other); }
    bool operator<(const SatelliteKey& other) const {
        if (constellation != other.constellation) {
            return constellation < other.constellation;
        }
        return svid < other.svid;
    }
};

// One raw observation from a single GnssStatus callback.
// Unknown optional values stay unset; callers must not substitute 0.
struct SatelliteSignal {
    int constellation = kUnknown;
    int svid = 0;
    float azimuthDeg = NAN;
    float elevationDeg = NAN;
    float cn0DbHz = NAN;
    std::optional<double> carrierFrequencyHz;
    bool usedInFix = false;
    bool hasEphemeris = false;
    bool hasAlmanac = false;
};

struct SatelliteKeyHash {
    std::size_t operator()(const SatelliteKey& key) const {
        return (static_cast<std::size_t>(key.constellation) << 16) ^
               static_cast<std::size_t>(key.svid);
    }
};

inline bool isKnownConstellation(int constellation) {
    return constellation >= kUnknown && constellation <= kNavIc;
}

inline const char* constellationPrefix(int constellation) {
    switch (constellation) {
        case kGps:
            return "G";
        case kSbas:
            return "S";
        case kGlonass:
            return "R";
        case kQzss:
            return "J";
        case kBeiDou:
            return "C";
        case kGalileo:
            return "E";
        case kNavIc:
            return "I";
        default:
            return "?";
    }
}

}  // namespace gnss
