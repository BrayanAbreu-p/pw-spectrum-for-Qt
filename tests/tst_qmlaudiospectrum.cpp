#include <QQmlComponent>
#include <QQmlEngine>
#include <QTest>

#include <memory>

class TestQmlAudioSpectrum : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<QObject> create(const QByteArray &body)
    {
        QQmlComponent component(&m_engine);
        component.setData("import PwSpectrum\nAudioSpectrum {\n" + body + "\n}\n", QUrl());
        std::unique_ptr<QObject> object(component.create());
        if (!object)
            qWarning().noquote() << component.errorString();
        return object;
    }

    QQmlEngine m_engine;

private slots:
    void initTestCase()
    {
        m_engine.addImportPath(QStringLiteral(PW_SPECTRUM_QML_DIR));
    }

    void defaults()
    {
        const auto spectrum = create({});
        QVERIFY(spectrum);
        QCOMPARE(spectrum->property("active").toBool(), false);
        QCOMPARE(spectrum->property("running").toBool(), false);
        QCOMPARE(spectrum->property("bandCount").toInt(), 16);
        QCOMPARE(spectrum->property("interval").toInt(), 16);
        QCOMPARE(spectrum->property("captureOutput").toBool(), true);
        QCOMPARE(spectrum->property("bands").value<QList<qreal>>().size(), 16);
        QCOMPARE(spectrum->property("level").toReal(), 0.0);
        QCOMPARE(spectrum->property("waveformPoints").toInt(), 256);
        QCOMPARE(spectrum->property("waveform").value<QList<qreal>>().size(), 256);
        QCOMPARE(spectrum->property("leftLevel").toReal(), 0.0);
        QCOMPARE(spectrum->property("rightPeak").toReal(), 0.0);
        QCOMPARE(spectrum->property("bpm").toReal(), 0.0);
        QCOMPARE(spectrum->property("tempoConfidence").toReal(), 0.0);
        QCOMPARE(spectrum->property("beatSensitivity").toReal(), 1.5);
    }

    void beatSignalIsAvailable()
    {
        const auto spectrum = create("property int beats: 0\nbeatSensitivity: 2.5\nonBeat: (strength) => beats++");
        QVERIFY(spectrum);
        QCOMPARE(spectrum->property("beatSensitivity").toReal(), 2.5);
        QCOMPARE(spectrum->property("beats").toInt(), 0);
    }

    void waveformPointsResizesWaveform()
    {
        const auto spectrum = create("waveformPoints: 64");
        QVERIFY(spectrum);
        QCOMPARE(spectrum->property("waveformPoints").toInt(), 64);
        QCOMPARE(spectrum->property("waveform").value<QList<qreal>>().size(), 64);
    }

    void bandCountResizesBands()
    {
        const auto spectrum = create("bandCount: 24");
        QVERIFY(spectrum);
        QCOMPARE(spectrum->property("bandCount").toInt(), 24);
        QCOMPARE(spectrum->property("bands").value<QList<qreal>>().size(), 24);
    }

    void invalidValuesAreSanitized()
    {
        const auto spectrum = create("bandCount: 0; windowSize: 1000; interval: -5");
        QVERIFY(spectrum);
        QCOMPARE(spectrum->property("bandCount").toInt(), 1);
        QCOMPARE(spectrum->property("windowSize").toInt(), 1024);
        QCOMPARE(spectrum->property("interval").toInt(), 1);
    }
};

QTEST_GUILESS_MAIN(TestQmlAudioSpectrum)
#include "tst_qmlaudiospectrum.moc"
