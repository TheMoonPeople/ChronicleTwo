#include <gtest/gtest.h>

#include <algorithm>
#include <cstdlib>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "mainloop.hpp"
#include "options/rows.hpp"
#include "options/screen.hpp"
#include "platform/input.hpp"
#include "snd_mngr.hpp"

namespace {
const options::Row &Find(std::string_view key) {
    for (const auto &page : options::Pages()) {
        for (const auto &row : page.rows) {
            if (row.key == key) {
                return row;
            }
        }
    }
    throw std::runtime_error("Missing settings row");
}
} // namespace

TEST(PcOptions, RequestedSettingsHaveUniqueRowsAndRoundTripTheirEdits) {
    const std::set<std::string> required{
        "video.fullscreen",
        "video.width",
        "video.vsync",
        "video.max_fps",
        "video.interpolation",
        "video.aspect",
        "video.ui_scale",
        "video.fov",
        "video.render_scale",
        "video.show_fps",
        "audio.master_volume",
        "audio.soundtrack",
        "audio.controller_volume",
        "input.mouse_sensitivity",
        "input.mouse_invert_y",
        "input.mouse_capture",
        "input.mouse_zoom",
        "input.camera_distance",
        "input.stick_sensitivity",
        "input.stick_invert_y",
        "input.haptics_strength",
        "input.glyph_device",
        "game.debug_mode",
        "game.language",
        "game.autosave",
        "game.skip_intro",
        "game.auto_use_event_item",
        "game.spheda_handicap",
        "game.floor_info_monsters",
        "game.more_monsters",
        "game.transformation_stats",
        "game.transformation_exp",
        "game.shared_badge_exp",
        "save.fast_time",
        "save.dof",
        "save.sound_mode",
        "save.message_speed",
        "save.captions",
        "save.map",
        "save.damage",
        "save.enemy_hp",
        "save.monster_name",
        "save.cursor_memory",
        "save.camera_pitch",
        "save.camera_rotation",
        "save.vibration",
    };
    std::set<std::string> actual;
    for (const auto &page : options::Pages()) {
        for (const auto &row : page.rows) {
            ASSERT_TRUE(actual.insert(row.key).second) << row.key;
            ASSERT_FALSE(row.help.empty()) << row.key;
            if (!row.step) {
                continue;
            }
            Config config;
            ASSERT_TRUE(options::StepRow(row, config, 1) || options::StepRow(row, config, -1)) << row.key;
            EXPECT_NE(config, Config{}) << row.key;
            EXPECT_EQ(ConfigParse(ConfigSerialize(config)), config) << row.key;
            EXPECT_DOUBLE_EQ(config.tick_rate, 60);
        }
    }
    for (const auto &key : required) {
        EXPECT_TRUE(actual.contains(key)) << key;
    }
}

TEST(PcOptions, EverySaveOptionHasOneRowWhoseButtonsReadBackAndReset) {
    int saved = 0;
    for (const auto &page : options::Pages()) {
        for (const auto &row : page.rows) {
            if (!row.get || row.step) {
                continue;
            }
            ++saved;
            EXPECT_GE(row.choices.size(), 2u) << row.key;
            Config           config;
            SV_CONFIG_OPTION save{};
            for (int choice = 0; std::cmp_less(choice, row.choices.size()); ++choice) {
                row.set(config, save, row.choices[choice].value);
                EXPECT_EQ(options::SelectedChoice(row, config, save), choice) << row.key;
            }
            EXPECT_EQ(config, Config{}) << row.key;
        }
    }
    EXPECT_EQ(saved, 13);
}

TEST(PcOptions, SwitchButtonsStoreTheirSettings) {
    for (const auto &page : options::Pages()) {
        for (const auto &row : page.rows) {
            if (!row.step || row.choices.empty()) {
                continue;
            }
            Config           config;
            SV_CONFIG_OPTION save{};
            row.set(config, save, 1);
            EXPECT_EQ(row.value(config), "On") << row.key;
            row.set(config, save, 1);
            EXPECT_EQ(options::SelectedChoice(row, config, save), 0) << row.key;
            row.set(config, save, 0);
            EXPECT_EQ(row.value(config), "Off") << row.key;
            EXPECT_EQ(options::SelectedChoice(row, config, save), 1) << row.key;
        }
    }
}

