#include "QmlAudioSpectrum.h"

#include <algorithm>

QmlAudioSpectrum::QmlAudioSpectrum(QObject *parent)
    : QObject(parent)
    , m_analyzer(m_settings)
{
    m_timer.setInterval(16);
    m_timer.setTimerType(Qt::PreciseTimer);
    connect(&m_timer, &QTimer::timeout, this, &QmlAudioSpectrum::tick);
    m_bands.fill(0.0, m_settings.bandCount);
    m_waveform.fill(0.0, m_meter.settings().waveformPoints);
}

QmlAudioSpectrum::~QmlAudioSpectrum()
{
    m_timer.stop();
    m_capture.reset();
}

bool QmlAudioSpectrum::active() const
{
    return m_active;
}

void QmlAudioSpectrum::setActive(bool active)
{
    if (m_active == active)
        return;
    m_active = active;
    if (m_completed) {
        if (active)
            startCapture();
        else
            stopCapture();
    }
    emit activeChanged();
}

bool QmlAudioSpectrum::running() const
{
    return m_running;
}

QString QmlAudioSpectrum::target() const
{
    return m_target;
}

void QmlAudioSpectrum::setTarget(const QString &target)
{
    if (m_target == target)
        return;
    m_target = target;
    restartIfRunning();
    emit targetChanged();
}

bool QmlAudioSpectrum::captureOutput() const
{
    return m_captureOutput;
}

void QmlAudioSpectrum::setCaptureOutput(bool captureOutput)
{
    if (m_captureOutput == captureOutput)
        return;
    m_captureOutput = captureOutput;
    restartIfRunning();
    emit captureOutputChanged();
}

int QmlAudioSpectrum::interval() const
{
    return m_timer.interval();
}

void QmlAudioSpectrum::setInterval(int interval)
{
    interval = std::max(1, interval);
    if (m_timer.interval() == interval)
        return;
    m_timer.setInterval(interval);
    emit intervalChanged();
}

int QmlAudioSpectrum::bandCount() const
{
    return m_analyzer.settings().bandCount;
}

void QmlAudioSpectrum::setBandCount(int bandCount)
{
    pwspectrum::AnalyzerSettings settings = m_settings;
    settings.bandCount = bandCount;
    applySettings(settings);
}

int QmlAudioSpectrum::windowSize() const
{
    return m_analyzer.settings().windowSize;
}

void QmlAudioSpectrum::setWindowSize(int windowSize)
{
    pwspectrum::AnalyzerSettings settings = m_settings;
    settings.windowSize = windowSize;
    applySettings(settings);
}

qreal QmlAudioSpectrum::lowestFrequency() const
{
    return m_analyzer.settings().lowestFrequency;
}

void QmlAudioSpectrum::setLowestFrequency(qreal frequency)
{
    pwspectrum::AnalyzerSettings settings = m_settings;
    settings.lowestFrequency = frequency;
    applySettings(settings);
}

qreal QmlAudioSpectrum::highestFrequency() const
{
    return m_analyzer.settings().highestFrequency;
}

void QmlAudioSpectrum::setHighestFrequency(qreal frequency)
{
    pwspectrum::AnalyzerSettings settings = m_settings;
    settings.highestFrequency = frequency;
    applySettings(settings);
}

qreal QmlAudioSpectrum::attack() const
{
    return m_analyzer.settings().attack;
}

void QmlAudioSpectrum::setAttack(qreal attack)
{
    pwspectrum::AnalyzerSettings settings = m_settings;
    settings.attack = attack;
    applySettings(settings);
}

qreal QmlAudioSpectrum::release() const
{
    return m_analyzer.settings().release;
}

void QmlAudioSpectrum::setRelease(qreal release)
{
    pwspectrum::AnalyzerSettings settings = m_settings;
    settings.release = release;
    applySettings(settings);
}

bool QmlAudioSpectrum::autoGain() const
{
    return m_settings.autoGain;
}

void QmlAudioSpectrum::setAutoGain(bool autoGain)
{
    pwspectrum::AnalyzerSettings settings = m_settings;
    settings.autoGain = autoGain;
    applySettings(settings);
}

qreal QmlAudioSpectrum::level() const
{
    return m_spectrum.level;
}

qreal QmlAudioSpectrum::bass() const
{
    return m_spectrum.bass;
}

qreal QmlAudioSpectrum::mid() const
{
    return m_spectrum.mid;
}

qreal QmlAudioSpectrum::treble() const
{
    return m_spectrum.treble;
}

QList<qreal> QmlAudioSpectrum::bands() const
{
    return m_bands;
}

int QmlAudioSpectrum::waveformPoints() const
{
    return m_meter.settings().waveformPoints;
}

void QmlAudioSpectrum::setWaveformPoints(int points)
{
    pwspectrum::MeterSettings settings = m_meter.settings();
    const int before = settings.waveformPoints;
    settings.waveformPoints = points;
    m_meter.setSettings(settings);
    resetSpectrum();
    if (m_meter.settings().waveformPoints != before)
        emit waveformPointsChanged();
}

