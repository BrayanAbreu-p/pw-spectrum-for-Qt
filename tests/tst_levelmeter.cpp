#include "pwspectrum/LevelMeter.h"

#include <QTest>

#include <cmath>
#include <limits>
#include <numbers>
#include <vector>

using pwspectrum::LevelMeter;
using pwspectrum::MeterReading;
using pwspectrum::MeterSettings;

class TestLevelMeter : public QObject
{
    Q_OBJECT

private:
    static std::vector<float> stereoTone(double leftAmplitude, double rightAmplitude, std::size_t frames)
    {
        std::vector<float> samples(frames * 2);
        for (std::size_t frame = 0; frame < frames; ++frame) {
            const double wave = std::sin(2.0 * std::numbers::pi * 440.0 * static_cast<double>(frame) / 48000.0);
            samples[frame * 2] = static_cast<float>(leftAmplitude * wave);
            samples[frame * 2 + 1] = static_cast<float>(rightAmplitude * wave);
        }
        return samples;
    }

private slots:
    void silenceIsZero()
    {
        LevelMeter meter;
        const MeterReading reading = meter.read(0.016);
        QCOMPARE(reading.left, 0.0);
        QCOMPARE(reading.right, 0.0);
        QCOMPARE(reading.leftPeak, 0.0);
        QCOMPARE(reading.waveform.size(), std::size_t(256));
        for (const double point : reading.waveform)
            QCOMPARE(point, 0.0);
    }

    void channelsAreKeptApart()
    {
        LevelMeter meter;
        meter.addInterleaved(stereoTone(0.8, 0.0, 4096), 2);
        const MeterReading reading = meter.read(0.016);
        QVERIFY2(reading.left > 0.9, qPrintable(QString::number(reading.left)));
        QCOMPARE(reading.right, 0.0);
        QVERIFY(reading.leftPeak >= reading.left - 0.05);
        QCOMPARE(reading.rightPeak, 0.0);
    }

    void monoFeedsBothSides()
    {
        LevelMeter meter;
        std::vector<float> mono(4096);
        for (std::size_t index = 0; index < mono.size(); ++index)
            mono[index] = static_cast<float>(0.5 * std::sin(2.0 * std::numbers::pi * 440.0 * static_cast<double>(index) / 48000.0));
        meter.addInterleaved(mono, 1);
        const MeterReading reading = meter.read(0.016);
        QVERIFY(reading.left > 0.5);
        QCOMPARE(reading.left, reading.right);
    }

    void louderReadsHigher()
    {
        LevelMeter quiet;
        LevelMeter loud;
        quiet.addInterleaved(stereoTone(0.05, 0.05, 4096), 2);
        loud.addInterleaved(stereoTone(0.8, 0.8, 4096), 2);
        QVERIFY(loud.read(0.016).left > quiet.read(0.016).left);
    }

    void fullScaleSineReadsFull()
    {
        LevelMeter meter;
        meter.addInterleaved(stereoTone(1.0, 1.0, 4096), 2);
        const MeterReading reading = meter.read(0.016);
        QVERIFY2(reading.left > 0.99, qPrintable(QString::number(reading.left)));
        QVERIFY2(reading.leftPeak > 0.99, qPrintable(QString::number(reading.leftPeak)));
    }

    void levelFallsSmoothly()
    {
        LevelMeter meter;
        meter.addInterleaved(stereoTone(0.8, 0.8, 4096), 2);
        const double loud = meter.read(0.016).left;
        meter.addInterleaved(std::vector<float>(8192, 0.0f), 2);
        const double next = meter.read(0.016).left;
        QVERIFY(next < loud);
        QVERIFY(next > 0.0);
    }

    void peakHoldsThenFalls()
    {
        MeterSettings settings;
        settings.peakHoldSeconds = 1.0;
        settings.peakFallPerSecond = 0.5;
        LevelMeter meter(settings);
        meter.addInterleaved(stereoTone(0.8, 0.8, 4096), 2);
        const double peak = meter.read(0.016).leftPeak;
        QVERIFY(peak > 0.9);

        meter.addInterleaved(std::vector<float>(8192, 0.0f), 2);
        QCOMPARE(meter.read(0.5).leftPeak, peak);
        QCOMPARE(meter.read(0.6).leftPeak, peak);
        const double falling = meter.read(0.4).leftPeak;
        QVERIFY(std::abs(falling - (peak - 0.2)) < 1e-9);
        QCOMPARE(meter.read(10.0).leftPeak, 0.0);
    }

    void waveformFollowsTheSignal()
    {
        MeterSettings settings;
        settings.waveformFrames = 1024;
        settings.waveformPoints = 64;
        LevelMeter meter(settings);
        meter.addInterleaved(stereoTone(0.5, 0.5, 1024), 2);
        const MeterReading reading = meter.read(0.016);
        QCOMPARE(reading.waveform.size(), std::size_t(64));
        bool positive = false;
        bool negative = false;
        for (const double point : reading.waveform) {
            QVERIFY(point >= -1.0 && point <= 1.0);
            positive = positive || point > 0.4;
            negative = negative || point < -0.4;
        }
        QVERIFY(positive && negative);
    }

    void waveformMixesAllChannels()
    {
        MeterSettings settings;
        settings.waveformFrames = 64;
        settings.waveformPoints = 64;
        LevelMeter meter(settings);
        std::vector<float> frames(64 * 2);
        for (std::size_t frame = 0; frame < 64; ++frame) {
            frames[frame * 2] = 0.6f;
            frames[frame * 2 + 1] = 0.2f;
        }
        meter.addInterleaved(frames, 2);
        for (const double point : meter.read(0.0).waveform)
            QVERIFY(std::abs(point - 0.4) < 1e-6);
    }

    void ignoresInvalidInput()
    {
        LevelMeter meter;
        const float infinity = std::numeric_limits<float>::infinity();
        const float garbage[] = {std::numeric_limits<float>::quiet_NaN(), infinity, -infinity, 50.0f};
        meter.addInterleaved(garbage, 2);
        meter.addInterleaved(garbage, 0);
        const MeterReading reading = meter.read(std::numeric_limits<double>::quiet_NaN());
        for (const double value : {reading.left, reading.right, reading.leftPeak, reading.rightPeak})
            QVERIFY(std::isfinite(value) && value >= 0.0 && value <= 1.0);
        for (const double point : reading.waveform)
            QVERIFY(std::isfinite(point));
    }

    void settingsAreSanitized()
    {
        MeterSettings settings;
        settings.levelFrames = 1;
        settings.waveformFrames = 100;
        settings.waveformPoints = 5000;
        settings.release = std::numeric_limits<double>::quiet_NaN();
        const MeterSettings result = settings.sanitized();
        QCOMPARE(result.levelFrames, MeterSettings::MinimumFrames);
        QCOMPARE(result.waveformPoints, 100);
        QVERIFY(std::isfinite(result.release) && result.release > 0.0);
    }

    void clearResets()
    {
        LevelMeter meter;
        meter.addInterleaved(stereoTone(0.8, 0.8, 4096), 2);
        meter.read(0.016);
        meter.clear();
        const MeterReading reading = meter.read(0.016);
        QCOMPARE(reading.left, 0.0);
        QCOMPARE(reading.leftPeak, 0.0);
    }
};

QTEST_GUILESS_MAIN(TestLevelMeter)
#include "tst_levelmeter.moc"
