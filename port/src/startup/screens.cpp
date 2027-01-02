#include "startup/screens.hpp"

#ifndef __SWITCH__
#include "kazarov_bridge/rust/lib.h"
#endif

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <format>
#include <future>
#include <memory>
#include <mutex>
#include <thread>
#include <utility>

#include "gfx/gfx.hpp"
#include "log/log.hpp"
#include "platform/firstrun.hpp"
#include "platform/input.hpp"
#include "platform/input_startup.hpp"
#include "platform/mouse.hpp"
#include "platform/paths.hpp"
#include "platform/settings.hpp"
#include "platform/window.hpp"

namespace startup {
namespace {

using Clock = std::chrono::steady_clock;

// Cells of the textures, in texels.
constexpr Area kScreenCell{.w = 512.0f, .h = 416.0f};
constexpr Area kLeatherCell{.w = 512.0f, .h = 480.0f};
constexpr Area kLogoCell{.x = 104.0f, .y = 6.0f, .w = 324.0f, .h = 328.0f};
constexpr Area kTitleCell{.x = 1.0f, .y = 32.5f, .w = 229.0f, .h = 32.5f};
constexpr Area kButtonCell{.x = 154.5f, .y = 1.0f, .w = 100.5f, .h = 30.0f};
constexpr Area kButtonEdge{.x = 18.0f, .y = 14.0f, .w = 18.0f, .h = 14.0f};
constexpr Area kHandCell{.x = 60.0f, .w = 40.0f, .h = 24.0f};
constexpr Area kPanelTop{.w = 96.0f, .h = 54.0f};
constexpr Area kPanelSlot{.y = 54.0f, .w = 96.0f, .h = 30.0f};
constexpr Area kPanelBottom{.y = 84.0f, .w = 96.0f, .h = 40.0f};
constexpr Area kSlotCell{.x = 116.0f, .w = 12.0f, .h = 12.0f};
constexpr Area kBarCell{.x = 110.0f, .y = 1.0f, .w = 4.0f, .h = 10.0f};

// Places in the menus' space.
constexpr Area  kTitle{.x = 126.0f, .y = 26.0f, .w = 260.0f, .h = 38.0f};
constexpr Area  kMessage{.x = 61.0f, .y = 82.0f, .w = 390.0f, .h = 130.0f};
constexpr Area  kProgress{.x = 76.0f, .y = 336.0f, .w = 360.0f, .h = 116.0f};
constexpr Area  kStatus{.x = 66.0f, .y = 428.0f, .w = 380.0f, .h = 40.0f};
constexpr Area  kButton{.x = 146.0f, .y = 244.0f, .w = 220.0f, .h = 36.0f};
constexpr float kButtonStep = 48.0f;
constexpr float kPanelInset = 26.0f;

constexpr auto kShaderDelay = std::chrono::milliseconds(150);
constexpr auto kShaderInterval = std::chrono::milliseconds(33);
constexpr auto kPaintingTime = std::chrono::seconds(8);
constexpr auto kFadeTime = std::chrono::seconds(1);
// A taller window is drawn at this height and enlarged, which keeps the menu's motion smooth.
constexpr float kMaxHeight = 1440.0f;

constexpr std::array<std::string_view, kSetupButtons> kButtonText = {"Choose disc image", "Choose disc folder", "Quit"};

/**
 * Draws the brown panel without its progress slot, or with it at a height below the panel's top.
 */
void Panel(Canvas &canvas, const Art &art, const Area &dest, std::optional<float> slot) {
    const auto body = [&](const Area &at, Tint tint) {
        constexpr float side = 32.0f;
        const float     split = slot.value_or(at.h - kPanelBottom.h);
        canvas.Frame(art, {.x = at.x, .y = at.y, .w = at.w, .h = split}, kPanelTop, {.x = side, .y = 26.0f, .w = side, .h = 2.0f}, tint);
        float y = at.y + split;
        if (slot) {
            canvas.Frame(art, {.x = at.x, .y = y, .w = at.w, .h = kPanelSlot.h}, kPanelSlot, {.x = side, .y = 1.0f, .w = side, .h = 1.0f}, tint);
            y += kPanelSlot.h;
        }
        canvas.Frame(art, {.x = at.x, .y = y, .w = at.w, .h = at.y + at.h - y}, kPanelBottom, {.x = side, .y = 1.0f, .w = side, .h = 30.0f}, tint);
    };
    body({.x = dest.x + 4.0f, .y = dest.y + 4.0f, .w = dest.w, .h = dest.h}, {.light = 0.0f, .alpha = 0.35f});
    body(dest, {});
}

/**
 * Shows canvases in the game's window without needing a compiled shader.
 */
class Presenter {
public:
    Presenter() = default;
    Presenter(const Presenter &) = delete;
    Presenter &operator=(const Presenter &) = delete;

