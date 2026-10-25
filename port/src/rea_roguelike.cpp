#include "common.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cstdio>
#include <string>

#include "gamepad.hpp"
#include "gfx/gfx.hpp"
#include "log/log.hpp"
#include "mainloop.hpp"
#include "mglib_port.hpp"
#include "platform/overlay.hpp"
#include "rea_mod.hpp"
#include "rea_roguelike.hpp"

namespace {

struct ChoiceInfo {
    const char *name;
    int         max_level;
    int         percent_per_level;
};

constexpr ChoiceInfo kChoices[static_cast<int>(ReaChoice::Count)] = {
    {"Throw Speed",  17, 5}, // -5% delay between throws per level, capped at -85%
    {"Attack Range", 20, 5}, // +5% projectile travel per level, capped at +100%
    {"Attack Power", 20, 5}, // +5% damage to monsters per level, capped at +100%
    {"Stealth",      10, 5}, // 0.0.0.32: -5% monster aggro range per level, capped at -50%
    {"Stack Size",   24, 10}, // 0.0.0.34: +25 stack cap, then +10 per level, ceiling 250
};
constexpr int kChoiceCount = static_cast<int>(ReaChoice::Count);
constexpr int kToastFrames = 300;

int  levels[kChoiceCount] = {};
int  banked = 0; // 0.0.0.28: level-up points put off with "Decide later"
bool menu_open = false;
int  pending = 0;
int  cursor = 0;
int  toast_until = -1;
char toast[128] = {};
std::string open_reason;
int  pad_previous = 0;
int  swallowed = 0;
bool key_previous[SDL_SCANCODE_COUNT] = {};

// 0.0.0.32: game.rea_roguelike is the one switch for the menu, its triggers and every pick's effect.
bool Enabled() { return ReaMod(&Config::rea_roguelike); }

// Rows: the choices, then "Decide later" (row kChoiceCount).
constexpr int kRowCount = kChoiceCount + 1;

bool KeyPressed(const bool *keys, SDL_Scancode code) {
    return keys != nullptr && keys[code] && !key_previous[code];
}

std::string EffectText(int choice, int level) {
    char text[96];
    const int pct = level * kChoices[choice].percent_per_level;
    if (choice == static_cast<int>(ReaChoice::ThrowSpeed)) {
        std::snprintf(text, sizeof text, "-%d%% throw delay", pct);
    } else if (choice == static_cast<int>(ReaChoice::AttackRange)) {
        if (level >= kChoices[choice].max_level) {
            std::snprintf(text, sizeof text, "+%d%% projectile range, no distance falloff", pct);
        } else {
            std::snprintf(text, sizeof text, "+%d%% projectile range, falloff %d%% further", pct, level * 10);
        }
    } else if (choice == static_cast<int>(ReaChoice::StackSize)) {
        std::snprintf(text, sizeof text, "+%d item stack cap (max %d)", level <= 0 ? 0 : 25 + 10 * (level - 1), kReaStackCeiling);
    } else if (choice == static_cast<int>(ReaChoice::Stealth)) {
        std::snprintf(text, sizeof text, "-%d%% monster aggro range", pct);
    } else {
        std::snprintf(text, sizeof text, "+%d%% damage", pct);
    }
    return text;
}

void Open(const char *reason) {
    menu_open = true;
    cursor = 0;
    open_reason = reason;
    CT_LOG_INFO(Dungeon, "rea roguelike: menu opened ({})", reason);
}

void Close(const char *why) {
    menu_open = false;
    CT_LOG_INFO(Dungeon, "rea roguelike: menu closed ({})", why);
}

void DecideLater() {
    banked++;
    toast_until = mgPortFrameCount() + kToastFrames;
    std::snprintf(toast, sizeof toast, "Decided later: %d unspent point%s (F7 or L1+R1+Select)", banked, banked == 1 ? "" : "s");
    CT_LOG_INFO(Dungeon, "rea roguelike: decide later, {} banked", banked);
    Close("decide later");
}

void TryPick(int choice) {
    if (choice == kChoiceCount) {
        DecideLater();
        return;
    }
    const bool spending = open_reason == "unspent point";
    const char *text = ReaRoguelikePick(static_cast<ReaChoice>(choice));
    if (text[0] == '\0') {
        return; // maxed: stay open
    }
    if (spending && banked > 0) {
        banked--;
    }
    toast_until = mgPortFrameCount() + kToastFrames;
    Close("picked");
}

void DrawLine(const std::string &text, const gfx::LogicalMapping &mapping, int pixel, float lx, float ly) {
    const int x = static_cast<int>(mapping.offset_x + lx * mapping.scale_x);
    const int y = static_cast<int>(mapping.offset_y + ly * mapping.scale_y);
    OverlayDrawText(text, mapping, pixel, x, y);
}

} // namespace

