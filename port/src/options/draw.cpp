#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <format>
#include <string>
#include <utility>
#include <vector>

#include "font.hpp"
#include "mainloop.hpp"
#include "menudraw.hpp"
#include "options/rows.hpp"
#include "options/screen.hpp"
#include "platform/display.hpp"

namespace options {
namespace {

// The fitted view this frame's entry or page draws through. Layout and text measurement stay in
// page units; DrawScaledText and DrawScaledFill apply the view, once, as they draw.
View g_view;

// Font sizes round down, so scaled text stays inside the width it was measured against.
int FontSize(int size) { return std::max(1, static_cast<int>(size * g_view.scale)); }

void DrawScaledText(CFont &font, std::string &text, int x, int y, int size) {
    font.SetDrawSize(FontSize(size), FontSize(size + 4));
    font.SetClearance(FontSize(size), FontSize(size + 5));
    const Point at = g_view.ToUi({.x = static_cast<float>(x), .y = static_cast<float>(y)});
    font.DrawDirect(text.data(), static_cast<int>(std::lround(at.x)), static_cast<int>(std::lround(at.y)));
}

void DrawScaledFill(int x, int y, int w, int h, int alpha, int r, int g, int b) {
    const Point at = g_view.ToUi({.x = static_cast<float>(x), .y = static_cast<float>(y)});
    DrawMenuFillBox(at.x, at.y, w * g_view.scale, h * g_view.scale, alpha, r, g, b);
}

void Text(std::string text, int x, int y, int width, bool gold = false, int size = 16) {
    CFont font;
    font.SetDrawSize(size, size + 4);
    font.SetClearance(size, size + 5);
    font.SetFuchi(FUCHI_SHADOW_BLACK);
    font.SetColor(gold ? 128 : 118, gold ? 108 : 118, gold ? 64 : 118, 128);
    int w = 0;
    int h = 0;
    font.CalcDrawWH(text.data(), &w, &h);
    // Keep both custom values and lists of key bindings inside their own column.
    if (w > width) {
        while (text.size() > 3 && w > width) {
            text.pop_back();
            std::string shortened = text + "...";
            font.CalcDrawWH(shortened.data(), &w, &h);
        }
        text += "...";
    }
    DrawScaledText(font, text, x, y, size);
}

// REA 0.0.0.35a: the largest size from `size` down to `min_size` at which `text` fits `width`, or 0 when it
// does not fit even at `min_size` (Text then still shortens it with "...").
int TextWidth(const std::string &text, int size) {
    CFont font;
    font.SetDrawSize(size, size + 4);
    font.SetClearance(size, size + 5);
    int w = 0;
    int h = 0;
    std::string copy = text;
    font.CalcDrawWH(copy.data(), &w, &h);
    return w;
}

int FitSize(const std::string &text, int width, int size, int min_size) {
    for (int s = size; s >= min_size; --s) {
        if (TextWidth(text, s) <= width) {
            return s;
        }
    }
    return 0;
}

constexpr int kLabelSize = 15, kLabelMin = 11, kChoiceSize = 14, kChoiceMin = 10;

int LabelWidth() { return kValueX - kLeft - 18; }

// Whether any of a row's option buttons cannot show its whole label even at the smallest size.
bool ChoicesTruncate(const Row &row) {
    const int count = ChoiceCount(row);
    for (int i = 0; i < count; ++i) {
        int bx = 0;
        int bw = 0;
        ChoiceBox(i, count, bx, bw);
        if (FitSize(row.choices[i], bw - 4, kChoiceSize, kChoiceMin) == 0) {
            return true;
        }
    }
    return false;
}

// REA_OPTIONS_AUDIT=<file>: once, list every label and option button that has to shrink or still truncates.
void Audit() {
    static bool done = false;
    const char *path = std::getenv("REA_OPTIONS_AUDIT");
    if (done || path == nullptr || *path == 0) {
        return;
    }
    done = true;
    FILE *out = std::fopen(path, "w");
    if (out == nullptr) {
        return;
    }
    int truncated = 0;
    for (const auto &page : Pages()) {
        for (const auto &row : page.rows) {
            const int ls = FitSize(row.label, LabelWidth(), kLabelSize, kLabelMin);
            if (ls != kLabelSize) {
                std::fprintf(out, "%s | label \"%s\" | %s\n", page.name, row.label.c_str(), ls ? std::format("size {}", ls).c_str() : "TRUNCATED");
                truncated += ls == 0;
            }
            const int count = ChoiceCount(row);
            for (int i = 0; i < count; ++i) {
                int bx = 0;
                int bw = 0;
                ChoiceBox(i, count, bx, bw);
                const int cs = FitSize(row.choices[i], bw - 4, kChoiceSize, kChoiceMin);
                if (cs != kChoiceSize) {
                    std::fprintf(out, "%s | %s | choice \"%s\" (%d px) | %s\n", page.name, row.label.c_str(), row.choices[i].c_str(), bw - 4, cs ? std::format("size {}", cs).c_str() : "TRUNCATED");
                    truncated += cs == 0;
                }
            }
        }
    }
    std::fprintf(out, "truncated: %d\n", truncated);
    std::fclose(out);
}

void Fill(int x, int y, int w, int h, int r, int g, int b) { DrawScaledFill(x, y, w, h, 128, r, g, b); }

void Plate(int x, int y, int width, int height, bool selected) {
    Fill(x, y, width, height, selected ? 108 : 65, selected ? 83 : 48, selected ? 38 : 28);
    Fill(x + 1, y + 1, width - 2, height - 2, selected ? 55 : 36, selected ? 42 : 27, selected ? 28 : 20);
    if (selected) {
        Fill(x + 2, y + height - 2, width - 4, 1, 124, 106, 66);
    }
}

// 0.0.0.29: retail's focus frame colour, a blue dashed outline.
void Dashed(int x, int y, int w, int h) {
    constexpr int kOn = 4, kOff = 3, r = 70, g = 120, b = 220;
    for (int i = 0; i < w; i += kOn + kOff) {
        Fill(x + i, y, std::min(kOn, w - i), 1, r, g, b);
        Fill(x + i, y + h - 1, std::min(kOn, w - i), 1, r, g, b);
    }
    for (int i = 0; i < h; i += kOn + kOff) {
        Fill(x, y + i, 1, std::min(kOn, h - i), r, g, b);
        Fill(x + w - 1, y + i, 1, std::min(kOn, h - i), r, g, b);
    }
}

// 0.0.0.29: retail-style option button: the current value lit tan, the others dark.
void ChoiceButton(const std::string &label, int x, int y, int w, int h, bool current) {
    if (current) {
        Fill(x, y, w, h, 124, 100, 60);
        Fill(x + 1, y + 1, w - 2, h - 2, 98, 76, 42);
    } else {
        Fill(x, y, w, h, 40, 36, 30);
        Fill(x + 1, y + 1, w - 2, h - 2, 24, 22, 19);
    }
    // 0.0.0.35a: shrink to fit before Text would shorten the label with "...".
    const int fit = FitSize(label, w - 4, kChoiceSize, kChoiceMin);
    const int size = fit ? fit : kChoiceMin;
    const int tw = TextWidth(label, size);
    Text(label, x + std::max(2, (w - tw) / 2), y + 1 + (kChoiceSize - size) / 2, w - 4, current, size);
}

// The page's ground over retail's Options contents.
void Backdrop() {
    Fill(72, 90, 366, 236, 18, 17, 16);
    Fill(48, 386, 420, 60, 18, 17, 16);
}

// REA 0.0.0.26: help text word-wraps (explicit \n still breaks) instead of ending in "...". The font shrinks
// from 14 until every line fits between the box top and the shortcut line, so no description is cut.
std::vector<std::string> WrapHelp(const std::string &help, int size, int width) {
    CFont font;
    font.SetDrawSize(size, size + 4);
    font.SetClearance(size, size + 5);
    std::vector<std::string> lines;
    size_t start = 0;
    while (start <= help.size()) {
        size_t end = help.find('\n', start);
        if (end == std::string::npos) end = help.size();
        const std::string para = help.substr(start, end - start);
        std::string line;
        size_t i = 0;
        while (i <= para.size()) {
            size_t sp = para.find(' ', i);
            if (sp == std::string::npos) sp = para.size();
            std::string word = para.substr(i, sp - i);
            std::string trial = line.empty() ? word : line + " " + word;
            int w = 0, h = 0;
            font.CalcDrawWH(trial.data(), &w, &h);
            if (w > width && !line.empty()) {
                lines.push_back(line);
                line = word;
            } else {
                line = trial;
            }
            i = sp + 1;
        }
        lines.push_back(line);
        start = end + 1;
    }
    return lines;
}

void Help(const std::string &help) {
    constexpr int kTop = 389, kBottom = 431, kWidth = 404;
    for (int size = 14;; --size) {
        const int step = size + 7 - (size < 12 ? 2 : 0) - (size < 10 ? 1 : 0);
        auto lines = WrapHelp(help, size, kWidth);
        if (static_cast<int>(lines.size()) * step <= kBottom - kTop + (step - size) || size <= 7) {
            for (size_t i = 0; i < lines.size(); ++i) {
                Text(lines[i], 53, kTop + static_cast<int>(i) * step, kWidth + 40, false, size);
            }
            return;
        }
    }
}

} // namespace

void Draw() {
    Audit();
    // Retail owns the textured background, gold frame, title and transitions. Cover only its
    // contents while on the PC page; no form or message state is rewritten.
    ResetMenuScissor();
    const auto &config = ConfigGet();
    const auto  point = PointerPosition();
    const auto  hit = Pointing() ? HitTest(g_screen, point.x, point.y) : Hit{};
    g_view = CurrentView(g_screen);
    if (g_screen.open && g_view.scale < 1) {
        // Drawn smaller than the UI scale, the page still covers retail's contents at the UI's size.
        const View page = std::exchange(g_view, View{});
        Backdrop();
        g_view = page;
    }
    if (!g_screen.open) {
        Plate(284, 51, 160, 25, g_entry_focus);
        Text(ButtonName("select", config) + ": PC SETTINGS", 291, 54, 147, true, 13);
        // 0.0.0.35a: UNSTUCK (Left from PC SETTINGS), with its tooltip while focused or hovered.
        const bool on_unstuck = g_unstuck_focus || (Pointing() && point.x >= kUnstuckX && point.x < kUnstuckX + kUnstuckW &&
                                                    point.y >= kUnstuckY && point.y < kUnstuckY + kUnstuckH);
        Plate(kUnstuckX, kUnstuckY, kUnstuckW, kUnstuckH, on_unstuck);
        Text("UNSTUCK", kUnstuckX + 7, kUnstuckY + 3, kUnstuckW - 14, true, 13);
        if (on_unstuck) {
            Text("Stuck? Moves Max to the nearest room centre.", 44, 80, 400, false, 11);
        }
    } else {
        Backdrop();
        // 0.0.0.29: the scrollbar is retail's own slider sprites, laid out in MenuOptionDraw.
        const auto &page = Pages()[g_screen.page];
        const int   count = static_cast<int>(page.rows.size());
        const int   first = g_screen.first[g_screen.page];
        Text("PC SETTINGS", 83, 55, 190, true, 18);
        Text(std::format("{} / {}", g_screen.page + 1, Pages().size()), 385, 56, 60, false, 14);
        for (int p = 0; p < kPages; ++p) {
            const int  x = kLeft + p * kTabStep;
            const bool selected = p == g_screen.page;
            Plate(x, 91, kTabStep - 3, 23, selected || (hit.kind == HitKind::Tab && hit.index == p));
            Text(Pages()[p].name, x + 4, 93, kTabStep - 9, selected, 13);
        }
        for (int row = first; row < std::min(count, first + kVisibleRows); ++row) {
            int         y = kRowY + (row - first) * kRowStep;
            const auto &item = page.rows[row];
            const bool  selected = g_screen.row[g_screen.page] == row;
            if (selected) {
                Fill(kLeft - 6, y, kRight - kLeft + 6, 23, 42, 33, 23);
                Text(">", kLeft - 5, y + 1, 12, true, 14);
            }
            const int label_fit = FitSize(item.label, LabelWidth(), kLabelSize, kLabelMin);
            const int label_size = label_fit ? label_fit : kLabelMin;
            Text(item.label, kLeft + 8, y + 1 + (kLabelSize - label_size) / 2, LabelWidth(), false, label_size);
            const int buttons = g_screen.binding == row ? 0 : ChoiceCount(item);
            if (buttons > 0) {
                const int current = item.choice(config);
                const int focus = selected ? FocusedChoice(g_screen) : -1;
                for (int i = 0; i < buttons; ++i) {
                    int bx = 0;
                    int bw = 0;
                    ChoiceBox(i, buttons, bx, bw);
                    ChoiceButton(item.choices[i], bx, y + 1, bw, 21, i == current);
                    const bool hovered = hit.kind == HitKind::Choice && hit.index == row && hit.direction == i;
                    if (i == focus || (hovered && focus < 0)) {
                        Dashed(bx - 1, y, bw + 2, 23);
                    }
                }
                continue;
            }
            Plate(kValueX, y + 1, kRight - kValueX, 21, selected);
            std::string value;
            if (g_screen.binding == row) {
                value = item.pad ? "Press a button..." : "Press a key...";
            } else {
                value = item.value(config);
            }
            Text(value, kValueX + 15, y + 2, kRight - kValueX - 29, selected, 14);
            if (selected && item.step) {
                Text("<", kValueX + 3, y + 2, 10, true, 14);
                Text(">", kRight - 11, y + 2, 10, true, 14);
            }
        }
        Text(std::format("{}-{} of {}", first + 1, std::min(first + kVisibleRows, count), count),
             332, 314, 103, false, 12);
        Plate(kLeft, 343, 105, 27, hit.kind == HitKind::Back);
        Text(g_screen.binding >= 0 ? "Cancel capture" : "Back to Options", kLeft + 5, 348, 96, false, 12);
        if (BindingPage(g_screen.page) && g_screen.binding < 0) {
            Plate(272, 343, kRight - 272, 27, hit.kind == HitKind::ResetBinding);
            Text(ButtonName("square", config) + ": Restore binding", 278, 348, kRight - 284, false, 12);
        }
        if (g_screen.save_failed) {
            Help("Could not save config.json. Settings work this session.\nCheck the folder above the saves; change a setting to retry.");
        } else if (DisplayGetWarning() != DisplayWarning::None) {
            Help("The display could not apply that mode.\nThe setting shows the mode the window kept.");
        } else if (g_screen.binding >= 0 && g_screen.page == kPadBindingsPage) {
            Help("Press a controller button or trigger. Escape or five\nseconds cancels. A button another one has swaps.");
        } else if (g_screen.binding >= 0) {
            Help("Press a key or mouse button. Escape cancels.\nEscape is reserved and cannot be bound.");
        } else {
            // 0.0.0.35a: a row whose label or option buttons still cannot show their whole text names them in full here.
            const auto &row = page.rows[g_screen.row[g_screen.page]];
            std::string help = row.help;
            if (FitSize(row.label, LabelWidth(), kLabelSize, kLabelMin) == 0) {
                help += "\n" + row.label + ".";
            }
            if (ChoicesTruncate(row)) {
                const int focus = FocusedChoice(g_screen);
                const int current = row.choice(config);
                const int shown = focus >= 0 ? focus : current;
                std::string list;
                for (size_t i = 0; i < row.choices.size(); ++i) {
                    list += (i ? " / " : "") + row.choices[i];
                }
                if (shown >= 0 && shown < static_cast<int>(row.choices.size())) {
                    help += "\nHighlighted: " + row.choices[shown] + ".";
                }
                help += " Choices: " + list + ".";
            }
            Help(help);
        }
        const auto *const confirm = LanguageCode > 0 ? "cross" : "circle";
        const auto *const cancel = LanguageCode > 0 ? "circle" : "cross";
        const std::string shortcuts = g_screen.binding >= 0 ? "Escape: Cancel capture" : ButtonName("l1", config) + "/" + ButtonName("r1", config) + ": Tab   " + ButtonName("l2", config) + "/" + ButtonName("r2", config) + ": Scroll page   " + ButtonName(confirm, config) + (ChoiceCount(page.rows[g_screen.row[g_screen.page]]) > 0 ? ": Select   " : ": Change   ") + ButtonName(cancel, config) + ": Back";
        Text(shortcuts, 53, 432, 404, true, 12);
    }
}

} // namespace options