TEST(PcOptions, CameraInversionMatchesTheGameplayFlags) {
    Config           config;
    SV_CONFIG_OPTION save{};
    const auto      &rotation = Find("save.camera_rotation");
    const auto      &pitch = Find("save.camera_pitch");
    for (int choice : {0, 1}) {
        rotation.set(config, save, rotation.choices[choice].value);
        pitch.set(config, save, pitch.choices[choice].value);
        EXPECT_EQ(save.rot_normal, choice);
        EXPECT_EQ(save.eye_reverse, choice);
    }
}

TEST(PcOptions, HoverFromAnotherRowCannotSelectAMissingButton) {
    options::State state{.page = 1, .hovered = 2};
    state.row[state.page] = 1;
    ASSERT_EQ(options::SelectedRow(state).key, "save.sound_mode");
    EXPECT_EQ(options::SelectedCell(state, {}), 0);
}

TEST(PcOptions, EnemyHpCarriesTheAngerCounter) {
    const auto      &enemy_hp = Find("save.enemy_hp");
    Config           config;
    SV_CONFIG_OPTION save{};
    enemy_hp.set(config, save, 1);
    EXPECT_EQ(save.anger_counter, 1);
    enemy_hp.set(config, save, 0);
    EXPECT_EQ(save.anger_counter, 0);
}

TEST(PcOptions, ControllerVolumeTurnsTheSpeakerOffAtItsLowestStop) {
    const auto &volume = Find("audio.controller_volume");
    Config      config;
    volume.set_stop(config, 0);
    EXPECT_FALSE(config.dualsense_speaker);
    EXPECT_TRUE(options::StepRow(volume, config, 1));
    EXPECT_TRUE(config.dualsense_speaker);
    EXPECT_FLOAT_EQ(config.controller_volume, 0.1f);
    // A speaker turned off by hand reads as silent and comes back from the lowest stop.
    config = {.dualsense_speaker = false};
    EXPECT_EQ(volume.value(config), "0%");
    EXPECT_EQ(volume.stop(config), 0);
    EXPECT_FALSE(options::StepRow(volume, config, -1));
    EXPECT_TRUE(options::StepRow(volume, config, 1));
    EXPECT_TRUE(config.dualsense_speaker);
    EXPECT_FLOAT_EQ(config.controller_volume, 0.1f);
}

TEST(PcOptions, ButtonSymbolsStepThroughTheOriginalsAndEveryStyle) {
    const auto           &symbols = Find("input.glyph_device");
    Config                config;
    std::set<std::string> seen;
    EXPECT_EQ(symbols.value(config), "Auto");
    for (int n = 0; n < 11; ++n) {
        EXPECT_TRUE(seen.insert(symbols.value(config)).second);
        EXPECT_TRUE(options::StepRow(symbols, config, 1));
    }
    EXPECT_EQ(config, Config{});
    EXPECT_TRUE(options::StepRow(symbols, config, -1));
    EXPECT_EQ(symbols.value(config), "Original");
    EXPECT_FALSE(config.glyphs_new);
}

TEST(PcOptions, NamesCapitaliseOnlyTheirFirstWord) {
    const std::set<std::string_view> kept{"FPS", "EXP", "HP", "X", "Y"};
    std::vector<std::string>         names;
    for (const auto &page : options::Pages()) {
        names.emplace_back(page.name);
        for (const auto &row : page.rows) {
            names.push_back(row.label);
        }
    }
    for (const std::string &name : names) {
        for (auto space = name.find(' '); space != std::string::npos; space = name.find(' ', space + 1)) {
            const std::string_view word = std::string_view(name).substr(space + 1, name.find(' ', space + 1) - space - 1);
            EXPECT_TRUE(kept.contains(word) || word.front() < 'A' || word.front() > 'Z') << name;
        }
    }
}

