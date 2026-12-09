# Changelog

All notable changes to this project are listed here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and versions follow
[Semantic Versioning](https://semver.org/). Before 1.0, minor versions may break the API.

## [Unreleased]

### Added

- `LevelMeter`: left and right loudness, peaks that hold and then fall, and a waveform of the
  latest audio.
- `AudioSpectrum` properties `leftLevel`, `rightLevel`, `leftPeak`, `rightPeak`, `waveform`
  and `waveformPoints`.
- `BeatDetector`: beats from spectral flux in the low frequencies, and tempo from 60 to
  200 BPM.
- `AudioSpectrum` signal `beat(strength)` and properties `bpm`, `tempoConfidence` and
  `beatSensitivity`.
- `Analyzer::addInterleaved()` to feed multichannel frames directly.
- The bars example now shows the waveform, the stereo meters, the tempo and a beat pulse.

### Changed

- **Breaking:** the `PipeWireCapture` callback now receives interleaved frames and the channel
  count, `(frames, channels, sampleRate)`, instead of a mono mix. Use
  `Analyzer::addInterleaved()` to get the old behavior.

## [0.1.0] - 2026-12-09

### Added

- First release: spectrum analyzer, PipeWire capture, the `AudioSpectrum` QML element, a bars
  example, install rules with a CMake package, and CI.

[Unreleased]: https://github.com/BrayanAbreu-p/pw-spectrum-for-Qt/compare/v0.1.0...HEAD
[0.1.0]: https://github.com/BrayanAbreu-p/pw-spectrum-for-Qt/releases/tag/v0.1.0
