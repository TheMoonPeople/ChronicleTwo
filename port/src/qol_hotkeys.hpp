#pragma once

// Native PC conveniences driven by fixed keyboard hotkeys, polled once a logic tick from the host pump:
//   F11 or Alt+Enter  fullscreen / windowed (saved to config.json like PC SETTINGS)
//   F4                game speed 1x -> 2x -> 3x -> 1x (logic ticks and audio together; not saved)
//   T / misc1 pad button  turbo toggle: 1.5x on top of the F4 multiplier (game.turbo_key, game.turbo_pad_button)
//   F6                frame limiter on (60 FPS display cap, FIFO) / off (uncapped, mailbox); saved
//   F5                quick save (town, player in control): writes the autosave with the current spot
// F3 keeps toggling the FPS counter (a binding of its own).

// Polls the hotkeys. Game thread, outside a tick's recording.
void QolPollHotkeys();

// The current game speed multiplier (1, 2 or 3).
int QolSpeed();

// Sets the game speed: the logic clock runs at 60 * speed Hz and the audio output at speed times.
void QolSetSpeed(int speed);

// Turbo (1.5x) toggle; the effective speed is QolSpeed() * (turbo ? 1.5 : 1).
bool   QolTurbo();
void   QolSetTurbo(bool on);
double QolEffectiveSpeed();

// Consumes a pending quick-save request (set by F5).
bool QolTakeQuickSave();
