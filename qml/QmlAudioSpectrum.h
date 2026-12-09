#pragma once

#include "pwspectrum/Analyzer.h"
#include "pwspectrum/PipeWireCapture.h"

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

    void classBegin() override;
    void componentComplete() override;

signals:
    void activeChanged();
    void runningChanged();
    void targetChanged();
    void captureOutputChanged();
    void intervalChanged();
    void settingsChanged();
    void spectrumChanged();

private:
    void applySettings(const pwspectrum::AnalyzerSettings &settings);
    void restartIfRunning();
    void startCapture();
    void stopCapture();
    void tick();
    void resetSpectrum();
    void updateRunning();

    bool m_active = false;
    bool m_completed = true;
    bool m_running = false;
    QString m_target;
    bool m_captureOutput = true;
    pwspectrum::AnalyzerSettings m_settings;
    pwspectrum::Analyzer m_analyzer;
    std::unique_ptr<pwspectrum::PipeWireCapture> m_capture;
    QTimer m_timer;
    pwspectrum::Spectrum m_spectrum;
    QList<qreal> m_bands;
};
