#include "common.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>

#include <SDL3/SDL.h>

#include "gamepad.hpp"
#include "mainloop.hpp"
#include "menu_mouse.hpp"
#include "menucommon.hpp"
#include "menudraw.hpp"
#include "menumain.hpp"
#include "menuop.hpp"
#include "menusys.hpp"
#include "options/rows.hpp"
#include "options/screen.hpp"
#include "rea_unstuck.hpp"
#include "platform/display.hpp"
#include "platform/input.hpp"
#include "platform/input_script.hpp"
#include "platform/mouse.hpp"
#include "platform/window.hpp"
#include "snd_mngr.hpp"

extern CMenuOption *PortMenuOption asm("MenuOption_Current");

namespace options {

State g_screen;
bool  g_entry_focus = false;
bool  g_unstuck_focus = false;
bool  g_unstuck_fire = false;

namespace {

// PageUp/PageDown edges this frame: -1, 0 or 1 (read once per frame, cached by frame counter).
int KeyPage() {
    static bool up_was = false, down_was = false;
    static int  cached = 0;
    static unsigned long long last = ~0ull;
    const unsigned long long now = SDL_GetTicksNS() / 1000000ull;
    if (now == last) {
        return cached;
    }
    last = now;
    const bool *keys = SDL_GetKeyboardState(nullptr);
    const bool up = keys && keys[SDL_SCANCODE_PAGEUP];
    const bool down = keys && keys[SDL_SCANCODE_PAGEDOWN];
    cached = (down && !down_was ? 1 : 0) - (up && !up_was ? 1 : 0);
    up_was = up;
    down_was = down;
    return cached;
}

// MenuMouseSample button bits.
constexpr std::uint32_t kMouseLeft = 1;
constexpr std::uint32_t kMouseRight = 2;

Repeat        g_repeat;
bool          g_tracking = false;
bool          g_pointing = false;
float         g_pointer_x = 0;
float         g_pointer_y = 0;
std::uint32_t g_buttons = 0;
std::string   g_wait_source;
bool          g_drain = false;
// Frames a controller capture has waited; a pad has no Escape, so waiting cancels it.
int g_capture_frames = 0;

constexpr int kPadCaptureFrames = 5 * 60;

bool Inside(float x, float y, float left, float top, float right, float bottom) {
    return x >= left && x < right && y >= top && y < bottom;
}

const Row &CurrentRow() { return Pages()[g_screen.page].rows[g_screen.row[g_screen.page]]; }

void Save(const Config &config) {
    g_screen.save_failed = !DisplayApply([&] { return ConfigChange(config); });
}

void Change(int direction) {
    Config config = ConfigGet();
    if (StepRow(CurrentRow(), config, direction)) {
        Save(config);
        MenuSePlay(SYSTEM_SE_CURSOR);
    }
}

// 0.0.0.29: Left/Right move the focus between a row's choice buttons; confirm or a click picks one.
void MoveChoice(int direction) {
    const int count = ChoiceCount(CurrentRow());
    const int next = std::clamp(FocusedChoice(g_screen) + direction, 0, count - 1);
    if (next != FocusedChoice(g_screen)) {
        g_screen.choice = next;
        MenuSePlay(SYSTEM_SE_CURSOR);
    }
}

void Choose(int index) {
    Config config = ConfigGet();
    g_screen.choice = index;
    if (ChooseRow(CurrentRow(), config, index)) {
        Save(config);
    }
    MenuSePlay(SYSTEM_SE_DECIDE);
}

// The raw pointer in retail menu coordinates (the scrollbar is retail's own, unscaled).
bool OnTrack(float x, float y) {
    const auto t = ScrollTrack();
    return x >= t.x - 6 && x < t.x + t.w + 6 && y >= t.y - 4 && y < t.y + t.h + 4;
}

void Drag(float y) {
    const auto t = ScrollTrack();
    ScrollTo(g_screen, ScrollFromTrack(y, t.y, t.h, static_cast<int>(Pages()[g_screen.page].rows.size())));
}

// Right stick up/down scrolls the list, faster the further it is pushed.
void StickScroll() {
    static float carry = 0;
    const float  ry = GamePad__2.GetRYf();
    if (std::fabs(ry) < 0.35f) {
        carry = 0;
        return;
    }
    carry += ry * 0.25f;
    while (std::fabs(carry) >= 1.0f) {
        const int step = carry > 0 ? 1 : -1;
        carry -= static_cast<float>(step);
        ScrollTo(g_screen, g_screen.first[g_screen.page] + step);
    }
}

void BeginBinding() {
    g_screen.binding = g_screen.row[g_screen.page];
    g_capture_frames = 0;
    InputBeginBindCapture();
    MenuSePlay(SYSTEM_SE_DECIDE);
}

void Close() {
    g_screen.open = false;
    g_screen.binding = -1;
    g_wait_source.clear();
    // Swallow the closing click or held key so it cannot change a retail option underneath.
    g_drain = true;
    MenuSePlay(SYSTEM_SE_CANCEL);
}

void Open() {
    g_screen = {};
    g_screen.open = true;
    g_screen.save_failed = !ConfigSaved();
    ListResolutions();
    g_wait_source.clear();
    g_drain = true;
    MenuSePlay(SYSTEM_SE_DECIDE);
}

void Activate(const Hit &hit) {
    switch (hit.kind) {
        case HitKind::Entry:
            Open();
            break;
        case HitKind::Tab:
            SelectPage(g_screen, hit.index);
            break;
        case HitKind::Previous:
            SelectPage(g_screen, g_screen.page - 1);
            break;
        case HitKind::Next:
            SelectPage(g_screen, g_screen.page + 1);
            break;
        case HitKind::Choice:
            g_screen.row[g_screen.page] = hit.index;
            Choose(hit.direction);
            break;
        case HitKind::Row:
            g_screen.row[g_screen.page] = hit.index;
            if (!CurrentRow().action.empty()) {
                BeginBinding();
            } else {
                Change(hit.direction);
            }
            break;
        case HitKind::Back:
            Close();
            break;
        case HitKind::ResetBinding: {
            Config config = ConfigGet();
            if (CurrentRow().pad) {
                ResetPadBinding(config, CurrentRow().action);
            } else {
                ResetBinding(config, CurrentRow().action);
            }
            Save(config);
            break;
        }
        default:
            break;
    }
}

InputMenuMouse Pointer() {
    const auto &sample = MenuMouseTake();
    g_pointer_x = sample.x;
    g_pointer_y = sample.y;
    g_pointing = sample.pointing;
    // This page handles its own clicks; they must not also reach the retail Options screen as pad edges.
    MenuMouseSetButtons(0);
    return {.dx = sample.pointing && sample.moved ? 1.0f : 0.0f, .dy = 0, .wheel = sample.wheel, .buttons = sample.held};
}

void Track(bool on) {
    if (on == g_tracking) {
        return;
    }
    g_tracking = on;
    g_buttons = MenuMouseTake().held;
    g_repeat.Reset(GamePad__2.GetPadOn());
    g_drain = false;
    g_wait_source.clear();
    g_screen = {};
    g_entry_focus = false;
    g_unstuck_focus = false;
    g_unstuck_fire = false;
    g_pointing = false;
    const auto &sample = MenuMouseTake();
    g_pointer_x = sample.x;
    g_pointer_y = sample.y;
}

} // namespace

bool Capturing() { return g_screen.binding >= 0 || !g_wait_source.empty(); }

bool Run() {
    auto       mouse = Pointer();
    const auto pressed_mouse = MenuMouseTake().clicked & ~g_buttons;
    g_buttons = mouse.buttons;
    const auto held = static_cast<std::uint16_t>(GamePad__2.GetPadOn());
    const auto pressed = g_repeat.Step(held);
    if (auto saved = DisplayTakePumpSave()) {
        g_screen.save_failed = !*saved;
    }
    if (g_drain) {
        if (held == 0 && mouse.buttons == 0 && (g_wait_source.empty() || !InputBindSourceHeld(g_wait_source))) {
            g_drain = false;
            g_wait_source.clear();
            g_repeat.Reset();
        }
        return true;
    }
    const int cancel = LanguageCode > 0 ? PAD_CIRCLE : PAD_CROSS;
    const int confirm = LanguageCode > 0 ? PAD_CROSS : PAD_CIRCLE;
    if (pressed_mouse & kMouseRight) {
        if (g_screen.binding >= 0) {
            g_screen.binding = -1;
            g_drain = true;
        } else if (g_screen.open) {
            Close();
        } else {
            MenuMousePress(cancel);
        }
        return g_screen.open || g_drain;
    }
    if (g_screen.binding >= 0) {
        const auto point = PointerPosition();
        if ((pressed_mouse & kMouseLeft) && HitTest(g_screen, point.x, point.y).kind == HitKind::Back) {
            g_screen.binding = -1;
            g_drain = true;
            return true;
        }
        if (CurrentRow().pad) {
            // Every button is the binding's, Circle and Cross too: Escape, a right click, Back or a wait cancels.
            const std::string button = InputTakeBindPadButton();
            const std::string key = InputTakeBindKey(false);
            if (!button.empty()) {
                Config config = ConfigGet();
                if (SetPadBinding(config, CurrentRow().action, button)) {
                    Save(config);
                }
                g_screen.binding = -1;
                g_wait_source = "Gamepad:" + button;
                g_drain = true;
            } else if (key == "Escape" || ++g_capture_frames >= kPadCaptureFrames) {
                g_screen.binding = -1;
                g_drain = true;
            }
            return true;
        }
        const std::string key = InputTakeBindKey(false);
        if (!key.empty()) {
            Config config = ConfigGet();
            if (SetBinding(config, CurrentRow().action, key)) {
                Save(config);
            }
            g_screen.binding = -1;
            g_wait_source = key;
            g_drain = true;
        } else if (pressed & cancel) {
            g_screen.binding = -1;
            g_drain = true;
        }
        return true;
    }
    if (!g_screen.open) {
        if (pressed & PAD_SELECT) {
            Open();
            return true;
        }
        // 0.0.0.29: PC SETTINGS is a row above retail's first option. Up from the first row moves the
        // retail cursor onto it; Down hands it back; confirm opens the page; cancel still leaves Options.
        if (g_unstuck_focus) {
            if (pressed & cancel) {
                g_unstuck_focus = false;
                if (PortMenuOption) PortMenuOption->cursor_jump = true;
                return false;
            }
            if (pressed & confirm) {
                g_unstuck_fire = true;
                MenuSePlay(SYSTEM_SE_CURSOR);
                return true;
            }
            if (pressed & PAD_RIGHT) {
                g_unstuck_focus = false;
                g_entry_focus = true;
                MenuSePlay(SYSTEM_SE_CURSOR);
            } else if (pressed & PAD_DOWN) {
                g_unstuck_focus = false;
                if (PortMenuOption) PortMenuOption->cursor_jump = true;
                MenuSePlay(SYSTEM_SE_CURSOR);
            }
            if (!(pressed_mouse & kMouseLeft)) {
                return true;
            }
        } else if (g_entry_focus) {
            if (pressed & PAD_LEFT) {
                g_entry_focus = false;
                g_unstuck_focus = true;
                MenuSePlay(SYSTEM_SE_CURSOR);
                return true;
            }
            if (pressed & cancel) {
                g_entry_focus = false;
                if (PortMenuOption) PortMenuOption->cursor_jump = true;
                return false;
            }
            if (pressed & confirm) {
                Open();
                return true;
            }
            if (pressed & PAD_DOWN) {
                g_entry_focus = false;
                if (PortMenuOption) PortMenuOption->cursor_jump = true;
                MenuSePlay(SYSTEM_SE_CURSOR);
            }
            if (!(pressed_mouse & kMouseLeft)) {
                return true;
            }
        } else if ((pressed & PAD_UP) && PortMenuOption && PortMenuOption->select == 0 &&
                   PortMenuOption->top == 0) {
            g_entry_focus = true;
            MenuSePlay(SYSTEM_SE_CURSOR);
            return true;
        }
    } else if (pressed != 0 || KeyPage() != 0) {
        g_pointing = false;
        if (pressed & cancel) {
            Close();
            return true;
        }
        // 0.0.0.28: LT/L2 and PageUp jump a page up, RT/R2 and PageDown a page down; LB/RB keep the tabs.
        const int page = PageDirection(pressed, KeyPage());
        if (page != 0) {
            MoveRow(g_screen, page > 0 ? kVisibleRows : -kVisibleRows);
        } else if (pressed & PAD_L1) {
            SelectPage(g_screen, g_screen.page - 1);
        } else if (pressed & PAD_R1) {
            SelectPage(g_screen, g_screen.page + 1);
        } else if (pressed & PAD_UP) {
            MoveRow(g_screen, -1);
        } else if (pressed & PAD_DOWN) {
            MoveRow(g_screen, 1);
        } else if (pressed & PAD_LEFT) {
            ChoiceCount(CurrentRow()) > 0 ? MoveChoice(-1) : Change(-1);
        } else if (pressed & PAD_RIGHT) {
            ChoiceCount(CurrentRow()) > 0 ? MoveChoice(1) : Change(1);
        } else if (pressed & confirm) {
            if (!CurrentRow().action.empty()) {
                BeginBinding();
            } else if (ChoiceCount(CurrentRow()) > 0) {
                Choose(FocusedChoice(g_screen));
            } else {
                Change(1);
            }
        } else if ((pressed & PAD_SQUARE) && !CurrentRow().action.empty()) {
            Activate({.kind = HitKind::ResetBinding});
        }
    }
    if (g_screen.open) {
        StickScroll();
        // 0.0.0.29: the retail slider drags; a click on its track jumps there.
        if (!(mouse.buttons & kMouseLeft)) {
            g_screen.dragging = false;
        } else if (g_screen.dragging) {
            Drag(g_pointer_y);
        }
        if ((pressed_mouse & kMouseLeft) && g_pointing && OnTrack(g_pointer_x, g_pointer_y)) {
            g_screen.dragging = true;
            Drag(g_pointer_y);
            return true;
        }
        if (g_screen.dragging) {
            return true;
        }
    }
    const auto point = PointerPosition();
    const Hit  hit = HitTest(g_screen, point.x, point.y);
    NavigatePointer(g_screen, point, mouse.dx != 0 || mouse.dy != 0, mouse.wheel);
    if (!g_screen.open && (mouse.dx != 0 || mouse.dy != 0)) {
        // 0.0.0.35a: hover and pad focus share one state, so the mouse shows the same retail waku.
        const bool on_entry = hit.kind == HitKind::Entry;
        if (on_entry && !g_entry_focus) {
            g_entry_focus = true;
            MenuSePlay(SYSTEM_SE_CURSOR);
        } else if (!on_entry && g_entry_focus) {
            g_entry_focus = false;
            if (PortMenuOption) PortMenuOption->cursor_jump = true;
        }
    }
    if (pressed_mouse & kMouseLeft) {
        if (!g_screen.open && point.x >= kUnstuckX && point.x < kUnstuckX + kUnstuckW && point.y >= kUnstuckY &&
            point.y < kUnstuckY + kUnstuckH) {
            g_unstuck_fire = true;
            MenuSePlay(SYSTEM_SE_CURSOR);
            return true;
        }
        if (hit.kind == HitKind::Entry) {
            g_entry_focus = false;
        }
        Activate(hit);
        if (g_screen.open) {
            return true;
        }
        if (!g_drain && PortMenuOption && MenuPosData &&
            MenuMouseOption(*PortMenuOption, MenuPosData->GetFormInfo(const_cast<char *>("Op_Switch")),
                            MenuPosData->GetFormInfo(const_cast<char *>("clip0")))) {
            MenuMousePress(confirm);
        }
    }
    return g_screen.open || g_drain;
}

Point PointerPosition() { return CurrentView(g_screen).ToPage({.x = g_pointer_x, .y = g_pointer_y}); }

bool Pointing() { return g_tracking && g_pointing; }

Point PointerToUi(float x, float y, int w, int h, const gfx::LogicalMapping &mapping) {
    if (w <= 0 || h <= 0 || mapping.scale_x <= 0 || mapping.scale_y <= 0) {
        return {.x = -1, .y = -1};
    }
    return {.x = (x * mapping.pixel_width / w - mapping.offset_x) / mapping.scale_x,
            .y = (y * mapping.pixel_height / h - mapping.offset_y) / mapping.scale_y};
}

Point View::ToUi(Point page) const {
    return {.x = centre_x + (page.x - centre_x) * scale, .y = centre_y + (page.y - centre_y) * scale};
}

Point View::ToPage(Point ui) const {
    return {.x = centre_x + (ui.x - centre_x) / scale, .y = centre_y + (ui.y - centre_y) / scale};
}

View FitView(const gfx::LogicalRect &bounds, const gfx::LogicalRect &visible, const gfx::LogicalRect &frame,
             float ui_scale) {
    View view{.centre_x = frame.x + frame.w / 2, .centre_y = frame.y + frame.h / 2, .scale = 1};
    if (!(ui_scale > 0) || frame.w <= 0 || frame.h <= 0) {
        return view;
    }
    // Each edge of bounds may sit as far from the centre as the visible edge on the same side.
    float      fit = ui_scale;
    const auto limit = [&](float centre, float edge, float low, float high) {
        const float room = edge > centre ? high - centre : centre - low;
        if (edge != centre) {
            fit = std::min(fit, std::max(0.0f, room / std::fabs(edge - centre)));
        }
    };
    limit(view.centre_x, bounds.x, visible.x, visible.x + visible.w);
    limit(view.centre_x, bounds.x + bounds.w, visible.x, visible.x + visible.w);
    limit(view.centre_y, bounds.y, visible.y, visible.y + visible.h);
    limit(view.centre_y, bounds.y + bounds.h, visible.y, visible.y + visible.h);
    if (fit > 0) {
        view.scale = fit / ui_scale;
    }
    return view;
}

View CurrentView(const State &state) {
    return FitView(state.open ? kPageBounds : kEntryBounds, gfx::VisibleLogicalRect(gfx::kMainTarget),
                   gfx::LogicalFrame(), gfx::CurrentFrameLayout().ui_scale);
}

Hit HitTest(const State &state, float x, float y) {
    if (state.binding >= 0) {
        return Inside(x, y, kLeft, 343, kLeft + 105, 370) ? Hit{.kind = HitKind::Back} : Hit{};
    }
    if (!state.open) {
        return Inside(x, y, 284, 51, 444, 76) ? Hit{.kind = HitKind::Entry} : Hit{};
    }
    for (int page = 0; page < kPages; ++page) {
        if (Inside(x, y, kLeft + page * kTabStep, 91, kLeft + (page + 1) * kTabStep, 114)) {
            return {.kind = HitKind::Tab, .index = page};
        }
    }
    if (Inside(x, y, kLeft, 343, kLeft + 105, 370)) {
        return {.kind = HitKind::Back};
    }
    if (BindingPage(state.page) && Inside(x, y, 272, 343, kRight, 370)) {
        return {.kind = HitKind::ResetBinding};
    }
    if (Inside(x, y, kLeft, kRowY, kRight, kRowY + kVisibleRows * kRowStep)) {
        int row = state.first[state.page] + static_cast<int>(y - kRowY) / kRowStep;
        if (std::cmp_less(row, Pages()[state.page].rows.size())) {
            const int count = ChoiceCount(Pages()[state.page].rows[row]);
            if (count > 0) {
                const int button = ChoiceAt(x, count);
                if (button < 0) {
                    return {.kind = HitKind::Row, .index = row, .direction = 0};
                }
                return {.kind = HitKind::Choice, .index = row, .direction = button};
            }
            return {.kind = HitKind::Row, .index = row, .direction = x < kValueX + 65 ? -1 : 1};
        }
    }
    return {};
}

bool SelectPage(State &state, int page) {
    const int previous = state.page;
    state.page = (page + kPages) % kPages;
    state.binding = -1;
    if (state.page == previous) {
        return false;
    }
    MenuSePlay(SYSTEM_SE_CURSOR);
    return true;
}

int PageDirection(std::uint16_t pressed, int key_page) {
    const int page = ((pressed & PAD_R2) ? 1 : 0) - ((pressed & PAD_L2) ? 1 : 0) + key_page;
    return page > 0 ? 1 : page < 0 ? -1 : 0;
}

void ScrollTo(State &state, int first) {
    const int count = static_cast<int>(Pages()[state.page].rows.size());
    int      &top = state.first[state.page];
    top = std::clamp(first, 0, std::max(0, count - kVisibleRows));
    int &row = state.row[state.page];
    const int kept = std::clamp(row, top, std::min(count - 1, top + kVisibleRows - 1));
    if (kept != row) {
        row = kept;
        state.choice = -1;
    }
}

int ScrollFromTrack(float y, float top, float height, int count) {
    const int travel = count - kVisibleRows;
    if (travel <= 0 || height <= 0) {
        return 0;
    }
    // The slider is shown/count of the track; its centre follows the pointer.
    const float slider = height * kVisibleRows / count;
    const float t = std::clamp((y - top - slider / 2) / std::max(1.0f, height - slider), 0.0f, 1.0f);
    return static_cast<int>(std::lround(t * travel));
}

void ChoiceBox(int index, int count, int &x, int &w) {
    constexpr int kGap = 4;
    w = (kRight - kValueX - (count - 1) * kGap) / std::max(1, count);
    x = kValueX + index * (w + kGap);
}

int ChoiceAt(float x, int count) {
    for (int i = 0; i < count; ++i) {
        int left = 0;
        int w = 0;
        ChoiceBox(i, count, left, w);
        if (x >= left && x < left + w) {
            return i;
        }
    }
    return -1;
}

int FocusedChoice(const State &state) {
    const auto &row = Pages()[state.page].rows[state.row[state.page]];
    const int   count = ChoiceCount(row);
    if (count == 0) {
        return -1;
    }
    if (state.choice >= 0 && state.choice < count) {
        return state.choice;
    }
    return std::max(0, row.choice(ConfigGet()));
}

gfx::LogicalRect ScrollTrack() {
    if (MenuPosData) {
        if (auto *form = MenuPosData->GetFormInfo(const_cast<char *>("op_bg"))) {
            int x = 0, y = 0, w = 0, h = 0;
            form->GetPutPosXY(const_cast<char *>("scrlbase"), x, y);
            MenuPosData->GetEtcTblValue(const_cast<char *>("manualbarwh"), w, h);
            if (w > 0 && h > 0) {
                return {.x = static_cast<float>(x), .y = static_cast<float>(y), .w = static_cast<float>(w),
                        .h = static_cast<float>(h)};
            }
        }
    }
    return {.x = 446, .y = 98, .w = 5, .h = 225};
}

void MoveRow(State &state, int direction) {
    const int count = static_cast<int>(Pages()[state.page].rows.size());
    int      &row = state.row[state.page];
    if (direction != 0) {
        state.choice = -1;
    }
    row = std::clamp(row + direction, 0, count - 1);
    int &first = state.first[state.page];
    first = std::clamp(first, std::max(0, row - kVisibleRows + 1), row);
}

void NavigatePointer(State &state, Point point, bool moved, float wheel) {
    if (!state.open || state.binding >= 0) {
        return;
    }
    const auto hit = HitTest(state, point.x, point.y);
    if (moved && (hit.kind == HitKind::Row || hit.kind == HitKind::Choice)) {
        if (state.row[state.page] != hit.index) {
            state.choice = -1;
        }
        state.row[state.page] = hit.index;
        if (hit.kind == HitKind::Choice) {
            state.choice = hit.direction;
        }
    }
    if (wheel != 0) {
        MoveRow(state, wheel > 0 ? -1 : 1);
    }
}

std::uint16_t Repeat::Step(std::uint16_t held) {
    std::uint16_t pressed = 0;
    for (int bit = 0; bit < 16; ++bit) {
        if (!(held & (1u << bit))) {
            frames_[bit] = 0;
            continue;
        }
        const int  frame = ++frames_[bit];
        const bool repeat = (1u << bit) & (PAD_UP | PAD_DOWN | PAD_LEFT | PAD_RIGHT);
        if (frame == 1 || (repeat && frame >= 20 && (frame - 20) % 5 == 0)) {
            pressed |= 1u << bit;
        }
    }
    return pressed;
}

void Repeat::Reset(std::uint16_t held) {
    for (int bit = 0; bit < 16; ++bit) {
        frames_[bit] = held & (1u << bit) ? 1 : 0;
    }
}

} // namespace options