TEST(PcOptions, ResettingASectionLeavesTheOthersAlone) {
    for (const auto &page : options::Pages()) {
        Config           config;
        SV_CONFIG_OPTION save{};
        SV_CONFIG_OPTION defaults{};
        for (const auto &every : options::Pages()) {
            options::ResetPage(every, config, defaults);
        }
        EXPECT_EQ(config, Config{}) << page.name;
        save = defaults;
        for (const auto &every : options::Pages()) {
            for (const auto &row : every.rows) {
                if (row.get && !row.step) {
                    row.set(config, save, row.choices[options::SelectedChoice(row, config, save) == 0 ? 1 : 0].value);
                } else if (row.step && !options::StepRow(row, config, 1)) {
                    options::StepRow(row, config, -1);
                }
            }
        }
        const Config           changed = config;
        const SV_CONFIG_OPTION changed_save = save;
        options::ResetPage(page, config, save);
        for (const auto &every : options::Pages()) {
            const bool own = &every == &page;
            for (const auto &row : every.rows) {
                if (row.get && !row.step) {
                    EXPECT_EQ(options::SelectedChoice(row, config, save), options::SelectedChoice(row, config, own ? defaults : changed_save)) << row.key;
                } else if (row.value) {
                    EXPECT_EQ(row.value(config), row.value(own ? Config{} : changed)) << row.key;
                }
            }
        }
    }
}

TEST(PcOptions, EveryTextIsTranslatedIntoTheGamesLanguages) {
    // Names that stay the same in every language.
    const std::set<std::string> names{"PS2", "PS3", "PS4", "PS5", "Xbox", "Switch", "Steam Deck", "Steam Controller",
                                      "L1", "R1", "L2", "R2", "L3", "R3", "Start", "Select"};
    const int                   language = LanguageCode;
    for (int code = LANG_FRENCH; code <= LANG_SPANISH; ++code) {
        LanguageCode = code;
        const auto expect_translated = [&](const std::string &english, std::string_view where) {
            const auto text = options::Translate(english);
            EXPECT_NE(text.data(), english.data()) << where << ": " << english;
            for (const char c : text) {
                // The game's font holds Latin-1, whose UTF-8 lead bytes are C2 and C3.
                EXPECT_LT(static_cast<unsigned char>(c), 0xC4) << text;
            }
        };
        for (const auto &page : options::Pages()) {
            expect_translated(page.name, "section");
            for (const auto &row : page.rows) {
                if (!names.contains(row.label)) {
                    expect_translated(row.label, row.key);
                }
                expect_translated(row.help, row.key);
                if (!row.value || !row.choices.empty() || row.stops != 0) {
                    continue;
                }
                Config config;
                for (int n = 0; n < 12; ++n) {
                    const std::string value = row.value(config);
                    if (std::ranges::none_of(value, [](char c) { return c >= '0' && c <= '9'; }) && !names.contains(value)) {
                        expect_translated(value, row.key);
                    }
                    options::StepRow(row, config, 1);
                }
            }
        }
    }
    LanguageCode = LANG_ENGLISH;
    EXPECT_EQ(options::Translate("Gameplay"), "Gameplay");
    LanguageCode = language;
}

TEST(PcOptions, FontTextUsesTheLanguagesEncoding) {
    const int language = LanguageCode;
    LanguageCode = LANG_ENGLISH;
    EXPECT_EQ(options::FontText("52°"), "52\x81\x8B");
    LanguageCode = LANG_FRENCH;
    EXPECT_EQ(options::FontText("Jeu à 52°"), "Jeu \xE0 52\xB0");
    LanguageCode = language;
}