    ~Presenter() { Release(); }

    /**
     * Makes a black canvas that covers the window.
     */
    [[nodiscard]] static Canvas Blank() {
        const gfx::LogicalMapping mapping = gfx::GetLogicalMapping(gfx::kMainTarget);
        const gfx::LogicalRect    shown = gfx::VisibleLogicalRect(gfx::kMainTarget);
        const float               reduce = std::min(1.0f, kMaxHeight / (shown.h * mapping.scale_y));
        return {
            std::max(1, static_cast<int>(std::lround(shown.w * mapping.scale_x * reduce))),
            std::max(1, static_cast<int>(std::lround(shown.h * mapping.scale_y * reduce))),
            {.x = shown.x, .y = shown.y, .w = shown.w, .h = shown.h}
        };
    }

    /**
     * Presents a canvas, or reports false while the window cannot show one.
     */
    bool Show(const Canvas &canvas) {
        const auto width = static_cast<std::uint32_t>(canvas.Width());
        const auto height = static_cast<std::uint32_t>(canvas.Height());
        const auto info = gfx::GetTextureInfo(texture);
        if (texture == gfx::kNullTexture || !info || info->pixel_width != width || info->pixel_height != height) {
            Release();
            texture = gfx::CreateTexture({.width = width, .height = height});
        }
        if (texture == gfx::kNullTexture || !gfx::BeginFrame()) {
            return false;
        }
        const Area &view = canvas.View();
        const int   left = static_cast<int>(std::floor(view.x));
        const int   top = static_cast<int>(std::floor(view.y));
        gfx::UpdateTexture(texture, 0, 0, 0, width, height, canvas.Pixels().data());
        gfx::BlitTexture(texture, {.x = 0, .y = 0, .w = canvas.Width(), .h = canvas.Height()}, gfx::kMainTarget,
                         {.x = left, .y = top, .w = static_cast<int>(std::ceil(view.x + view.w)) - left, .h = static_cast<int>(std::ceil(view.y + view.h)) - top}, gfx::Filter::Linear);
        gfx::EndFrame();
        return true;
    }

    /**
     * Blacks out both images the game's first frames can sample.
     */
    static void Black() {
        constexpr std::uint8_t black[4] = {0, 0, 0, 0x80};
        for (int i = 0; i < 2; ++i) {
            if (gfx::BeginFrame()) {
                gfx::Clear(true, black, false, 0.0f);
                gfx::EndFrame();
            }
        }
    }

private:
    void Release() {
        if (texture != gfx::kNullTexture) {
            gfx::DestroyTexture(std::exchange(texture, gfx::kNullTexture));
        }
    }

