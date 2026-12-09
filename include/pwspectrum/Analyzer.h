#pragma once

#include "pwspectrum/AnalyzerSettings.h"
#include "pwspectrum/Spectrum.h"

#include <complex>
#include <cstdint>
#include <mutex>
#include <span>
#include <vector>

namespace pwspectrum {

class Analyzer
{
public:
    static constexpr double DefaultSampleRate = 48000.0;

    explicit Analyzer(const AnalyzerSettings &settings = {}, double sampleRate = DefaultSampleRate);

    Analyzer(const Analyzer &) = delete;
    Analyzer &operator=(const Analyzer &) = delete;

    AnalyzerSettings settings() const;
    void setSettings(const AnalyzerSettings &settings);

    double sampleRate() const;
    void setSampleRate(double sampleRate);

    void addSamples(std::span<const float> mono);
    void addSamples(std::span<const float> mono, double sampleRate);
    void addInterleaved(std::span<const float> frames, std::uint32_t channels, double sampleRate);
    void clear();

    Spectrum analyze();

private:
    struct Band
    {
        double low = 0.0;
        double high = 0.0;
    };

    void resetState();
    void writeSamples(std::span<const float> mono);
    static std::vector<Band> bandEdges(const AnalyzerSettings &settings);
    static double normalize(double magnitude, double tiltDecibels, double floorDecibels);
    static void transform(std::vector<std::complex<double>> &values);

    mutable std::mutex m_mutex;
    AnalyzerSettings m_settings;
    double m_sampleRate;
    std::vector<float> m_ring;
    std::size_t m_writeIndex = 0;
    std::vector<double> m_window;
    std::vector<std::complex<double>> m_values;
    std::vector<double> m_smoothedBands;
    double m_smoothedLevel = 0.0;
    double m_peak = 0.0;
};

}
