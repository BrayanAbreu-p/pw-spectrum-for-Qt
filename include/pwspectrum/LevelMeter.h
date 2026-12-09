#pragma once

#include "pwspectrum/MeterReading.h"
#include "pwspectrum/MeterSettings.h"

#include <cstdint>
#include <mutex>
#include <span>
#include <vector>

namespace pwspectrum {

class LevelMeter
{
public:
    explicit LevelMeter(const MeterSettings &settings = {});

    LevelMeter(const LevelMeter &) = delete;
    LevelMeter &operator=(const LevelMeter &) = delete;

    MeterSettings settings() const;
    void setSettings(const MeterSettings &settings);

    void addInterleaved(std::span<const float> frames, std::uint32_t channels);
    void clear();

    MeterReading read(double elapsedSeconds);

private:
    struct Channel
    {
        double level = 0.0;
        double peak = 0.0;
        double hold = 0.0;
    };

    void resetState();
    static void updateChannel(Channel &channel, const std::vector<float> &samples, double elapsedSeconds,
                              const MeterSettings &settings);
    static double normalize(double amplitude, double floorDecibels);

    mutable std::mutex m_mutex;
    MeterSettings m_settings;
    std::vector<float> m_left;
    std::vector<float> m_right;
    std::size_t m_levelIndex = 0;
    std::vector<float> m_wave;
    std::size_t m_waveIndex = 0;
    std::vector<float> m_leftCopy;
    std::vector<float> m_rightCopy;
    std::vector<float> m_waveCopy;
    Channel m_leftChannel;
    Channel m_rightChannel;
};

}