    gfx::TextureHandle texture = gfx::kNullTexture; /**< Texture the canvas is copied through. */
};

/**
 * Holds the shader screen while the renderer starts.
 */
struct ShaderScreen {
    Clock::time_point     opened = Clock::now(); /**< When the renderer first reported progress. */
    Clock::time_point     shown;                 /**< When the screen was last presented. */
    Art                   panel;                 /**< Progress panel. */
    std::optional<Canvas> backdrop;              /**< Everything behind the panel, drawn once. */
    Presenter             presenter;             /**< Shows the screen. */
};

std::unique_ptr<ShaderScreen> shader_screen;

} // namespace

SetupArt LoadSetupArt() {
    return {.backdrop = LoadArt("textures/title/hddb_0.png"), .menu = LoadArt("textures/menu/1/frametex_1.png"), .panel = LoadArt("textures/menu/eventdl_0.png")};
}

Area SetupButtonArea(SetupButton button) {
    return {.x = kButton.x, .y = kButton.y + static_cast<float>(button) * kButtonStep, .w = kButton.w, .h = kButton.h};
}

void DrawSetup(Canvas &canvas, const SetupArt &art, const SetupView &view) {
    canvas.Frame(art.menu, kTitle, kTitleCell, {.x = 24.0f, .y = 10.0f, .w = 24.0f, .h = 10.0f});
    canvas.Text("Game Setup", kTitle.x, kTitle.y + 8.0f, kTitle.w, 23.0f, Align::Centre);

    Panel(canvas, art.panel, kMessage, std::nullopt);
    const float width = kMessage.w - 2.0f * kPanelInset;
    float       y = kMessage.y + 28.0f;
    const auto  lines = [&](std::string_view text, std::size_t most, float light) {
        for (const std::string &line : WrapText(text, width, 17.0f, most)) {
            canvas.Text(line, kMessage.x + kPanelInset, y, width, 17.0f, Align::Left, light);
            y += 21.0f;
        }
    };
    if (view.error.empty()) {
        lines("The game needs the files from your Dark Chronicle disc. Choose an image of the disc, or a folder holding its files.", 3, 1.0f);
        y += 6.0f;
        lines("You can also drop it on this window. This is only done once.", 1, 0.8f);
    } else {
        lines("The files could not be extracted.", 1, 1.0f);
        y += 4.0f;
        lines(view.error, 3, 0.8f);
    }

    for (int i = 0; i < kSetupButtons; ++i) {
        const auto  button = static_cast<SetupButton>(i);
        const bool  selected = button == view.selected;
        const Area  at = SetupButtonArea(button);
        const float light = selected ? 1.0f : 0.7f;
        canvas.Frame(art.menu, at, kButtonCell, kButtonEdge, {.light = light});
        canvas.Text(kButtonText[i], at.x, at.y + 8.0f, at.w, 19.0f, Align::Centre, light);
        if (selected) {
            // The hand sways as the retail installer's does.
            const float sway = view.seconds * 60.0f * 0.05235988f;
            canvas.Sprite(art.menu, {.x = at.x - 46.0f + 4.0f * std::cos(sway), .y = at.y + 6.0f + 2.0f * std::sin(2.0f * sway), .w = kHandCell.w, .h = kHandCell.h}, kHandCell);
        }
    }
}

void DrawProgress(Canvas &canvas, const Art &panel, std::string_view heading, std::string_view figure, float fraction, std::string_view detail) {
    constexpr float slot = 46.0f;
    const float     bar_y = kProgress.y + slot;
    const float     width = kProgress.w - 2.0f * kPanelInset;
    Panel(canvas, panel, kProgress, slot);
    // The panel's slot is open, so its inside is drawn within the rim.
    const Area inside{.x = kProgress.x + 21.0f, .y = bar_y + 8.0f, .w = kProgress.w - 42.0f, .h = 14.0f};
    canvas.Sprite(panel, inside, kSlotCell);
    canvas.Sprite(panel, {.x = inside.x + 1.0f, .y = inside.y + 1.5f, .w = (inside.w - 2.0f) * std::clamp(fraction, 0.0f, 1.0f), .h = inside.h - 3.0f}, kBarCell);
    canvas.Text(heading, kProgress.x + kPanelInset, kProgress.y + 25.0f, width * 0.7f, 18.0f);
    canvas.Text(figure, kProgress.x + kPanelInset, kProgress.y + 25.0f, width, 18.0f, Align::Right);
    canvas.Text(detail, kProgress.x + kPanelInset, bar_y + 29.0f, width, 15.0f, Align::Left, 0.85f);
}

void DrawExtraction(Canvas &canvas, const SetupArt &art, std::string_view stage, float fraction) {
    constexpr float            inset = 22.0f;
    constexpr Area             bar{.x = kStatus.x + inset, .y = kStatus.y + 25.0f, .w = kStatus.w - 2.0f * inset, .h = 4.0f};
    constexpr float            text_y = kStatus.y + 8.0f;
    constexpr float            text_size = 13.0f;
    constexpr std::string_view ellipsis = "\u2026";
    // The game's typeface draws an ellipsis as raised dots.
    if (stage.ends_with(ellipsis)) {
        stage.remove_suffix(ellipsis.size());
    }
    canvas.Frame(art.menu, kStatus, kButtonCell, kButtonEdge);
    canvas.Text(stage, bar.x, text_y, bar.w * 0.85f, text_size);
    canvas.Text(std::format("{}%", static_cast<int>(fraction * 100.0f)), bar.x, text_y, bar.w, text_size, Align::Right);
    canvas.Fill(bar, 0.0f, 0.6f);
    canvas.Sprite(art.panel, {.x = bar.x, .y = bar.y, .w = bar.w * std::clamp(fraction, 0.0f, 1.0f), .h = bar.h}, kBarCell);
}

void DrawShaderBackdrop(Canvas &canvas) {
    canvas.Backdrop(LoadArt("textures/menu/1/op_bg_0.png"), kLeatherCell);
    canvas.Sprite(LoadArt("textures/title/title1_0.png"), {.x = 106.0f, .y = 14.0f, .w = 300.0f, .h = 304.0f}, kLogoCell);
}

std::optional<std::filesystem::path> DiscSource(const std::filesystem::path &chosen) {
    std::error_code error;
    if (std::filesystem::is_regular_file(chosen, error)) {
        return chosen;
    }
    if (!std::filesystem::is_directory(chosen, error)) {
        return std::nullopt;
    }
    std::vector<std::filesystem::path> images;
    for (const auto &entry : std::filesystem::directory_iterator(chosen, error)) {
        const std::string name = PathsDisplay(entry.path().filename());
        if (SDL_strcasecmp(name.c_str(), "DATA.DAT") == 0) {
            return chosen;
        }
        if (SDL_strcasecmp(PathsDisplay(entry.path().extension()).c_str(), ".iso") == 0 && entry.is_regular_file(error)) {
            images.push_back(entry.path());
        }
    }
    return images.size() == 1 ? images.front() : chosen;
}

void ShowShaderProgress(std::uint32_t done, std::uint32_t total) {
    if (shader_screen == nullptr) {
        shader_screen = std::make_unique<ShaderScreen>();
    }
    ShaderScreen &screen = *shader_screen;
    const auto    now = Clock::now();
    if (total == 0 || now - screen.opened < kShaderDelay || now - screen.shown < kShaderInterval) {
        return;
    }
    if (!screen.backdrop) {
        screen.panel = LoadArt("textures/menu/eventdl_0.png");
        screen.backdrop = Presenter::Blank();
        DrawShaderBackdrop(*screen.backdrop);
    }
    // Without the shipped textures, as on Switch, the window stays black until the game starts.
    if (screen.panel.rgba.empty()) {
        return;
    }
    Canvas      canvas = *screen.backdrop;
    const float fraction = static_cast<float>(done) / static_cast<float>(total);
    DrawProgress(canvas, screen.panel, "Compiling shaders", std::format("{}%", static_cast<int>(fraction * 100.0f)), fraction, std::format("{} of {}", done, total));
    screen.presenter.Show(canvas);
    screen.shown = Clock::now();
}

void CloseShaderProgress() {
    if (shader_screen != nullptr && shader_screen->shown != Clock::time_point{}) {
        Presenter::Black();
    }
    shader_screen.reset();
}

#ifndef __SWITCH__

namespace {

/**
 * Receives what the system's file dialogs and dropped files deliver, which may be from another thread.
 */
struct Chosen {
    std::mutex                           mutex;          /**< Guards the other fields. */
    std::optional<std::filesystem::path> path;           /**< Path chosen and not yet taken. */
    std::string                          error;          /**< Why a dialog could not open, or empty. */
    bool                                 dialog = false; /**< Whether a dialog is open. */
};

Chosen chosen;

void SDLCALL DialogDone(void * /*user*/, const char *const *files, int /*filter*/) {
    const std::scoped_lock lock(chosen.mutex);
    chosen.dialog = false;
    if (files == nullptr) {
        chosen.error = std::format("The file chooser could not open: {}. Drop the disc image on this window instead.", SDL_GetError());
    } else if (files[0] != nullptr) {
        chosen.path = PathsFromUtf8(files[0]);
    }
}

void TakeDrop(const SDL_Event &event) {
    if (event.type == SDL_EVENT_DROP_FILE && event.drop.data != nullptr) {
        const std::scoped_lock lock(chosen.mutex);
        chosen.path = PathsFromUtf8(event.drop.data);
    }
}

void OpenDialog(SetupButton button) {
    {
        const std::scoped_lock lock(chosen.mutex);
        if (std::exchange(chosen.dialog, true)) {
            return;
        }
    }
    static constexpr SDL_DialogFileFilter filters[] = {
        {.name = "Disc image", .pattern = "iso"}
    };
    if (button == SetupButton::Image) {
        SDL_ShowOpenFileDialog(DialogDone, nullptr, WindowHandle(), filters, 1, nullptr, false);
    } else {
        SDL_ShowOpenFolderDialog(DialogDone, nullptr, WindowHandle(), nullptr, false);
    }
}

/**
 * Starts the extraction, whose result is the reason it failed or empty.
 */
std::future<std::string> StartExtraction(const std::filesystem::path &source, const std::filesystem::path &root) {
    CT_LOG_INFO(Main, "Extracting game data from {}", PathsDisplay(source));
    return std::async(std::launch::async, [source = PathsDisplay(source), root] {
        try {
            // The game runs the scripts' Luau modules, so the compiled scripts are not published.
            kazarov::extract_tracked_with_script_policy(source, PathsDisplay(root), std::clamp(std::thread::hardware_concurrency(), 1u, 32u), kazarov::ScriptPublicationPolicy::LuauOnly);
            return FirstRunDataMissing(root) ? std::string("The extraction finished without current game data.") : std::string{};
        } catch (const std::exception &error) {
            return std::string(error.what());
        }
    });
}

/**
 * Cycles through the paintings the retail hard disk installer shows while it copies.
 */
class Paintings {
public:
    /**
     * Gives the picture to show now on a blank canvas's size, faded from the previous one.
     */
    const Canvas &Step(const Canvas &blank) {
        const auto now = Clock::now();
        if (!shown || shown->Width() != blank.Width() || shown->Height() != blank.Height()) {
            shown = Load(blank);
            next.reset();
            turned = now;
        }
        if (now - turned < kPaintingTime) {
            return *shown;
        }
        if (!next) {
            number = (number + 1) % 10;
            next = Load(blank);
            turned = now - kPaintingTime;
        }
        const float fade = std::chrono::duration<float>(now - turned - kPaintingTime) / std::chrono::duration<float>(kFadeTime);
        if (fade >= 1.0f) {
            shown = std::move(*next);
            next.reset();
            turned = now;
            return *shown;
        }
        mixed = shown;
        mixed->Blend(*next, fade);
        return *mixed;
    }

private:
    [[nodiscard]] Canvas Load(Canvas canvas) const {
        canvas.Backdrop(LoadArt(std::format("textures/title/hdd{}_{}.png", number / 5, number % 5)), kScreenCell);
        return canvas;
    }

