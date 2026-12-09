#pragma once

#include <complex>
#include <vector>

namespace pwspectrum::detail {

void fft(std::vector<std::complex<double>> &values);
std::vector<double> hannWindow(std::size_t size);

}
