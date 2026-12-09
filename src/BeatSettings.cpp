#include "pwspectrum/BeatSettings.h"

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

BeatSettings BeatSettings::sanitized() const
{
    const BeatSettings defaults;
    BeatSettings result = *this;

    const int window = std::clamp(windowSize, MinimumWindowSize, MaximumWindowSize);
    result.windowSize = static_cast<int>(std::bit_ceil(static_cast<unsigned int>(window)));
    result.hopSize = std::clamp(hopSize, 32, result.windowSize);

    result.lowFrequency = std::max(0.0, finiteOr(lowFrequency, defaults.lowFrequency));
    result.highFrequency = finiteOr(highFrequency, defaults.highFrequency);
    if (result.highFrequency <= result.lowFrequency)
        result.highFrequency = result.lowFrequency + 100.0;

    result.sensitivity = std::clamp(finiteOr(sensitivity, defaults.sensitivity), 0.0, 10.0);
    result.minimumInterval = std::clamp(finiteOr(minimumInterval, defaults.minimumInterval), 0.05, 5.0);
    result.thresholdSeconds = std::clamp(finiteOr(thresholdSeconds, defaults.thresholdSeconds), 0.25, 10.0);
    result.tempoSeconds = std::clamp(finiteOr(tempoSeconds, defaults.tempoSeconds), 2.0, 30.0);

    result.minimumBpm = std::clamp(finiteOr(minimumBpm, defaults.minimumBpm), 20.0, 400.0);
    result.maximumBpm = std::clamp(finiteOr(maximumBpm, defaults.maximumBpm), 20.0, 400.0);
    if (result.maximumBpm < result.minimumBpm * 1.5)
        result.maximumBpm = std::min(400.0, result.minimumBpm * 2.0);
    return result;
}

}
