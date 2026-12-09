#include "pwspectrum/PipeWireCapture.h"

#include <pipewire/pipewire.h>
#include <spa/param/audio/format-utils.h>

#include <algorithm>
#include <mutex>

namespace pwspectrum {

namespace {

constexpr std::size_t ReservedFrames = 8192;

void initializePipeWire()
{
    static std::once_flag once;
    std::call_once(once, [] { pw_init(nullptr, nullptr); });
}

PipeWireCapture::State toState(pw_stream_state state)
{
    switch (state) {
    case PW_STREAM_STATE_ERROR:
        return PipeWireCapture::State::Failed;
    case PW_STREAM_STATE_UNCONNECTED:
        return PipeWireCapture::State::Stopped;
    case PW_STREAM_STATE_CONNECTING:
        return PipeWireCapture::State::Connecting;
    case PW_STREAM_STATE_PAUSED:
        return PipeWireCapture::State::Paused;
    case PW_STREAM_STATE_STREAMING:
        return PipeWireCapture::State::Streaming;
    }
    return PipeWireCapture::State::Failed;
}

}

struct CaptureEvents
{
    static void stateChanged(void *data, pw_stream_state, pw_stream_state state, const char *)
    {
        static_cast<PipeWireCapture *>(data)->m_state = toState(state);
    }

    static void paramChanged(void *data, std::uint32_t id, const spa_pod *param)
    {
        auto *capture = static_cast<PipeWireCapture *>(data);
        if (!param || id != SPA_PARAM_Format)
            return;

        spa_audio_info_raw info{};
        if (spa_format_audio_raw_parse(param, &info) < 0)
            return;
        capture->m_channels = std::max<std::uint32_t>(1, info.channels);
        capture->m_rate = info.rate > 0 ? info.rate : capture->m_options.preferredRate;
    }

    static void process(void *data)
    {
        auto *capture = static_cast<PipeWireCapture *>(data);
        pw_buffer *buffer = pw_stream_dequeue_buffer(capture->m_stream);
        if (!buffer)
            return;

        const spa_buffer *spaBuffer = buffer->buffer;
        if (spaBuffer->n_datas > 0) {
            const spa_data &chunk = spaBuffer->datas[0];
            if (chunk.data && chunk.chunk && chunk.chunk->offset < chunk.maxsize) {
                const std::uint32_t available = std::min(chunk.chunk->size, chunk.maxsize - chunk.chunk->offset);
                const std::uint32_t negotiatedChannels = capture->m_channels.load();
                const std::uint32_t channels = negotiatedChannels > 0 ? negotiatedChannels : capture->m_options.preferredChannels;
                const std::size_t frames = available / (sizeof(float) * channels);
                const auto *samples = static_cast<const float *>(SPA_PTROFF(chunk.data, chunk.chunk->offset, void));

                capture->m_mono.resize(frames);
                for (std::size_t frame = 0; frame < frames; ++frame) {
                    float sum = 0.0f;
                    for (std::uint32_t channel = 0; channel < channels; ++channel)
                        sum += samples[frame * channels + channel];
                    capture->m_mono[frame] = sum / static_cast<float>(channels);
                }
                const std::uint32_t negotiatedRate = capture->m_rate.load();
                const std::uint32_t rate = negotiatedRate > 0 ? negotiatedRate : capture->m_options.preferredRate;
                if (frames > 0)
                    capture->m_callback(std::span<const float>(capture->m_mono.data(), frames), rate);
            }
        }

        pw_stream_queue_buffer(capture->m_stream, buffer);
    }

