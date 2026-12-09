#include "pwspectrum/BeatDetector.h"

#include "Fft.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <numeric>

namespace pwspectrum {

namespace {

constexpr std::size_t RingSize = std::size_t(1) << 17;
constexpr double Compression = 100.0;
constexpr double MinimumOnset = 0.02;
constexpr double TempoCenter = 120.0;
constexpr double TempoSpreadOctaves = 1.0;
constexpr double MinimumConfidence = 0.05;
constexpr double TempoSmoothing = 0.3;
constexpr double TempoTolerance = 0.04;
constexpr double DoubleTempoRatio = 0.8;
constexpr std::array<double, 5> SmoothingTaps = {1.0, 2.0, 3.0, 2.0, 1.0};

float sanitize(float sample)
{
    return std::isfinite(sample) ? std::clamp(sample, -1.0f, 1.0f) : 0.0f;
}

}

BeatDetector::BeatDetector(const BeatSettings &settings, double sampleRate)
    : m_settings(settings.sanitized())
    , m_sampleRate(sampleRate > 0.0 && std::isfinite(sampleRate) ? sampleRate : DefaultSampleRate)
    , m_ring(RingSize, 0.0f)
{
    resetState();
}

BeatSettings BeatDetector::settings() const
{
    std::lock_guard lock(m_mutex);
    return m_settings;
}

void BeatDetector::setSettings(const BeatSettings &settings)
{
    std::lock_guard lock(m_mutex);
    m_settings = settings.sanitized();
    resetState();
}

void BeatDetector::addSamples(std::span<const float> mono, double sampleRate)
{
    std::lock_guard lock(m_mutex);
    if (sampleRate > 0.0 && std::isfinite(sampleRate))
        m_sampleRate = sampleRate;
    for (const float sample : mono)
        writeSample(sanitize(sample));
}

void BeatDetector::addInterleaved(std::span<const float> frames, std::uint32_t channels, double sampleRate)
{
    if (channels == 0)
        return;
    std::lock_guard lock(m_mutex);
    if (sampleRate > 0.0 && std::isfinite(sampleRate))
        m_sampleRate = sampleRate;
    const std::size_t frameCount = frames.size() / channels;
    for (std::size_t frame = 0; frame < frameCount; ++frame) {
        float sum = 0.0f;
        for (std::uint32_t channel = 0; channel < channels; ++channel)
            sum += sanitize(frames[frame * channels + channel]);
        writeSample(sum / static_cast<float>(channels));
    }
}

void BeatDetector::clear()
{
    std::lock_guard lock(m_mutex);
    resetState();
}

BeatReading BeatDetector::update()
{
    BeatSettings settings;
    double sampleRate = 0.0;
    {
        std::lock_guard lock(m_mutex);
        settings = m_settings;
        sampleRate = m_sampleRate;
        std::uint64_t available = m_written - m_read;
        if (available > RingSize) {
            m_read = m_written - RingSize;
            available = RingSize;
        }
        m_incoming.resize(static_cast<std::size_t>(available));
        for (std::size_t index = 0; index < m_incoming.size(); ++index)
            m_incoming[index] = m_ring[static_cast<std::size_t>((m_read + index) % RingSize)];
        m_read = m_written;
    }

    BeatReading reading;
    const auto window = static_cast<std::size_t>(settings.windowSize);
    const auto hop = static_cast<std::size_t>(settings.hopSize);
    m_buffer.insert(m_buffer.end(), m_incoming.cbegin(), m_incoming.cend());
    std::size_t consumed = 0;
    while (m_buffer.size() - consumed >= window) {
        std::copy_n(m_buffer.cbegin() + static_cast<std::ptrdiff_t>(consumed), window, m_values.begin());
        processHop(settings, sampleRate, reading);
        consumed += hop;
    }
    m_buffer.erase(m_buffer.begin(), m_buffer.begin() + static_cast<std::ptrdiff_t>(consumed));

    reading.bpm = m_bpm;
    reading.confidence = m_confidence;
    return reading;
}

void BeatDetector::resetState()
{
    const auto window = static_cast<std::size_t>(m_settings.windowSize);
    m_read = m_written;
    m_hops = 0;
    m_buffer.clear();
    m_window = detail::hannWindow(window);
    m_values.assign(window, {});
    m_previousMagnitudes.assign(window / 2, 0.0);
    m_onsets.clear();
    m_onsetHistory.clear();
    m_previousOnset = 0.0;
    m_olderOnset = 0.0;
    m_lastBeatTime = -1.0;
    m_hopsSinceTempo = 0;
    m_bpm = 0.0;
    m_confidence = 0.0;
}

void BeatDetector::writeSample(float sample)
{
    m_ring[static_cast<std::size_t>(m_written % RingSize)] = sample;
    ++m_written;
}

void BeatDetector::processHop(const BeatSettings &settings, double sampleRate, BeatReading &reading)
{
    const std::size_t window = m_values.size();
    for (std::size_t index = 0; index < window; ++index)
        m_values[index] *= m_window[index];
    detail::fft(m_values);

    const double binWidth = sampleRate / static_cast<double>(window);
    const std::size_t lastBin = window / 2 - 1;
    const std::size_t first = std::clamp<std::size_t>(static_cast<std::size_t>(std::ceil(settings.lowFrequency / binWidth)), 1, lastBin);
    const std::size_t last = std::clamp<std::size_t>(static_cast<std::size_t>(std::floor(settings.highFrequency / binWidth)), first, lastBin);

    double flux = 0.0;
    for (std::size_t bin = first; bin <= last; ++bin) {
        const double amplitude = std::abs(m_values[bin]) * 4.0 / static_cast<double>(window);
        const double magnitude = std::log1p(Compression * amplitude);
        flux += std::max(0.0, magnitude - m_previousMagnitudes[bin]);
        m_previousMagnitudes[bin] = magnitude;
    }
    const double onset = flux / static_cast<double>(last - first + 1);

    const double hopsPerSecond = sampleRate / static_cast<double>(settings.hopSize);
    const double time = (static_cast<double>(m_hops * static_cast<std::uint64_t>(settings.hopSize)) + static_cast<double>(window)) / sampleRate;
    ++m_hops;

    const auto thresholdLength = static_cast<std::size_t>(std::max(4.0, settings.thresholdSeconds * hopsPerSecond));
    m_onsets.push_back(onset);
    while (m_onsets.size() > thresholdLength)
        m_onsets.pop_front();
    const double mean = std::accumulate(m_onsets.cbegin(), m_onsets.cend(), 0.0) / static_cast<double>(m_onsets.size());
    double variance = 0.0;
    double loudest = 0.0;
    for (const double value : m_onsets) {
        variance += (value - mean) * (value - mean);
        loudest = std::max(loudest, value);
    }
    const double deviation = std::sqrt(variance / static_cast<double>(m_onsets.size()));
    const double threshold = mean + settings.sensitivity * deviation;

    const double candidate = m_previousOnset;
    if (candidate > m_olderOnset && candidate >= onset && candidate > threshold && candidate > MinimumOnset) {
        const double beatTime = time - static_cast<double>(settings.hopSize) / sampleRate;
        if (m_lastBeatTime < 0.0 || beatTime - m_lastBeatTime >= settings.minimumInterval) {
            m_lastBeatTime = beatTime;
            reading.beats.push_back({beatTime, std::clamp(candidate / std::max(loudest, MinimumOnset), 0.0, 1.0)});
        }
    }
    m_olderOnset = m_previousOnset;
    m_previousOnset = onset;

    const auto tempoLength = static_cast<std::size_t>(settings.tempoSeconds * hopsPerSecond);
    m_onsetHistory.push_back(onset);
    while (m_onsetHistory.size() > tempoLength)
        m_onsetHistory.pop_front();
    if (++m_hopsSinceTempo >= static_cast<std::uint64_t>(std::max(1.0, hopsPerSecond / 2.0))) {
        m_hopsSinceTempo = 0;
        estimateTempo(settings, hopsPerSecond);
    }
}

void BeatDetector::estimateTempo(const BeatSettings &settings, double hopsPerSecond)
{
    const auto minimumLag = static_cast<std::size_t>(std::max(1.0, std::floor(60.0 * hopsPerSecond / settings.maximumBpm)));
    const auto maximumLag = static_cast<std::size_t>(std::ceil(60.0 * hopsPerSecond / settings.minimumBpm));
    const std::size_t count = m_onsetHistory.size();
    if (count < maximumLag * 2 + 2)
        return;

    m_centered.resize(count);
    for (std::size_t index = 0; index < count; ++index) {
        double sum = 0.0;
        double weights = 0.0;
        for (std::size_t tap = 0; tap < SmoothingTaps.size(); ++tap) {
            const auto position = static_cast<std::ptrdiff_t>(index + tap) - static_cast<std::ptrdiff_t>(SmoothingTaps.size() / 2);
            if (position < 0 || position >= static_cast<std::ptrdiff_t>(count))
                continue;
            sum += SmoothingTaps[tap] * m_onsetHistory[static_cast<std::size_t>(position)];
            weights += SmoothingTaps[tap];
        }
        m_centered[index] = sum / weights;
    }
    const double mean = std::accumulate(m_centered.cbegin(), m_centered.cend(), 0.0) / static_cast<double>(count);
    double energy = 0.0;
    for (double &value : m_centered) {
        value -= mean;
        energy += value * value;
    }
    energy /= static_cast<double>(count);
    if (energy <= 1e-12) {
        m_bpm = 0.0;
        m_confidence = 0.0;
        return;
    }

    const auto correlation = [this, count, energy](std::size_t lag) {
        double sum = 0.0;
        for (std::size_t index = 0; index + lag < count; ++index)
            sum += m_centered[index] * m_centered[index + lag];
        return sum / static_cast<double>(count - lag) / energy;
    };

    std::size_t bestLag = 0;
    double bestScore = 0.0;
    double bestCorrelation = 0.0;
    for (std::size_t lag = minimumLag; lag <= maximumLag; ++lag) {
        const double value = correlation(lag);
        const double bpm = 60.0 * hopsPerSecond / static_cast<double>(lag);
        const double octaves = std::log2(bpm / TempoCenter) / TempoSpreadOctaves;
        const double score = value * std::exp(-0.5 * octaves * octaves);
        if (score > bestScore) {
            bestScore = score;
            bestLag = lag;
            bestCorrelation = value;
        }
    }
    const std::size_t halfLag = bestLag / 2;
    if (halfLag >= minimumLag) {
        const double half = std::max({correlation(halfLag), halfLag + 1 <= maximumLag ? correlation(halfLag + 1) : 0.0});
        if (half >= DoubleTempoRatio * bestCorrelation) {
            const bool nextIsBetter = halfLag + 1 <= maximumLag && correlation(halfLag + 1) > correlation(halfLag);
            bestLag = nextIsBetter ? halfLag + 1 : halfLag;
            bestCorrelation = correlation(bestLag);
        }
    }

    if (bestLag == 0 || bestCorrelation < MinimumConfidence) {
        m_bpm = 0.0;
        m_confidence = std::max(0.0, bestCorrelation);
        return;
    }

    double refinedLag = static_cast<double>(bestLag);
    if (bestLag > minimumLag && bestLag < maximumLag) {
        const double before = correlation(bestLag - 1);
        const double after = correlation(bestLag + 1);
        const double curvature = before - 2.0 * bestCorrelation + after;
        if (curvature < 0.0)
            refinedLag += std::clamp(0.5 * (before - after) / curvature, -0.5, 0.5);
    }

    const double bpm = 60.0 * hopsPerSecond / refinedLag;
    if (m_bpm > 0.0 && std::abs(bpm - m_bpm) / m_bpm < TempoTolerance)
        m_bpm += (bpm - m_bpm) * TempoSmoothing;
    else
        m_bpm = bpm;
    m_confidence = std::clamp(bestCorrelation, 0.0, 1.0);
}

}
