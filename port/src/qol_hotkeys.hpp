#pragma once

// Native PC conveniences driven by fixed keyboard hotkeys, polled once a logic tick from the host pump:
//   F11 or Alt+Enter  fullscreen / windowed (saved to config.json like PC SETTINGS)
// F3 keeps toggling the FPS counter (a binding of its own).

// Polls the hotkeys. Game thread, outside a tick's recording.
void QolPollHotkeys();
