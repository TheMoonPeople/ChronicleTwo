// REA rule (PORT_PLAN_REA.md): no game-speed multiplier may change audio pitch or song tempo.
// Renders a known tone through the playback device path at every speed (REA base 1.1x, turbo 1.5x
// stacked on it, F4 2x/3x) and checks that frequency and consumed duration match normal speed.
#include <gtest/gtest.h>

#include <cmath>
#include <cstdint>
#include <memory>
#include <vector>

#include "audio/mixer.hpp"
#include "audio/pcm.hpp"
#include "audio/stream.hpp"
#include "audio_init.hpp"
#include "ezbgm.hpp"
#include "platform/clock.hpp"
#include "movie_port.hpp"
#include "qol_hotkeys.hpp"
#include "sound_port.hpp"
#include "video/player.hpp"

#include <filesystem>

namespace {

constexpr double kToneHz = 500.0;

struct Measure {
    double  hz = 0.0;
    int64_t consumed = 0;
    float   peak = 0.0f;
};

audio::StreamChannel &Channel() { return EzBgmChannel(1); }

Measure RenderOneSecond(int speed, bool turbo, double direct = 0.0) {
    QolSetSpeed(speed);
    QolSetTurbo(turbo);
    if (direct > 0.0) {
        AudioSetSpeed(direct);
    }
    const int rate = audio::DefaultMixer().Rate();
    auto      track = std::make_shared<audio::PcmTrack>();
    track->rate = rate;
    track->samples.resize(static_cast<size_t>(rate) * 4 * 2);
    for (size_t i = 0; i < track->samples.size() / 2; ++i) {
        const auto v = static_cast<int16_t>(12000.0 * std::sin(2.0 * 3.14159265358979 * kToneHz * i / rate));
        track->samples[i * 2] = v;
        track->samples[i * 2 + 1] = v;
    }
    Channel().Open(track);
    Channel().SetLoop(false);
    Channel().Play();
    std::vector<float> out(static_cast<size_t>(rate) * 2);
    for (int done = 0; done < rate;) {
        const int n = std::min(441, rate - done);
        AudioRenderDevice(out.data() + static_cast<size_t>(done) * 2, n);
        done += n;
    }
    Measure m;
    m.consumed = Channel().Position();
    int crossings = 0;
    for (int i = 1; i < rate; ++i) {
        const float a = out[static_cast<size_t>(i - 1) * 2], b = out[static_cast<size_t>(i) * 2];
        crossings += (a < 0.0f) != (b < 0.0f);
        m.peak = std::max(m.peak, std::fabs(b));
    }
    m.hz = crossings / 2.0;
    Channel().Close();
    return m;
}

class AudioSpeedPitch : public testing::Test {
protected:
    void SetUp() override { previous_rate_ = ClockTickRate(); }
    void TearDown() override {
        QolSetTurbo(false);
        QolSetSpeed(1);
        AudioSetSpeed(1.0);
        ClockSetTickRate(previous_rate_);
    }
    double previous_rate_ = 60.0;
};

} // namespace

TEST_F(AudioSpeedPitch, EverySpeedKeepsPitchAndSongTempo) {
    const Measure reference = RenderOneSecond(1, false, 1.0);
    ASSERT_GT(reference.peak, 0.01f) << "the tone must reach the device path";
    ASSERT_NEAR(reference.hz, kToneHz, kToneHz * 0.01);
    const int rate = audio::DefaultMixer().Rate();
    ASSERT_NEAR(static_cast<double>(reference.consumed), rate, rate * 0.01);

    struct Case {
        const char *name;
        int         speed;
        bool        turbo;
        double      direct;
    };
    const Case cases[] = {
        {"base 1.1x", 1, false, 1.1},       {"base 1.1x (config)", 1, false, 0.0},
        {"turbo 1.5x on 1.1x", 1, true, 0.0}, {"F4 2x", 2, false, 0.0},
        {"F4 3x", 3, false, 0.0},           {"F4 2x + turbo", 2, true, 0.0},           {"F4 3x + turbo", 3, true, 0.0},
    };
    for (const Case &c : cases) {
        const Measure m = RenderOneSecond(c.speed, c.turbo, c.direct);
        SCOPED_TRACE(c.name);
        EXPECT_GE(QolEffectiveSpeed(), 1.0);
        EXPECT_DOUBLE_EQ(AudioSpeed(), 1.0) << "playback rate must stay 1 (effective game speed " << QolEffectiveSpeed() << ")";
        EXPECT_NEAR(m.hz, reference.hz, reference.hz * 0.005) << "pitch changed";
        EXPECT_NEAR(static_cast<double>(m.consumed), static_cast<double>(reference.consumed), rate * 0.002)
            << "song tempo changed";
        EXPECT_NEAR(m.peak, reference.peak, reference.peak * 0.05) << "level changed";
    }
}

// Movies: the device plays wall time and MoviePump times pictures from wall time while a device runs,
// so at every game speed the movie audio must end with its last picture (within one 25 fps picture)
// and never run ahead of it.
TEST_F(AudioSpeedPitch, MovieAudioAndPicturesStayInSyncAtEverySpeed) {
    const std::filesystem::path fixture = std::filesystem::path(__FILE__).parent_path() / "fixtures/movie.mp4";
    const int                   rate = audio::DefaultMixer().Rate();
    const int                   speeds[][2] = {{1, 0}, {1, 1}, {2, 0}, {3, 0}, {3, 1}};
    int64_t                     reference_end = -1;
    for (const auto &sp : speeds) {
        QolSetSpeed(sp[0]);
        QolSetTurbo(sp[1] != 0);
        SCOPED_TRACE(QolEffectiveSpeed());
        video::MoviePlayer player;
        ASSERT_TRUE(player.Open(fixture, true));
        auto &mixer = audio::DefaultMixer();
        mixer.SetStream(kMoviePortAudioPort, player.Audio());
        mixer.SetVolume(kMoviePortAudioPort, audio::kFullPortVolume);
        mixer.Play(kMoviePortAudioPort);
        const int64_t      length = player.Length();
        std::vector<float> out(480 * 2);
        int64_t            device = 0, last_sound = -1, video_end = -1;
        while (device < rate) {
            AudioRenderDevice(out.data(), 480);
            for (int i = 0; i < 480; ++i) {
                if (out[static_cast<size_t>(i) * 2] != 0.0f || out[static_cast<size_t>(i) * 2 + 1] != 0.0f) {
                    last_sound = device + i;
                }
            }
            device += 480;
            const int64_t elapsed = device * 90000 / rate; // MoviePump's wall-clock formula
            player.Advance(elapsed);
            if (video_end < 0 && elapsed >= length) {
                video_end = device;
            }
        }
        mixer.Stop(kMoviePortAudioPort);
        mixer.SetStream(kMoviePortAudioPort, nullptr);
        ASSERT_GE(video_end, 0);
        EXPECT_DOUBLE_EQ(AudioSpeed(), 1.0);
        if (last_sound < 0) {
            GTEST_SKIP() << "fixture soundtrack is silent";
        }
        const int64_t picture = rate / 25;
        EXPECT_NEAR(static_cast<double>(last_sound), static_cast<double>(video_end), static_cast<double>(picture))
            << "movie audio drifted from its pictures";
        if (reference_end < 0) {
            reference_end = last_sound;
        }
        EXPECT_NEAR(static_cast<double>(last_sound), static_cast<double>(reference_end), 480.0) << "movie audio tempo changed";
    }
}