TEST(PcOptions, SectionsWrapAndKeepTheirCursors) {
    const u32 sound = std::exchange(SystemSND_ID, static_cast<u32>(-1));
    ASSERT_EQ(options::Pages().size(), static_cast<std::size_t>(options::kPages));
    const std::vector<std::string> order{"Video", "Audio", "Controls", "Bindings", "Interface", "Gameplay"};
    EXPECT_TRUE(std::ranges::equal(options::Pages(), order, {}, [](const auto &page) { return std::string(page.name); }));
    EXPECT_STREQ(options::Pages()[options::kBindingsPage].name, "Bindings");
    options::State state;
    state.row[0] = 3;
    EXPECT_TRUE(options::SelectPage(state, -1));
    EXPECT_EQ(state.page, options::kPages - 1);
    EXPECT_EQ(state.row[state.page], 0);
    EXPECT_TRUE(options::SelectPage(state, options::kPages));
    EXPECT_EQ(state.page, 0);
    EXPECT_EQ(state.row[0], 3);
    // Selecting the section already shown changes nothing.
    EXPECT_FALSE(options::SelectPage(state, 0));
    SystemSND_ID = sound;
}

TEST(PcOptions, HitTestingFindsEveryControlOfTheShownRows) {
    options::State state;
    state.layout = {.x = 20, .y = -10, .list_y = -10 + options::kListTop, .bar_x = 20 + 446};
    const auto at = [&](float x, float y) { return options::HitTest(state, {.x = x + 20, .y = y - 10}); };
    for (int tab = 0; tab < options::kPages; ++tab) {
        const auto hit = at(options::kTabsLeft + (tab + 0.5f) * options::kTabStep, options::kTabsTop + 10);
        EXPECT_EQ(hit.target, options::Target::Tab);
        EXPECT_EQ(hit.index, tab);
    }
    EXPECT_EQ(at(options::kTabsLeft - 10, options::kTabsTop + 10).index, -1);
    EXPECT_EQ(at(options::kTabsLeft + options::kPages * options::kTabStep + 10, options::kTabsTop + 10).index, 1);
    EXPECT_EQ(at(options::kPromptLeft + 5, options::kPromptTop + 5).target, options::Target::None);
    EXPECT_EQ(at(options::kPromptLeft + options::kPromptStep + 5, options::kPromptTop + 5).target, options::Target::Defaults);
    EXPECT_EQ(at(options::kPromptLeft + 2 * options::kPromptStep + 5, options::kPromptTop + 5).target, options::Target::Back);
    EXPECT_EQ(at(448, 200).target, options::Target::ScrollBar);
    for (int page = 0; page < options::kPages; ++page) {
        state.page = page;
        const auto &rows = options::Pages()[page].rows;
        state.layout.list_y = -10.0f + options::RowsTop(page);
        for (int row = 0; row < std::min<int>(options::RowsShown(page), rows.size()); ++row) {
            const float y = options::RowsTop(page) + row * options::kRowStep + 12;
            EXPECT_EQ(at(100, y).index, row);
            EXPECT_EQ(at(100, y).cell, -1);
            const auto cells = options::Cells(rows[row]);
            for (int cell = 0; std::cmp_less(cell, cells.size()); ++cell) {
                if (cells[cell].w != 0) {
                    EXPECT_EQ(at(cells[cell].x + 2, y).cell, cell) << rows[row].key;
                    EXPECT_LE(cells[cell].x + cells[cell].w, options::kListRight) << rows[row].key;
                }
            }
        }
    }
    state.page = options::kBindingsPage;
    state.layout.list_y = -10.0f + options::RowsTop(state.page);
    // Scrolled four rows down, the first row shown is the fifth; while a key is awaited only Back acts.
    state.layout.list_y -= 4 * options::kRowStep;
    EXPECT_EQ(at(100, options::RowsTop(state.page) + 2).index, 4);
    EXPECT_EQ(at(100, options::kListTop + 2).target, options::Target::None);
    state.binding = 4;
    EXPECT_EQ(at(100, options::RowsTop(state.page) + 2).target, options::Target::None);
    EXPECT_EQ(at(options::kPromptLeft + 2 * options::kPromptStep + 5, options::kPromptTop + 5).target, options::Target::Back);
}