    static const pw_stream_events &events()
    {
        static const pw_stream_events streamEvents = [] {
            pw_stream_events result{};
            result.version = PW_VERSION_STREAM_EVENTS;
            result.state_changed = &CaptureEvents::stateChanged;
            result.param_changed = &CaptureEvents::paramChanged;
            result.process = &CaptureEvents::process;
            return result;
        }();
        return streamEvents;
    }
};

PipeWireCapture::PipeWireCapture(SampleCallback callback, CaptureOptions options)
    : m_callback(std::move(callback))
    , m_options(std::move(options))
{
    m_options.preferredChannels = std::max<std::uint32_t>(1, m_options.preferredChannels);
    if (m_options.preferredRate == 0)
        m_options.preferredRate = 48000;
    m_mono.reserve(ReservedFrames);
}

PipeWireCapture::~PipeWireCapture()
{
    stop();
}

const CaptureOptions &PipeWireCapture::options() const
{
    return m_options;
}

PipeWireCapture::State PipeWireCapture::state() const
{
    return m_state;
}

bool PipeWireCapture::running() const
{
    const State current = m_state;
    return m_stream && current != State::Failed && current != State::Stopped;
}

bool PipeWireCapture::start()
{
    if (m_stream)
        return true;
    if (!m_callback)
        return false;

    initializePipeWire();
    m_loop = pw_thread_loop_new(m_options.nodeName.c_str(), nullptr);
    if (!m_loop) {
        m_state = State::Failed;
        return false;
    }

    pw_properties *properties = pw_properties_new(
        PW_KEY_MEDIA_TYPE, "Audio",
        PW_KEY_MEDIA_CATEGORY, "Capture",
        PW_KEY_MEDIA_ROLE, "Music",
        PW_KEY_NODE_NAME, m_options.nodeName.c_str(),
        PW_KEY_NODE_DESCRIPTION, m_options.nodeDescription.c_str(),
        PW_KEY_APP_NAME, m_options.applicationName.c_str(),
        nullptr);
    if (m_options.captureSink)
        pw_properties_set(properties, PW_KEY_STREAM_CAPTURE_SINK, "true");
    if (!m_options.target.empty())
        pw_properties_set(properties, PW_KEY_TARGET_OBJECT, m_options.target.c_str());

    m_channels = 0;
    m_rate = 0;
    m_state = State::Connecting;

    pw_thread_loop_lock(m_loop);
    m_stream = pw_stream_new_simple(pw_thread_loop_get_loop(m_loop), m_options.nodeName.c_str(), properties,
                                    &CaptureEvents::events(), this);
    if (!m_stream) {
        pw_thread_loop_unlock(m_loop);
        pw_thread_loop_destroy(m_loop);
        m_loop = nullptr;
        m_state = State::Failed;
        return false;
    }

    std::uint8_t buffer[1024];
    spa_pod_builder builder = SPA_POD_BUILDER_INIT(buffer, sizeof(buffer));
    spa_audio_info_raw info{};
    info.format = SPA_AUDIO_FORMAT_F32;
    info.rate = m_options.preferredRate;
    info.channels = m_options.preferredChannels;
    const spa_pod *params[1] = {spa_format_audio_raw_build(&builder, SPA_PARAM_EnumFormat, &info)};

    const int connected = pw_stream_connect(
        m_stream, PW_DIRECTION_INPUT, PW_ID_ANY,
        static_cast<pw_stream_flags>(PW_STREAM_FLAG_AUTOCONNECT | PW_STREAM_FLAG_MAP_BUFFERS | PW_STREAM_FLAG_RT_PROCESS),
        params, 1);
    pw_thread_loop_unlock(m_loop);

    if (connected < 0 || pw_thread_loop_start(m_loop) < 0) {
        stop();
        m_state = State::Failed;
        return false;
    }
    return true;
}

void PipeWireCapture::stop()
{
    if (m_loop)
        pw_thread_loop_stop(m_loop);
    if (m_stream) {
        pw_stream_destroy(m_stream);
        m_stream = nullptr;
    }
    if (m_loop) {
        pw_thread_loop_destroy(m_loop);
        m_loop = nullptr;
    }
    m_state = State::Stopped;
}

}
