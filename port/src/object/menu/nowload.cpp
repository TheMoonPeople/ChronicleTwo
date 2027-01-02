#include "common.h"

#include <eekernel.h>

#include <algorithm>
#include <cstdio>
#include <cstring>

#include "dataread.hpp"
#include "event.hpp"
#include "gamepad.hpp"
#include "mainloop.hpp"
#include "memory/tracked_copy.hpp"
#include "menucommon.hpp"
#include "mg_drawprim.hpp"
#include "mg_texture.hpp"
#include "mglib.hpp"
#include "nowload.hpp"
#include "object/menu/loading_screen.hpp"
#include "padcontrol.hpp"
#include "platform/config.hpp"
#include "savedata.hpp"
#include "scenesnd.hpp"
#include "snd_mngr.hpp"
#include "sound.hpp"
#include "test_hooks.hpp"
#include "text/bounded.hpp"
#include "title.hpp"

/**
 *
 * Pause information initialized without an active scene or event skip.
 *
 */
struct PauseState : PAUSE_INFO {
    /**
     *
     * Clears the pause scene and event skip state.
     *
     */
    PauseState() : PAUSE_INFO() {
        scene = nullptr;
        event_skip = 0;
    }
};

/**
 *
 * Memory and progress settings of the active loading screen.
 *
 */
NowLoadingInfo LoadInfo;

/**
 *
 * Current stage of the loading-screen thread.
 *
 */
static int LoopStep = NOW_LOADING_STEP_NONE;

/**
 *
 * ID of the loading-screen thread.
 *
 */
static int TheadID__3;

/**
 *
 * Current loading progress bar width as a ratio.
 *
 */
static float ProgBarWidth;

/**
 *
 * Per-frame increase of the loading progress bar ratio.
 *
 */
float ProgBarWidthStep;

/**
 *
 * Target loading progress bar width as a ratio.
 *
 */
static float NextProgBarWidth;

/**
 *
 * Number of completed loading progress steps.
 *
 */
int ProgBarCnt;

/**
 *
 * Whether loading-screen shutdown has been requested.
 *
 */
static int EndFlag;

/**
 *
 * Whether the next loading-screen request is ignored.
 *
 */
static int cancel_now_loading;

/**
 *
 * Whether the pause skip image has been loaded.
 *
 */
static int load_skip_img;

/**
 *
 * Whether the pause screen is active.
 *
 */
static int PauseFlag__2;

/**
 *
 * Whether the game may enter the pause screen.
 *
 */
static int PauseEnableFlag;

/**
 *
 * Remaining frames before another pause is allowed.
 *
 */
static int PauseCancelCnt;

/**
 *
 * Texture block containing the pause screen images.
 *
 */
static int PauseTexb;

/**
 *
 * Scene and event-skip settings of the active pause screen.
 *
 */
static PauseState PauseInfo;

/**
 *
 * Elapsed pause-screen frames, capped at one thousand.
 *
 */
static int InitFlag;

/**
 *
 * Master sound volume saved when the game pauses.
 *
 */
static float SeCoreVol;

/**
 *
 * Play-time counting flag saved when the game pauses.
 *
 */
static int play_time_count;

/**
 *
 * Stream playback status saved when the game pauses.
 *
 */
static int wave_status;

/**
 *
 * VSync count recorded when the boot logo fades in.
 *
 */
static int start_vcount;

/**
 *
 * Stack memory for the loading-screen thread.
 *
 */
static u8 ThreadStack__3[0x1000];

/**
 *
 * Loaded skip-button image data for the pause screen.
 *
 */
static u8 SkipImage[0x2800];

/**
 *
 * Music status words whose first word controls pause-end replay.
 *
 */
static int bgm_status[7];

void SwitchNowLoadingThread() {
    RotateThreadReadyQueue(10);
}

/**
 *
 * Draws the loading image and progress bar until the main thread requests shutdown.
 *
 */
