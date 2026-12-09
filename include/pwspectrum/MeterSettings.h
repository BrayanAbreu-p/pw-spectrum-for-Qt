#pragma once

namespace pwspectrum {

struct MeterSettings
{
    static constexpr int MinimumFrames = 64;
    static constexpr int MaximumFrames = 65536;
    static constexpr int MinimumWaveformPoints = 2;
    static constexpr int MaximumWaveformPoints = 4096;

    int levelFrames = 2048;
    int waveformFrames = 2048;
    int waveformPoints = 256;
    double floorDecibels = -60.0;
    double release = 0.2;
    double peakHoldSeconds = 1.0;
    double peakFallPerSecond = 0.6;

    MeterSettings sanitized() const;
};

}
