#pragma once

#include "pwspectrum/Analyzer.h"
#include "pwspectrum/BeatDetector.h"
#include "pwspectrum/LevelMeter.h"
#include "pwspectrum/PipeWireCapture.h"

#include <QElapsedTimer>
#include <QList>
#include <QObject>
#include <QQmlParserStatus>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

#include <memory>

class QmlAudioSpectrum : public QObject, public QQmlParserStatus
{
    Q_OBJECT
    Q_INTERFACES(QQmlParserStatus)
    QML_NAMED_ELEMENT(AudioSpectrum)

    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged FINAL)
    Q_PROPERTY(bool running READ running NOTIFY runningChanged FINAL)
    Q_PROPERTY(QString target READ target WRITE setTarget NOTIFY targetChanged FINAL)
    Q_PROPERTY(bool captureOutput READ captureOutput WRITE setCaptureOutput NOTIFY captureOutputChanged FINAL)
    Q_PROPERTY(int interval READ interval WRITE setInterval NOTIFY intervalChanged FINAL)
    Q_PROPERTY(int bandCount READ bandCount WRITE setBandCount NOTIFY settingsChanged FINAL)
    Q_PROPERTY(int windowSize READ windowSize WRITE setWindowSize NOTIFY settingsChanged FINAL)
    Q_PROPERTY(qreal lowestFrequency READ lowestFrequency WRITE setLowestFrequency NOTIFY settingsChanged FINAL)
    Q_PROPERTY(qreal highestFrequency READ highestFrequency WRITE setHighestFrequency NOTIFY settingsChanged FINAL)
    Q_PROPERTY(qreal attack READ attack WRITE setAttack NOTIFY settingsChanged FINAL)
    Q_PROPERTY(qreal release READ release WRITE setRelease NOTIFY settingsChanged FINAL)
    Q_PROPERTY(bool autoGain READ autoGain WRITE setAutoGain NOTIFY settingsChanged FINAL)
    Q_PROPERTY(qreal level READ level NOTIFY spectrumChanged FINAL)
    Q_PROPERTY(qreal bass READ bass NOTIFY spectrumChanged FINAL)
    Q_PROPERTY(qreal mid READ mid NOTIFY spectrumChanged FINAL)
    Q_PROPERTY(qreal treble READ treble NOTIFY spectrumChanged FINAL)
    Q_PROPERTY(QList<qreal> bands READ bands NOTIFY spectrumChanged FINAL)
    Q_PROPERTY(int waveformPoints READ waveformPoints WRITE setWaveformPoints NOTIFY waveformPointsChanged FINAL)
    Q_PROPERTY(qreal leftLevel READ leftLevel NOTIFY spectrumChanged FINAL)
    Q_PROPERTY(qreal rightLevel READ rightLevel NOTIFY spectrumChanged FINAL)
    Q_PROPERTY(qreal leftPeak READ leftPeak NOTIFY spectrumChanged FINAL)
    Q_PROPERTY(qreal rightPeak READ rightPeak NOTIFY spectrumChanged FINAL)
    Q_PROPERTY(QList<qreal> waveform READ waveform NOTIFY spectrumChanged FINAL)
    Q_PROPERTY(qreal beatSensitivity READ beatSensitivity WRITE setBeatSensitivity NOTIFY beatSensitivityChanged FINAL)
    Q_PROPERTY(qreal bpm READ bpm NOTIFY tempoChanged FINAL)
    Q_PROPERTY(qreal tempoConfidence READ tempoConfidence NOTIFY tempoChanged FINAL)

public:
    explicit QmlAudioSpectrum(QObject *parent = nullptr);
    ~QmlAudioSpectrum() override;

    bool active() const;
    void setActive(bool active);
    bool running() const;

    QString target() const;
    void setTarget(const QString &target);
    bool captureOutput() const;
    void setCaptureOutput(bool captureOutput);
    int interval() const;
    void setInterval(int interval);

    int bandCount() const;
    void setBandCount(int bandCount);
    int windowSize() const;
    void setWindowSize(int windowSize);
    qreal lowestFrequency() const;
    void setLowestFrequency(qreal frequency);
    qreal highestFrequency() const;
    void setHighestFrequency(qreal frequency);
    qreal attack() const;
    void setAttack(qreal attack);
    qreal release() const;
    void setRelease(qreal release);
    bool autoGain() const;
    void setAutoGain(bool autoGain);

    qreal level() const;
    qreal bass() const;
    qreal mid() const;
    qreal treble() const;
    QList<qreal> bands() const;
    int waveformPoints() const;
    void setWaveformPoints(int points);
    qreal leftLevel() const;
    qreal rightLevel() const;
    qreal leftPeak() const;
    qreal rightPeak() const;
    QList<qreal> waveform() const;
    qreal beatSensitivity() const;
    void setBeatSensitivity(qreal sensitivity);
    qreal bpm() const;
    qreal tempoConfidence() const;

    void classBegin() override;
    void componentComplete() override;

signals:
    void activeChanged();
    void runningChanged();
    void targetChanged();
    void captureOutputChanged();
    void intervalChanged();
    void settingsChanged();
    void waveformPointsChanged();
    void spectrumChanged();
    void beatSensitivityChanged();
    void tempoChanged();
    void beat(qreal strength);

private:
    void applySettings(const pwspectrum::AnalyzerSettings &settings);
    void restartIfRunning();
    void startCapture();
    void stopCapture();
    void tick();
    void resetSpectrum();
    void updateRunning();
    void setTempo(qreal bpm, qreal confidence);

    bool m_active = false;
    bool m_completed = true;
    bool m_running = false;
    QString m_target;
    bool m_captureOutput = true;
    pwspectrum::AnalyzerSettings m_settings;
    pwspectrum::Analyzer m_analyzer;
    pwspectrum::LevelMeter m_meter;
    pwspectrum::BeatDetector m_beats;
    std::unique_ptr<pwspectrum::PipeWireCapture> m_capture;
    QTimer m_timer;
    QElapsedTimer m_clock;
    pwspectrum::Spectrum m_spectrum;
    QList<qreal> m_bands;
    pwspectrum::MeterReading m_reading;
    QList<qreal> m_waveform;
    qreal m_bpm = 0.0;
    qreal m_tempoConfidence = 0.0;
};