qreal QmlAudioSpectrum::leftLevel() const
{
    return m_reading.left;
}

qreal QmlAudioSpectrum::rightLevel() const
{
    return m_reading.right;
}

qreal QmlAudioSpectrum::leftPeak() const
{
    return m_reading.leftPeak;
}

qreal QmlAudioSpectrum::rightPeak() const
{
    return m_reading.rightPeak;
}

QList<qreal> QmlAudioSpectrum::waveform() const
{
    return m_waveform;
}

qreal QmlAudioSpectrum::beatSensitivity() const
{
    return m_beats.settings().sensitivity;
}

void QmlAudioSpectrum::setBeatSensitivity(qreal sensitivity)
{
    pwspectrum::BeatSettings settings = m_beats.settings();
    const double before = settings.sensitivity;
    settings.sensitivity = sensitivity;
    m_beats.setSettings(settings);
    if (m_beats.settings().sensitivity != before)
        emit beatSensitivityChanged();
}

qreal QmlAudioSpectrum::bpm() const
{
    return m_bpm;
}

qreal QmlAudioSpectrum::tempoConfidence() const
{
    return m_tempoConfidence;
}

void QmlAudioSpectrum::classBegin()
{
    m_completed = false;
}

void QmlAudioSpectrum::componentComplete()
{
    m_completed = true;
    if (m_active)
        startCapture();
}

void QmlAudioSpectrum::applySettings(const pwspectrum::AnalyzerSettings &settings)
{
    const pwspectrum::AnalyzerSettings before = m_analyzer.settings();
    m_settings = settings;
    m_analyzer.setSettings(settings);
    const pwspectrum::AnalyzerSettings after = m_analyzer.settings();
    const bool changed = before.bandCount != after.bandCount || before.windowSize != after.windowSize
        || before.lowestFrequency != after.lowestFrequency || before.highestFrequency != after.highestFrequency
        || before.attack != after.attack || before.release != after.release || before.autoGain != after.autoGain;
    resetSpectrum();
    if (changed)
        emit settingsChanged();
}

void QmlAudioSpectrum::restartIfRunning()
{
    if (!m_capture)
        return;
    stopCapture();
    startCapture();
}

void QmlAudioSpectrum::startCapture()
{
    if (m_capture)
        return;

    pwspectrum::CaptureOptions options;
    options.target = m_target.toStdString();
    options.captureSink = m_captureOutput;
    m_capture = std::make_unique<pwspectrum::PipeWireCapture>(
        [this](std::span<const float> frames, std::uint32_t channels, std::uint32_t sampleRate) {
            m_analyzer.addInterleaved(frames, channels, sampleRate);
            m_meter.addInterleaved(frames, channels);
            m_beats.addInterleaved(frames, channels, sampleRate);
        },
        options);
    if (!m_capture->start()) {
        qWarning("PwSpectrum: could not connect to PipeWire.");
        m_capture.reset();
        updateRunning();
        return;
    }
    m_clock.start();
    m_timer.start();
    updateRunning();
}

void QmlAudioSpectrum::stopCapture()
{
    m_timer.stop();
    m_capture.reset();
    m_analyzer.clear();
    m_meter.clear();
    m_beats.clear();
    resetSpectrum();
    setTempo(0.0, 0.0);
    updateRunning();
}

void QmlAudioSpectrum::tick()
{
    updateRunning();
    if (!m_running)
        return;

    m_spectrum = m_analyzer.analyze();
    m_bands.resize(static_cast<qsizetype>(m_spectrum.bands.size()));
    std::copy(m_spectrum.bands.cbegin(), m_spectrum.bands.cend(), m_bands.begin());

    const double elapsedSeconds = static_cast<double>(m_clock.restart()) / 1000.0;
    m_reading = m_meter.read(elapsedSeconds);
    m_waveform.resize(static_cast<qsizetype>(m_reading.waveform.size()));
    std::copy(m_reading.waveform.cbegin(), m_reading.waveform.cend(), m_waveform.begin());
    emit spectrumChanged();

    const pwspectrum::BeatReading beats = m_beats.update();
    setTempo(beats.bpm, beats.confidence);
    for (const pwspectrum::BeatEvent &event : beats.beats)
        emit beat(event.strength);
}

void QmlAudioSpectrum::resetSpectrum()
{
    m_spectrum = {};
    m_bands.fill(0.0, m_analyzer.settings().bandCount);
    m_reading = {};
    m_waveform.fill(0.0, m_meter.settings().waveformPoints);
    emit spectrumChanged();
}

void QmlAudioSpectrum::setTempo(qreal bpm, qreal confidence)
{
    if (qFuzzyCompare(m_bpm + 1.0, bpm + 1.0) && qFuzzyCompare(m_tempoConfidence + 1.0, confidence + 1.0))
        return;
    m_bpm = bpm;
    m_tempoConfidence = confidence;
    emit tempoChanged();
}

void QmlAudioSpectrum::updateRunning()
{
    const bool running = m_capture && m_capture->running();
    if (m_running == running)
        return;
    m_running = running;
    emit runningChanged();
}
