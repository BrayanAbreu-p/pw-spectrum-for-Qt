#include "pwspectrum/BeatDetector.h"

#include <QTest>

#include <cmath>
#include <limits>
#include <numbers>
#include <random>
#include <vector>

using pwspectrum::BeatDetector;
using pwspectrum::BeatEvent;
using pwspectrum::BeatReading;
using pwspectrum::BeatSettings;

namespace {

constexpr double SampleRate = 48000.0;

std::vector<float> metronome(double bpm, double seconds, double background = 0.0)
{
    const auto count = static_cast<std::size_t>(seconds * SampleRate);
    const double period = 60.0 / bpm;
    std::vector<float> samples(count);
    std::mt19937 random(7);
    std::uniform_real_distribution<double> noise(-1.0, 1.0);
    for (std::size_t index = 0; index < count; ++index) {
        const double time = static_cast<double>(index) / SampleRate;
        const double sinceBeat = std::fmod(time, period);
        const double kick = 0.8 * std::exp(-sinceBeat / 0.06) * std::sin(2.0 * std::numbers::pi * 60.0 * sinceBeat);
        const double bed = background * (0.5 * std::sin(2.0 * std::numbers::pi * 440.0 * time) + 0.5 * noise(random));
        samples[index] = static_cast<float>(kick + bed);
    }
    return samples;
}

std::vector<float> rockPattern(double bpm, double seconds)
{
    const auto count = static_cast<std::size_t>(seconds * SampleRate);
    const double beat = 60.0 / bpm;
    std::vector<float> samples(count);
    std::mt19937 random(11);
    std::uniform_real_distribution<double> noise(-1.0, 1.0);
    for (std::size_t index = 0; index < count; ++index) {
        const double time = static_cast<double>(index) / SampleRate;
        const double sinceBar = std::fmod(time, beat * 4.0);
        const double sinceKick = std::fmod(sinceBar, beat * 2.0);
        const double sinceSnare = std::fmod(sinceBar + beat, beat * 2.0);
        const double sinceHat = std::fmod(time, beat / 2.0);
        const double kick = 0.7 * std::exp(-sinceKick / 0.06) * std::sin(2.0 * std::numbers::pi * 55.0 * sinceKick);
        const double snare = std::exp(-sinceSnare / 0.08)
            * (0.35 * std::sin(2.0 * std::numbers::pi * 180.0 * sinceSnare) + 0.3 * noise(random));
        const double hat = 0.08 * std::exp(-sinceHat / 0.02) * noise(random);
        samples[index] = static_cast<float>(kick + snare + hat);
    }
    return samples;
}

struct Result
{
    std::vector<BeatEvent> beats;
    BeatReading last;
};

Result run(BeatDetector &detector, const std::vector<float> &samples)
{
    Result result;
    constexpr std::size_t chunk = 800;
    for (std::size_t start = 0; start < samples.size(); start += chunk) {
        const std::size_t size = std::min(chunk, samples.size() - start);
        detector.addSamples(std::span<const float>(samples.data() + start, size), SampleRate);
        result.last = detector.update();
        result.beats.insert(result.beats.end(), result.last.beats.cbegin(), result.last.beats.cend());
    }
    return result;
}

}

class TestBeatDetector : public QObject
{
    Q_OBJECT

private slots:
    void silenceHasNoBeats()
    {
        BeatDetector detector;
        const Result result = run(detector, std::vector<float>(static_cast<std::size_t>(SampleRate * 4), 0.0f));
        QVERIFY(result.beats.empty());
        QCOMPARE(result.last.bpm, 0.0);
    }

    void findsEveryKickAt120()
    {
        BeatDetector detector;
        const Result result = run(detector, metronome(120.0, 8.0));
        QVERIFY2(result.beats.size() >= 14 && result.beats.size() <= 17,
                 qPrintable(QString::number(result.beats.size())));
        for (std::size_t index = 2; index < result.beats.size(); ++index) {
            const double gap = result.beats[index].time - result.beats[index - 1].time;
            QVERIFY2(std::abs(gap - 0.5) < 0.03, qPrintable(QString::number(gap)));
            QVERIFY(result.beats[index].strength > 0.0 && result.beats[index].strength <= 1.0);
        }
    }

    void beatTimesLineUpWithKicks()
    {
        BeatDetector detector;
        const Result result = run(detector, metronome(120.0, 6.0));
        QVERIFY(!result.beats.empty());
        for (const BeatEvent &beat : result.beats) {
            const double offset = std::fmod(beat.time, 0.5);
            const double distance = std::min(offset, 0.5 - offset);
            QVERIFY2(distance < 0.04, qPrintable(QString::number(beat.time)));
        }
    }

    void tempo_data()
    {
        QTest::addColumn<double>("bpm");
        QTest::newRow("70") << 70.0;
        QTest::newRow("90") << 90.0;
        QTest::newRow("100") << 100.0;
        QTest::newRow("120") << 120.0;
        QTest::newRow("128") << 128.0;
        QTest::newRow("140") << 140.0;
        QTest::newRow("150") << 150.0;
        QTest::newRow("174") << 174.0;
    }