    int                   number = 0; /**< Painting shown, or fading in. */
    Clock::time_point     turned;     /**< When the shown painting was fully in. */
    std::optional<Canvas> shown;      /**< Painting shown. */
    std::optional<Canvas> next;       /**< Painting fading in. */
    std::optional<Canvas> mixed;      /**< Mix of the two during a fade. */
};

/**
 * Finds the button under the mouse.
 */
std::optional<SetupButton> ButtonUnder(float mouse_x, float mouse_y) {
    int width = 0;
    int height = 0;
    if (!WindowSize(width, height) || width <= 0 || height <= 0) {
        return std::nullopt;
    }
    const gfx::LogicalMapping mapping = gfx::GetLogicalMapping(gfx::kMainTarget);
    const float               x = (mouse_x / static_cast<float>(width) * static_cast<float>(mapping.pixel_width) - mapping.offset_x) / mapping.scale_x;
    const float               y = (mouse_y / static_cast<float>(height) * static_cast<float>(mapping.pixel_height) - mapping.offset_y) / mapping.scale_y;
    for (int i = 0; i < kSetupButtons; ++i) {
        const Area at = SetupButtonArea(static_cast<SetupButton>(i));
        if (x >= at.x && x < at.x + at.w && y >= at.y && y < at.y + at.h) {
            return static_cast<SetupButton>(i);
        }
    }
    return std::nullopt;
}

} // namespace

bool RunSetup(const std::filesystem::path &root) {
    static bool hooked = false;
    if (!std::exchange(hooked, true)) {
        WindowAddEventHook(TakeDrop);
    }
    // The menu is pointed at with the system's own cursor, so the mouse is not captured while it is open.
    MouseConfigure(false, {});
    InputSetMenuNavigation(true);

    const SetupArt           art = LoadSetupArt();
    const auto               opened = Clock::now();
    Presenter                presenter;
    Paintings                paintings;
    std::optional<Canvas>    backdrop;
    std::future<std::string> worker;
    SetupView                view;
    std::uint16_t            held = 0xFFFF;
    std::uint32_t            mouse_held = ~0u;
    float                    mouse_x = -1.0f;
    float                    mouse_y = -1.0f;
    bool                     ready = false;
    while (!ready) {
        const bool open = WindowPollEvents();
        InputPoll();
        Canvas canvas = Presenter::Blank();
        if (worker.valid()) {
            // The window stays until the worker finishes, which must not be cut off while it writes.
            if (worker.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
                view.error = worker.get();
                ready = view.error.empty();
                if (!ready) {
                    CT_LOG_ERROR(Main, "Game data setup: {}", view.error);
                    held = 0xFFFF;
                }
                continue;
            }
            const auto status = kazarov::extract_status();
            canvas = paintings.Step(canvas);
            DrawExtraction(canvas, art, status.stage.empty() ? std::string_view("Reading disc image") : std::string_view(status.stage.data(), status.stage.size()), status.fraction);
        } else {
            if (!open) {
                break;
            }
            std::optional<std::filesystem::path> path;
            bool                                 dialog = false;
            {
                const std::scoped_lock lock(chosen.mutex);
                path = std::exchange(chosen.path, std::nullopt);
                dialog = chosen.dialog;
                if (!chosen.error.empty()) {
                    view.error = std::exchange(chosen.error, {});
                }
            }
            const std::uint16_t buttons = InputGetPad(0).buttons;
            const std::uint32_t mouse = MouseButtons();
            const int           pressed = buttons & ~held;
            bool                confirm = (pressed & (kInputCross | kInputStart)) != 0;
            if ((pressed & (kInputUp | kInputDown)) != 0) {
                const int step = (pressed & kInputDown) != 0 ? 1 : kSetupButtons - 1;
                view.selected = static_cast<SetupButton>((static_cast<int>(view.selected) + step) % kSetupButtons);
            }
            float x = 0.0f;
            float y = 0.0f;
            SDL_GetMouseState(&x, &y);
            if (const auto under = ButtonUnder(x, y)) {
                const bool clicked = (mouse & ~mouse_held & 1u) != 0;
                if (clicked || x != mouse_x || y != mouse_y) {
                    view.selected = *under;
                }
                confirm |= clicked;
            }
            held = buttons;
            mouse_held = mouse;
            mouse_x = x;
            mouse_y = y;
            if (confirm && !dialog && !path) {
                if (view.selected == SetupButton::Quit) {
                    break;
                }
                OpenDialog(view.selected);
            }
            if (path) {
                if (const auto source = DiscSource(*path)) {
                    view.error.clear();
                    worker = StartExtraction(*source, root);
                    continue;
                }
                view.error = "That file or folder does not exist.";
            }
            if (!backdrop || backdrop->Width() != canvas.Width() || backdrop->Height() != canvas.Height()) {
                backdrop = canvas;
                backdrop->Backdrop(art.backdrop, kScreenCell, {.light = 0.75f});
            }
            canvas = *backdrop;
            view.seconds = std::chrono::duration<float>(Clock::now() - opened).count();
            DrawSetup(canvas, art, view);
        }
        presenter.Show(canvas);
        // The extraction wants the processor more than the picture does.
        std::this_thread::sleep_for(std::chrono::milliseconds(worker.valid() ? 40 : 10));
    }
    Presenter::Black();
    InputSetMenuNavigation(false);
    InputApplyGameConfig(SettingsGet());
    return ready;
}

#endif

} // namespace startup
