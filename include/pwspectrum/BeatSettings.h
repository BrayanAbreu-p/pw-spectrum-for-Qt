#pragma once

namespace pwspectrum {

struct BeatSettings
{
    static constexpr int MinimumWindowSize = 256;
    static constexpr int MaximumWindowSize = 8192;

    int windowSize = 2048;
    int hopSize = 512;
    double lowFrequency = 30.0;
    double highFrequency = 200.0;
    double sensitivity = 1.5;
    double minimumInterval = 0.2;
    double thresholdSeconds = 1.5;
    double tempoSeconds = 6.0;
    double minimumBpm = 60.0;
    double maximumBpm = 200.0;

    BeatSettings sanitized() const;
};

}