TEST(PcOptions, SectionsWithNoScrollBarRowsStopAtTheirLastRow) {
    options::State state;
    state.page = 1;
    state.layout.list_y = options::kListTop;
    state.layout.bar_x = 446;
    EXPECT_EQ(options::HitTest(state, {.x = 448, .y = 200}).target, options::Target::None);
    const float below = options::kListTop + static_cast<float>(options::Pages()[1].rows.size()) * options::kRowStep + 2;
    ASSERT_LT(below, options::kListBottom);
    EXPECT_EQ(options::HitTest(state, {.x = 100, .y = below}).target, options::Target::None);
}

TEST(PcOptions, SlidersReachBothEndsAndKeepAHandEditedValue) {
    const auto &volume = Find("audio.master_volume");
    const auto  plate = options::Cells(volume)[0];
    EXPECT_EQ(options::SliderStop(volume, plate.x - 50), 0);
    EXPECT_EQ(options::SliderStop(volume, plate.x + plate.w + 50), volume.stops - 1);
    Config config;
    for (int stop = 0; stop < volume.stops; ++stop) {
        volume.set_stop(config, stop);
        EXPECT_EQ(volume.stop(config), stop);
    }
    EXPECT_FLOAT_EQ(config.master_volume, 1.0f);
    config.master_volume = 0.52f;
    EXPECT_EQ(volume.stop(config), 10);
    EXPECT_FLOAT_EQ(config.master_volume, 0.52f);
}

TEST(PcOptions, FieldOfViewAndRenderScaleNameTheirZeroAndStepThroughPresets) {
    Config      config;
    const auto &fov = Find("video.fov");
    EXPECT_EQ(fov.value(config), "Original");
    EXPECT_TRUE(options::StepRow(fov, config, 1));
    EXPECT_EQ(config.fov, 40.0f);
    EXPECT_EQ(fov.value(config), "40°");
    config.fov = 50.0f;
    EXPECT_TRUE(options::StepRow(fov, config, 1));
    EXPECT_EQ(config.fov, 56.0f);
    config.fov = 50.0f;
    EXPECT_TRUE(options::StepRow(fov, config, -1));
    EXPECT_EQ(config.fov, 48.0f);
    const auto &scale = Find("video.render_scale");
    EXPECT_EQ(scale.value(config), "Auto");
    EXPECT_TRUE(options::StepRow(scale, config, 1));
    EXPECT_EQ(config.render_scale, 0.75f);
    EXPECT_EQ(scale.value(config), "360p");
    EXPECT_EQ(config.fov, 48.0f);
}

TEST(PcOptions, CustomNumbersMoveToAdjacentPresetsWithoutChangingOtherSettings) {
    Config config;
    config.max_fps = 137;
    config.mouse_sensitivity = .123f;
    const auto &cap = Find("video.max_fps");
    EXPECT_EQ(cap.value(config), "137 FPS");
    EXPECT_TRUE(options::StepRow(cap, config, 1));
    EXPECT_EQ(config.max_fps, 144);
    EXPECT_FLOAT_EQ(config.mouse_sensitivity, .123f);
    config.max_fps = 137;
    EXPECT_TRUE(options::StepRow(cap, config, -1));
    EXPECT_EQ(config.max_fps, 120);
    config.max_fps = 0;
    EXPECT_FALSE(options::StepRow(cap, config, -1));
    EXPECT_EQ(cap.value(config), "Unlimited");
}

TEST(PcOptions, BooleanAndEnumChoicesWrapInBothDirections) {
    Config config;
    EXPECT_TRUE(options::StepRow(Find("video.fullscreen"), config, -1));
    EXPECT_TRUE(config.fullscreen);
    EXPECT_TRUE(options::StepRow(Find("video.fullscreen"), config, 1));
    EXPECT_FALSE(config.fullscreen);
    EXPECT_TRUE(options::StepRow(Find("video.vsync"), config, -1));
    EXPECT_EQ(config.present_mode, ConfigPresentMode::Immediate);
    EXPECT_EQ(Find("video.vsync").value(config), "Off");
    EXPECT_TRUE(options::StepRow(Find("video.vsync"), config, 1));
    EXPECT_EQ(config.present_mode, ConfigPresentMode::Fifo);
    EXPECT_EQ(Find("video.vsync").value(config), "On");
}

