#include "gnss/GnssEngine.h"
#include "gnss/GnssTypes.h"
#include "gnss/SatelliteManager.h"
#include "gnss/SkyPlot.h"

#include <cmath>
#include <iostream>
#include <string>
#include <vector>

namespace {

int gFailures = 0;

void expect(bool condition, const std::string& message) {
    if (!condition) {
        ++gFailures;
        std::cerr << "FAIL: " << message << "\n";
    }
}

void expectNear(float actual, float expected, float eps, const std::string& message) {
    if (!(std::fabs(actual - expected) <= eps)) {
        ++gFailures;
        std::cerr << "FAIL: " << message << " actual=" << actual << " expected=" << expected << "\n";
    }
}

gnss::SatelliteSignal makeSignal(int constellation,
                                 int svid,
                                 float azimuth,
                                 float elevation,
                                 float cn0,
                                 bool used,
                                 std::optional<double> frequency = std::nullopt) {
    gnss::SatelliteSignal signal;
    signal.constellation = constellation;
    signal.svid = svid;
    signal.azimuthDeg = azimuth;
    signal.elevationDeg = elevation;
    signal.cn0DbHz = cn0;
    signal.usedInFix = used;
    signal.hasEphemeris = true;
    signal.hasAlmanac = true;
    signal.carrierFrequencyHz = frequency;
    return signal;
}

}  // namespace

