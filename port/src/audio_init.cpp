#include "audio_init.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <vector>
#include <cstdint>
#include <cstring>

#include "audio/mixer.hpp"
#include "log/log.hpp"
#include "platform/audio.hpp"
#include "platform/clock.hpp"
#include "platform/settings.hpp"

namespace {

bool         g_tick_audio = false;
std::int64_t g_last_tick = 0;
double       g_fraction = 0.0;
double       g_span_fraction = 0.0;
double       g_tick_rate = 0.0;
std::int64_t g_span_start = 0;
std::int64_t g_span_frames = 0;

void RenderTicks() {
    const auto   tick = ClockTickCount();
    const double rate = ClockTickRate();
    if (rate != g_tick_rate || tick < g_last_tick) {
        g_span_start = tick < g_last_tick ? tick : g_last_tick;
        g_span_fraction = g_fraction;
        g_span_frames = 0;
        g_tick_rate = rate;
    }
    g_last_tick = tick;
    auto &mixer = audio::DefaultMixer();
    // Compute the cumulative budget before truncation, so fractional samples cannot lose a whole
    // sample through repeated addition. Keep the remainder when the tick rate changes.
    const double budget = g_span_fraction + static_cast<double>(tick - g_span_start) * mixer.Rate() / rate;
    const auto   total = static_cast<std::int64_t>(budget);
    auto         frames = total - g_span_frames;
    g_span_frames = total;
    g_fraction = budget - static_cast<double>(total);
    std::array<float, 2048> samples{};
    while (frames > 0) {
        const int count = static_cast<int>(std::min<std::int64_t>(frames, samples.size() / 2));
        mixer.Render(samples.data(), count);
        frames -= count;
    }
}

std::atomic<double> g_speed{1.0};

void RenderMixer(void *user, float *out, int frames) {
    // The device thread's first callback readies its log queue, so a later line from it never allocates.
    thread_local const bool log_ready = (LogThreadReady(), true);
    static_cast<void>(log_ready);
    // Mixer::Render takes the mixer's own lock, and every game-thread setter takes it too, so the
    // device thread needs no lock of its own here.
    auto     *mixer = static_cast<audio::Mixer *>(user);
    const double speed = g_speed.load(std::memory_order_relaxed);
    if (speed <= 1.0) {
        mixer->Render(out, frames);
        return;
    }
    // Game speed above 1x: the mixer advances speed times as far as the device plays, so voices,
    // sequences and streams keep pace with the faster logic clock. Each output frame averages the
    // mixed frames that fall in its span (a box filter against aliasing); the pitch rises with speed.
    // A fractional speed (1.5x) carries the remainder from one callback to the next.
    thread_local std::vector<float> scratch;
    thread_local double             carry = 0.0;
    const double                    want = frames * speed + carry;
    const int                       count = std::max(frames, static_cast<int>(want));
    carry = want - count;
    scratch.resize(static_cast<std::size_t>(count) * 2);
    mixer->Render(scratch.data(), count);
    const double step = static_cast<double>(count) / frames;
    for (int i = 0; i < frames; ++i) {
        const int begin = static_cast<int>(i * step);
        const int end = std::max(begin + 1, std::min(count, static_cast<int>((i + 1) * step)));
        float     left = 0.0f;
        float     right = 0.0f;
        for (int k = begin; k < end; ++k) {
            left += scratch[static_cast<std::size_t>(k) * 2];
            right += scratch[static_cast<std::size_t>(k) * 2 + 1];
        }
        const float scale = 1.0f / static_cast<float>(end - begin);
        out[i * 2] = left * scale;
        out[i * 2 + 1] = right * scale;
    }
}

// AudioOutputStart returns false for "off" and for a failed device alike, so "off" is recognised
// here before the platform layer is asked. The WAV capture outranks "off" there and must here too.
bool OutputDisabled() {
    if (const char *wav = SettingsEnv("AUDIO_WAV"); wav != nullptr && *wav != '\0') {
        return false;
    }
    const char *setting = SettingsEnv("AUDIO");
    return setting != nullptr && std::strcmp(setting, "off") == 0;
}

} // namespace

void AudioSetSpeed(double speed) {
    g_speed.store(std::max(1.0, speed), std::memory_order_relaxed);
}

double AudioSpeed() {
    return g_speed.load(std::memory_order_relaxed);
}

bool AudioUsesTickClock() {
    return g_tick_audio;
}

bool AudioInit(bool headless) {
    if (headless) {
        // Stream levels and completion are game inputs (voice animation and script waits).
        // Device callbacks run in real time, while headless VSyncs run as fast as possible.
        // A requested WAV capture already renders from VSyncs in the platform layer.
        const char *wav = SettingsEnv("AUDIO_WAV");
        if (wav == nullptr || *wav == '\0') {
            g_tick_audio = true;
            g_last_tick = ClockTickCount();
            g_fraction = 0.0;
            g_span_fraction = 0.0;
            g_tick_rate = ClockTickRate();
            g_span_start = g_last_tick;
            g_span_frames = 0;
            ClockAddPumpHook(RenderTicks);
            return true;
        }
    }
    if (OutputDisabled()) {
        return true;
    }
    audio::Mixer &mixer = audio::DefaultMixer();
    return AudioOutputStart(mixer.Rate(), RenderMixer, &mixer);
}

void AudioShutdown() {
    ClockRemovePumpHook(RenderTicks);
    g_tick_audio = false;
    g_fraction = 0.0;
    AudioOutputStop();
}