[[noreturn]] void NowLoadingLoop(void *unused) {
    mgRect<int> image_rect(0, 0, 256, 192);
    int         image_y = mgScreenHeight - 186;

    if (LanguageCode > 0 && LanguageCode < 6) {
        image_y -= 20;
    }

    int bar_y = image_y + 158;

    for (;;) {
        if (LoopStep == NOW_LOADING_STEP_START) {
            LoopStep = NOW_LOADING_STEP_DRAW;
        } else if (LoopStep == NOW_LOADING_STEP_DRAW) {
            for (;;) {
                mgSetBackGround(0.0f, 0.0f, 0.0f, 0.0f);
                mgBeginFrame(nullptr);
                mgTexManager.ReloadTexture(LoadInfo.tex_block, (sceVif1Packet *) nullptr);
                mgCTexture *loading = mgTexManager.GetTexture("loading", LoadInfo.tex_block);
                mgCDrawPrim prim;
                prim.Initialize(nullptr, nullptr);
                prim.DepthTestEnable(0);
                prim.AlphaBlendEnable(1);
                prim.ZMask(MG_Z_MASK_WRITE);
                prim.TextureMapEnable(0);
                prim.Shading(1);
                prim.AntiAliasing(1);
                prim.Begin(MG_PRIM_TRIANGLE_STRIP);
                float        x_local = 91.0f;
                const float &x_value = x_local;
                float        top_y = {};
                float        end_x = {};
                float        bottom_y = {};
                top_y = 0.0f;
                top_y = static_cast<float>(bar_y) + top_y;
                end_x = x_value + 157.0f * ProgBarWidth;
                bottom_y = top_y;
                bottom_y += 5.0f;
                prim.Color(40, 100, 255, 128);
                prim.Vertex(91.0f, top_y, 0.0f);
                prim.Vertex(end_x, top_y, 0.0f);
                prim.Color(5, 20, 50, 128);
                prim.Vertex(91.0f, bottom_y, 0.0f);
                prim.Vertex(end_x, bottom_y, 0.0f);
                prim.End();
                prim.TextureMapEnable(1);
                prim.AntiAliasing(0);
                prim.Bilinear(0);
                prim.Begin(MG_PRIM_SPRITE);
                prim.Color(128, 128, 128, 128);
                prim.Texture(loading);
                prim.TextureCrd(image_rect.left, image_rect.top);
                prim.Vertex(50, image_y, 0);
                prim.TextureCrd(image_rect.right, image_rect.bottom);
                prim.Vertex(image_rect.right + 50 - image_rect.left, image_y + image_rect.bottom - image_rect.top, 0);
                prim.End();
                ProgBarWidth += ProgBarWidthStep;

                if (!(ProgBarWidth <= NextProgBarWidth)) {
                    ProgBarWidth = NextProgBarWidth;
                }

                mgSetRotateThread(10);
                mgEndFrame(nullptr);
                mgSetRotateThread(-1);

                if (EndFlag && !(ProgBarWidth < 1.0f)) {
                    LoopStep = NOW_LOADING_STEP_END;
                    SwitchNowLoadingThread();
                    break;
                }

                SwitchNowLoadingThread();
            }
        } else if (LoopStep == NOW_LOADING_STEP_END) {
            LoopStep = NOW_LOADING_STEP_END;
        }

        SwitchNowLoadingThread();
    }
}

void CancelNowLoading() {
    cancel_now_loading = 1;
}

void CreateNowLoading(NowLoadingInfo *info) {
    if (info == nullptr) {
        return;
    }
    char name[0x40];
    char path[0x40];

    struct {
        ThreadParam param;
        int         reserved[4];
    } thread{};

    int        size = {};
    mgCMemory *memory = {};
    u8        *buffer = {};
    int        language = {};
    LoopStep = -1;

    if (cancel_now_loading != 0) {
        cancel_now_loading = 0;
        return;
    }

    LoadInfo.tex_block = info->tex_block;
    LoadInfo.unk_4 = info->unk_4;
    memory = &LoadInfo.memory;
    if (!memory->stShareStack(info->memory)) {
        memory->stSetBuffer(nullptr, 0);
        return;
    }
    language = LanguageCode;
    LoadInfo.step_count = info->step_count;
    buffer = reinterpret_cast<u8 *>(memory->stGetTop());

    if (language > 0 && language < 6) {
        language = 2;
    }

    std::snprintf(name, sizeof(name), "textures/img/%d/", language);
    dc2::text::Copy(path, dc2::text::View(name));
    dc2::text::Append(path, dc2::text::View("loading.json"));

    if (LoadFile2(path, dc2::memory::AvailableFrom(*memory, buffer), &size, 0) != 0) {
        u32 blocks = {};

        if (static_cast<u32>(size) & 0xF) {
            blocks = (static_cast<u32>(size) >> 4) + 1;
        } else {
            blocks = static_cast<u32>(size) >> 4;
        }

        if (size <= 0 || dc2::memory::NewArray<u_long128>(*memory, blocks) == nullptr) {
            return;
        }
        mgTexManager.EnterIMGFile(buffer, LoadInfo.tex_block, memory, nullptr);
        ProgBarWidthStep = 0.2f / static_cast<float>(LoadInfo.step_count);
        ProgBarWidth = 0;
        ProgBarCnt = 0;
        NextProgBarWidth = 0;
        LoopStep = 0;
        thread.param.entry = NowLoadingLoop;
        EndFlag = 0;
        thread.param.stack = ThreadStack__3;
        thread.param.option = 0;
        thread.param.stackSize = 0x1000;
        thread.param.initPriority = 10;
        thread.param.gpReg = &_gp;
        TheadID__3 = CreateThread(&thread.param);
        StartThread(TheadID__3, nullptr);
    }
}

