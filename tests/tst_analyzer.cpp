#include "pwspectrum/Analyzer.h"

#include <QTest>

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>
#include <vector>

using pwspectrum::Analyzer;
using pwspectrum::AnalyzerSettings;
using pwspectrum::Spectrum;

class TestAnalyzer : public QObject
{
    Q_OBJECT

private:
    static void feedTone(Analyzer &analyzer, double frequency, double amplitude, double sampleRate, int rounds,
                         Spectrum &spectrum)
    {
        std::vector<float> samples(static_cast<std::size_t>(analyzer.settings().windowSize));
        for (int round = 0; round < rounds; ++round) {
            for (std::size_t index = 0; index < samples.size(); ++index) {
                const double time = static_cast<double>(static_cast<std::size_t>(round) * samples.size() + index) / sampleRate;
                samples[index] = static_cast<float>(amplitude * std::sin(2.0 * std::numbers::pi * frequency * time));
            }
            analyzer.addSamples(samples, sampleRate);
            spectrum = analyzer.analyze();
        }
    }

    static Spectrum analyzeTone(double frequency, double amplitude, const AnalyzerSettings &settings = {})
    {
        constexpr double sampleRate = 48000.0;
        Analyzer analyzer(settings, sampleRate);
        Spectrum spectrum;
        feedTone(analyzer, frequency, amplitude, sampleRate, 12, spectrum);
        return spectrum;
    }

    static std::size_t loudestBand(const Spectrum &spectrum)
    {
        const auto loudest = std::max_element(spectrum.bands.cbegin(), spectrum.bands.cend());
        return static_cast<std::size_t>(std::distance(spectrum.bands.cbegin(), loudest));
    }

private slots:
    void silenceIsZero()
    {
        Analyzer analyzer;
        const Spectrum spectrum = analyzer.analyze();
        QCOMPARE(spectrum.bands.size(), std::size_t(16));
        QCOMPARE(spectrum.level, 0.0);
        QCOMPARE(spectrum.bass, 0.0);
        QCOMPARE(spectrum.mid, 0.0);
        QCOMPARE(spectrum.treble, 0.0);
    }

    void bassToneLightsLowBands()
    {
        const Spectrum spectrum = analyzeTone(80.0, 0.5);
        QVERIFY2(spectrum.bass > 0.6, qPrintable(QString::number(spectrum.bass)));
        QVERIFY2(spectrum.treble < 0.2, qPrintable(QString::number(spectrum.treble)));
        QVERIFY(spectrum.bass > spectrum.mid);
        QVERIFY(spectrum.level > 0.6);
    }

    void midToneLightsMiddleBands()
    {
        const Spectrum spectrum = analyzeTone(700.0, 0.5);
        QVERIFY2(spectrum.mid > 0.6, qPrintable(QString::number(spectrum.mid)));
        QVERIFY(spectrum.mid > spectrum.bass);
        QVERIFY(spectrum.mid > spectrum.treble);
    }

    void highToneLightsHighBands()
    {
        const Spectrum spectrum = analyzeTone(8000.0, 0.5);
        QVERIFY2(spectrum.treble > 0.3, qPrintable(QString::number(spectrum.treble)));
        QVERIFY2(spectrum.bass < 0.2, qPrintable(QString::number(spectrum.bass)));
    }

    void higherToneMovesTheLoudestBandUp()
    {
        QVERIFY(loudestBand(analyzeTone(2500.0, 0.5)) > loudestBand(analyzeTone(200.0, 0.5)));
    }

    void louderHasHigherLevel()
    {
        QVERIFY(analyzeTone(440.0, 0.8).level > analyzeTone(440.0, 0.05).level);
    }

    void quietMusicStillReachesTheTop()
    {
        const Spectrum spectrum = analyzeTone(120.0, 0.02);
        QVERIFY2(spectrum.bass > 0.85, qPrintable(QString::number(spectrum.bass)));
    }

    void withoutAutoGainQuietStaysLow()
    {
        AnalyzerSettings settings;
        settings.autoGain = false;
        const Spectrum spectrum = analyzeTone(120.0, 0.005, settings);
        QVERIFY2(spectrum.bass < 0.5, qPrintable(QString::number(spectrum.bass)));
    }

    void highBandsAreNotFlattened()
    {
        const Spectrum low = analyzeTone(100.0, 0.3);
        const Spectrum high = analyzeTone(6000.0, 0.3);
        QVERIFY2(high.treble > 0.85, qPrintable(QString::number(high.treble)));
        QVERIFY(low.bass > 0.85);
    }