    void tempo()
    {
        QFETCH(double, bpm);
        BeatDetector detector;
        const Result result = run(detector, metronome(bpm, 12.0));
        QVERIFY2(std::abs(result.last.bpm - bpm) < bpm * 0.02,
                 qPrintable(QStringLiteral("%1 for %2").arg(result.last.bpm).arg(bpm)));
        QVERIFY(result.last.confidence > 0.3);
    }

    void worksOverABackground()
    {
        BeatDetector detector;
        const Result result = run(detector, metronome(120.0, 12.0, 0.1));
        QVERIFY2(std::abs(result.last.bpm - 120.0) < 2.5, qPrintable(QString::number(result.last.bpm)));
        QVERIFY2(result.beats.size() >= 20, qPrintable(QString::number(result.beats.size())));
    }

    void rockPatternKeepsTheBeat()
    {
        BeatDetector detector;
        const Result result = run(detector, rockPattern(120.0, 12.0));
        QVERIFY2(std::abs(result.last.bpm - 120.0) < 2.5, qPrintable(QString::number(result.last.bpm)));
    }

    void steadyToneHasNoRhythm()
    {
        BeatDetector detector;
        std::vector<float> tone(static_cast<std::size_t>(SampleRate * 6));
        for (std::size_t index = 0; index < tone.size(); ++index)
            tone[index] = static_cast<float>(0.5 * std::sin(2.0 * std::numbers::pi * 80.0 * static_cast<double>(index) / SampleRate));
        const Result result = run(detector, tone);
        QVERIFY2(result.beats.size() <= 1, qPrintable(QString::number(result.beats.size())));
        QCOMPARE(result.last.bpm, 0.0);
    }

    void respectsMinimumInterval()
    {
        BeatSettings settings;
        settings.minimumInterval = 1.0;
        BeatDetector detector(settings);
        const Result result = run(detector, metronome(120.0, 6.0));
        for (std::size_t index = 1; index < result.beats.size(); ++index)
            QVERIFY(result.beats[index].time - result.beats[index - 1].time >= 1.0 - 1e-9);
    }

    void interleavedMatchesMono()
    {
        const std::vector<float> mono = metronome(120.0, 4.0);
        std::vector<float> stereo(mono.size() * 2);
        for (std::size_t index = 0; index < mono.size(); ++index) {
            stereo[index * 2] = mono[index];
            stereo[index * 2 + 1] = mono[index];
        }
        BeatDetector fromMono;
        BeatDetector fromStereo;
        const Result monoResult = run(fromMono, mono);
        std::size_t stereoBeats = 0;
        constexpr std::size_t chunk = 800;
        for (std::size_t start = 0; start < mono.size(); start += chunk) {
            const std::size_t frames = std::min(chunk, mono.size() - start);
            fromStereo.addInterleaved(std::span<const float>(stereo.data() + start * 2, frames * 2), 2, SampleRate);
            stereoBeats += fromStereo.update().beats.size();
        }
        QCOMPARE(stereoBeats, monoResult.beats.size());
    }

    void clearForgetsEverything()
    {
        BeatDetector detector;
        run(detector, metronome(120.0, 8.0));
        detector.clear();
        const BeatReading reading = detector.update();
        QVERIFY(reading.beats.empty());
        QCOMPARE(reading.bpm, 0.0);
    }

    void ignoresInvalidInput()
    {
        BeatDetector detector;
        const float infinity = std::numeric_limits<float>::infinity();
        std::vector<float> garbage(48000, std::numeric_limits<float>::quiet_NaN());
        garbage[10] = infinity;
        garbage[20] = -infinity;
        detector.addSamples(garbage, SampleRate);
        detector.addInterleaved(garbage, 0, SampleRate);
        const BeatReading reading = detector.update();
        QVERIFY(std::isfinite(reading.bpm));
        for (const BeatEvent &beat : reading.beats)
            QVERIFY(std::isfinite(beat.time) && std::isfinite(beat.strength));
    }

    void settingsAreSanitized()
    {
        BeatSettings settings;
        settings.windowSize = 1000;
        settings.hopSize = 100000;
        settings.highFrequency = 10.0;
        settings.minimumBpm = 150.0;
        settings.maximumBpm = 100.0;
        settings.sensitivity = std::numeric_limits<double>::quiet_NaN();
        const BeatSettings result = settings.sanitized();
        QCOMPARE(result.windowSize, 1024);
        QVERIFY(result.hopSize <= result.windowSize);
        QVERIFY(result.highFrequency > result.lowFrequency);
        QVERIFY(result.maximumBpm > result.minimumBpm);
        QVERIFY(std::isfinite(result.sensitivity));
    }
};

QTEST_GUILESS_MAIN(TestBeatDetector)
#include "tst_beatdetector.moc"
