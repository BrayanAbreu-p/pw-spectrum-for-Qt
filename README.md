# pw-spectrum for Qt

Real-time audio spectrum from [PipeWire](https://pipewire.org), ready to use from QML or C++.

Drop an `AudioSpectrum` into your QML scene, set `active: true`, and bind your visuals to
`bands`, `level`, `bass`, `mid`, `treble`, the stereo meters or the waveform, or react to
`onBeat`. Useful for music visualizers, animated wallpapers,
Plasma widgets, status bars and anything else that should move with the sound.

![Spectrum bars example](docs/bars.png)

## Features

- Listens to what your computer is playing (the default output) or to any PipeWire node you name.
- Logarithmic frequency bands, with an adjustable number of bands and frequency range.
- Automatic gain, so quiet music still fills the bars, with optional fixed scaling.
- Smooth attack and release, plus ready-made `bass`, `mid`, `treble` and overall `level` values.
- Left and right meters with peak hold, and a waveform of the latest audio ready to draw.
- Beat detection with a `beat` signal, and a tempo estimate in BPM.
- Small C++ core with no Qt dependency, and a QML module on top.
- Audio is processed in memory only: nothing is recorded or stored.

## Requirements

- Linux with PipeWire 0.3.64 or newer
- CMake 3.21 or newer and a C++20 compiler
- Qt 6.5 or newer (Qt Qml) for the QML module, plus Qt Quick and Qt Quick Shapes for the example

On Arch Linux:

```bash
sudo pacman -S --needed base-devel cmake qt6-base qt6-declarative pipewire
```

## Build and install

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j4
ctest --test-dir build
sudo cmake --install build
```

The QML module is installed to `lib/qt6/qml/PwSpectrum` under the install prefix. Change it with
`-DPW_SPECTRUM_QML_INSTALL_DIR=...`. Other options:

| Option | Default | Meaning |
| --- | --- | --- |
| `PW_SPECTRUM_BUILD_QML` | `ON` | Build the QML module |
| `PW_SPECTRUM_BUILD_EXAMPLES` | `ON` when top level | Build the examples |
| `PW_SPECTRUM_BUILD_TESTS` | `ON` when top level | Build the tests |

Run the example from the build directory:

```bash
./build/examples/bars/spectrum-bars
```

## Using it from QML

```qml
import QtQuick
import PwSpectrum

Item {
    AudioSpectrum {
        id: spectrum
        active: true
        bandCount: 32
        windowSize: 4096
    }

    Row {
        anchors.fill: parent
        Repeater {
            model: spectrum.bandCount
            Rectangle {
                required property int index
                anchors.bottom: parent.bottom
                width: parent.width / spectrum.bandCount
                height: spectrum.bands[index] * parent.height
                color: "deepskyblue"
            }
        }
    }
}
```

If the module is not installed in one of Qt's import paths, add its folder with
`QML_IMPORT_PATH` or `QQmlEngine::addImportPath()`.

### AudioSpectrum properties

| Property | Type | Default | Meaning |
| --- | --- | --- | --- |
| `active` | bool | `false` | Start or stop listening |
| `running` | bool, read-only | | `true` while connected to PipeWire |
| `target` | string | empty | PipeWire node to listen to; empty means the default output |
| `captureOutput` | bool | `true` | Listen to an output (what is playing) instead of an input such as a microphone |
| `interval` | int | `16` | Milliseconds between updates |
| `bandCount` | int | `16` | Number of bands (1 to 256) |
| `windowSize` | int | `1024` | FFT size, rounded up to a power of two (64 to 16384) |
| `lowestFrequency` | real | `30` | Lower edge of the first band, in Hz |
| `highestFrequency` | real | `16000` | Upper edge of the last band, in Hz |
| `attack` | real | `0.6` | How fast values rise (0.01 to 1) |
| `release` | real | `0.15` | How fast values fall (0.01 to 1) |
| `autoGain` | bool | `true` | Scale bands to the loudest recent value |
| `bands` | list&lt;real&gt;, read-only | | One value per band, from 0 to 1 |
| `level` | real, read-only | | Overall loudness, from 0 to 1 |
| `bass`, `mid`, `treble` | real, read-only | | Loudest band below 160 Hz, between, and above 2 kHz |
| `leftLevel`, `rightLevel` | real, read-only | | Loudness of each channel, from 0 to 1 (mono feeds both) |
| `leftPeak`, `rightPeak` | real, read-only | | Recent peak of each channel; holds for a second, then falls |
| `waveformPoints` | int | `256` | Number of points in `waveform` (2 to 2048) |
| `waveform` | list&lt;real&gt;, read-only | | The last ~40 ms of audio, from -1 to 1, mixed to mono |
| `beatSensitivity` | real | `1.5` | How far above the recent average a hit must be to count as a beat; lower finds more beats |
| `bpm` | real, read-only | | Estimated tempo between 60 and 200 BPM, or 0 while unknown |
| `tempoConfidence` | real, read-only | | How regular the rhythm is, from 0 to 1 |

| Signal | Meaning |
| --- | --- |
| `spectrumChanged()` | New values are ready, once per `interval` |
| `beat(real strength)` | A beat was heard; `strength` goes from 0 to 1 |
| `tempoChanged()` | `bpm` or `tempoConfidence` changed |

Spectrum, meter and waveform values update together.

```qml
AudioSpectrum {
    active: true
    onBeat: (strength) => logo.scale = 1 + 0.2 * strength
}
```

Beats come from sudden rises in the low frequencies, so kicks and bass hits count the most.
The tempo needs a few seconds of steady rhythm before it appears. When half and double the
tempo fit equally well, the faster one wins, so a drum and bass track reads as 174 rather than 87.

With many bands, use a bigger `windowSize`: low bands are narrow, and a small FFT cannot tell
them apart. 1024 works well for 16 bands and 4096 for 32 or more.

## Using it from C++

The core library has no Qt dependency. Link it with CMake:

```cmake
find_package(PwSpectrum 0.1 REQUIRED)
target_link_libraries(my_app PRIVATE PwSpectrum::PwSpectrum)
```

```cpp
#include <pwspectrum/Analyzer.h>
#include <pwspectrum/PipeWireCapture.h>

#include <pwspectrum/BeatDetector.h>
#include <pwspectrum/LevelMeter.h>

pwspectrum::Analyzer analyzer;
pwspectrum::LevelMeter meter;
pwspectrum::BeatDetector beats;
pwspectrum::PipeWireCapture capture(
    [&](std::span<const float> frames, std::uint32_t channels, std::uint32_t sampleRate) {
        analyzer.addInterleaved(frames, channels, sampleRate);
        meter.addInterleaved(frames, channels);
        beats.addInterleaved(frames, channels, sampleRate);
    });
capture.start();

pwspectrum::Spectrum spectrum = analyzer.analyze();
pwspectrum::MeterReading levels = meter.read(secondsSinceLastRead);
pwspectrum::BeatReading rhythm = beats.update();
```

The capture callback receives interleaved float frames exactly as PipeWire delivers them, and
runs on PipeWire's real-time thread. The `add...()` methods and `Analyzer::setSampleRate()` are
safe to call from there. Call `analyze()`, `read()`, `update()`, `setSettings()` and `clear()` from a single
thread of your own, for example a timer on the GUI thread.

## How it works

PipeWire delivers 32-bit float audio. For the spectrum it is mixed down to mono and stored in a
ring buffer. The level meter keeps the left and right channels apart and measures RMS loudness
and peaks in decibels. The beat detector measures how much the low frequencies rise from one
short window to the next (spectral flux), marks a beat when that rise stands out from the last
second and a half, and estimates the tempo from how those rises repeat over the last six seconds
(autocorrelation).
Each update applies a Hann window and an FFT, groups the bins into logarithmic bands,
converts each band to decibels with a gentle tilt toward high frequencies, scales to 0 to 1
and smooths the result over time.

## License

MIT. See [LICENSE](LICENSE).

Qt is a registered trademark of The Qt Company Ltd. and its subsidiaries. This project is not
affiliated with or endorsed by The Qt Company or the PipeWire project.
