#include "SignalAnalyzer.h"

#include "GnssTypes.h"

#include <algorithm>
#include <cmath>

namespace gnss {
namespace {

constexpr std::size_t kMaxSamplesPerSatellite = 180;

}  // namespace

void SignalAnalyzer::reset() {
    history_.clear();
}

void SignalAnalyzer::pruneKey(std::vector<SignalSample>& samples, int64_t nowNs) {
    const int64_t cutoff = nowNs - kHistoryWindowNs;
    samples.erase(std::remove_if(samples.begin(), samples.end(),
                                 [cutoff](const SignalSample& sample) {
                                     return sample.timestampNs < cutoff;
                                 }),
                  samples.end());
    if (samples.size() > kMaxSamplesPerSatellite) {
        samples.erase(samples.begin(),
                      samples.begin() + static_cast<std::ptrdiff_t>(samples.size() - kMaxSamplesPerSatellite));
    }
}

void SignalAnalyzer::addFrame(int64_t timestampNs, const std::vector<Satellite>& satellites) {
    for (const Satellite& sat : satellites) {
        if (!sat.cn0Valid) {
            continue;
        }
        SignalSample sample;
        sample.timestampNs = timestampNs;
        sample.cn0DbHz = sat.cn0DbHz;
        sample.valid = true;
        auto& samples = history_[sat.key];
        if (!samples.empty() && samples.back().timestampNs == timestampNs) {
            samples.back() = sample;
        } else {
            samples.push_back(sample);
        }
        pruneKey(samples, timestampNs);
    }

    // Drop satellites whose entire history has aged out. Do not invent zeros
    // for satellites absent from this frame.
    for (auto it = history_.begin(); it != history_.end();) {
        pruneKey(it->second, timestampNs);
        if (it->second.empty()) {
            it = history_.erase(it);
        } else {
            ++it;
        }
    }
}

void SignalAnalyzer::prune(int64_t nowNs) {
    for (auto it = history_.begin(); it != history_.end();) {
        pruneKey(it->second, nowNs);
        if (it->second.empty()) {
            it = history_.erase(it);
        } else {
            ++it;
        }
    }
}

std::vector<SignalSample> SignalAnalyzer::history(const SatelliteKey& key) const {
    const auto it = history_.find(key);
    if (it == history_.end()) {
        return {};
    }
    return it->second;
}

SignalStats SignalAnalyzer::stats(const SatelliteKey& key) const {
    SignalStats stats;
    const auto it = history_.find(key);
    if (it == history_.end()) {
        return stats;
    }
    float sum = 0.0f;
    float minValue = 0.0f;
    float maxValue = 0.0f;
    int count = 0;
    for (const SignalSample& sample : it->second) {
        if (!sample.valid || !std::isfinite(sample.cn0DbHz)) {
            continue;
        }
        if (count == 0) {
            minValue = sample.cn0DbHz;
            maxValue = sample.cn0DbHz;
        } else {
            minValue = std::min(minValue, sample.cn0DbHz);
            maxValue = std::max(maxValue, sample.cn0DbHz);
        }
        sum += sample.cn0DbHz;
        ++count;
    }
    if (count == 0) {
        return stats;
    }
    stats.hasData = true;
    stats.sampleCount = count;
    stats.minDbHz = minValue;
    stats.maxDbHz = maxValue;
    stats.meanDbHz = sum / static_cast<float>(count);
    return stats;
}

}  // namespace gnss