    void customBandCount()
    {
        AnalyzerSettings settings;
        settings.bandCount = 48;
        settings.windowSize = 4096;
        const Spectrum spectrum = analyzeTone(440.0, 0.5, settings);
        QCOMPARE(spectrum.bands.size(), std::size_t(48));
        for (const double band : spectrum.bands)
            QVERIFY(band >= 0.0 && band <= 1.0);
    }

    void bandsAboveNyquistStayEmpty()
    {
        constexpr double sampleRate = 8000.0;
        Analyzer analyzer({}, sampleRate);
        Spectrum spectrum;
        feedTone(analyzer, 1000.0, 0.5, sampleRate, 12, spectrum);
        QCOMPARE(spectrum.bands.back(), 0.0);
        QVERIFY(spectrum.mid > 0.6);
    }

    void followsTheSampleRateOfTheSamples()
    {
        Analyzer analyzer;
        Spectrum spectrum;
        feedTone(analyzer, 80.0, 0.5, 44100.0, 12, spectrum);
        QCOMPARE(analyzer.sampleRate(), 44100.0);
        QVERIFY(spectrum.bass > 0.6);
    }

    void setSettingsResetsState()
    {
        Analyzer analyzer;
        Spectrum spectrum;
        feedTone(analyzer, 80.0, 0.5, Analyzer::DefaultSampleRate, 6, spectrum);
        QVERIFY(spectrum.level > 0.0);

        AnalyzerSettings settings;
        settings.bandCount = 8;
        analyzer.setSettings(settings);
        spectrum = analyzer.analyze();
        QCOMPARE(spectrum.bands.size(), std::size_t(8));
        QCOMPARE(spectrum.level, 0.0);
    }

    void clearSilences()
    {
        Analyzer analyzer;
        Spectrum spectrum;
        feedTone(analyzer, 80.0, 0.5, Analyzer::DefaultSampleRate, 6, spectrum);
        analyzer.clear();
        spectrum = analyzer.analyze();
        QCOMPARE(spectrum.level, 0.0);
        QCOMPARE(spectrum.bass, 0.0);
    }

    void interleavedStereoMatchesMono()
    {
        constexpr double sampleRate = 48000.0;
        Analyzer mono({}, sampleRate);
        Analyzer stereo({}, sampleRate);
        std::vector<float> monoSamples(1024);
        std::vector<float> stereoFrames(monoSamples.size() * 2);
        Spectrum fromMono;
        Spectrum fromStereo;
        for (int round = 0; round < 12; ++round) {
            for (std::size_t index = 0; index < monoSamples.size(); ++index) {
                const double time = static_cast<double>(static_cast<std::size_t>(round) * monoSamples.size() + index) / sampleRate;
                const auto sample = static_cast<float>(0.5 * std::sin(2.0 * std::numbers::pi * 80.0 * time));
                monoSamples[index] = sample;
                stereoFrames[index * 2] = sample;
                stereoFrames[index * 2 + 1] = sample;
            }
            mono.addSamples(monoSamples, sampleRate);
            stereo.addInterleaved(stereoFrames, 2, sampleRate);
            fromMono = mono.analyze();
            fromStereo = stereo.analyze();
        }
        QCOMPARE(fromStereo.bands.size(), fromMono.bands.size());
        for (std::size_t band = 0; band < fromMono.bands.size(); ++band)
            QVERIFY(std::abs(fromStereo.bands[band] - fromMono.bands[band]) < 1e-6);
        QVERIFY(std::abs(fromStereo.level - fromMono.level) < 1e-6);
    }

    void interleavedIgnoresZeroChannels()
    {
        Analyzer analyzer;
        const float frames[] = {0.5f, 0.5f};
        analyzer.addInterleaved(frames, 0, 48000.0);
        QCOMPARE(analyzer.analyze().level, 0.0);
    }

    void ignoresInvalidSamples()
    {
        Analyzer analyzer;
        const float infinity = std::numeric_limits<float>::infinity();
        const float garbage[] = {std::numeric_limits<float>::quiet_NaN(), infinity, -infinity, 50.0f};
        analyzer.addSamples(garbage);
        const Spectrum spectrum = analyzer.analyze();
        for (const double band : spectrum.bands)
            QVERIFY(std::isfinite(band) && band >= 0.0 && band <= 1.0);
        QVERIFY(std::isfinite(spectrum.level));
    }

    void ignoresInvalidSampleRates()
    {
        Analyzer analyzer;
        analyzer.setSampleRate(0.0);
        analyzer.setSampleRate(-1.0);
        analyzer.setSampleRate(std::numeric_limits<double>::quiet_NaN());
        QCOMPARE(analyzer.sampleRate(), Analyzer::DefaultSampleRate);
    }
};

QTEST_GUILESS_MAIN(TestAnalyzer)
#include "tst_analyzer.moc"
