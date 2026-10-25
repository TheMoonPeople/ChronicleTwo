#pragma once

#include <functional>
#include <span>
#include <string>
#include <vector>

#include "platform/config.hpp"
#include "platform/window.hpp"

namespace options {

struct Row {
    std::string                                key;
    std::string                                label;
    std::string                                help;
    std::function<std::string(const Config &)> value;
    std::function<void(Config &, int)>         step;
    std::string                                action;
    bool                                       pad = false; /**< Selects the action's controller binding. */
    // 0.0.0.29: rows with two or three values show retail-style side-by-side buttons (ON|OFF, 1|2|3).
    std::vector<std::string>                   choices;
    std::function<int(const Config &)>         choice; /**< Index of the current value in choices, or -1. */
    std::function<void(Config &, int)>         choose; /**< Sets the value at an index of choices. */
};

struct Page {
    const char      *name;
    std::vector<Row> rows;
};

std::span<const Page> Pages();
bool                  StepRow(const Row &row, Config &config, int direction);
// 0.0.0.29: number of side-by-side choice buttons (0 for a many-valued or action row).
int                   ChoiceCount(const Row &row);
// Sets choice index; false when out of range or unchanged.
bool                  ChooseRow(const Row &row, Config &config, int index);
bool                  SetBinding(Config &config, std::string_view action, std::string_view key);
void                  ResetBinding(Config &config, std::string_view action);
/**
 * Binds a controller button to an action and swaps conflicting pad-button bindings.
 */
bool SetPadBinding(Config &config, std::string_view action, std::string_view button);
/**
 * Restores an action's default controller buttons and swaps conflicting pad-button bindings.
 */
void ResetPadBinding(Config &config, std::string_view action);
/**
 * Names a physical controller button using the configured glyph style.
 */
std::string                  PadButtonName(std::string_view button, const Config &config);
std::vector<DisplayModeSize> ResolutionList(std::span<const DisplayModeSize> modes, int width, int height);
void                         ListResolutions();
// Names for the PC page's prompts, including keyboard rebinding and forced controller families.
std::string ButtonName(std::string_view action, const Config &config);

} // namespace options
