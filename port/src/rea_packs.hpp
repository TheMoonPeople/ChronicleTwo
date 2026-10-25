#pragma once

// REA mod (PC port) 0.0.0.23: texture override packs shipped beside the executable in rea_packs/, ported from
// the PS2 ISO mod 0.0.0.16 logo recolour (game.rea_logo_colors) and the staged Max outfit recolours
// (game.rea_max_outfit: 0 off, 1 purple/green, 2 blue/red, 3 black/white). ps2/src stays untouched.
#include <filesystem>
#include <utility>
#include <vector>

// 0.0.0.29: this start-up's {hat, boots} variant, each 0-2 (0 is the black max_outfit_C look).
std::pair<int, int> ReaHatShoeShuffle();
// Pack folder names for the current settings, lowest priority first (empty with game.rea_mod off).
std::vector<std::filesystem::path> ReaPackNames();
// Absolute pack directories under <executable dir>/rea_packs that exist for the current settings.
std::vector<std::filesystem::path> ReaPackDirectories();