void NowLoadingBarStep() {
    ProgBarCnt++;

    if (ProgBarCnt >= LoadInfo.step_count) {
        ProgBarCnt = LoadInfo.step_count;
    }

    NextProgBarWidth = static_cast<float>(ProgBarCnt + 1) / static_cast<float>(LoadInfo.step_count);

    if (NextProgBarWidth > 0.99f) {
        NextProgBarWidth = 1.0f;
    }
}

void NowLoadingBarSteEnd();

void DeleteNowLoading() {
    if (LoopStep == NOW_LOADING_STEP_NONE) {
        return;
    }

    SwitchNowLoadingThread();
    EndFlag = 1;
    SwitchNowLoadingThread();

    while (LoopStep != NOW_LOADING_STEP_END) {
        SwitchNowLoadingThread();
    }

    TerminateThread(TheadID__3);
    DeleteThread(TheadID__3);
    mgTexManager.DeleteBlock(LoadInfo.tex_block);
}

NowLoadingInfo::NowLoadingInfo() {
    tex_block = -1;
    unk_4 = 0;
    step_count = 0;
}

int InitPauseData() {
    int  size = {};
    u8   data[0x10000];
    char path[0x40];

    if (LanguageCode > 1) {
        std::snprintf(path, sizeof(path), "textures/img/%d/skip.json", LanguageCode);

        if (LoadFile2(path, std::span<u8>(data), &size, 0) == 0) {
            return 0;
        }
    } else if (LoadFile2("textures/img/skip.json", std::span<u8>(data), &size, 0) == 0) {
        return 0;
    }

    if (size < 0 || size >= 0x2800) {
        return 0;
    }

    dc2::memory::CopyTrackedBytes(SkipImage, data, size);
    load_skip_img = 1;
    return 1;
}

int InitPause(int block) {
    mgCTextureManager *tex = &mgTexManager;
    PauseEnableFlag = 1;
    PauseFlag__2 = 0;
    InitFlag = 0;
    PauseCancelCnt = 0;
    tex->DeleteBlock(block);
    tex->EnterTexture(block, "pause_work", nullptr, mgScreenWidth, mgScreenHeight, 0x20, nullptr, 0, 0);

    if (load_skip_img != 0) {
        tex->EnterIMGFile(SkipImage, block, nullptr, nullptr);
    }

    PauseTexb = block;
    return 1;
}

int PauseEnable(int enable) {
    int previous = PauseEnableFlag;
    PauseEnableFlag = enable;
    return previous;
}

int GetPauseFlag() {
    return PauseFlag__2;
}

int PauseStart(PAUSE_INFO *info) {
    int result = 1;

    if (PauseEnableFlag == 0) {
        return 0;
    }

    if (PauseCancelCnt > 0) {
        return 0;
    }

    InitFlag = 0;
    PauseFlag__2 = result;
    PauseCancelCnt = 10;
    static_cast<PAUSE_INFO &>(PauseInfo) = *info;
    SeCoreVol = -1.0f;
    return result;
}

void PauseCancel() {
    PauseFlag__2 = 0;
}

void PauseEnd() {
    if (PauseFlag__2 == 0 || InitFlag <= 0) {
        return;
    }

    PauseFlag__2 = 0;

    if (bgm_status[0] == 1) {
        PauseInfo.scene->RePlayBGM();
    }

    if ((wave_status & SND_STREAM_STATE_PLAYING) != 0) {
        sndStreamRePlay();
    }

    sndPortSqReplay(SND_PORT_EVENT);
    sndPortSqReplay(SND_PORT_BGM);
    PlayTimeCount(play_time_count);

    if (SeCoreVol >= 0.0f) {
        sndMasterVolFadeInOut(1, 15, SeCoreVol, 0.0f);
    }

    sndSePlay(GetSystemSndID(), SYSTEM_SE_MESSAGE, 0);
}

