#include "pwspectrum/MeterSettings.h"

#include <algorithm>
#include <cmath>

namespace pwspectrum {

namespace {

double finiteOr(double value, double fallback)
{
    return std::isfinite(value) ? value : fallback;
}

}

MeterSettings MeterSettings::sanitized() const
{
    const MeterSettings defaults;
    MeterSettings result = *this;
    result.levelFrames = std::clamp(levelFrames, MinimumFrames, MaximumFrames);
    result.waveformFrames = std::clamp(waveformFrames, MinimumFrames, MaximumFrames);
    result.waveformPoints = std::clamp(waveformPoints, MinimumWaveformPoints,
                                       std::min(MaximumWaveformPoints, result.waveformFrames));
    result.floorDecibels = std::clamp(finiteOr(floorDecibels, defaults.floorDecibels), -200.0, -1.0);
    result.release = std::clamp(finiteOr(release, defaults.release), 0.01, 1.0);
    result.peakHoldSeconds = std::clamp(finiteOr(peakHoldSeconds, defaults.peakHoldSeconds), 0.0, 10.0);
    result.peakFallPerSecond = std::clamp(finiteOr(peakFallPerSecond, defaults.peakFallPerSecond), 0.01, 100.0);
    return result;
}

}
