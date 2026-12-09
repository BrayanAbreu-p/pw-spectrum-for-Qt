#pragma once

#include "pwspectrum/CaptureOptions.h"

#include <atomic>
#include <cstdint>
#include <functional>
#include <span>
#include <vector>

struct pw_thread_loop;
struct pw_stream;

namespace pwspectrum {

class PipeWireCapture
{
public:
    enum class State
    {
        Stopped,
        Connecting,
        Paused,
        Streaming,
        Failed,
    };

    using SampleCallback = std::function<void(std::span<const float> mono, std::uint32_t sampleRate)>;

    explicit PipeWireCapture(SampleCallback callback, CaptureOptions options = {});
    ~PipeWireCapture();

    PipeWireCapture(const PipeWireCapture &) = delete;
    PipeWireCapture &operator=(const PipeWireCapture &) = delete;

    bool start();
    void stop();
    bool running() const;
    State state() const;
    const CaptureOptions &options() const;

private:
    friend struct CaptureEvents;

    SampleCallback m_callback;
    CaptureOptions m_options;
    pw_thread_loop *m_loop = nullptr;
    pw_stream *m_stream = nullptr;
    std::atomic<State> m_state = State::Stopped;
    std::atomic<std::uint32_t> m_channels = 0;
    std::atomic<std::uint32_t> m_rate = 0;
    std::vector<float> m_mono;
};

}