int PauseLoop() {
    if (!PauseFlag__2) {
        return 0;
    }

    mgCTextureManager *tex = &mgTexManager;
    mgBeginFrame(nullptr);
    tex->ReloadTexture(PauseTexb, (sceVif1Packet *) nullptr);
    mgCTexture *backdrop = tex->GetTexture("pause_work", -1);

    if (InitFlag == 0) {
        sndSePlay(GetSystemSndID(), SYSTEM_SE_MESSAGE, 0);
        SeCoreVol = sndGetMasterVol(1);

        sndMasterVolFadeInOut(1, 15, 0.0f, -1.0f);
        sndPortSqPause(SND_PORT_EVENT);
        sndPortSqPause(SND_PORT_BGM);
        mgCTexture back_buffer;
        mgGetFrameBackBuffer(&back_buffer);
        mgRect<int> source(0, 0, (mgScreenWidth - 1) * 16, (mgScreenHeight - 1) * 16);
        mgSetPkMoveImage(&back_buffer, source, backdrop, 0, 0, 0);
        play_time_count = GetPlayTimeCountFlag();
        PlayTimeCount(0);
        wave_status = 0;
    }

    if (InitFlag == 15) {
        wave_status = sndStreamGetState();

        if (wave_status & SND_STREAM_STATE_PLAYING) {
            sndStreamPause();
            sndSetMasterVol(1, 0.0f);
        }
    }

    if (InitFlag <= 15) {
        sndStep(2.0f);
    }

    ++InitFlag;

    if (InitFlag > 1000) {
        InitFlag = 1000;
    }

    SV_CONFIG_OPTION *config = &GetSaveData()->config;
    mgCDrawPrim       prim;
    prim.Initialize(nullptr, nullptr);
    prim.DepthTestEnable(0);
    prim.AlphaBlendEnable(0);
    prim.Bilinear(0);
    prim.ZMask(MG_Z_MASK_MASKED);
    prim.TextureMapEnable(1);
    prim.Begin(MG_PRIM_SPRITE);
    prim.Texture(backdrop);

    if (config->pause_overlay_off == 0) {
        prim.Color(64, 64, 64, 128);
    } else {
        prim.Color(128, 128, 128, 128);
    }

    prim.TextureCrd(0, 0);
    prim.Vertex(0, 0, 0);
    prim.TextureCrd(mgScreenWidth + 1, mgScreenHeight + 1);
    prim.Vertex(mgScreenWidth, mgScreenHeight, 0);
    prim.End();
    mgCTexture *skip = tex->GetTexture("skip", -1);

    if (skip != nullptr && config->pause_overlay_off == 0) {
        int width = 82;
        int height = 22;

        if (LanguageCode == 3) {
            width = 112;
        }

        if (PauseInfo.event_skip == 1) {
            height = 46;
        }

        int x = mgScreenWidth / 2 - width / 2;
        int y = mgScreenHeight / 2 - height / 2;
        prim.AlphaBlendEnable(1);
        prim.Begin(MG_PRIM_SPRITE);
        prim.Texture(skip);
        prim.Color(128, 128, 128, 128);
        prim.TextureCrd(0, 0);
        prim.Vertex(x, y, 0);
        prim.TextureCrd(width, height);
        prim.Vertex(x + width, y + height, 0);
        prim.End();
    }

    mgEndFrame(nullptr);
    GamePad__2.UpDate();
    PadCtrl.Update(&GamePad__2);
    int quit = 0;

    if (InitFlag > 17 && PadCtrl.Btn(PAD_BTN_PAUSE)) {
        quit = 1;
    }

    if (PauseInfo.event_skip == 1 && PadCtrl.Btn(PAD_BTN_EVENT_SKIP)) {
        SkipEventStart();
        quit = 1;
    }

    if (quit) {
        PauseEnd();
        return 0;
    }

    return 1;
}

void PauseCount() {
    PauseCancelCnt--;

    if (PauseCancelCnt < 0) {
        PauseCancelCnt = 0;
    }
}

namespace {
/** Skip buttons held at the last input check. */
int intro_buttons = 0;
/** Whether to skip the rest of this startup sequence. */
bool skip_intro = false;

/**
 * Reads held buttons and one-frame mouse clicks mapped to menu buttons.
 */
int IntroButtons() {
    return (GamePad__2.GetPadOn() | GamePad__2.GetPadDown()) & (PAD_CROSS | PAD_CIRCLE | PAD_START);
}
} // namespace

