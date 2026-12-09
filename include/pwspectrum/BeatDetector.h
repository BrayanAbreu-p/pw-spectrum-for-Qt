#pragma once

#include "pwspectrum/BeatReading.h"
#include "pwspectrum/BeatSettings.h"

#include <complex>
#include <cstdint>
#include <deque>
#include <mutex>
#include <span>
#include <vector>

namespace pwspectrum {

class BeatDetector
{
public:
    static constexpr double DefaultSampleRate = 48000.0;

    explicit BeatDetector(const BeatSettings &settings = {}, double sampleRate = DefaultSampleRate);

    BeatDetector(const BeatDetector &) = delete;
    BeatDetector &operator=(const BeatDetector &) = delete;

    BeatSettings settings() const;
    void setSettings(const BeatSettings &settings);

    void addSamples(std::span<const float> mono, double sampleRate);
    void addInterleaved(std::span<const float> frames, std::uint32_t channels, double sampleRate);
    void clear();

    BeatReading update();

private:
    void resetState();
    void writeSample(float sample);
    void processHop(const BeatSettings &settings, double sampleRate, BeatReading &reading);
    void estimateTempo(const BeatSettings &settings, double hopsPerSecond);

    mutable std::mutex m_mutex;
    BeatSettings m_settings;
    double m_sampleRate;
    std::vector<float> m_ring;
    std::uint64_t m_written = 0;

    std::uint64_t m_read = 0;
    std::uint64_t m_hops = 0;
    std::vector<float> m_buffer;
    std::vector<float> m_incoming;
    std::vector<double> m_window;
    std::vector<std::complex<double>> m_values;
    std::vector<double> m_previousMagnitudes;
    std::deque<double> m_onsets;
    std::deque<double> m_onsetHistory;
    std::vector<double> m_centered;
    double m_previousOnset = 0.0;
    double m_olderOnset = 0.0;
    double m_lastBeatTime = -1.0;
    std::uint64_t m_hopsSinceTempo = 0;
    double m_bpm = 0.0;
    double m_confidence = 0.0;
};

}
