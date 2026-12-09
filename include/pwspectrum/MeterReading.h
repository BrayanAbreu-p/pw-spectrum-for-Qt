#pragma once

#include <vector>

namespace pwspectrum {

struct MeterReading
{
    double left = 0.0;
    double right = 0.0;
    double leftPeak = 0.0;
    double rightPeak = 0.0;
    std::vector<double> waveform;
};

}
