#pragma once

// False only when a device was requested and could not be opened. True when output runs, when a WAV
// capture is open, or when <prefix>_AUDIO=off.
// Headless runs advance the full mixer from logic ticks without a playback device.
bool AudioInit(bool headless = false);

// Prevents the stream-only fallback from advancing streams a second time.
bool AudioUsesTickClock();

void AudioShutdown();

// Records the game speed. Playback ignores it: audio stays on wall time at every game speed, so pitch
// and song tempo never change (REA rule; guarded by AudioSpeedPitch tests). AudioSpeed() is the playback
// rate and is always 1.
void   AudioSetSpeed(double speed);
double AudioSpeed();

// Renders frames exactly as the playback device callback does (tests).
void AudioRenderDevice(float *out, int frames);
