#include "pwspectrum/LevelMeter.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace pwspectrum {

namespace {

float sanitize(float sample)
{
    return std::isfinite(sample) ? std::clamp(sample, -1.0f, 1.0f) : 0.0f;
}

}

LevelMeter::LevelMeter(const MeterSettings &settings)
    : m_settings(settings.sanitized())
{
    resetState();
}

MeterSettings LevelMeter::settings() const
{
    std::lock_guard lock(m_mutex);
    return m_settings;
}

void LevelMeter::setSettings(const MeterSettings &settings)
{
    std::lock_guard lock(m_mutex);
    m_settings = settings.sanitized();
    resetState();
}

void LevelMeter::addInterleaved(std::span<const float> frames, std::uint32_t channels)
{
    if (channels == 0)
        return;
    std::lock_guard lock(m_mutex);
    const std::size_t levelSize = m_left.size();
    const std::size_t waveSize = m_wave.size();
    const std::size_t frameCount = frames.size() / channels;
    for (std::size_t frame = 0; frame < frameCount; ++frame) {
        const float *samples = frames.data() + frame * channels;
        const float left = sanitize(samples[0]);
        const float right = channels > 1 ? sanitize(samples[1]) : left;
        float sum = 0.0f;
        for (std::uint32_t channel = 0; channel < channels; ++channel)
            sum += sanitize(samples[channel]);

        m_left[m_levelIndex] = left;
        m_right[m_levelIndex] = right;
        m_levelIndex = (m_levelIndex + 1) % levelSize;
        m_wave[m_waveIndex] = sum / static_cast<float>(channels);
        m_waveIndex = (m_waveIndex + 1) % waveSize;
    }
}

void LevelMeter::clear()
{
    std::lock_guard lock(m_mutex);
    resetState();
}

MeterReading LevelMeter::read(double elapsedSeconds)
{
    if (!std::isfinite(elapsedSeconds) || elapsedSeconds < 0.0)
        elapsedSeconds = 0.0;

    MeterSettings settings;
    {
        std::lock_guard lock(m_mutex);
        settings = m_settings;
        const std::size_t levelSize = m_left.size();
        m_leftCopy.resize(levelSize);
        m_rightCopy.resize(levelSize);
        for (std::size_t index = 0; index < levelSize; ++index) {
            m_leftCopy[index] = m_left[(m_levelIndex + index) % levelSize];
            m_rightCopy[index] = m_right[(m_levelIndex + index) % levelSize];
        }
        const std::size_t waveSize = m_wave.size();
        m_waveCopy.resize(waveSize);
        for (std::size_t index = 0; index < waveSize; ++index)
            m_waveCopy[index] = m_wave[(m_waveIndex + index) % waveSize];
    }

    updateChannel(m_leftChannel, m_leftCopy, elapsedSeconds, settings);
    updateChannel(m_rightChannel, m_rightCopy, elapsedSeconds, settings);

    MeterReading reading;
    reading.left = m_leftChannel.level;
    reading.right = m_rightChannel.level;
    reading.leftPeak = m_leftChannel.peak;
    reading.rightPeak = m_rightChannel.peak;

    const auto points = static_cast<std::size_t>(settings.waveformPoints);
    const std::size_t frames = m_waveCopy.size();
    reading.waveform.resize(points);
    for (std::size_t point = 0; point < points; ++point) {
        const std::size_t first = point * frames / points;
        const std::size_t last = std::max(first + 1, (point + 1) * frames / points);
        float strongest = 0.0f;
        for (std::size_t index = first; index < last; ++index) {
            if (std::abs(m_waveCopy[index]) > std::abs(strongest))
                strongest = m_waveCopy[index];
        }
        reading.waveform[point] = strongest;
    }
    return reading;
}

void LevelMeter::resetState()
{
    const auto levelSize = static_cast<std::size_t>(m_settings.levelFrames);
    const auto waveSize = static_cast<std::size_t>(m_settings.waveformFrames);
    m_left.assign(levelSize, 0.0f);
    m_right.assign(levelSize, 0.0f);
    m_levelIndex = 0;
    m_wave.assign(waveSize, 0.0f);
    m_waveIndex = 0;
    m_leftChannel = {};
    m_rightChannel = {};
}

void LevelMeter::updateChannel(Channel &channel, const std::vector<float> &samples, double elapsedSeconds,
                               const MeterSettings &settings)
{
    double sumOfSquares = 0.0;
    float highest = 0.0f;
    for (const float sample : samples) {
        sumOfSquares += static_cast<double>(sample) * sample;
        highest = std::max(highest, std::abs(sample));
    }
    const double rms = samples.empty() ? 0.0 : std::sqrt(sumOfSquares / static_cast<double>(samples.size()));

    const double level = normalize(rms * std::numbers::sqrt2, settings.floorDecibels);
    channel.level = level >= channel.level ? level : channel.level + (level - channel.level) * settings.release;

    const double peak = normalize(highest, settings.floorDecibels);
    if (peak >= channel.peak) {
        channel.peak = peak;
        channel.hold = settings.peakHoldSeconds;
    } else if (channel.hold > 0.0) {
        channel.hold = std::max(0.0, channel.hold - elapsedSeconds);
    } else {
        channel.peak = std::max(peak, channel.peak - settings.peakFallPerSecond * elapsedSeconds);
    }
}

double LevelMeter::normalize(double amplitude, double floorDecibels)
{
    if (amplitude <= 0.0)
        return 0.0;
    const double decibels = 20.0 * std::log10(amplitude);
    return std::clamp((decibels - floorDecibels) / -floorDecibels, 0.0, 1.0);
}

}