const char *ReaRoguelikePick(ReaChoice choice) {
    const int c = static_cast<int>(choice);
    if (c < 0 || c >= kChoiceCount || levels[c] >= kChoices[c].max_level) {
        CT_LOG_INFO(Dungeon, "rea roguelike: pick refused, {} already at max", c >= 0 && c < kChoiceCount ? kChoices[c].name : "?");
        return "";
    }
    levels[c]++;
    std::snprintf(toast, sizeof toast, "%s Lv %d: %s%s", kChoices[c].name, levels[c], EffectText(c, levels[c]).c_str(),
                  levels[c] >= kChoices[c].max_level ? " (MAX)" : "");
    CT_LOG_INFO(Dungeon, "rea roguelike: PICK {} -> Lv {} ({})", kChoices[c].name, levels[c], toast);
    return toast;
}

void ReaRoguelikeResetForTest() {
    std::fill(std::begin(levels), std::end(levels), 0);
    banked = 0;
    menu_open = false;
    pending = 0;
    toast_until = -1;
}

int ReaRoguelikeBanked() { return banked; }

void ReaRoguelikeDecideLaterForTest() { DecideLater(); }

bool ReaRoguelikeSpendBankedForTest(ReaChoice choice) {
    if (banked <= 0) {
        return false;
    }
    open_reason = "unspent point";
    menu_open = true;
    const int before = banked;
    TryPick(static_cast<int>(choice));
    return banked == before - 1;
}

int ReaRoguelikeLevel(ReaChoice choice) { return levels[static_cast<int>(choice)]; }

float ReaRoguelikeThrowDelayScale() {
    if (!Enabled()) {
        return 1.0f;
    }
    return 1.0f - 0.05f * static_cast<float>(levels[static_cast<int>(ReaChoice::ThrowSpeed)]);
}

float ReaRoguelikeDamageScale() {
    if (!Enabled()) {
        return 1.0f;
    }
    return 1.0f + 0.05f * static_cast<float>(levels[static_cast<int>(ReaChoice::AttackPower)]);
}

float ReaRoguelikeRangeScale() {
    if (!Enabled()) {
        return 1.0f;
    }
    return 1.0f + 0.05f * static_cast<float>(levels[static_cast<int>(ReaChoice::AttackRange)]);
}

float ReaRoguelikeFalloffScale() {
    const int c = static_cast<int>(ReaChoice::AttackRange);
    if (!Enabled() || levels[c] <= 0) {
        return 1.0f;
    }
    if (levels[c] >= kChoices[c].max_level) {
        return kReaNoFalloffScale;
    }
    return 1.0f + 0.10f * static_cast<float>(levels[c]);
}

float ReaRoguelikeStealthScale() {
    if (!Enabled()) {
        return 1.0f;
    }
    return 1.0f - 0.05f * static_cast<float>(levels[static_cast<int>(ReaChoice::Stealth)]);
}

float ReaAggroRemap(float distance, float scale) {
    if (!(scale > 0.0f) || distance <= kReaAggroKeepDistance) {
        return distance;
    }
    return kReaAggroKeepDistance + (distance - kReaAggroKeepDistance) / scale;
}

int ReaRoguelikeStackBonus() {
    if (!Enabled()) {
        return 0;
    }
    const int level = levels[static_cast<int>(ReaChoice::StackSize)];
    return level <= 0 ? 0 : 25 + 10 * (level - 1);
}

int ReaStackCapFor(int base, int stack_level) {
    if (base <= 1) {
        return base; // single items stay single
    }
    const int bonus = stack_level <= 0 ? 0 : 25 + 10 * (stack_level - 1);
    return std::max(base, std::min(kReaStackCeiling, base + bonus));
}

int ReaStackCap(int base) {
    if (base <= 1) {
        return base;
    }
    if (Enabled()) {
        return ReaStackCapFor(base, levels[static_cast<int>(ReaChoice::StackSize)]);
    }
    if (ReaMod(&Config::rea_stack_255)) {
        return std::max(base, 255);
    }
    return base;
}

ReaRoguelikeState ReaRoguelikeExport() {
    ReaRoguelikeState state;
    std::copy(std::begin(levels), std::end(levels), state.levels);
    state.banked = banked;
    return state;
}

void ReaRoguelikeImport(const ReaRoguelikeState &state) {
    for (int i = 0; i < kChoiceCount; i++) {
        levels[i] = std::clamp(state.levels[i], 0, kChoices[i].max_level);
    }
    banked = std::clamp(state.banked, 0, 999);
    CT_LOG_INFO(Dungeon, "rea roguelike: levels loaded from save (stack {}, banked {})",
                levels[static_cast<int>(ReaChoice::StackSize)], banked);
}

bool ReaRoguelikeMenuOpen() { return menu_open; }

void ReaRoguelikeOnLevelUp(const char *source) {
    if (!Enabled()) {
        return;
    }
    pending++;
    CT_LOG_INFO(Dungeon, "rea roguelike: level-up ({}), {} menu(s) queued", source, pending);
}

bool paused_menu = false;

