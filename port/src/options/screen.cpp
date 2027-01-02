#include "common.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>

#include "gamepad.hpp"
#include "mainloop.hpp"
#include "menu_mouse.hpp"
#include "menucommon.hpp"
#include "menudraw.hpp"
#include "menumain.hpp"
#include "menusys.hpp"
#include "options/screen.hpp"
#include "platform/display.hpp"
#include "platform/input.hpp"
#include "snd_mngr.hpp"
#include "stubs/menuop.hpp"

namespace options {

State g_screen;

namespace {

// MenuMouseSample button bits.
constexpr std::uint32_t kMouseLeft = 1;
constexpr std::uint32_t kMouseRight = 2;

// A timeout lets controller users cancel without reserving a button.
constexpr int kPadCaptureFrames = 5 * 60;

/** New binding to ignore until the player releases it. */
std::string g_bound_input;
/** Whether the menu waits for every button to be released. */
bool g_waiting_for_release = false;
/** Ticks since the player started rebinding. */
int g_capture_frames = 0;
/** Slider or scroll bar being dragged. */
Target g_drag_target = Target::None;

/**
 * Applies and saves changed settings.
 */
void Save(const Config &config) {
    if (config != ConfigGet()) {
        g_screen.save_failed = !DisplayApply([&] { return ConfigChange(config); });
    }
}

/**
 * Applies the selected choice if its value changed.
 */
void Choose(CMenuOption &menu, int choice) {
    const Row &row = SelectedRow(g_screen);
    if (choice == SelectedChoice(row, ConfigGet(), menu.config)) {
        return;
    }
    Config config = ConfigGet();
    row.set(config, menu.config, row.choices[choice].value);
    Save(config);
    MenuSePlay(SYSTEM_SE_CURSOR);
}

/**
 * Moves the selected row's value, or the binding column, to the left or right.
 */
void Change(CMenuOption &menu, int direction, bool wrap) {
    const Row &row = SelectedRow(g_screen);
    if (!row.action.empty()) {
        const int column = direction > 0 ? 1 : 0;
        if (column != SelectedCell(g_screen, menu.config) && Cells(row)[column].w != 0) {
            g_screen.column = column;
            MenuSePlay(SYSTEM_SE_CURSOR);
        }
        return;
    }
    if (!row.choices.empty()) {
        const int count = static_cast<int>(row.choices.size());
        const int next = SelectedChoice(row, ConfigGet(), menu.config) + direction;
        Choose(menu, wrap ? (next + count) % count : std::clamp(next, 0, count - 1));
        return;
    }
    Config config = ConfigGet();
    if (StepRow(row, config, direction)) {
        Save(config);
        MenuSePlay(SYSTEM_SE_CURSOR);
    }
}

/**
 * Waits for a new key or button for the selected binding.
 */
void BeginBinding() {
    g_screen.binding = g_screen.row[g_screen.page];
    g_capture_frames = 0;
    InputBeginBindCapture();
    MenuSePlay(SYSTEM_SE_DECIDE);
}

/**
 * Ends the capture and waits for the bound input's release.
 */
void EndBinding(std::string source = {}) {
    g_screen.binding = -1;
    g_bound_input = std::move(source);
    g_waiting_for_release = true;
}

/**
 * Restores the section's settings, or the selected binding.
 */
void Defaults(CMenuOption &menu) {
    Config     config = ConfigGet();
    const Row &row = SelectedRow(g_screen);
    if (row.action.empty()) {
        ResetPage(Pages()[g_screen.page], config, menu.config);
    } else if (SelectedCell(g_screen, menu.config) != 0) {
        ResetPadBinding(config, row.action);
    } else {
        ResetBinding(config, row.action);
    }
    Save(config);
    MenuSePlay(SYSTEM_SE_DECIDE);
}

/**
 * Assigns the next input or cancels rebinding.
 */
void StepCapture(const MenuMouseSample &mouse, const CMenuOption &menu) {
    const bool on_back = HitTest(g_screen, {.x = mouse.x, .y = mouse.y}).target == Target::Back;
    if ((mouse.clicked & kMouseRight) || ((mouse.clicked & kMouseLeft) && on_back)) {
        EndBinding();
        return;
    }
    const Row  &row = SelectedRow(g_screen);
    Config      config = ConfigGet();
    std::string key = InputTakeBindKey(false);
    if (SelectedCell(g_screen, menu.config) != 0) {
        // Confirm and Cancel are both valid controller bindings.
        const std::string button = InputTakeBindPadButton();
        if (!button.empty()) {
            if (SetPadBinding(config, row.action, button)) {
                Save(config);
            }
            EndBinding("Gamepad:" + button);
        } else if (key == "Escape" || ++g_capture_frames >= kPadCaptureFrames) {
            EndBinding();
        }
    } else if (!key.empty()) {
        if (SetBinding(config, row.action, key)) {
            Save(config);
        }
        EndBinding(std::move(key));
    } else if (ConvertCheckPushButton(MenuCommonInfo->CheckPushButton()) & MENU_PUSH_BUTTON_CANCEL) {
        EndBinding();
    }
}

/**
 * Updates the selection after pointer movement or scrolling.
 */
void Hover(const MenuMouseSample &mouse, const Hit &hit) {
    g_screen.hovered = -1;
    if (!mouse.pointing) {
        return;
    }
    int          &row = g_screen.row[g_screen.page];
    int          &first = g_screen.first[g_screen.page];
    const int     count = static_cast<int>(Pages()[g_screen.page].rows.size());
    const bool    on_row = hit.target == Target::Row;
    MenuMouseView view{.top = first, .selected = on_row && mouse.moved ? hit.index : row};
    view = MenuMouseScroll(mouse.wheel, view, count, RowsShown(g_screen.page), on_row ? hit.index - first : -1);
    first = view.top;
    if (std::exchange(row, view.selected) != view.selected) {
        MenuMouseCursorSound();
    }
    if (!on_row || hit.index != row || hit.cell < 0) {
        return;
    }
    g_screen.hovered = hit.cell;
    if (!SelectedRow(g_screen).action.empty() && mouse.moved) {
        g_screen.column = hit.cell;
    }
}

/**
 * Updates the active slider or scroll bar as the pointer moves.
 */
void Drag(const MenuMouseSample &mouse) {
    const Row &row = SelectedRow(g_screen);
    if (g_drag_target == Target::Row && row.stops != 0) {
        Config    config = ConfigGet();
        const int stop = SliderStop(row, mouse.x - g_screen.layout.x);
        if (stop != row.stop(config)) {
            row.set_stop(config, stop);
            Save(config);
            MenuMouseCursorSound();
        }
    } else if (g_drag_target == Target::ScrollBar) {
        const int   shown = RowsShown(g_screen.page);
        const int   hidden = std::max(0, static_cast<int>(Pages()[g_screen.page].rows.size()) - shown);
        const float along = (mouse.y - g_screen.layout.y - kListTop) / (kListBottom - kListTop);
        int        &first = g_screen.first[g_screen.page];
        first = std::clamp(static_cast<int>(std::lround(along * (hidden + shown) - shown * 0.5f)), 0, hidden);
        g_screen.row[g_screen.page] = std::clamp(g_screen.row[g_screen.page], first, first + shown - 1);
    }
}

/**
 * Acts on a click and reports whether it closes the menu.
 */
bool Click(CMenuOption &menu, const MenuMouseSample &mouse, const Hit &hit) {
    switch (hit.target) {
        case Target::ScrollBar:
            g_drag_target = Target::ScrollBar;
            break;
        case Target::Tab:
            SelectPage(g_screen, hit.index);
            menu.cursor_jump = true;
            break;
        case Target::Row: {
            g_screen.row[g_screen.page] = hit.index;
            if (hit.cell < 0) {
                break;
            }
            const Row &row = SelectedRow(g_screen);
            if (!row.action.empty()) {
                g_screen.column = hit.cell;
                BeginBinding();
            } else if (!row.choices.empty()) {
                Choose(menu, hit.cell);
            } else if (row.stops != 0) {
                g_drag_target = Target::Row;
            } else {
                const Cell cell = Cells(row)[0];
                Change(menu, mouse.x - g_screen.layout.x < cell.x + cell.w * 0.5f ? -1 : 1, true);
            }
            break;
        }
        case Target::Defaults:
            Defaults(menu);
            break;
        case Target::Back:
            return true;
        default:
            break;
    }
    return false;
}

} // namespace

const Row &SelectedRow(const State &state) { return Pages()[state.page].rows[state.row[state.page]]; }

std::span<const Cell> Cells(const Row &row) {
    static constexpr Cell single[]{
        {.x = 316, .w = 116}
    };
    static constexpr Cell pair[]{
        {.x = 316, .w = kPlateWidth},
        {.x = 376, .w = kPlateWidth}
    };
    static constexpr Cell numbers[]{
        {.x = 316, .w = kNumberPlateWidth},
        {.x = 355, .w = kNumberPlateWidth},
        {.x = 394, .w = kNumberPlateWidth}
    };
    // Keep the controller in column 1 even when an action has no keyboard binding.
    static constexpr Cell both[]{
        {.x = 232, .w = 98},
        {.x = 334, .w = 98}
    };
    static constexpr Cell keyboard[]{
        {.x = 232, .w = 98},
        {.x = 334, .w = 0 }
    };
    static constexpr Cell controller[]{
        {.x = 232, .w = 0 },
        {.x = 334, .w = 98}
    };
    if (!row.action.empty()) {
        if (!row.keyboard) {
            return controller;
        }
        if (row.pad) {
            return both;
        }
        return keyboard;
    }
    if (row.choices.empty()) {
        return single;
    }
    if (row.choices.size() == 3) {
        return numbers;
    }
    return pair;
}

int SelectedCell(const State &state, const SV_CONFIG_OPTION &save) {
    const Row &row = SelectedRow(state);
    if (!row.action.empty()) {
        return row.keyboard && (state.column == 0 || !row.pad) ? 0 : 1;
    }
    if (row.choices.empty()) {
        return 0;
    }
    return state.hovered >= 0 && std::cmp_less(state.hovered, row.choices.size()) ? state.hovered : std::max(0, SelectedChoice(row, ConfigGet(), save));
}

int SliderStop(const Row &row, float x) {
    const Cell  cell = Cells(row)[0];
    const float along = (x - static_cast<float>(cell.x)) / static_cast<float>(cell.w);
    return std::clamp(static_cast<int>(std::lround(along * static_cast<float>(row.stops - 1))), 0, row.stops - 1);
}

Hit HitTest(const State &state, Point point) {
    const float x = point.x - state.layout.x;
    const float y = point.y - state.layout.y;
    const auto  inside = [&](int left, int top, int width, int height) {
        return MenuMouseRect{.x = static_cast<float>(left), .y = static_cast<float>(top), .w = static_cast<float>(width), .h = static_cast<float>(height)}.Contains(x, y);
    };
    if (inside(kPromptLeft + 2 * kPromptStep, kPromptTop, kPromptStep, kRowStep)) {
        return {.target = Target::Back};
    }
    if (state.binding >= 0) {
        return {};
    }
    if (inside(kPromptLeft + kPromptStep, kPromptTop, kPromptStep, kRowStep)) {
        return {.target = Target::Defaults};
    }
    // The buttons on either side of the tabs switch sections.
    if (inside(kTabsLeft - kPlateHeight - 8, kTabsTop, kPages * kTabStep + 2 * (kPlateHeight + 8), kPlateHeight)) {
        int tab = static_cast<int>(std::floor((x - kTabsLeft) / kTabStep));
        if (tab < 0) {
            tab = state.page - 1;
        } else if (tab >= kPages) {
            tab = state.page + 1;
        }
        return {.target = Target::Tab, .index = tab};
    }
    if (std::cmp_greater(Pages()[state.page].rows.size(), RowsShown(state.page)) && inside(static_cast<int>(state.layout.bar_x - state.layout.x) - 4, kListTop, 14, kListBottom - kListTop)) {
        return {.target = Target::ScrollBar};
    }
    const int top = RowsTop(state.page);
    if (!inside(kListLeft, top, kListRight - kListLeft, RowsShown(state.page) * kRowStep)) {
        return {};
    }
    const auto &rows = Pages()[state.page].rows;
    const int   index = static_cast<int>(std::floor((point.y - state.layout.list_y) / kRowStep));
    if (index < 0 || std::cmp_greater_equal(index, rows.size())) {
        return {};
    }
    const auto cells = Cells(rows[index]);
    const auto cell = std::ranges::find_if(cells, [&](const Cell &c) { return x >= c.x && x < c.x + c.w; });
    return {.target = Target::Row, .index = index, .cell = cell == cells.end() ? -1 : static_cast<int>(cell - cells.begin())};
}

bool SelectPage(State &state, int page) {
    page = (page + kPages) % kPages;
    if (std::exchange(state.page, page) == page) {
        return false;
    }
    state.hovered = -1;
    MenuSePlay(SYSTEM_SE_CURSOR);
    return true;
}

bool Capturing() { return g_screen.binding >= 0 || g_waiting_for_release; }

void Open() {
    g_screen = {.open = true, .save_failed = !ConfigSaved()};
    g_waiting_for_release = false;
    g_bound_input.clear();
    g_drag_target = Target::None;
    ListResolutions();
}

bool Step(CMenuOption &menu) {
    const MenuMouseSample mouse = MenuMouseTake();
    const bool            previous_tab = InputBindSourceHeld("A");
    const bool            next_tab = InputBindSourceHeld("D");
    const int             direction = next_tab - previous_tab;
    const bool            tab_pressed = std::exchange(g_screen.tab_direction, direction) != direction;
    if (const auto saved = DisplayTakePumpSave()) {
        g_screen.save_failed = !*saved;
    }
    if (Capturing()) {
        MenuMouseSetButtons(0);
        if (!g_waiting_for_release) {
            StepCapture(mouse, menu);
        } else if (GamePad__2.GetPadOn() == 0 && mouse.held == 0 && (g_bound_input.empty() || !InputBindSourceHeld(g_bound_input))) {
            g_waiting_for_release = false;
            g_bound_input.clear();
        }
        return false;
    }
    // Handle clicks here so they cannot also trigger Confirm.
    MenuMouseSetButtons(MenuMouseButtons() & ~PAD_CROSS);
    MenuMouseLanguageClicks();

    const Hit hit = mouse.pointing ? HitTest(g_screen, {.x = mouse.x, .y = mouse.y}) : Hit{};
    if (!(mouse.held & kMouseLeft)) {
        g_drag_target = Target::None;
    }
    if (g_drag_target == Target::None) {
        Hover(mouse, hit);
        if ((mouse.clicked & kMouseLeft) && Click(menu, mouse, hit)) {
            return true;
        }
    }
    if (g_drag_target != Target::None) {
        Drag(mouse);
        return false;
    }
    if (Capturing()) {
        return false;
    }

    MenuCommonInfo->CheckSelectKey();
    const int pushed = ConvertCheckPushButton(MenuCommonInfo->CheckPushButton());
    int       keys = MenuCommonInfo->CheckLRKey();
    // A and D also move the left stick. Keep a held shortcut from changing the new tab's settings.
    if (previous_tab || next_tab) {
        if (tab_pressed && direction != 0 && MenuCommonInfo->key_enable) {
            menu.cursor_jump = SelectPage(g_screen, g_screen.page + direction);
        }
        return false;
    }
    if (keys & (MENU_SELECT_KEY_L1 | MENU_SELECT_KEY_R1)) {
        SelectPage(g_screen, g_screen.page + (keys & MENU_SELECT_KEY_R1 ? 1 : -1));
        menu.cursor_jump = true;
        return false;
    }
    // L1 and R1 switch tabs, so use L2 and R2 to scroll a page.
    if (keys & (MENU_SELECT_KEY_L2 | MENU_SELECT_KEY_R2)) {
        keys = keys & MENU_SELECT_KEY_L2 ? MENU_SELECT_KEY_L1 : MENU_SELECT_KEY_R1;
    }
    const int shown = RowsShown(g_screen.page);
    if (MenuKeySelectCheck(MenuListSelectKeyCheck(keys, shown), &g_screen.row[g_screen.page], &g_screen.first[g_screen.page], 0,
                           static_cast<int>(Pages()[g_screen.page].rows.size()), shown, MENU_CURSOR_LIMIT_CLAMP) != 0) {
        g_screen.hovered = -1;
        MenuSePlay(SYSTEM_SE_CURSOR);
    }
    if (keys & (MENU_SELECT_KEY_LEFT | MENU_SELECT_KEY_RIGHT)) {
        Change(menu, keys & MENU_SELECT_KEY_RIGHT ? 1 : -1, false);
    }
    switch (pushed) {
        case MENU_PUSH_BUTTON_DECIDE:
            if (SelectedRow(g_screen).action.empty()) {
                Change(menu, 1, true);
            } else {
                BeginBinding();
            }
            break;
        case MENU_PUSH_BUTTON_SQUARE:
            Defaults(menu);
            break;
        case MENU_PUSH_BUTTON_CANCEL:
            return true;
        default:
            break;
    }
    return false;
}

} // namespace options

int MenuOptionKey() {
    const int finished = CMenuOptionPtr->KeyStep();
    if (finished != 0) {
        options::g_screen.open = false;
    }
    return finished;
}

void MenuOptionDraw() { MenuPosData->FormDraw(); }
