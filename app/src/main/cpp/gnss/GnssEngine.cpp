#include "GnssEngine.h"

#include "GnssTypes.h"

namespace gnss {

void GnssEngine::startSession(int64_t sessionId) {
    std::lock_guard<std::mutex> lock(mutex_);
    sessionId_ = sessionId;
    sessionActive_ = true;
    snapshot_ = EngineSnapshot{};
    snapshot_.sessionId = sessionId;
    snapshot_.sessionActive = true;
    analyzer_.reset();
}

void GnssEngine::stopSession() {
    std::lock_guard<std::mutex> lock(mutex_);
    sessionActive_ = false;
    snapshot_.sessionActive = false;
}

void GnssEngine::resetSession() {
    std::lock_guard<std::mutex> lock(mutex_);
    sessionActive_ = false;
    sessionId_ = 0;
    snapshot_ = EngineSnapshot{};
    analyzer_.reset();
}

bool GnssEngine::updateSnapshot(int64_t sessionId,
                                int64_t timestampNs,
                                const std::vector<SatelliteSignal>& observations) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!sessionActive_ || sessionId != sessionId_) {
        return false;
    }
    if (timestampNs < 0) {
        return false;
    }

    const std::vector<SatelliteSignal> clean = sanitizeObservations(observations);
    std::vector<Satellite> satellites = aggregateSatellites(clean);

    snapshot_.sessionId = sessionId_;
    snapshot_.sessionActive = true;
    snapshot_.hasFrame = true;
    snapshot_.frameTimestampNs = timestampNs;
    snapshot_.satellites = satellites;
    snapshot_.uniqueDetected = static_cast<int>(satellites.size());
    snapshot_.uniqueUsed = countUsed(satellites);
    analyzer_.addFrame(timestampNs, satellites);
    return true;
}

EngineSnapshot GnssEngine::getSnapshot() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return snapshot_;
}

std::vector<Satellite> GnssEngine::getFilteredView(const ViewFilter& filter) const {
    std::lock_guard<std::mutex> lock(mutex_);
    return filterSatellites(snapshot_.satellites, filter);
}

std::vector<SignalSample> GnssEngine::getSignalHistory(const SatelliteKey& key) const {
    std::lock_guard<std::mutex> lock(mutex_);
    return analyzer_.history(key);
}

SignalStats GnssEngine::getSignalStats(const SatelliteKey& key) const {
    std::lock_guard<std::mutex> lock(mutex_);
    return analyzer_.stats(key);
}

bool isLocationStale(int64_t locationElapsedNs, int64_t nowElapsedNs, int64_t thresholdNs) {
    if (locationElapsedNs <= 0 || nowElapsedNs < locationElapsedNs || thresholdNs < 0) {
        return true;
    }
    return (nowElapsedNs - locationElapsedNs) > thresholdNs;
}

}  // namespace gnss