PORT_OVERRIDE int MenuOptionKey() {
    // The original menu still owns opening, saving retail options, closing and all pad behavior.
    // SELECT is unused by its KeyStep; L1/R1 keep their retail page-scroll meaning there.
    const bool ready = PortMenuOption->mode == MENU_ASK_MODE_NONE && GetMenuMainFrameEndFlag() != 0;
    options::Track(ready);
    if (ready && options::Run()) {
        if (options::g_unstuck_fire) {
            // 0.0.0.35a UNSTUCK: move Max, then close the whole menu (MenuMainKey's caller ends it on 2).
            options::g_unstuck_fire = false;
            ReaUnstuck(MenuCommonInfo && MenuCommonInfo->open_type == MENU_OPEN_MAIN_DUNGEON);
            options::Track(false);
            MenuArg.end_code = MENU_END_NONE;
            return 2;
        }
        if (options::g_unstuck_focus && !options::g_screen.open && MenuCommonInfo) {
            int position[2] = {options::kUnstuckX - 2, options::kUnstuckY - 3};
            int velocity[2] = {-48, 0};
            MenuCommonInfo->SetWakuWH(0, options::kUnstuckW + 4, 31);
            MenuCommonInfo->MenuPosStep(position, velocity);
        }
        if (options::g_entry_focus && !options::g_screen.open && MenuCommonInfo) {
            // 0.0.0.29: the retail cursor frame (the blue dashed waku) sits on PC SETTINGS, as retail
            // places it on an option button (button position - (2, 3)).
            int position[2] = {284 - 2, 51 - 3};
            int velocity[2] = {-48, 0};
            MenuCommonInfo->SetWakuWH(0, 164, 31);
            MenuCommonInfo->MenuPosStep(position, velocity);
        }
        return 0;
    }
    const int finished = PortMenuOption->KeyStep();
    if (finished || PortMenuOption->mode == MENU_ASK_MODE_CLOSE) {
        options::Track(false);
    }
    return finished;
}

