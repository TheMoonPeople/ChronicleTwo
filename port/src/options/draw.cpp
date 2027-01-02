#include <algorithm>
#include <string>

#include "drawwin.hpp"
#include "font.hpp"
#include "mainloop.hpp"
#include "menu_mouse.hpp"
#include "menudraw.hpp"
#include "mglib.hpp"
#include "nd_meswin.hpp"
#include "options/screen.hpp"
#include "platform/display.hpp"
#include "platform/glyphs.hpp"
#include "platform/input.hpp"
#include "render/primitive_submission.hpp"
#include "stubs/menuop.hpp"

namespace options {
namespace {

// Brightness of the retail Options buttons, lit and unlit.
constexpr int kLit = 0x80;
constexpr int kHovered = 0x60;
constexpr int kDim = 0x40;
// Keep both ends of the number button intact when stretching its blank centre.
constexpr int kPlateEnd = 6;
// The help frame, relative to the background form.
constexpr RECT kHelpFrame{.x = 38, .y = 387, .width = 436, .height = 72};
// Use smaller text inside buttons than in row labels.
constexpr int kListText = 16;
constexpr int kPlateText = 13;
// Binding rows leave less room for labels because they have two input columns.
constexpr int kLabelWidth = 194;
constexpr int kBindingLabelWidth = 98;

/**
 * Aligns text within its available space.
 */
enum class Align {
    Left,
    Centre
};

/**
 * Returns the source rectangle for a button in the Options texture.
 */
mgRect<int> PlateCell(Plate plate) {
    const auto wide = [](int column, int row) { return mgRect<int>(column * kPlateWidth, row * kPlateHeight, kPlateWidth, kPlateHeight); };
    const auto number = [](int column) { return mgRect<int>(column * kNumberPlateWidth, 5 * kPlateHeight, kNumberPlateWidth, kPlateHeight); };
    switch (plate) {
        case Plate::On:
            return wide(0, 0);
        case Plate::Off:
            return wide(1, 0);
        case Plate::Normal:
            return wide(0, 1);
        case Plate::Fast:
            return wide(1, 1);
        case Plate::Stereo:
            return wide(0, 2);
        case Plate::Mono:
            return wide(1, 2);
        case Plate::One:
            return number(0);
        case Plate::Two:
            return number(1);
        case Plate::Three:
            return number(2);
    }
    return wide(0, 0);
}

/**
 * Draws a section of the Options texture at the requested brightness.
 */
void Sprite(mgRect<int> dest, mgRect<int> cell, int light) {
    PrimQuad(mgTexManager.GetTexture(const_cast<char *>("option"), -1), dest, cell, 0x80, light, light, light);
}

/**
 * Draws a blank button with an optional highlight for the filled part of a slider.
 */
void BlankPlate(int x, int y, int width, int light, int lit_width = 0) {
    const mgRect<int> one = PlateCell(Plate::One);
    const auto        slices = [&](int shown, int brightness) {
        const int middle = std::clamp(shown - kPlateEnd, 0, width - 2 * kPlateEnd);
        Sprite({x, y, std::min(shown, kPlateEnd), kPlateHeight}, {one.left, one.top, std::min(shown, kPlateEnd), kPlateHeight}, brightness);
        if (middle > 0) {
            Sprite({x + kPlateEnd, y, middle, kPlateHeight}, {one.left + kPlateEnd + 1, one.top, 1, kPlateHeight}, brightness);
        }
        if (shown >= width) {
            Sprite({x + width - kPlateEnd, y, kPlateEnd, kPlateHeight}, {one.left + one.right - kPlateEnd, one.top, kPlateEnd, kPlateHeight}, brightness);
        }
    };
    slices(width, light);
    if (lit_width > 0) {
        slices(lit_width, kLit);
    }
}

/**
 * Narrows the text as needed to fit the available width.
 */
void Text(std::string_view utf8, int x, int y, int width, int size = kListText, int light = kLit, Align align = Align::Left) {
    std::string text = FontText(utf8);
    CFont       font;
    font.Preset(FONT_PRESET_SHADOWED);
    font.color.r = font.color.r * light / kLit;
    font.color.g = font.color.g * light / kLit;
    font.color.b = font.color.b * light / kLit;
    int w = 0;
    int h = 0;
    for (int narrow = size; narrow > size / 2; --narrow) {
        font.SetDrawSize(narrow, size + 4);
        font.SetClearance(narrow - 1, size + 8);
        font.CalcDrawWH(text.data(), &w, &h);
        if (w <= width) {
            break;
        }
    }
    font.DrawDirect(text.data(), align == Align::Centre ? x + (width - w) / 2 : x, y);
}

/**
 * Draws a grey keycap from the game's keyboard atlas, falling back to the letter if it is missing.
 */
void TabKey(int x, int y, const char *key) {
    glyphs::Image image;
    if (!glyphs::FindNamed("keyboard", key, image)) {
        Text(key, x, y + 2, 28, kListText, kLit, Align::Centre);
        return;
    }
    mgCDrawPrim prim;
    SetSpriteEnv(&prim, MENU_SPRITE_ENV_TEXTURE);
    prim.Begin(MG_PRIM_SPRITE);
    constexpr std::uint8_t white[] = {128, 128, 128, 128};
    const auto             vertex = [&](int dx, int dy, float u, float v) {
        return mgPortPrimVertex(prim, x + dx, y + dy, 0, u, v, white);
    };
    const gfx::Vertex2D quad[] = {
        vertex(6, 2, image.u0, image.v0), vertex(22, 2, image.u1, image.v0),
        vertex(22, 22, image.u1, image.v1), vertex(6, 22, image.u0, image.v1)};
    mgPortPrimSubmitTexture(prim, quad, image.binding);
    prim.End();
}

/**
 * Draws the tabs and the shortcuts for the active input device.
 */
void Tabs(const State &state, const Hit &hit, int x, int y) {
    for (int page = 0; page < kPages; ++page) {
        const bool hovered = hit.target == Target::Tab && hit.index == page;
        const int  unselected = hovered ? kHovered : kDim;
        const int  light = page == state.page ? kLit : unselected;
        const int  left = x + kTabsLeft + page * kTabStep;
        BlankPlate(left, y + kTabsTop, kTabStep - 2, light);
        Text(Translate(Pages()[page].name), left + 4, y + kTabsTop + 3, kTabStep - 10, kPlateText, std::max(light, kHovered), Align::Centre);
    }
    const bool keyboard = InputActiveGlyphFamily() == InputGlyphFamily::Keyboard || MenuMouseTake().pointing ||
                          ConfigGet().glyph_device == ConfigGlyphDevice::Keyboard;
    const int  left = x + kTabsLeft - 30;
    const int  right = x + kTabsLeft + kPages * kTabStep + 2;
    if (keyboard) {
        TabKey(left, y + kTabsTop, "a");
        TabKey(right, y + kTabsTop, "d");
    } else {
        Text("[l1]", left, y + kTabsTop + 2, 28);
        Text("[r1]", right, y + kTabsTop + 2, 28);
    }
}

/**
 * Draws a row's label and controls.
 */
void DrawRow(const State &state, const SV_CONFIG_OPTION &save, int index, int x, int y) {
    const Config &config = ConfigGet();
    const Row    &row = Pages()[state.page].rows[index];
    const bool    selected = index == state.row[state.page];
    const auto    cells = Cells(row);
    Text(Translate(row.label), x + kListLeft + 4, y + 2, row.action.empty() ? kLabelWidth : kBindingLabelWidth);
    if (!row.action.empty()) {
        for (int column = 0; column < 2; ++column) {
            if (cells[column].w == 0) {
                continue;
            }
            const bool  chosen = selected && SelectedCell(state, save) == column;
            std::string name = column == 0 ? InputBindingLabel(row.action) : PadBindingLabel(row.action, config);
            if (chosen && state.binding == index) {
                name = Translate(column == 0 ? "Press a key" : "Press a button");
            }
            BlankPlate(x + cells[column].x, y, cells[column].w, chosen ? kLit : kHovered);
            Text(Translate(name), x + cells[column].x + 5, y + 3, cells[column].w - 10, kPlateText, kLit, Align::Centre);
        }
        return;
    }
    if (!row.choices.empty()) {
        const int chosen = SelectedChoice(row, config, save);
        for (int i = 0; std::cmp_less(i, cells.size()); ++i) {
            const mgRect<int> cell = PlateCell(row.choices[i].plate);
            Sprite({x + cells[i].x, y, cell.right, cell.bottom}, cell, i == chosen ? kLit : kDim);
        }
        return;
    }
    const Cell cell = cells[0];
    if (row.stops != 0) {
        BlankPlate(x + cell.x, y, cell.w, kDim, cell.w * row.stop(config) / (row.stops - 1));
    } else {
        BlankPlate(x + cell.x, y, cell.w, kLit);
        if (selected) {
            Text("<", x + cell.x + 6, y + 3, 12, kPlateText);
            Text(">", x + cell.x + cell.w - 13, y + 3, 12, kPlateText);
        }
    }
    Text(Translate(row.value(config)), x + cell.x + 15, y + 3, cell.w - 30, kPlateText, kLit, Align::Centre);
}

/**
 * Shows the current description, warning or input prompt below the list.
 */
void Help(const State &state, const SV_CONFIG_OPTION &save, const Hit &hit, int x, int y) {
    mgCDrawPrim prim;
    RGBAQ_TYPE  shadow{.r = 0, .g = 0, .b = 0, .a = 0x40, .q = 0};
    RGBAQ_TYPE  color{.r = 0x80, .g = 0x80, .b = 0x80, .a = 0x80, .q = 0};
    RECT        frame{.x = x + kHelpFrame.x, .y = y + kHelpFrame.y, .width = kHelpFrame.width, .height = kHelpFrame.height};
    prim.Begin(MG_PRIM_SPRITE);
    DrawVersatileWin_4(&prim, {.x = frame.x + 5, .y = frame.y + 5, .width = frame.width, .height = frame.height}, &shadow, 0x80);
    DrawVersatileWin_4(&prim, frame, &color, 0x80);
    prim.End();

    const Row       &row = SelectedRow(state);
    const bool       capturing = state.binding >= 0;
    std::string_view line = row.help;
    if (capturing) {
        line = SelectedCell(state, save) == 0 ? "Press the new key or mouse button." : "Press the new button, or wait to cancel.";
    } else if (state.save_failed) {
        line = "Could not save. Changes last until you quit.";
    } else if (DisplayGetWarning() != DisplayWarning::None) {
        line = "The display could not use that mode.";
    }
    const int left = x + kPromptLeft;
    Text(Translate(line), left, y + kPromptTop - kRowStep, kHelpFrame.width - 24);

    const auto prompt = [&](int column, std::string_view button, std::string_view name, Target target) {
        const int light = hit.target == target && target != Target::None ? kLit + 0x20 : kLit;
        Text(std::string(button) + " " + std::string(Translate(name)), left + column * kPromptStep, y + kPromptTop, kPromptStep - 6, kListText, light);
    };
    if (capturing) {
        prompt(2, "Esc", "Cancel", Target::Back);
        return;
    }
    const bool binding = !row.action.empty();
    prompt(0, "(O)", binding ? "Rebind" : "Change", Target::None);
    prompt(1, "(#)", binding ? "Restore" : "Defaults", Target::Defaults);
    prompt(2, "(X)", "Back", Target::Back);
}

} // namespace

void Draw(const CMenuOption &menu) {
    const State           &state = g_screen;
    const MenuMouseSample &mouse = MenuMouseTake();
    const Hit              hit = mouse.pointing ? HitTest(state, {.x = mouse.x, .y = mouse.y}) : Hit{};
    const int              x = static_cast<int>(state.layout.x);
    const int              y = static_cast<int>(state.layout.y);
    ResetMenuScissor();
    Tabs(state, hit, x, y);
    Help(state, menu.config, hit, x, y);
    if (state.page == kBindingsPage) {
        const auto cells = Cells(SelectedRow(state));
        Text(Translate("Keyboard"), x + cells[0].x, y + kListTop + 3, 98, kPlateText, kHovered, Align::Centre);
        Text(Translate("Controller"), x + cells[1].x, y + kListTop + 3, 98, kPlateText, kHovered, Align::Centre);
    }
    // Clip partially visible rows during the scroll animation.
    const int top = y + RowsTop(state.page);
    const int bottom = top + RowsShown(state.page) * kRowStep;
    SetMenuScissor({std::max(0, x + kListLeft), std::max(0, top), std::max(0, x + kListRight), std::max(0, bottom)});
    const auto &rows = Pages()[state.page].rows;
    for (int i = 0; std::cmp_less(i, rows.size()); ++i) {
        const int row_y = static_cast<int>(state.layout.list_y) + i * kRowStep;
        if (row_y + kRowStep > top && row_y < bottom) {
            DrawRow(state, menu.config, i, x, row_y);
        }
    }
    ResetMenuScissor();
}

} // namespace options