int main() {
    // T03: empty snapshot
    {
        gnss::GnssEngine engine;
        engine.startSession(1);
        expect(engine.updateSnapshot(1, 1000, {}), "empty snapshot accepted");
        const auto snap = engine.getSnapshot();
        expect(snap.uniqueDetected == 0, "T03 detected == 0");
        expect(snap.uniqueUsed == 0, "T03 used == 0");
        expect(snap.satellites.empty(), "T03 no satellites");
    }

    // T04: GPS 12 and Galileo 12 are different satellites
    {
        gnss::GnssEngine engine;
        engine.startSession(1);
        std::vector<gnss::SatelliteSignal> obs = {
            makeSignal(gnss::kGps, 12, 10, 40, 35, true),
            makeSignal(gnss::kGalileo, 12, 80, 20, 30, false),
        };
        engine.updateSnapshot(1, 1000, obs);
        const auto snap = engine.getSnapshot();
        expect(snap.uniqueDetected == 2, "T04 two unique satellites");
        expect(snap.satellites.size() == 2, "T04 two records");
    }

    // T05: one satellite, two frequencies
    {
        gnss::GnssEngine engine;
        engine.startSession(1);
        std::vector<gnss::SatelliteSignal> obs = {
            makeSignal(gnss::kGps, 7, 15, 50, 32, false, 1575.42e6),
            makeSignal(gnss::kGps, 7, 15, 50, 28, false, 1176.45e6),
        };
        engine.updateSnapshot(1, 1000, obs);
        const auto snap = engine.getSnapshot();
        expect(snap.uniqueDetected == 1, "T05 one unique satellite");
        expect(snap.satellites.front().signals.size() == 2, "T05 two original signals");
        expectNear(snap.satellites.front().cn0DbHz, 32.0f, 0.01f, "T05 representative max C/N0");
    }

    // T06: any used signal marks the unique satellite as used
    {
        gnss::GnssEngine engine;
        engine.startSession(1);
        std::vector<gnss::SatelliteSignal> obs = {
            makeSignal(gnss::kGps, 3, 20, 45, 25, false, 1575.42e6),
            makeSignal(gnss::kGps, 3, 20, 45, 22, true, 1176.45e6),
        };
        engine.updateSnapshot(1, 1000, obs);
        const auto snap = engine.getSnapshot();
        expect(snap.uniqueUsed == 1, "T06 used count");
        expect(snap.satellites.front().usedInFix, "T06 aggregated usedInFix");
    }

    // T07: cardinal points on the horizon
    {
        const auto north = gnss::projectSky(0, 0);
        const auto east = gnss::projectSky(90, 0);
        const auto south = gnss::projectSky(180, 0);
        const auto west = gnss::projectSky(270, 0);
        expect(north.visible && east.visible && south.visible && west.visible, "T07 visible");
        expectNear(north.x, 0, 1e-5f, "T07 N x");
        expectNear(north.y, -1, 1e-5f, "T07 N y");
        expectNear(east.x, 1, 1e-5f, "T07 E x");
        expectNear(east.y, 0, 1e-5f, "T07 E y");
        expectNear(south.x, 0, 1e-5f, "T07 S x");
        expectNear(south.y, 1, 1e-5f, "T07 S y");
        expectNear(west.x, -1, 1e-5f, "T07 W x");
        expectNear(west.y, 0, 1e-5f, "T07 W y");
    }

    // T08: zenith is the center regardless of azimuth
    {
        const auto a = gnss::projectSky(0, 90);
        const auto b = gnss::projectSky(123, 90);
        expect(a.visible && b.visible, "T08 visible");
        expectNear(a.x, 0, 1e-5f, "T08 x0");
        expectNear(a.y, 0, 1e-5f, "T08 y0");
        expectNear(b.x, 0, 1e-5f, "T08 x1");
        expectNear(b.y, 0, 1e-5f, "T08 y1");
    }

    // T09: NaN, out of range, missing frequency
    {
        expect(!gnss::projectSky(NAN, 10).visible, "T09 NaN azimuth");
        expect(!gnss::projectSky(10, NAN).visible, "T09 NaN elevation");
        expect(!gnss::projectSky(10, -1).visible, "T09 elevation below horizon");
        expect(!gnss::projectSky(10, 91).visible, "T09 elevation above zenith");
        expectNear(gnss::normalizeAzimuthDeg(360), 0, 1e-5f, "T09 azimuth 360");
        expectNear(gnss::normalizeAzimuthDeg(-10), 350, 1e-4f, "T09 negative azimuth");

        gnss::GnssEngine engine;
        engine.startSession(1);
        gnss::SatelliteSignal bad = makeSignal(gnss::kGps, 1, NAN, 200, NAN, false);
        bad.carrierFrequencyHz = -5.0;
        gnss::SatelliteSignal unknown = makeSignal(99, 4, 40, 30, 18, false);
        engine.updateSnapshot(1, 1000, {bad, unknown});
        const auto snap = engine.getSnapshot();
        expect(snap.uniqueDetected == 2, "T09 invalid rows kept as satellites");
        bool sawUnknown = false;
        for (const auto& sat : snap.satellites) {
            if (sat.key.svid == 1) {
                expect(!sat.geometryValid, "T09 invalid geometry not plotted");
                expect(!sat.cn0Valid, "T09 invalid C/N0");
                expect(!sat.carrierFrequencyHz.has_value(), "T09 invalid frequency dropped");
            }
            if (sat.key.constellation == gnss::kUnknown && sat.key.svid == 4) {
                sawUnknown = true;
            }
        }
        expect(sawUnknown, "T09 unknown constellation preserved");
    }

    // T10: satellite disappears from the next frame
    {
        gnss::GnssEngine engine;
        engine.startSession(1);
        engine.updateSnapshot(1, 1'000'000'000LL, {makeSignal(gnss::kGps, 8, 10, 40, 33, true)});
        engine.updateSnapshot(2, 2'000'000'000LL, {});  // stale session ignored
        expect(engine.getSnapshot().uniqueDetected == 1, "stale session ignored");
        engine.updateSnapshot(1, 2'000'000'000LL, {});
        const auto snap = engine.getSnapshot();
        expect(snap.uniqueDetected == 0, "T10 gone from current sky");
        const auto history = engine.getSignalHistory({gnss::kGps, 8});
        expect(history.size() == 1, "T10 previous sample remains");
        expect(history.front().cn0DbHz > 0, "T10 no synthetic zero");
    }

    // T11: history limited to 120 seconds
    {
        gnss::GnssEngine engine;
        engine.startSession(1);
        for (int i = 0; i <= 130; ++i) {
            const int64_t ts = static_cast<int64_t>(i) * 1'000'000'000LL;
            engine.updateSnapshot(1, ts, {makeSignal(gnss::kGps, 9, 12, 35, 20.0f + (i % 5), true)});
        }
        const auto history = engine.getSignalHistory({gnss::kGps, 9});
        expect(!history.empty(), "T11 history not empty");
        expect(history.front().timestampNs >= 10'000'000'000LL, "T11 old samples pruned");
        expect(history.back().timestampNs == 130'000'000'000LL, "T11 latest sample kept");
        for (std::size_t i = 1; i < history.size(); ++i) {
            expect(history[i].timestampNs > history[i - 1].timestampNs, "T11 timestamps ordered");
        }
        const auto stats = engine.getSignalStats({gnss::kGps, 9});
        expect(stats.hasData && stats.sampleCount == static_cast<int>(history.size()), "T11 stats");
    }

    // T12: filters change the view, not global counters
    {
        gnss::GnssEngine engine;
        engine.startSession(1);
        engine.updateSnapshot(1, 1000, {
            makeSignal(gnss::kGps, 1, 10, 40, 40, true),
            makeSignal(gnss::kGlonass, 2, 20, 30, 25, false),
        });
        gnss::ViewFilter filter;
        filter.usedOnly = true;
        const auto view = engine.getFilteredView(filter);
        const auto snap = engine.getSnapshot();
        expect(view.size() == 1, "T12 filtered view");
        expect(snap.uniqueDetected == 2, "T12 global detected unchanged");
        expect(snap.uniqueUsed == 1, "T12 global used unchanged");
    }

    // T13: stale location threshold
    {
        const int64_t t0 = 5'000'000'000LL;
        expect(!gnss::isLocationStale(t0, t0 + 9'000'000'000LL, gnss::kLocationStaleNs), "T13 fresh");
        expect(gnss::isLocationStale(t0, t0 + 11'000'000'000LL, gnss::kLocationStaleNs), "T13 stale");
        expect(gnss::isLocationStale(0, t0, gnss::kLocationStaleNs), "T13 missing timestamp");
    }

    if (gFailures == 0) {
        std::cout << "gnss_core_tests: all checks passed\n";
        return 0;
    }
    std::cerr << gFailures << " checks failed\n";
    return 1;
}
