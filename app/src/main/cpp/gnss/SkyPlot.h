#pragma once

namespace gnss {

struct SkyProjection {
    bool visible = false;
    float x = 0.0f;
    float y = 0.0f;
    float azimuthDeg = 0.0f;
    float elevationDeg = 0.0f;
};

// Projects azimuth/elevation onto the visible hemisphere.
// Normalized coordinates use radius 1 and center (0, 0):
//   a = azimuth * pi / 180
//   r = (90 - elevation) / 90
//   x = r * sin(a)
//   y = -r * cos(a)
// Azimuth is normalized to [0, 360). Elevation outside [0, 90] or non-finite
// values are not projected.
SkyProjection projectSky(float azimuthDeg, float elevationDeg);

float normalizeAzimuthDeg(float azimuthDeg);

bool isFiniteNumber(float value);
bool isFiniteNumber(double value);

}  // namespace gnss
