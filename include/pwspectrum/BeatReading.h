#pragma once

#include <vector>

namespace pwspectrum {

struct BeatEvent
{
    double time = 0.0;
    double strength = 0.0;
};

struct BeatReading
{
    std::vector<BeatEvent> beats;
    double bpm = 0.0;
    double confidence = 0.0;
};

}
