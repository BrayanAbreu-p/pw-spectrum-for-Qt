#pragma once

#include <vector>

namespace pwspectrum {

struct Spectrum
{
    double level = 0.0;
    double bass = 0.0;
    double mid = 0.0;
    double treble = 0.0;
    std::vector<double> bands;
};

}
