#pragma once

namespace pwspectrum {

struct AnalyzerSettings
{
    static constexpr int MinimumWindowSize = 64;
    static constexpr int MaximumWindowSize = 16384;
    static constexpr int MaximumBandCount = 256;

    int windowSize = 1024;
    int bandCount = 16;
    double lowestFrequency = 30.0;
    double highestFrequency = 16000.0;
    double bassCutoff = 160.0;
    double trebleCutoff = 2000.0;
    double floorDecibels = -45.0;
    double spectralTiltDecibels = 19.2;
    double attack = 0.6;
    double release = 0.15;
    bool autoGain = true;
    double gainFloor = 0.35;
    double gainRelease = 0.995;

    AnalyzerSettings sanitized() const;
};

}
