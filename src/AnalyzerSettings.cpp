#include "pwspectrum/AnalyzerSettings.h"

#include <algorithm>
#include <bit>
#include <cmath>

namespace pwspectrum {

namespace {

double finiteOr(double value, double fallback)
{
    return std::isfinite(value) ? value : fallback;
}

}

AnalyzerSettings AnalyzerSettings::sanitized() const
{
    const AnalyzerSettings defaults;
    AnalyzerSettings result = *this;

    const int window = std::clamp(windowSize, MinimumWindowSize, MaximumWindowSize);
    result.windowSize = static_cast<int>(std::bit_ceil(static_cast<unsigned int>(window)));
    result.bandCount = std::clamp(bandCount, 1, MaximumBandCount);

    result.lowestFrequency = finiteOr(lowestFrequency, defaults.lowestFrequency);
    if (result.lowestFrequency <= 0.0)
        result.lowestFrequency = defaults.lowestFrequency;
    result.highestFrequency = finiteOr(highestFrequency, defaults.highestFrequency);
    if (result.highestFrequency <= result.lowestFrequency)
        result.highestFrequency = result.lowestFrequency * 2.0;

    result.bassCutoff = std::max(0.0, finiteOr(bassCutoff, defaults.bassCutoff));
    result.trebleCutoff = std::max(result.bassCutoff, finiteOr(trebleCutoff, defaults.trebleCutoff));

    result.floorDecibels = std::clamp(finiteOr(floorDecibels, defaults.floorDecibels), -200.0, -1.0);
    result.spectralTiltDecibels = std::clamp(finiteOr(spectralTiltDecibels, 0.0), -100.0, 100.0);
    result.attack = std::clamp(finiteOr(attack, defaults.attack), 0.01, 1.0);
    result.release = std::clamp(finiteOr(release, defaults.release), 0.01, 1.0);
    result.gainFloor = std::clamp(finiteOr(gainFloor, defaults.gainFloor), 0.001, 1.0);
    result.gainRelease = std::clamp(finiteOr(gainRelease, defaults.gainRelease), 0.0, 1.0);
    return result;
}

}