bool ReaRoguelikeWantsPause() {
    if (!Enabled() || menu_open || pending <= 0) {
        return false;
    }
    pending--;
    Open("level-up");
    paused_menu = true;
    return true;
}

bool ReaRoguelikePauseActive() { return paused_menu; }

void ReaRoguelikePauseDraw() {
    if (paused_menu) {
        ReaRoguelikeDraw();
    }
}

bool ReaRoguelikePausePad() {
    if (!paused_menu) {
        return false;
    }
    ReaRoguelikePad();
    if (!menu_open && pending > 0) {
        pending--;
        Open("level-up");
    }
    if (!menu_open) {
        paused_menu = false;
        return true;
    }
    return false;
}

void ReaRoguelikePad() {
    if (!Enabled()) {
        return;
    }
    const bool *keys = SDL_GetKeyboardState(nullptr);
    const int   raw = GamePad__2.pad[0].button;
    const int   pressed = raw & ~pad_previous;
    pad_previous = raw;

    const bool chord = (raw & PAD_L1) && (raw & PAD_R1) && (pressed & PAD_SELECT);
    if (!menu_open) {
        if (KeyPressed(keys, SDL_SCANCODE_F7) || chord) {
            Open(banked > 0 ? "unspent point" : (chord ? "debug L1+R1+Select" : "debug F7"));
            swallowed |= raw;
        } else if (pending > 0) {
            pending--;
            Open("level-up");
        }
    } else {
        if ((pressed & PAD_UP) || KeyPressed(keys, SDL_SCANCODE_UP)) {
            cursor = (cursor + kRowCount - 1) % kRowCount;
        }
        if ((pressed & PAD_DOWN) || KeyPressed(keys, SDL_SCANCODE_DOWN)) {
            cursor = (cursor + 1) % kRowCount;
        }
        int number = -1; // 1..4 pick a choice, 5 decides later
        for (int i = 0; i < kRowCount; i++) {
            if (KeyPressed(keys, static_cast<SDL_Scancode>(SDL_SCANCODE_1 + i))) {
                number = i;
            }
        }
        if (number >= 0) {
            cursor = number;
            TryPick(number);
        } else if ((pressed & PAD_CROSS) || KeyPressed(keys, SDL_SCANCODE_RETURN) ||
                   KeyPressed(keys, SDL_SCANCODE_KP_ENTER)) {
            TryPick(cursor);
        } else if ((open_reason.rfind("debug", 0) == 0 || open_reason == "unspent point") && KeyPressed(keys, SDL_SCANCODE_F7)) {
            Close("debug closed"); // a level-up choice cannot be dismissed; only the F7 debug menu closes
        }
        swallowed |= raw;
    }
    if (keys != nullptr) {
        std::copy(keys, keys + SDL_SCANCODE_COUNT, key_previous);
    }
    // Buttons the menu took stay away from the game until let go.
    swallowed &= raw;
    GamePad__2.pad[0].button &= ~swallowed;
}

void ReaRoguelikeDraw() {
    if (!Enabled()) {
        return;
    }
    const bool toast_on = toast_until >= 0 && mgPortFrameCount() < toast_until;
    if (!menu_open && !toast_on) {
        return;
    }
    const gfx::LogicalMapping mapping = gfx::GetUiMapping(gfx::kMainTarget);
    const int pixel = std::max(1, OverlayPixelSize(gfx::GetLogicalMapping(gfx::kMainTarget)));
    if (menu_open) {
        DrawLine("LEVEL UP - CHOOSE AN UPGRADE (" + open_reason + ")", mapping, pixel, 40.0f, 150.0f);
        for (int i = 0; i < kChoiceCount; i++) {
            const int  next = std::min(levels[i] + 1, kChoices[i].max_level);
            const bool maxed = levels[i] >= kChoices[i].max_level;
            char line[128];
            std::snprintf(line, sizeof line, "%s %d. %s Lv %d/%d: %s", i == cursor ? "-" : " ", i + 1, kChoices[i].name,
                          levels[i], kChoices[i].max_level,
                          maxed ? "MAX" : ("next " + EffectText(i, next)).c_str());
            DrawLine(line, mapping, pixel, 40.0f, 190.0f + 30.0f * static_cast<float>(i));
        }
        DrawLine(std::string(cursor == kChoiceCount ? "-" : " ") + " " + std::to_string(kChoiceCount + 1) + ". Decide later" +
                     (banked > 0 ? " (" + std::to_string(banked) + " unspent)" : std::string()),
                 mapping, pixel, 40.0f, 190.0f + 30.0f * static_cast<float>(kChoiceCount));
        DrawLine("UP/DOWN MOVE  CROSS/ENTER PICK", mapping, pixel, 40.0f, 190.0f + 30.0f * static_cast<float>(kRowCount) + 10.0f);
    }
    if (toast_on) {
        DrawLine(std::string("PICKED: ") + toast, mapping, pixel, 40.0f, 120.0f);
    }
}
