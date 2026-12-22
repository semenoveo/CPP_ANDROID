#include "SatelliteManager.h"

#include "SkyPlot.h"

#include <algorithm>
#include <cmath>
#include <map>

namespace gnss {
namespace {

bool cn0Usable(float cn0) {
    return std::isfinite(cn0) && cn0 >= 0.0f;
}

bool betterRepresentative(const SatelliteSignal& candidate, const SatelliteSignal& current) {
    const bool candidateCn0 = cn0Usable(candidate.cn0DbHz);
    const bool currentCn0 = cn0Usable(current.cn0DbHz);
    if (candidateCn0 != currentCn0) {
        return candidateCn0;
    }
    if (candidateCn0 && currentCn0 && candidate.cn0DbHz != current.cn0DbHz) {
        return candidate.cn0DbHz > current.cn0DbHz;
    }
    const SkyProjection candidateSky = projectSky(candidate.azimuthDeg, candidate.elevationDeg);
    const SkyProjection currentSky = projectSky(current.azimuthDeg, current.elevationDeg);
    if (candidateSky.visible != currentSky.visible) {
        return candidateSky.visible;
    }
    return false;
}

int compareCn0Desc(const Satellite& a, const Satellite& b) {
    if (a.cn0Valid != b.cn0Valid) {
        return a.cn0Valid ? -1 : 1;
    }
    if (a.cn0Valid && a.cn0DbHz != b.cn0DbHz) {
        return a.cn0DbHz > b.cn0DbHz ? -1 : 1;
    }
    return 0;
}

}  // namespace

std::vector<SatelliteSignal> sanitizeObservations(const std::vector<SatelliteSignal>& input) {
    std::vector<SatelliteSignal> out;
    out.reserve(std::min(input.size(), static_cast<std::size_t>(kMaxObservations)));
    for (const SatelliteSignal& raw : input) {
        if (out.size() >= static_cast<std::size_t>(kMaxObservations)) {
            break;
        }
        if (raw.svid < 0) {
            continue;
        }
        SatelliteSignal signal = raw;
        if (!isKnownConstellation(signal.constellation)) {
            signal.constellation = kUnknown;
        }
        if (signal.carrierFrequencyHz.has_value()) {
            const double hz = *signal.carrierFrequencyHz;
            if (!std::isfinite(hz) || hz <= 0.0) {
                signal.carrierFrequencyHz.reset();
            }
        }
        if (!std::isfinite(signal.azimuthDeg)) {
            signal.azimuthDeg = NAN;
        }
        if (!std::isfinite(signal.elevationDeg)) {
            signal.elevationDeg = NAN;
        }
        if (!std::isfinite(signal.cn0DbHz) || signal.cn0DbHz < 0.0f) {
            signal.cn0DbHz = NAN;
        }
        out.push_back(signal);
    }
    return out;
}

std::vector<Satellite> aggregateSatellites(const std::vector<SatelliteSignal>& observations) {
    std::map<SatelliteKey, Satellite> grouped;
    for (const SatelliteSignal& signal : observations) {
        SatelliteKey key{signal.constellation, signal.svid};
        Satellite& sat = grouped[key];
        if (sat.signals.empty()) {
            sat.key = key;
        }
        sat.signals.push_back(signal);
        sat.usedInFix = sat.usedInFix || signal.usedInFix;
        sat.hasEphemeris = sat.hasEphemeris || signal.hasEphemeris;
        sat.hasAlmanac = sat.hasAlmanac || signal.hasAlmanac;
    }

    std::vector<Satellite> satellites;
    satellites.reserve(grouped.size());
    for (auto& entry : grouped) {
        Satellite& sat = entry.second;
        const SatelliteSignal* best = &sat.signals.front();
        for (const SatelliteSignal& signal : sat.signals) {
            if (betterRepresentative(signal, *best)) {
                best = &signal;
            }
        }
        sat.azimuthDeg = best->azimuthDeg;
        sat.elevationDeg = best->elevationDeg;
        sat.cn0DbHz = best->cn0DbHz;
        sat.carrierFrequencyHz = best->carrierFrequencyHz;
        sat.cn0Valid = cn0Usable(best->cn0DbHz);
        const SkyProjection sky = projectSky(best->azimuthDeg, best->elevationDeg);
        sat.geometryValid = sky.visible;
        sat.skyX = sky.x;
        sat.skyY = sky.y;
        if (sky.visible) {
            sat.azimuthDeg = sky.azimuthDeg;
            sat.elevationDeg = sky.elevationDeg;
        }
        satellites.push_back(std::move(sat));
    }
    sortSatellites(satellites, SortMode::Default);
    return satellites;
}

void sortSatellites(std::vector<Satellite>& satellites, SortMode mode) {
    std::stable_sort(satellites.begin(), satellites.end(),
                     [mode](const Satellite& a, const Satellite& b) {
                         if (mode == SortMode::Default) {
                             if (a.usedInFix != b.usedInFix) {
                                 return a.usedInFix && !b.usedInFix;
                             }
                             const int cn0 = compareCn0Desc(a, b);
                             if (cn0 != 0) {
                                 return cn0 < 0;
                             }
                         } else if (mode == SortMode::Cn0) {
                             const int cn0 = compareCn0Desc(a, b);
                             if (cn0 != 0) {
                                 return cn0 < 0;
                             }
                         } else if (mode == SortMode::Elevation) {
                             if (a.geometryValid != b.geometryValid) {
                                 return a.geometryValid && !b.geometryValid;
                             }
                             if (a.geometryValid && a.elevationDeg != b.elevationDeg) {
                                 return a.elevationDeg > b.elevationDeg;
                             }
                         }
                         if (a.key.constellation != b.key.constellation) {
                             return a.key.constellation < b.key.constellation;
                         }
                         return a.key.svid < b.key.svid;
                     });
}

std::vector<Satellite> filterSatellites(const std::vector<Satellite>& satellites,
                                        const ViewFilter& filter) {
    std::vector<Satellite> out;
    out.reserve(satellites.size());
    for (const Satellite& sat : satellites) {
        const int constellation = sat.key.constellation;
        if (constellation < 0 || constellation > 7) {
            continue;
        }
        if ((filter.constellationMask & (1u << constellation)) == 0u) {
            continue;
        }
        if (filter.usedOnly && !sat.usedInFix) {
            continue;
        }
        out.push_back(sat);
    }
    sortSatellites(out, filter.sort);
    return out;
}

int countUsed(const std::vector<Satellite>& satellites) {
    int used = 0;
    for (const Satellite& sat : satellites) {
        if (sat.usedInFix) {
            ++used;
        }
    }
    return used;
}

}  // namespace gnss