void BeginIntro(bool skip) {
    intro_buttons = IntroButtons();
    skip_intro = skip;
}

bool PollIntroSkip() {
    if (!skip_intro) {
        // Compare with the last logo check because loading can read the pad several times between frames.
        const int buttons = IntroButtons();
        skip_intro = (buttons & ~intro_buttons) != 0;
        intro_buttons = buttons;
    }
    return skip_intro;
}

void SCElogoFade(int fade_out, mgCMemory *memory) {
    mgCMemory  packet0, packet1, data0, data1;
    u_long128 *vif0 = memory->stAlloc64(0x2710);
    u_long128 *vif1 = memory->stAlloc64(0x2710);
    mgInitVif1Packet(vif0, vif1, 0x27100);
    packet0.stSetChildBuffer(*memory, memory->stAlloc64(0x2710), 0x2710);
    packet1.stSetChildBuffer(*memory, memory->stAlloc64(0x2710), 0x2710);
    mgSetPacketBuffer(&packet0, &packet1);
    data0.stSetChildBuffer(*memory, memory->stAlloc64(0x2710), 0x2710);
    u_long128        *data1_buffer = memory->stAlloc64(0x2710);
    mgCMemory        *data1_pointer = &data1;
    mgCMemory *const &data1_memory = data1_pointer;
    data1_memory->stSetChildBuffer(*memory, data1_buffer, 0x2710);
    mgSetDataBuffer(&data0, data1_memory, 1);
    mgCTextureManager *tex = &mgTexManager;
    tex->SetTableBuffer(10, 10, memory);
    tex->Initialize(mgGetTopVRAMAddress(), -1);
    memory->Align64();

    if (!fade_out) {
        GamePad__2.WaitEnable();
        GamePad__2.UpDate();
        TitleLangSelInit(memory);

        int language = 0;
        do {
            mgBeginFrame(nullptr);
            language = TitleLangSelKey();
            TitleLangSelDraw();
            GamePad__2.UpDate();
            mgEndFrame(nullptr);
        } while (language <= 0);

        LanguageCode = language;
        BeginIntro(ConfigGet().skip_intro);
        if (skip_intro) {
            return;
        }

        char path[0x80];
        std::snprintf(path, sizeof(path), "textures/title/title%d.json", language);
        int image_size = {};

        void *image = memory->stGetTop();
        if (LoadFile2(path, dc2::memory::AvailableFrom(*memory, image), &image_size, 0)) {
            if (image_size <= 0 || dc2::memory::NewArray<u_long128>(*memory, static_cast<std::size_t>(image_size) / 16 + 1) == nullptr) {
                return;
            }
            tex->EnterIMGFile(static_cast<unsigned char *>(image), 0, nullptr, nullptr);
        }

        start_vcount = mgGetVSyncCount();
    } else {
        const int elapsed = mgGetVSyncCount() - start_vcount;
        if (elapsed > 0 && elapsed < 300) {
            for (int frame = 0; frame < 65; ++frame) {
                sceGsSyncV(0);
                GamePad__2.UpDate();
                if (PollIntroSkip()) {
                    return;
                }
            }
        }
    }

    for (int frame = 0; frame <= 22; ++frame) {
        mgBeginFrame(nullptr);
        tex->ReloadTexture(0, static_cast<sceVif1Packet *>(nullptr));
        auto       *logo = tex->GetTexture("moji", -1);
        mgCDrawPrim prim;
        prim.Initialize(nullptr, nullptr);
        prim.AlphaBlendEnable(1);
        prim.TextureMapEnable(1);
        prim.Begin(MG_PRIM_SPRITE);
        const int opacity = std::min(frame * 128 / 20, 128);
        prim.Color(128, 128, 128, fade_out ? 128 - opacity : opacity);
        prim.Texture(logo);
        prim.TextureCrd(0, 324);
        prim.Vertex(0, 176, 0);
        prim.TextureCrd(512, 384);
        prim.Vertex(512, 236, 0);
        prim.End();
        GamePad__2.UpDate();
        mgEndFrame(nullptr);
        if (PollIntroSkip()) {
            return;
        }
    }
}

void NowLoadingBarSteEnd() {
    PortProgBarCnt = PortLoadInfo.step_count;
    PortProgBarWidthStep = GameFastLoad() ? 1.0f : 0.05f;
}