TEST(PcOptions, ResolutionsKeepDesktopAndCustomSizeAndDeduplicateDisplayModes) {
    const DisplayModeSize modes[]{
        {.width = 1920, .height = 1080},
        {.width = 1920, .height = 1080},
        {.width = 2560, .height = 1440},
        {.width = 320,  .height = 200 }
    };
    const auto sizes = options::ResolutionList(modes, 1234, 789);
    EXPECT_EQ(sizes.front().width, 0);
    EXPECT_EQ(sizes.front().height, 0);
    EXPECT_EQ(std::ranges::count_if(sizes, [](auto s) { return s.width == 1920 && s.height == 1080; }), 1);
    EXPECT_TRUE(std::ranges::any_of(sizes, [](auto s) { return s.width == 1234 && s.height == 789; }));
    EXPECT_FALSE(std::ranges::any_of(sizes, [](auto s) { return s.width == 320; }));
}

TEST(PcOptions, EscapeAndWholeAxesCannotBeBoundAndResetOnlyTouchesOneAction) {
    Config config;
    config.key_bindings = {
        {.action = "circle", .keys = {"Q"}}
    };
    EXPECT_FALSE(options::SetBinding(config, "cross", "Escape"));
    EXPECT_FALSE(options::SetBinding(config, "cross", "ESCAPE"));
    EXPECT_FALSE(options::SetBinding(config, "cross", "not a key"));
    EXPECT_FALSE(options::SetBinding(config, "lx", "K"));
    EXPECT_FALSE(options::SetBinding(config, "missing", "K"));
    EXPECT_EQ(config.key_bindings.size(), 1);
    ASSERT_TRUE(options::SetBinding(config, "cross", "K"));
    ASSERT_TRUE(options::SetBinding(config, "cross", "Mouse3"));
    EXPECT_EQ(config.key_bindings.size(), 2);
    EXPECT_EQ(config.key_bindings[1].keys, std::vector<std::string>{"Mouse3"});
    options::ResetBinding(config, "cross");
    ASSERT_EQ(config.key_bindings.size(), 1);
    EXPECT_EQ(config.key_bindings[0].action, "circle");
}

TEST(PcOptions, CaptureSkipsItsOpeningKeyAndOnlyTakesNewPresses) {
    InputApplyConfig(Config{});
    InputKeyboardMouse devices;
    devices.keys = {InputScancodeFromName("Space")};
    InputSetScriptedDevices(devices);
    InputBeginBindCapture();
    EXPECT_TRUE(InputTakeBindKey(false).empty());
    InputSetScriptedDevices({});
    EXPECT_TRUE(InputTakeBindKey(false).empty());
    devices.keys = {InputScancodeFromName("K")};
    InputSetScriptedDevices(devices);
    const auto key = InputTakeBindKey(false);
    EXPECT_EQ(key, "K");
    Config config;
    EXPECT_TRUE(options::SetBinding(config, "cross", key));
    EXPECT_TRUE(InputBindSourceHeld(key));
    EXPECT_TRUE(InputTakeBindKey(false).empty());
    InputSetScriptedDevices({});
    EXPECT_FALSE(InputBindSourceHeld(key));
}

