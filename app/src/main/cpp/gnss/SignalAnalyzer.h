#pragma once

#include "Satellite.h"

#include <cstdint>
#include <map>
#include <vector>

namespace gnss {

struct SignalSample {
    int64_t timestampNs = 0;
    float cn0DbHz = NAN;
    bool valid = false;
};

struct SignalStats {
    bool hasData = false;
    float meanDbHz = NAN;
    float minDbHz = NAN;
    float maxDbHz = NAN;
    int sampleCount = 0;
};

// Bounded C/N0 history keyed by (constellation, svid).
// A missing satellite does not insert a synthetic 0 dB-Hz sample.
class SignalAnalyzer {
public:
    void reset();
    void addFrame(int64_t timestampNs, const std::vector<Satellite>& satellites);
    void prune(int64_t nowNs);

    std::vector<SignalSample> history(const SatelliteKey& key) const;
    SignalStats stats(const SatelliteKey& key) const;
    std::size_t trackedSatellites() const { return history_.size(); }

private:
    void pruneKey(std::vector<SignalSample>& samples, int64_t nowNs);

    std::map<SatelliteKey, std::vector<SignalSample>> history_;
};

}  // namespace gnss
