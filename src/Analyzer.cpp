#include "pwspectrum/Analyzer.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace pwspectrum {

namespace {

double smooth(double previous, double target, double attack, double release)
{
    const double factor = target > previous ? attack : release;
    return previous + (target - previous) * factor;
}

}

Analyzer::Analyzer(const AnalyzerSettings &settings, double sampleRate)
    : m_settings(settings.sanitized())
    , m_sampleRate(sampleRate > 0.0 && std::isfinite(sampleRate) ? sampleRate : DefaultSampleRate)
{
    resetState();
}

AnalyzerSettings Analyzer::settings() const
{
    std::lock_guard lock(m_mutex);
    return m_settings;
}

void Analyzer::setSettings(const AnalyzerSettings &settings)
{
    std::lock_guard lock(m_mutex);
    m_settings = settings.sanitized();
    resetState();
}

double Analyzer::sampleRate() const
{
    std::lock_guard lock(m_mutex);
    return m_sampleRate;
}

void Analyzer::setSampleRate(double sampleRate)
{
    std::lock_guard lock(m_mutex);
    if (sampleRate > 0.0 && std::isfinite(sampleRate))
        m_sampleRate = sampleRate;
}

void Analyzer::addSamples(std::span<const float> mono)
{
    std::lock_guard lock(m_mutex);
    writeSamples(mono);
}

void Analyzer::addSamples(std::span<const float> mono, double sampleRate)
{
    std::lock_guard lock(m_mutex);
    if (sampleRate > 0.0 && std::isfinite(sampleRate))
        m_sampleRate = sampleRate;
    writeSamples(mono);
}

void Analyzer::addInterleaved(std::span<const float> frames, std::uint32_t channels, double sampleRate)
{
    if (channels == 0)
        return;
    std::lock_guard lock(m_mutex);
    if (sampleRate > 0.0 && std::isfinite(sampleRate))
        m_sampleRate = sampleRate;

    const std::size_t size = m_ring.size();
    const std::size_t frameCount = frames.size() / channels;
    for (std::size_t frame = 0; frame < frameCount; ++frame) {
        float sum = 0.0f;
        for (std::uint32_t channel = 0; channel < channels; ++channel) {
            const float sample = frames[frame * channels + channel];
            sum += std::isfinite(sample) ? std::clamp(sample, -1.0f, 1.0f) : 0.0f;
        }
        m_ring[m_writeIndex] = sum / static_cast<float>(channels);
        m_writeIndex = (m_writeIndex + 1) % size;
    }
}

void Analyzer::clear()
{
    std::lock_guard lock(m_mutex);
    resetState();
}

Spectrum Analyzer::analyze()
{
    AnalyzerSettings settings;
    double sampleRate = 0.0;
    double sumOfSquares = 0.0;
    {
        std::lock_guard lock(m_mutex);
        settings = m_settings;
        sampleRate = m_sampleRate;
        const std::size_t size = m_ring.size();
        m_values.resize(size);
        for (std::size_t index = 0; index < size; ++index) {
            const double sample = m_ring[(m_writeIndex + index) % size];
            sumOfSquares += sample * sample;
            m_values[index] = sample * m_window[index];
        }
    }

    transform(m_values);

    const auto windowSize = static_cast<double>(m_values.size());
    const double binWidth = sampleRate / windowSize;
    const std::size_t lastBin = m_values.size() / 2 - 1;
    const std::vector<Band> edges = bandEdges(settings);
    const std::size_t bandCount = edges.size();

    std::vector<double> bands(bandCount, 0.0);
    for (std::size_t band = 0; band < bandCount; ++band) {
        const auto first = static_cast<std::size_t>(std::max(1.0, std::floor(edges[band].low / binWidth)));
        if (first > lastBin)
            continue;
        const std::size_t last = std::clamp(static_cast<std::size_t>(std::ceil(edges[band].high / binWidth)), first, lastBin);

        double peak = 0.0;
        for (std::size_t bin = first; bin <= last; ++bin)
            peak = std::max(peak, std::abs(m_values[bin]) * 4.0 / windowSize);
        const double tilt = settings.spectralTiltDecibels * static_cast<double>(band) / static_cast<double>(bandCount);
        bands[band] = normalize(peak, tilt, settings.floorDecibels);
    }

    if (settings.autoGain) {
        const double loudest = *std::max_element(bands.cbegin(), bands.cend());
        m_peak = std::max({loudest, m_peak * settings.gainRelease, settings.gainFloor});
        for (double &value : bands)
            value = std::min(1.0, value / m_peak);
    }

    Spectrum spectrum;
    for (std::size_t band = 0; band < bandCount; ++band)
        m_smoothedBands[band] = smooth(m_smoothedBands[band], bands[band], settings.attack, settings.release);
    spectrum.bands = m_smoothedBands;

    const double rms = std::sqrt(sumOfSquares / windowSize);
    m_smoothedLevel = smooth(m_smoothedLevel, normalize(rms * std::numbers::sqrt2, 0.0, settings.floorDecibels), settings.attack, settings.release);
    spectrum.level = m_smoothedLevel;

    for (std::size_t band = 0; band < bandCount; ++band) {
        const double value = spectrum.bands[band];
        if (edges[band].high <= settings.bassCutoff)
            spectrum.bass = std::max(spectrum.bass, value);
        else if (edges[band].low >= settings.trebleCutoff)
            spectrum.treble = std::max(spectrum.treble, value);
        else
            spectrum.mid = std::max(spectrum.mid, value);
    }
    return spectrum;
}

