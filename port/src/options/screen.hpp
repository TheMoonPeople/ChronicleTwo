#pragma once

#include <array>
#include <span>

#include "kazarov/vec2.hpp"
#include "options/rows.hpp"

class CMenuOption;

namespace options {

using Point = kz::Vec2f;

constexpr int kPages = 6;
constexpr int kBindingsPage = 3;
constexpr int kRowStep = 24;
// Button sizes in the Options texture.
constexpr int kPlateHeight = 24;
constexpr int kPlateWidth = 56;
constexpr int kNumberPlateWidth = 36;
// Extents of the list inside the retail frame, relative to the background form.
constexpr int kListLeft = 82;
constexpr int kListRight = 442;
constexpr int kListTop = 113;
constexpr int kListBottom = 331;
// The sections' plates above the frame.
constexpr int kTabsLeft = 62;
constexpr int kTabsTop = 64;
constexpr int kTabStep = 66;
// The prompts on the second line of the help frame.
constexpr int kPromptLeft = 54;
constexpr int kPromptTop = 424;
constexpr int kPromptStep = 138;

/**
 * Returns the number of visible rows, allowing space for the binding headers.
 */
constexpr int RowsShown(int page) { return page == kBindingsPage ? 8 : 9; }

/**
 * Returns the top of the first visible row relative to the menu.
 */
constexpr int RowsTop(int page) { return page == kBindingsPage ? kListTop + kRowStep : kListTop; }

/**
 * Stores the menu coordinates used for drawing and hit testing.
 */
struct Layout {
    float x = 0;      /**< Left edge of the background form. */
    float y = 0;      /**< Top edge of the background form. */
    float list_y = 0; /**< Top edge of the list's first row, which eases as the list scrolls. */
    float bar_x = 0;  /**< Left edge of the scroll bar for the current language. */
};

/**
 * Tracks the current section, selection and input state.
 */
struct State {
    bool                    open = false;        /**< Whether the menu is on the screen. */
    int                     page = 0;            /**< Section shown. */
    std::array<int, kPages> row{};               /**< Row the cursor is on in each section. */
    std::array<int, kPages> first{};             /**< First row shown in each section. */
    int                     tab_direction = 0;   /**< Held tab shortcut, -1 for A and 1 for D. */
    int                     column = 0;          /**< Binding column: 0 for the keyboard and 1 for the controller. */
    int                     hovered = -1;        /**< Control of the selected row under the pointer, or -1. */
    int                     binding = -1;        /**< Row being rebound, or -1 when idle. */
    bool                    save_failed = false; /**< Whether the last change could not be written to config.json. */
    Layout                  layout;              /**< Menu coordinates from the last frame. */
};

/**
 * Names the parts of the menu the pointer acts on.
 */
enum class Target {
    None,
    Tab,
    Row,
    ScrollBar,
    Defaults,
    Back
};

/**
 * Describes what lies under the pointer.
 */
struct Hit {
    Target target = Target::None; /**< Part under the pointer. */
    int    index = -1;            /**< Section or row under the pointer. */
    int    cell = -1;             /**< Control of the row under the pointer, or -1 on its label. */
};

/**
 * Holds one control's extent, relative to the background form.
 */
struct Cell {
    int x; /**< Left edge. */
    int w; /**< Width, or 0 for a control the row lacks. */
};

/**
 * Gives the controls of a row from left to right.
 */
std::span<const Cell> Cells(const Row &row);
/**
 * Finds what lies under a point in UI units.
 */
Hit HitTest(const State &state, Point point);
/**
 * Returns the nearest slider position for a horizontal coordinate.
 */
int SliderStop(const Row &row, float x);
/**
 * Returns the selected row.
 */
const Row &SelectedRow(const State &state);
/**
 * Returns the control to highlight in the selected row.
 */
int SelectedCell(const State &state, const SV_CONFIG_OPTION &save);
/**
 * Shows a section, wrapping at either end, and reports whether it changed.
 */
bool SelectPage(State &state, int page);

/**
 * Starts the menu at its first section.
 */
void Open();
/**
 * Steps the open menu's input by one tick and reports whether the player closed it.
 */
bool Step(CMenuOption &menu);
/**
 * Reports whether binding capture or release of a newly bound input is pending.
 */
bool Capturing();
/**
 * Draws the sections, rows, values and help over the background form.
 */
void Draw(const CMenuOption &menu);

/** What the Options menu shows. */
extern State g_screen;

} // namespace options
