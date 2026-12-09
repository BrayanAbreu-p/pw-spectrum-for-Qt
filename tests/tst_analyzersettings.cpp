#include "pwspectrum/AnalyzerSettings.h"

#include <QTest>

#include <cmath>
#include <limits>

using pwspectrum::AnalyzerSettings;

class TestAnalyzerSettings : public QObject
{
    Q_OBJECT

private slots:
    void defaultsAreKept()
    {
        const AnalyzerSettings defaults;
        const AnalyzerSettings result = defaults.sanitized();
        QCOMPARE(result.windowSize, defaults.windowSize);
        QCOMPARE(result.bandCount, defaults.bandCount);
        QCOMPARE(result.lowestFrequency, defaults.lowestFrequency);
        QCOMPARE(result.highestFrequency, defaults.highestFrequency);
        QCOMPARE(result.attack, defaults.attack);
        QCOMPARE(result.release, defaults.release);
    }

    void windowSizeBecomesPowerOfTwo_data()
    {
        QTest::addColumn<int>("requested");
        QTest::addColumn<int>("expected");
        QTest::newRow("exact") << 2048 << 2048;
        QTest::newRow("rounds up") << 1000 << 1024;
        QTest::newRow("too small") << 3 << AnalyzerSettings::MinimumWindowSize;
        QTest::newRow("negative") << -10 << AnalyzerSettings::MinimumWindowSize;
        QTest::newRow("too large") << (1 << 30) << AnalyzerSettings::MaximumWindowSize;
    }

    void windowSizeBecomesPowerOfTwo()
    {
        QFETCH(int, requested);
        QFETCH(int, expected);
        AnalyzerSettings settings;
        settings.windowSize = requested;
        QCOMPARE(settings.sanitized().windowSize, expected);
    }

    void bandCountIsClamped()
    {
        AnalyzerSettings settings;
        settings.bandCount = 0;
        QCOMPARE(settings.sanitized().bandCount, 1);
        settings.bandCount = 100000;
        QCOMPARE(settings.sanitized().bandCount, AnalyzerSettings::MaximumBandCount);
    }

    void frequencyRangeStaysValid()
    {
        AnalyzerSettings settings;
        settings.lowestFrequency = 500.0;
        settings.highestFrequency = 100.0;
        const AnalyzerSettings result = settings.sanitized();
        QVERIFY(result.highestFrequency > result.lowestFrequency);

        settings.lowestFrequency = -5.0;
        QVERIFY(settings.sanitized().lowestFrequency > 0.0);
    }

    void nonFiniteValuesFallBack()
    {
        const double nan = std::numeric_limits<double>::quiet_NaN();
        const double infinity = std::numeric_limits<double>::infinity();
        AnalyzerSettings settings;
        settings.lowestFrequency = nan;
        settings.highestFrequency = infinity;
        settings.floorDecibels = nan;
        settings.attack = nan;
        settings.release = -infinity;
        settings.gainRelease = nan;
        const AnalyzerSettings result = settings.sanitized();
        for (const double value : {result.lowestFrequency, result.highestFrequency, result.floorDecibels,
                                   result.attack, result.release, result.gainRelease})
            QVERIFY(std::isfinite(value));
        QVERIFY(result.floorDecibels < 0.0);
        QVERIFY(result.attack > 0.0);
        QVERIFY(result.release > 0.0);
    }

    void trebleCutoffIsNotBelowBass()
    {
        AnalyzerSettings settings;
        settings.bassCutoff = 3000.0;
        settings.trebleCutoff = 1000.0;
        const AnalyzerSettings result = settings.sanitized();
        QVERIFY(result.trebleCutoff >= result.bassCutoff);
    }
};

QTEST_GUILESS_MAIN(TestAnalyzerSettings)
#include "tst_analyzersettings.moc"