void Analyzer::resetState()
{
    const auto size = static_cast<std::size_t>(m_settings.windowSize);
    m_ring.assign(size, 0.0f);
    m_writeIndex = 0;
    m_window.resize(size);
    for (std::size_t index = 0; index < size; ++index)
        m_window[index] = 0.5 - 0.5 * std::cos(2.0 * std::numbers::pi * static_cast<double>(index) / static_cast<double>(size - 1));
    m_values.assign(size, {});
    m_smoothedBands.assign(static_cast<std::size_t>(m_settings.bandCount), 0.0);
    m_smoothedLevel = 0.0;
    m_peak = m_settings.gainFloor;
}

void Analyzer::writeSamples(std::span<const float> mono)
{
    const std::size_t size = m_ring.size();
    for (const float sample : mono) {
        m_ring[m_writeIndex] = std::isfinite(sample) ? std::clamp(sample, -1.0f, 1.0f) : 0.0f;
        m_writeIndex = (m_writeIndex + 1) % size;
    }
}

std::vector<Analyzer::Band> Analyzer::bandEdges(const AnalyzerSettings &settings)
{
    const auto count = static_cast<std::size_t>(settings.bandCount);
    const double ratio = std::pow(settings.highestFrequency / settings.lowestFrequency, 1.0 / static_cast<double>(count));
    std::vector<Band> edges(count);
    for (std::size_t band = 0; band < count; ++band) {
        edges[band].low = settings.lowestFrequency * std::pow(ratio, static_cast<double>(band));
        edges[band].high = edges[band].low * ratio;
    }
    return edges;
}

double Analyzer::normalize(double magnitude, double tiltDecibels, double floorDecibels)
{
    if (magnitude <= 0.0)
        return 0.0;
    const double decibels = 20.0 * std::log10(magnitude) + tiltDecibels;
    return std::clamp((decibels - floorDecibels) / -floorDecibels, 0.0, 1.0);
}

void Analyzer::transform(std::vector<std::complex<double>> &values)
{
    const std::size_t count = values.size();
    for (std::size_t index = 1, reversed = 0; index < count; ++index) {
        std::size_t bit = count >> 1;
        for (; reversed & bit; bit >>= 1)
            reversed ^= bit;
        reversed ^= bit;
        if (index < reversed)
            std::swap(values[index], values[reversed]);
    }

    for (std::size_t length = 2; length <= count; length <<= 1) {
        const double angle = -2.0 * std::numbers::pi / static_cast<double>(length);
        const std::complex<double> step(std::cos(angle), std::sin(angle));
        for (std::size_t start = 0; start < count; start += length) {
            std::complex<double> twiddle(1.0, 0.0);
            for (std::size_t offset = 0; offset < length / 2; ++offset) {
                const std::complex<double> even = values[start + offset];
                const std::complex<double> odd = values[start + offset + length / 2] * twiddle;
                values[start + offset] = even + odd;
                values[start + offset + length / 2] = even - odd;
                twiddle *= step;
            }
        }
    }
}

}
