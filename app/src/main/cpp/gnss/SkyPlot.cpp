#include "SkyPlot.h"

#include <cmath>

namespace gnss {
namespace {

constexpr float kPi = 3.14159265358979323846f;

}  // namespace

bool isFiniteNumber(float value) {
    return std::isfinite(value);
}

bool isFiniteNumber(double value) {
    return std::isfinite(value);
}

float normalizeAzimuthDeg(float azimuthDeg) {
    if (!std::isfinite(azimuthDeg)) {
        return NAN;
    }
    float wrapped = std::fmod(azimuthDeg, 360.0f);
    if (wrapped < 0.0f) {
        wrapped += 360.0f;
    }
    // fmod(360, 360) is 0; keep the half-open interval.
    if (wrapped >= 360.0f) {
        wrapped = 0.0f;
    }
    return wrapped;
}

SkyProjection projectSky(float azimuthDeg, float elevationDeg) {
    SkyProjection out;
    if (!std::isfinite(azimuthDeg) || !std::isfinite(elevationDeg)) {
        return out;
    }
    if (elevationDeg < 0.0f || elevationDeg > 90.0f) {
        return out;
    }

    const float azimuth = normalizeAzimuthDeg(azimuthDeg);
    const float radians = azimuth * kPi / 180.0f;
    const float radius = (90.0f - elevationDeg) / 90.0f;
    out.visible = true;
    out.azimuthDeg = azimuth;
    out.elevationDeg = elevationDeg;
    out.x = radius * std::sin(radians);
    out.y = -radius * std::cos(radians);
    return out;
}

}  // namespace gnss