PORT_OVERRIDE void MenuOptionDraw() {
    // 0.0.0.29: on the PC page the retail scroll slider (op_bg bar0/bar1/bar2, the tan slider in its gold
    // frame) is laid out for this page's rows, then put back for retail's own list.
    MENUFORMPARTS_TYPE *bar[3] = {};
    float               saved[3][2] = {};
    const bool          pc_bar = options::g_screen.open && PortMenuOption->mode == MENU_ASK_MODE_NONE;
    if (pc_bar) {
        if (auto *bg = MenuPosData->GetFormInfo(const_cast<char *>("op_bg"))) {
            bar[0] = bg->GetPartInfo(const_cast<char *>("bar0"));
            bar[1] = bg->GetPartInfo(const_cast<char *>("bar1"));
            bar[2] = bg->GetPartInfo(const_cast<char *>("bar2"));
            if (bar[0] && bar[1] && bar[2]) {
                for (int i = 0; i < 3; ++i) {
                    saved[i][0] = bar[i]->y;
                    saved[i][1] = bar[i]->h;
                }
                int pos[2] = {};
                int range[2] = {};
                bg->GetPutPosXY(const_cast<char *>("scrlbase"), pos[0], pos[1]);
                MenuPosData->GetEtcTblValue(const_cast<char *>("manualbarwh"), range[0], range[1]);
                const auto &page = options::Pages()[options::g_screen.page];
                const float count = static_cast<float>(std::max<std::size_t>(page.rows.size(), 1));
                LocalFunc_AdjustScrlBar(bar, pos, range, options::g_screen.first[options::g_screen.page], count,
                                        std::min<float>(options::kVisibleRows, count), 1);
            } else {
                bar[0] = nullptr;
            }
        }
    }
    MenuPosData->FormDraw();
    if (bar[0]) {
        for (int i = 0; i < 3; ++i) {
            bar[i]->y = saved[i][0];
            bar[i]->h = saved[i][1];
        }
    }
    if (PortMenuOption->mode == MENU_ASK_MODE_NONE) {
        options::Draw();
    }
    // 0.0.0.35a: the PC SETTINGS plate is drawn over retail's forms, so the retail animated waku that
    // MenuOptionKey moved onto it is drawn again on top (it replaces the old thin dashed imitation).
    if (PortMenuOption->mode == MENU_ASK_MODE_NONE && !options::g_screen.open && (options::g_entry_focus || options::g_unstuck_focus) &&
        MenuCommonInfo && MenuCommonInfo->waku_form && MenuCommonInfo->waku_form->draw_flag) {
        int state = -1;
        MenuCommonInfo->waku_form->MenuFormDraw(state);
    }
}