TEST(PcOptions, ControllerBindingsAreASetApartThatSwapsOnConflict) {
    ASSERT_EXIT(
        {
            using Names = std::vector<std::string>;
            InputApplyConfig(Config{});
            EXPECT_EQ(InputPadBindingNames("cross"), Names{"a"});
            EXPECT_EQ(InputPadBindingNames("l2"), Names{"lefttrigger"});
            EXPECT_EQ(InputPadBindingNames("select"), Names{"touchpad"});
            EXPECT_EQ(InputPadBindingNames("quick_loadout"), Names{"dpdown"});
            EXPECT_EQ(InputPadBindingNames("debug_menu"), Names{"paddle1"});
            EXPECT_TRUE(InputPadBindingNames("lx-").empty());
            EXPECT_EQ(Find("input.bindings.quick_loadout").label, "Quick loadout");
            EXPECT_TRUE(Find("input.bindings.quick_loadout").pad);

            Config config;
            EXPECT_FALSE(options::SetPadBinding(config, "lx-", "a"));
            EXPECT_FALSE(options::SetPadBinding(config, "cross", "not a button"));
            EXPECT_FALSE(options::SetPadBinding(config, "cross", "a"));
            EXPECT_TRUE(config.pad_bindings.empty());
            // Circle gives up b and takes Cross's a.
            ASSERT_TRUE(options::SetPadBinding(config, "cross", "b"));
            ASSERT_EQ(config.pad_bindings.size(), 2);
            EXPECT_EQ(config.pad_bindings[1].action, "circle");
            EXPECT_EQ(config.pad_bindings[1].keys, Names{"a"});
            EXPECT_TRUE(config.key_bindings.empty());
            EXPECT_EQ(ConfigParse(ConfigSerialize(config)), config);
            // A host action shares a button with a pad button.
            ASSERT_TRUE(options::SetPadBinding(config, "quick_loadout", "leftstick"));
            EXPECT_EQ(config.pad_bindings.size(), 3);
            InputApplyConfig(config);
            EXPECT_EQ(InputPadBindingNames("cross"), Names{"b"});
            EXPECT_EQ(InputPadBindingNames("l3"), Names{"leftstick"});
            EXPECT_EQ(InputPadGlyphAction("cross"), "circle");
            EXPECT_EQ(InputPadGlyphAction("circle"), "cross");
            EXPECT_EQ(InputPadGlyphAction("square"), "square");
            config.glyph_device = ConfigGlyphDevice::Xbox;
            EXPECT_EQ(options::PadButtonName("b", config), "B");
            config.glyph_device = ConfigGlyphDevice::Switch;
            EXPECT_EQ(options::PadButtonName("a", config), "B");
            config.glyph_device = ConfigGlyphDevice::Ps5;
            EXPECT_EQ(options::PadButtonName("back", config), "Create");

            // Cross takes a back, and Circle, left without a button, its b.
            options::ResetPadBinding(config, "cross");
            InputApplyConfig(config);
            EXPECT_EQ(InputPadBindingNames("cross"), Names{"a"});
            EXPECT_EQ(InputPadBindingNames("circle"), Names{"b"});
            InputApplyConfig(Config{});
            std::_Exit(testing::Test::HasFailure() ? 1 : 0);
        },
        testing::ExitedWithCode(0), "");
}

TEST(PcOptions, ZoomResetHasAVisibleRebindableRow) {
    const auto &row = Find("input.bindings.zoom_reset");
    EXPECT_EQ(row.label, "Reset zoom");
    EXPECT_EQ(row.action, "zoom_reset");
    Config config;
    EXPECT_TRUE(options::SetBinding(config, row.action, "K"));
}

TEST(PcOptions, TimingRowIsAbsentAndOtherSettingsRemain) {
    EXPECT_EQ(options::Pages().size(), static_cast<std::size_t>(options::kPages));
    for (const auto &page : options::Pages()) {
        for (const auto &row : page.rows) {
            EXPECT_NE(row.key, "game.timing");
            EXPECT_NE(row.key, "game.tick_rate");
        }
    }
    Config config;
    EXPECT_TRUE(options::StepRow(Find("audio.master_volume"), config, -1));
    EXPECT_FLOAT_EQ(config.master_volume, 0.95f);
    EXPECT_TRUE(options::StepRow(Find("video.fullscreen"), config, 1));
    EXPECT_TRUE(config.fullscreen);
    EXPECT_DOUBLE_EQ(config.tick_rate, 60);
}
