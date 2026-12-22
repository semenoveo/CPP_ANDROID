#pragma once

#include "SatelliteManager.h"
#include "SignalAnalyzer.h"

#include <cstdint>
#include <mutex>
#include <vector>

namespace gnss {

struct EngineSnapshot {
    int64_t sessionId = 0;
    int64_t frameTimestampNs = 0;
    bool sessionActive = false;
    bool hasFrame = false;
    int uniqueDetected = 0;
    int uniqueUsed = 0;
    std::vector<Satellite> satellites;
};

// Portable GNSS processing core. No JNI, Android, or UI types.
class GnssEngine {
public:
    void startSession(int64_t sessionId);
    void stopSession();
    void resetSession();

    // Returns false if the snapshot belongs to a stale session or is rejected.
    bool updateSnapshot(int64_t sessionId,
                        int64_t timestampNs,
                        const std::vector<SatelliteSignal>& observations);

    EngineSnapshot getSnapshot() const;
    std::vector<Satellite> getFilteredView(const ViewFilter& filter) const;
    std::vector<SignalSample> getSignalHistory(const SatelliteKey& key) const;
    SignalStats getSignalStats(const SatelliteKey& key) const;

private:
    mutable std::mutex mutex_;
    int64_t sessionId_ = 0;
    bool sessionActive_ = false;
    EngineSnapshot snapshot_;
    SignalAnalyzer analyzer_;
};

// True when a location timestamp is older than the stale threshold.
bool isLocationStale(int64_t locationElapsedNs, int64_t nowElapsedNs, int64_t thresholdNs);

}  // namespace gnss
