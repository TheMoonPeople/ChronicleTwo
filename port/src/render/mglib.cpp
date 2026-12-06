#define MGLIB_IMPLICIT_TEX0_ASSIGNMENT
#include "common.h"
#include "mw_runtime.h"

#include <eekernel.h>
#include <libdev.h>
#include <sifdev.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <functional>
#include <limits>
#include <map>
#include <numbers>
#include <optional>
#include <print>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "crash/crash.hpp"
#include "dng_main.hpp"
#include "exitcodes.hpp"
#include "gfx/gfx.hpp"
#include "log/log.hpp"
#include "mainloop.hpp"
#include "menu_mouse.hpp"
#include "menu_world.hpp"
#include "mg_drawenv.hpp"
#include "mg_drawprim.hpp"
#include "mg_frame.hpp"
#include "mg_math.hpp"
#include "mg_memory.hpp"
#include "mg_tanime.hpp"
#include "mg_texture.hpp"
#include "mg_visual.hpp"
#include "mglib.hpp"
#include "photo_hd.hpp"
#include "platform/clock.hpp"
#include "platform/config.hpp"
#include "platform/frame_timing.hpp"
#include "platform/paths.hpp"
#include "present.hpp"
#include "profile.hpp"
#include "render/primitive_submission.hpp"
#include "render/renderer.hpp"
#include "render/texture_runtime.hpp"
#include "render/visual_mesh.hpp"
#include "scenesnd.hpp"
#include "test_hooks.hpp"

mgRENDER_INFO     mgRenderInfo;
mgCTextureManager mgTexManager;
mgCDrawManager    mgDrawManager;

/**
 *
 * Packet-memory stacks alternated between frames.
 *
 */
static mgCMemory packet_buf[2];

/**
 *
 * Texture descriptions laid over the depth buffer.
 *
 */
static mgCTexture fixz_tex[2];

/**
 *
 * Controls drawing of the frame performance meter.
 *
 */
static int draw_performance_meter;

/**
 *
 * Non-zero while the vertical-sync callback runs.
 *
 */
static int call_back_active;

/**
 *
 * Vertical-sync count since graphics initialization.
 *
 */
static int vcount;

/**
 *
 * Ready-queue priority rotated while waiting for vertical sync.
 *
 */
static int rot_priority = -1;

/**
 *
 * Word buffers used by the two VIF1 packet cursors.
 *
 */
static u_int *packetbuf[2];

/**
 *
 * Packet cursors alternated between frames.
 *
 */
static sceVif1Packet vifpacket[2];

/**
 *
 * Capacity of each VIF1 packet buffer.
 *
 */
static int packet_size;

/**
 *
 * Index of the packet and data buffers used by the current frame.
 *
 */
static int mgDataID;

/**
 *
 * Index of the display environment used by the current frame.
 *
 */
static int mgDBuffID;

/**
 *
 * Root-counter value sampled when frame drawing begins.
 *
 */
static int h_count;

/**
 *
 * Non-zero when lighting changes require the render state to be flushed.
 *
 */
static int mgChangeLight;

/**
 *
 * Development-console handle, or -1 while it is closed.
 *
 */
static int font_cons = -1;

/**
 *
 * Non-zero when the development console should be drawn at frame end.
 *
 */
static int font_draw_flag;

/**
 *
 * Non-zero when the frame exceeds its requested vertical-sync interval.
 *
 */
static int over_vsync;

/**
 *
 * Requests a frame capture at the next frame end.
 *
 */
static int capture_on;

/**
 *
 * Frame-capture cadence counter used at the fastest frame rate.
 *
 */
static int cap_ture_cnt;

/**
 *
 * Packed GS dither matrix presets.
 *
 */
static sceGsDimx mgDIMX[1];

/**
 *
 * TIMER0 count register sampled for frame timing.
 *
 */
static const u_int timer0_count = 0x10000000;
/**
 *
 * TIMER0 mode register controlling the frame timer clock and counter enable.
 *
 */
static const u_int timer0_mode = 0x10000010;
/**
 *
 * GS status register sampled for the displayed interlace field.
 *
 */
static const u_int gs_csr = 0x12001000;
/**
 *
 * GS PMODE register selecting and blending the display read circuits.
 *
 */
static const u_int gs_pmode = 0x12000000;
/**
 *
 * GS DISPFB1 register addressing the frame buffer of read circuit 1.
 *
 */
static const u_int gs_dispfb1 = 0x12000070;
/**
 *
 * GS DISPLAY1 register positioning the display area of read circuit 1.
 *
 */
static const u_int gs_display1 = 0x12000080;
/**
 *
 * GS DISPFB2 register addressing the frame buffer of read circuit 2.
 *
 */
static const u_int gs_dispfb2 = 0x12000090;
/**
 *
 * GS DISPLAY2 register positioning the display area of read circuit 2.
 *
 */
static const u_int gs_display2 = 0x120000A0;

/**
 *
 * DMA channel identifiers used by the graphics library.
 *
 */
enum mgDMA_CHANNEL {
    MG_DMA_CHANNEL_VIF1 = 1,     /**< VIF1 DMA channel for drawing and microprogram uploads. */
    MG_DMA_CHANNEL_GIF = 2,      /**< GIF DMA channel for GS transfers. */
    MG_DMA_CHANNEL_FROM_SPR = 8, /**< DMA channel transferring data from scratchpad memory. */
};

/**
 *
 * Dither presets converted to signed three-bit GS coefficients.
 *
 */
static signed char dimx_281[1][16] = {
    {10, 4, 6, 8, 12, 0, 2, 14, 7, 9, 11, 5, 3, 15, 13, 1}
};

void mgPerformanceMeter(int enable) {
    draw_performance_meter = enable;
}

int mgGetPerformanceMeterFlag() {
    return draw_performance_meter;
}

/**
 *
 * Waits for the requested vertical-sync interval while rotating the selected ready queue.
 *
 * @mangled WaitVSync__Fii
 * @address 0x141910
 * @size 0x64
 */
void WaitVSync(int start, int frames);

int mgGetVSyncCount();

/**
 *
 * Returns the normalized screen mode and its dimensions and centered bounds.
 *
 * @mangled GetScreenSize__FiPiPiPiPiPiPi
 * @address 0x141990
 * @size 0xC0
 */
static int GetScreenSize(int mode, int *width, int *height, int *left, int *top, int *right, int *bottom) {
    switch (mode) {
        case MG_SCREEN_MODE_640X448:
            *width = 640;
            *height = 448;
            break;
        case MG_SCREEN_MODE_512X480:
            *width = 512;
            *height = 480;
            break;
        case MG_SCREEN_MODE_512X416:
            *width = 512;
            *height = 416;
            break;
        case MG_SCREEN_MODE_512X448:
        default:
            mode = MG_SCREEN_MODE_512X448;
            *width = 512;
            *height = 448;
            break;
    }

    *left = -(*width >> 1);
    *top = -(*height >> 1);
    *right = *width + *left;
    *bottom = *height + *top;
    return mode;
}

void mgInit(int screen_mode, int video_mode);

void mgInitVif1Packet(u_long128 *buffer_a, u_long128 *buffer_b, int size);

void mgSetPacketBuffer(mgCMemory *pool_a, mgCMemory *pool_b);

void mgSetDataBuffer(mgCMemory *pool_a, mgCMemory *pool_b, int skip_header);

mgCMemory *mgGetDataBuffer();

int mgGetTopVRAMAddress() {
    int height = mgScreenHeight;

    if (height % 32 != 0) {
        height += 32 - height % 32;
    }

    height = mgScreenWidth * height;
    int blocks = mgScreenDepth * height * 2 / 256 / 8;
    blocks += mgScreenZDepth * height / 256 / 8;
    return blocks;
}

float mgGetNowFrameRate() {
    return (float) mgFrameRate;
}

void mgBeginFrame(mgCDrawManager *manager);

void mgBeginPacket(mgCDrawManager *manager);

void mgBeginDraw(mgCMemory *memory, std::span<const int> draw_size, mgCDrawManager *manager) {
    mgCDrawManager *mgr = manager;

    if (mgr == nullptr) {
        mgr = &mgDrawManager;
    }

    mgr->BeginDraw(memory, draw_size);
}

void mgEndDraw(mgCDrawManager *manager) {
    if (manager == nullptr) {
        manager = &mgDrawManager;
    }

    manager->EndDraw(mgVif1Packet);
}

void mgPreEndDraw(mgCDrawManager *manager) {
    if (manager == nullptr) {
        manager = &mgDrawManager;
    }

    manager->PreEndDraw();
}

int mgEndDrawReloadTexture(int texture, mgCDrawManager *manager) {
    if (manager == nullptr) {
        manager = &mgDrawManager;
    }

    return manager->ReloadTexture(texture, mgVif1Packet);
}

void mgEndDraw(int mode, mgCDrawManager *manager) {
    if (manager == nullptr) {
        manager = &mgDrawManager;
    }

    manager->Draw(mode, mgVif1Packet);
}

void mgStoreFrameImage() {
    StoreImage(0);
}

void mgEndFrame(mgCDrawManager *manager);

void mgSendPacket(mgCDrawManager *manager);

void mgEndPacket(mgCDrawManager *manager);

void mgWaitFrame();

int mgDraw(mgCFrame *frame) {
    if (frame != nullptr) {
        return frame->Draw();
    }

    return 0;
}

int mgDrawDirect(mgCFrame *frame);

int mgDrawDirect(mgCVisual *visual, float (*matrix)[4]);

void mgDrawDirectStart();

int mgDrawDirect2(mgCFrame *frame);

void mgDrawDirectEnd();

int mgGetDrawRect(mgCFrame *frame, mgVu0FBOX *box) {
    if (frame != nullptr) {
        return frame->GetDrawRect(box, nullptr);
    }

    return 0;
}

void mgBeginDrawShadow(mgCTexture *shadow, mgCTexture *unused);

void mgEndDrawShadow(mgCTexture *shadow, mgCTexture *unused);

void mgSetRenderInfo(float fov, float clip_near, float clip_far);

void mgSetProjection(float fov) {
    mgSetRenderInfo(fov, mgRenderInfo.clip_min[2], mgRenderInfo.clip_max[2]);
    mgSetViewMatrix(mgRenderInfo.view, mgRenderInfo.camera_pos);
}

float mgGetProjection() {
    return mgRenderInfo.projection;
}

namespace {

// The gameplay camera's projection as the game asked for it, and as last applied with video.fov.
float field_base_projection = 0.0f;
float field_applied_projection = 0.0f;

// Retail's 52 degree horizontal view over the 4:3 screen sets the projection distance; video.fov
// scales that distance, so an area that sets its own projection widens or narrows from there.
float FieldOfViewScale() {
    const float degrees = ConfigGet().fov;
    if (!(degrees > 0.0f)) {
        return 1.0f;
    }
    constexpr float kRadiansPerDegree = std::numbers::pi_v<float> / 180.0f;
    const float     retail = std::tan(26.0f * kRadiansPerDegree);
    const float     wanted = std::tan(std::clamp(degrees, 30.0f, 120.0f) * 0.5f * kRadiansPerDegree);
    return retail / wanted;
}

} // namespace

void mgSetFieldRenderInfo(float projection, float clip_near, float clip_far) {
    field_base_projection = projection;
    field_applied_projection = projection * FieldOfViewScale();
    mgSetRenderInfo(field_applied_projection, clip_near, clip_far);
}

void mgRefreshFieldProjection() {
    // Only while the projection is still the one applied for the gameplay camera: a menu, an event or
    // photo mode that set its own keeps it, and the refresh resumes once it restores ours.
    if (!(field_base_projection > 0.0f) || mgRenderInfo.projection != field_applied_projection) {
        return;
    }
    const float wanted = field_base_projection * FieldOfViewScale();
    if (wanted != field_applied_projection) {
        field_applied_projection = wanted;
        mgSetProjection(wanted);
    }
}

void mgSetBackGround(float *color) {
    sceVu0CopyVector(mgBackColor, color);
}

void mgSetBackGround(float red, float green, float blue, float alpha) {
    float vector[4] = {red, green, blue, alpha};
    mgSetBackGround(vector);
}

void mgInitLighting() {
    mgRenderInfo.InitLighting();
    mgChangeLight = true;
}

void mgInitActiveLighting() {
    mgRenderInfo.InitActiveLighting();
    mgChangeLight = true;
}

int mgActiveLighting(int slot, int copy_from_previous) {
    mgChangeLight = true;
    return mgRenderInfo.ActiveLighting(slot, copy_from_previous);
}

void mgSetLight(float (*directions)[4], float (*colors)[4]) {
    mgChangeLight = true;
    mgRenderInfo.SetLight(directions, colors);
}

void mgGetLight(float (*directions)[4], float (*colors)[4]) {
    mgRenderInfo.GetLight(directions, colors);
}

void mgSetLight(int index, float *direction, float *color) {
    mgChangeLight = true;
    mgRenderInfo.SetLight(index, direction, color);
}

void mgSetAmbient(float *color) {
    mgChangeLight = true;
    mgRenderInfo.SetAmbient(color);
}

void mgGetAmbient(float *ambient) {
    mgRenderInfo.GetAmbient(ambient);
}

void mgSetPlight(int index, float *position, float *color, float attenuation, float range) {
    mgChangeLight = true;
    mgRenderInfo.SetPlight(index, position, color, attenuation, range);
}

void mgSetPlight(int index, mgPOINT_LIGHT *light) {
    mgChangeLight = true;
    mgRenderInfo.SetPlight(index, light);
}

void mgGetPlight(int index, mgPOINT_LIGHT *out) {
    mgRenderInfo.GetPlight(index, out);
}

void mgResetPlight() {
    int index = {};

    mgChangeLight = true;
    index = 0;

    do {
        mgRenderInfo.SetPlight(index, nullptr);
        index += 1;
    } while (index < 4);
}

void mgSetViewMatrix(float (*matrix)[4], std::span<const float> eye) {
    if (eye.size() < 3) {
        throw std::invalid_argument("camera view requires three position coordinates");
    }
    mgRenderInfo.SetViewMatrix(matrix, eye.first<3>());
}

void mgSetDropShadowMatrix(std::span<const float> light, std::span<const float> position, std::span<const float> normal) {
    if (light.size() < 3 || position.size() < 3 || normal.size() < 3) {
        throw std::invalid_argument("drop shadow requires three coordinates per vector");
    }
    mgRenderInfo.SetDropShadowMatrix(light.first<3>(), position.first<3>(), normal.first<3>());
}

void mgFogEnable(int enabled) {
    mgRenderInfo.FogEnable(enabled);
}

int mgGetFogEnable() {
    return mgRenderInfo.GetFogEnable();
}

void mgPlightEnable(int enabled) {
    mgRenderInfo.PlightEnable(enabled);
}

int mgGetPlightEnable() {
    return mgRenderInfo.GetPlightEnable();
}

void mgSetFogParam(float near_dist, float far_dist, u_char r, u_char g, u_char b, float far_value,
                   float near_value) {
    mgRenderInfo.SetFogParam(near_dist, far_dist, r, g, b, far_value, near_value);
}

void mgSetFogParam(mgFOG_PARAM *fog) {
    mgRenderInfo.SetFogParam(fog->near_dist, fog->far_dist, fog->r, fog->g, fog->b, fog->far_value,
                             fog->near_value);
}

/**
 *
 * Copies the four fog colour channels as one value.
 *
 */
struct mgFogColor {
    u_char values[4]; /**< Four fog colour channels. */
};

/**
 *
 * Copies the four fog coefficient floats as one vector.
 *
 */
struct mgFogVector {
    float values[4]; /**< Four fog coefficients. */
};

void mgGetFogParam(mgFOG_PARAM *param) {
    param->near_dist = mgRenderInfo.fog.near_dist;
    param->far_dist = mgRenderInfo.fog.far_dist;
    *(mgFogColor *) &param->r = *(mgFogColor *) &mgRenderInfo.fog.r;
    param->offset = mgRenderInfo.fog.offset;
    param->far_value = mgRenderInfo.fog.far_value;
    param->near_value = mgRenderInfo.fog.near_value;
    param->scale = mgRenderInfo.fog.scale;
    *(mgFogVector *) param->coef = *(mgFogVector *) mgRenderInfo.fog.coef;
}

void mgSetAllScissorFlag(int flag) {
    mgRenderInfo.all_scissor = flag;
}

void mgFlushRenderInfo();

void mgSetPkTextureRepeat(int mode);

void mgSetPkTextureRepeat(sceGsClamp clamp);

void mgSetPkFrameBuffer(mgCTexture *texture);

void mgSetPkFrameBuffer(int fbp, int width, int height, int psm);

void mgGetFrameBuffer(mgCTexture *texture);

void mgGetFrameBackBuffer(mgCTexture *texture);

mgCDrawEnv *mgGetpDrawEnv(int which) {
    u_int index = (u_int) which > 0;
    return &mgRenderInfo.draw_env[index];
}

void mgSetPkMoveImage(mgCTexture *source, mgRect<int> rect, mgCTexture *destination, int dst_x,
                      int dst_y, int direction);

void mgSetPkMoveImage(sceGsTex0 *src, mgRect<int> src_rect, sceGsTex0 *dst, int dst_x, int dst_y, int direction);

void mgSetPkMoveImage(mgCTexture *source, mgRect<int> source_rect, mgCTexture *destination,
                      mgRect<int> destination_rect, mgCDrawEnv *draw_env);

void mgSetPkMoveImage(sceGsTex0 *src, mgRect<int> src_rect, sceGsTex0 *dst, int dst_height, mgRect<int> dst_rect, mgCDrawEnv *env);

void mgSetPkClearScreen(u_char red, u_char green, u_char blue, u_char alpha);

float mgConvZBuffToDist(u_int zbuf) {
    return mgRenderInfo.view_screen[3][2] / ((float) zbuf - mgRenderInfo.view_screen[2][2]);
}

mgCTexture *mgGetTextureZ(int index) {
    if (index < 0 || index > 1) {
        return nullptr;
    }

    return &fixz_tex[index];
}

/**
 *
 * Tests a projected position against the screen and depth clipping bounds.
 *
 * @mangled prim_clip_check__FPf
 * @address 0x145C70
 * @size 0xB0
 */
static int prim_clip_check(float *vertex) {
    mgRENDER_INFO *info = &mgRenderInfo;

    if (vertex[0] < 0.0f || vertex[0] > 4095.0f) {
        return false;
    }

    if (vertex[1] < 0.0f || vertex[1] > 4095.0f) {
        return false;
    }

    float z = vertex[3];

    if (z < info->clip_min[2] || z > info->clip_max[2]) {
        return false;
    }

    return true;
}

int mgTransWorldPrim(int *out, float *pos) {
    float v[4];
    sceVu0ApplyMatrix(v, mgRenderInfo.world_screen, pos);
    float inv = 1.0f / v[3];
    v[0] *= inv;
    v[1] *= inv;
    v[2] *= inv;
    out[0] = fptosi(16.0f * v[0]);
    out[1] = fptosi(16.0f * v[1]);
    out[2] = fptosi(v[2]);
    out[3] = 0;
    return prim_clip_check(v);
}

int mgTransWorldScreen(int *out, float *pos) {
    int visible = mgTransWorldPrim(out, pos);
    out[0] = out[0] - (mgScreenOffx << 4);
    out[1] = out[1] - (mgScreenOffy << 4);
    return visible;
}

int mgTransViewPrim(int *out, float *pos) {
    float v[4];
    sceVu0ApplyMatrix(v, mgRenderInfo.view_screen, pos);
    float inv = 1.0f / v[3];
    v[0] *= inv;
    v[1] *= inv;
    v[2] *= inv;
    out[0] = fptosi(16.0f * v[0]);
    out[1] = fptosi(16.0f * v[1]);
    out[2] = fptosi(v[2]);
    out[3] = 0;
    return prim_clip_check(v);
}

void mgTransWorldView(float *view_pos, float *world_pos) {
    sceVu0ApplyMatrix(view_pos, mgRenderInfo.view, world_pos);
}

int mgTransZPrim(float z) {
    float pos[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    int   screen[4];
    pos[2] = z;
    mgTransViewPrim(screen, pos);
    return screen[2];
}

float mgGetDistFromCamera(float *pos) {
    return mgDistVector(pos, mgRenderInfo.camera_pos);
}

void mgGetDirFromCamera(float *dir, float *pos) {
    sceVu0SubVector(dir, pos, mgRenderInfo.camera_pos);
}

void mgGetCameraPos(float *out) {
    std::memcpy(out, mgRenderInfo.camera_pos, sizeof(mgRenderInfo.camera_pos));
}

void mgGetCameraPose(float (*pose)[4]) {
    std::memcpy(pose, mgRenderInfo.camera_pose, sizeof(mgRenderInfo.camera_pose));
}

int mgTransWorldPrim3DSprite(int *top_left, int *bottom_right, float *position, float width, float height, int unused) {
    sceVu0FVECTOR first;
    sceVu0FVECTOR second;
    sceVu0FVECTOR projected;
    float         scaled_width = {};
    float         scaled_height = {};
    float         reciprocal = {};
    int           visible = {};

    scaled_width = width * mgRenderInfo.view_screen[0][0];
    scaled_height = height * mgRenderInfo.view_screen[1][1];
    sceVu0ApplyMatrix(projected, mgRenderInfo.world_screen, position);

    if (projected[3] < 1.0f) {
        return 0;
    }

    reciprocal = 1.0f / projected[3];
    projected[0] *= reciprocal;
    projected[1] *= reciprocal;
    projected[2] *= reciprocal;
    scaled_width *= reciprocal;
    scaled_height *= reciprocal;
    sceVu0CopyVector(first, projected);
    sceVu0CopyVector(second, projected);
    first[0] -= 0.5f * scaled_width;
    first[1] -= 0.5f * scaled_height;
    second[0] += 0.5f * scaled_width;
    second[1] += 0.5f * scaled_height;
    top_left[0] = (int) (16.0f * first[0]);
    top_left[1] = (int) (16.0f * first[1]);
    top_left[2] = (int) first[2];
    top_left[3] = 0;
    bottom_right[0] = (int) (16.0f * second[0]);
    bottom_right[1] = (int) (16.0f * second[1]);
    bottom_right[2] = (int) second[2];
    bottom_right[3] = 0;
    visible = prim_clip_check(first);
    return visible & prim_clip_check(second);
}

void mgSetUserVuProg(u_long128 **table, int count);

void mgSetUserVuProgAdr(int index, u_long128 *adr);

void StoreImage(int front_buffer);

int mgInitFont();

void mgCloseFont();

int            mgAntialiasing;
int            mgFrameRate;
float          mgNowFrameRate;
sceDmaChan    *DmaCH1;
sceDmaChan    *DmaCH2;
sceDmaChan    *DmaCH8;
sceVif1Packet *mgVif1Packet;
int            mgClearBackFlag;
int            mgScreenMode;
int            mgScreenWidth;
int            mgScreenHeight;
int            mgScreenNX;
int            mgScreenNY;
int            mgScreenMX;
int            mgScreenMY;
int            mgScreenOffx;
int            mgScreenOffy;
int            mgScreenDepth;
int            mgScreenZDepth;
int            mgScreenLeft;
int            mgScreenRight;
int            mgScreenTop;
int            mgScreenBottom;
int            VSyncField;
sceGsTex1      mgTEX1_1;
sceGsTex1      mgTEX1_2;
sceGsTest      mgTEST_1;
sceGsTest      mgTEST_2;
sceGsZbuf      mgZBUF_1;
sceGsZbuf      mgZBUF_2;
sceGsAlpha     mgALPHA_1;
sceGsAlpha     mgALPHA_2;
sceGsTexa      mgTEXA_1;
sceGsTexa      mgTEXA_2;
sceGsFrame     mgFRAME_1;
int            ddraw_size;

sceGifTag       mgGiftagAD;
sceVu0FVECTOR   mgBackColor;
sceGsDBuff      mgDBuff;
MG_PICKZ        mgPickZBuff[4];
sceGsStoreImage gs_simage;

namespace {

// Bitfield structs are read and written as their 64-bit register image. The field order is the
// little-endian LP64 layout the PS2 headers describe.
template <typename T>
T FromRaw(uint64_t raw) {
    static_assert(sizeof(T) == sizeof(uint64_t));
    T value{};
    std::memcpy(&value, &raw, sizeof value);
    return value;
}

template <typename T>
uint64_t ToRaw(const T &value) {
    static_assert(sizeof(T) == sizeof(uint64_t));
    uint64_t raw = 0;
    std::memcpy(&raw, &value, sizeof value);
    return raw;
}

constexpr int      kExitScreenshotFailed = 1;
constexpr uint64_t kClampBoth = 1 | (1 << 2);
constexpr int      kDepthSlotCount = static_cast<int>(gfx::kDepthQueryCount);
// mgStoreZBuffImage's query slot. Slot 4 is outside the per-frame allocator, which starts above it.
constexpr int kStoreDepthSlot = 4;
constexpr int kFirstAllocatedDepthSlot = 5;

struct RenderTargetEntry {
    gfx::TextureHandle handle{};
    int                width{};
    int                height{};
    int                psm{};
    bool               frame_target{};
    float              texture_scale = 1.0f; /**< Physical canvas texels per retail texture texel. */
};

bool screen_clip = false;
bool ready = false;
bool frame_open = false;
bool gfx_open = false;
bool recording = false;
// Destination alpha occupies one stencil bit until frame reset or shadow rendering.
constexpr uint8_t   kDestAlphaBit = 0x80;
bool                dest_alpha_valid = false;
bool                dest_alpha_write = false;
bool                cut_next_tick = true;
bool                cut_camera_next_tick = true;
unsigned long long  camera_generation = 0;
gfx::DisplayListRef last_list;
gfx::DisplayListRef previous_list;
int                 frame_count = 0;
int                 exit_frames = 0;
// When the game thread's current tick began: the end of its wait for the previous tick.
std::chrono::steady_clock::time_point tick_start = std::chrono::steady_clock::now();
std::filesystem::path                 screenshot_path;
mgPortScreenshotOptions               screenshot_options;
int                                   store_count = 0;
// Ticks that cleared the bars since a switch to letterboxing was asked for; -1 when none waits.
int letterbox_clears = -1;

mgPortGsState                          gs_state;
gfx::TextureHandle                     current_target = gfx::kMainTarget;
std::map<uint32_t, RenderTargetEntry>  render_targets;  // by TBP0
std::map<const mgCTexture *, uint32_t> texture_targets; // by texture, the TBP0 of its entry

// Seeded from the registry image, which a reload replaces; a recreated target loses its pixels, so
// its record goes with it.
struct RegisteredTarget {
    uint32_t           tbp0;
    gfx::TextureHandle seeded_from;
};

std::map<const mgCTexture *, RegisteredTarget> registered_targets;

mgPortTextureLookup lookup_texture = nullptr;
mgPortTex0Lookup    lookup_tex0 = nullptr;

mgCTexture frame_tex;
int        frame_buf0 = 0;
int        frame_buf1 = 0;
int        dbuff_id = 0;

// mgCDrawPrim disables primitives when mgVif1Packet is null, so the sentinel must stay addressable.
sceVif1Packet vif_packet{};
// Non-null selects the immediate Draw path; NULL selects the deferred one. Nothing on PC writes through it.
u_int     direct_tag[4] = {};
int       data_id = 0;
mgCMemory data_buf[2];

int         old_vcount = 0;
int         now_prog_id = -1;
u_long128  *prog_adr[MG_VU_PROG_BUILTIN_NUM] = {Vu_prog0, Vu_prog_sdw, Vu_prog_3dsp};
u_long128 **user_prog_adr = nullptr;
int         user_prog_num = 0;

struct ColorImage {
    std::vector<uint8_t> rgba;
    uint32_t             width = 0;
    uint32_t             height = 0;
};

struct DepthRect {
    int  x = 0;
    int  y = 0;
    int  width = 0;
    int  height = 0;
    bool operator==(const DepthRect &) const = default;
};

std::optional<float> depth_answer[gfx::kDepthQueryCount];
bool                 depth_pending[gfx::kDepthQueryCount] = {};
int                  depth_next = kFirstAllocatedDepthSlot;
DepthRect            depth_queued_rect;
DepthRect            depth_answered_rect;

std::map<gfx::TextureHandle, ColorImage> color_cache;
std::set<gfx::TextureHandle>             color_marks;

bool in_shadow = false;

int ScreenSizeForMode(int mode, int *width, int *height) {
    switch (mode) {
        case MG_SCREEN_MODE_640X448:
            *width = 640;
            *height = 448;
            break;
        case MG_SCREEN_MODE_512X480:
            *width = 512;
            *height = 480;
            break;
        case MG_SCREEN_MODE_512X416:
            *width = 512;
            *height = 416;
            break;
        case MG_SCREEN_MODE_512X448:
        default:
            mode = MG_SCREEN_MODE_512X448;
            *width = 512;
            *height = 448;
            break;
    }

    return mode;
}

int CeilLog2(int value) {
    int shift = 0;

    while ((1 << shift) < value) {
        ++shift;
    }

    return shift;
}

float DepthRange() {
    return mgScreenZDepth == 16 ? 65000.0f : 1.67e7f;
}

void SetIdentity(float matrix[16]) {
    std::memset(matrix, 0, 16 * sizeof(float));
    matrix[0] = matrix[5] = matrix[10] = matrix[15] = 1.0f;
}

// out = a * b, column-major.
void MultiplyColumnMajor(const float a[16], const float b[16], float out[16]) {
    float result[16];

    for (int column = 0; column < 4; ++column) {
        for (int row = 0; row < 4; ++row) {
            float sum = 0.0f;

            for (int k = 0; k < 4; ++k) {
                sum += a[k * 4 + row] * b[column * 4 + k];
            }

            result[column * 4 + row] = sum;
        }
    }

    std::memcpy(out, result, sizeof result);
}

uint8_t BackColorByte(int channel) {
    return static_cast<uint8_t>(static_cast<int>(mgBackColor[channel]));
}

int DrawFbp() {
    return dbuff_id == 0 ? frame_buf0 : frame_buf1;
}

int DisplayFbp() {
    return dbuff_id == 0 ? frame_buf1 : frame_buf0;
}

bool VuProgIdValid(int id) {
    if (id < MG_VU_PROG_USER) {
        return id >= 0 && id < MG_VU_PROG_BUILTIN_NUM;
    }

    const int index = id - MG_VU_PROG_USER;
    return index < user_prog_num && user_prog_adr != nullptr && user_prog_adr[index] != nullptr;
}

gfx::TextureBinding BindingFor(mgPortTexture found, uint64_t tex0, uint64_t tex1) {
    gfx::TextureBinding binding;
    binding.texture = found.texture;
    binding.palette = found.palette;
    binding.filter = mgPortFilter(tex1);
    binding.wrap_u = mgPortWrapU(gs_state.clamp);
    binding.wrap_v = mgPortWrapV(gs_state.clamp);
    binding.ignore_alpha = FromRaw<sceGsTex0>(tex0).TCC == 0;
    return binding;
}

// The renderer refuses a draw that samples the target it renders into, and the frame moves on within a
// tick, so a frame sampled into another target is grabbed at the binding: the snapshot is recorded
// here and holds the frame as it stands at this draw.
mgPortTexture GrabFrameIfSampled(mgPortTexture found) {
    if (found.texture != gfx::kMainTarget || current_target == gfx::kMainTarget || !gfx_open) {
        return found;
    }

    const gfx::TextureHandle grab = mgPortSnapshotFrame();
    if (grab == gfx::kNullTexture) {
        return found;
    }

    return {.texture = grab, .palette = found.palette};
}

gfx::TextureHandle RenderTargetHandle(uint32_t tbp0) {
    const auto it = render_targets.find(tbp0);
    return it != render_targets.end() ? it->second.handle : gfx::kNullTexture;
}

int BytesPerTexel(int psm) {
    switch (psm) {
        case SCE_GS_PSMCT32:
            return 4;
        case SCE_GS_PSMCT24:
            return 3;
        case SCE_GS_PSMCT16:
        case SCE_GS_PSMCT16S:
            return 2;
        default:
            return 0;
    }
}

// rgba is the renderer's units (0xFF opaque); the 16-bit formats keep one alpha bit.
void WriteTexel(uint8_t *out, int psm, const uint8_t *rgba) {
    const int r = rgba[0];
    const int g = rgba[1];
    const int b = rgba[2];
    const int a = rgba[3];

    switch (psm) {
        case SCE_GS_PSMCT32:
            out[0] = static_cast<uint8_t>(r);
            out[1] = static_cast<uint8_t>(g);
            out[2] = static_cast<uint8_t>(b);
            out[3] = static_cast<uint8_t>((a * 0x80 + 127) / 0xFF);
            break;
        case SCE_GS_PSMCT24:
            out[0] = static_cast<uint8_t>(r);
            out[1] = static_cast<uint8_t>(g);
            out[2] = static_cast<uint8_t>(b);
            break;
        default: {
            const int texel = (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10) | (a >= 0x80 ? 1 << 15 : 0);
            out[0] = static_cast<uint8_t>(texel & 0xFF);
            out[1] = static_cast<uint8_t>(texel >> 8);
            break;
        }
    }
}

// Outside a recording and a frame. After a canonical render kPreviousFrame is the tick's image; the
// presented frame is only the fallback.
bool ReadNow(gfx::TextureHandle target, std::vector<uint8_t> &rgba, uint32_t &width, uint32_t &height) {
    if (target == gfx::kMainTarget) {
        return gfx::ReadbackTexture(gfx::kPreviousFrame, rgba, width, height) ||
               gfx::ReadbackFrame(rgba, width, height);
    }

    return gfx::ReadbackTexture(target, rgba, width, height);
}

bool WriteScreenshotDisplayFrames() {
    if (PresentGetSettings().interpolation && mgPortPreviousList() == nullptr) {
        CT_LOG_WARN(Gfx, "mglib: frame {} has no previous list, display frames skipped", frame_count);
        return true;
    }

    const int count = screenshot_options.display_frames;
    bool      written = true;

    for (int k = 0; k < count && written; ++k) {
        std::vector<uint8_t>  rgba;
        uint32_t              width = 0;
        uint32_t              height = 0;
        std::filesystem::path name = screenshot_path.stem();
        name += "-display-" + std::to_string(k) + ".png";
        const std::filesystem::path path = screenshot_path.parent_path() / name;
        const float                 alpha = static_cast<float>(k) / static_cast<float>(count);
        written = PresentScreenshotDisplay(alpha, rgba, width, height) && gfx::WritePng(path, rgba.data(), width, height);

        if (written) {
            CT_LOG_INFO(Gfx, "mglib: display frame {} of frame {} written to {}", k, frame_count,
                        PathsDisplay(path));
        } else {
            CT_LOG_ERROR(Gfx, "mglib: display frame {} of frame {} could not be written to {}", k, frame_count,
                         PathsDisplay(path));
        }
    }

    return written;
}

// Runs after the tick's canonical render, outside a recording, so the readbacks see the finished image.
void CacheMarkedColors() {
    for (const gfx::TextureHandle target : color_marks) {
        ColorImage image;
        const bool read = ReadNow(target, image.rgba, image.width, image.height);

        if (read) {
            color_cache[target] = std::move(image);
        }
    }

    color_marks.clear();
}

void AnswerDepthQueries() {
    for (int slot = kStoreDepthSlot; slot < kDepthSlotCount; ++slot) {
        if (!depth_pending[slot]) {
            continue;
        }

        depth_pending[slot] = false;
        depth_answer[slot] = gfx::DepthResult(static_cast<uint32_t>(slot));

        if (slot == kStoreDepthSlot) {
            depth_answered_rect = depth_queued_rect;
        }
    }
}

// Rect edges are 12.4 and inclusive, as mgRect defines them.
bool InclusiveLogicalRect(const mgRect<int> &rect, gfx::Rect &out) {
    if (rect.right - rect.left + 1 <= 0 || rect.bottom - rect.top + 1 <= 0) {
        return false;
    }

    const int left = rect.left / 16;
    const int top = rect.top / 16;
    out = gfx::Rect{.x = left, .y = top, .w = rect.right / 16 - left + 1, .h = rect.bottom / 16 - top + 1};
    return true;
}

/**
 * Finds the texel scale of a converted texture image or its animation target.
 */
float TextureScale(gfx::TextureHandle handle) {
    for (const auto &[key, target] : render_targets) {
        if (target.handle == handle) {
            return target.texture_scale;
        }
    }
    return MgTextureImageScale(handle);
}

/**
 * Maps a retail texture rectangle onto its physical canvas.
 */
gfx::Rect ScaleRectangle(gfx::Rect rect, float scale) {
    return {.x = static_cast<int>(rect.x * scale), .y = static_cast<int>(rect.y * scale), .w = static_cast<int>(rect.w * scale), .h = static_cast<int>(rect.h * scale)};
}

/**
 * Applies the current animation target's physical scale to the draw scissor.
 */
gfx::DrawState TargetDrawState(gfx::DrawState state) {
    const float scale = TextureScale(current_target);
    auto       &rect = state.scissor_rect;
    rect = {.x = rect.x * scale, .y = rect.y * scale, .w = rect.w * scale, .h = rect.h * scale};
    return state;
}

std::vector<gfx::Vertex2D> ScaleVertices(std::span<const gfx::Vertex2D> vertices, float target_scale,
                                         float source_scale) {
    std::vector<gfx::Vertex2D> scaled(vertices.begin(), vertices.end());
    for (auto &vertex : scaled) {
        vertex.x *= target_scale;
        vertex.y *= target_scale;
        vertex.u *= source_scale;
        vertex.v *= source_scale;
    }
    return scaled;
}

void CopyRectangle(gfx::TextureHandle src, const mgRect<int> &rect, gfx::TextureHandle dst, int dst_x, int dst_y) {
    if (src == gfx::kNullTexture || dst == gfx::kNullTexture) {
        return;
    }

    gfx::Rect source{};
    if (InclusiveLogicalRect(rect, source)) {
        const float     src_scale = TextureScale(src);
        const float     dst_scale = TextureScale(dst);
        const gfx::Rect destination{.x = dst_x >> 4, .y = dst_y >> 4, .w = source.w, .h = source.h};
        gfx::BlitTexture(src, ScaleRectangle(source, src_scale), dst,
                         ScaleRectangle(destination, dst_scale), gfx::Filter::Nearest);
    }
}

// A draw into a texture whose frame grab is registered goes to the grab: replacing it would drop the
// window's width and the grab's contents, which the same frame still samples.
gfx::TextureHandle FrameGrabAt(uint32_t tbp0) {
    const auto it = render_targets.find(tbp0);
    return it != render_targets.end() && it->second.frame_target ? it->second.handle : gfx::kNullTexture;
}

// The copy is retail's 1:1 texel copy in logical units; the frame target's mapping brings the window's sides.
void CopyFrameInto(gfx::TextureHandle frame, const mgRect<int> &rect, int dst_x, int dst_y,
                   gfx::TextureHandle target) {
    gfx::Rect source{};

    if (target != gfx::kNullTexture && InclusiveLogicalRect(rect, source)) {
        gfx::BlitTexture(frame, source, target, gfx::Rect{.x = dst_x >> 4, .y = dst_y >> 4, .w = source.w, .h = source.h},
                         gfx::Filter::Nearest);
    }
}

// Registers carry no size; the texture they resolve to is the only source of one.
gfx::TextureHandle FrameTargetFor(const sceGsTex0 &dst) {
    const std::optional<gfx::TextureInfo> info = gfx::GetTextureInfo(mgPortFindTexture(ToRaw(dst)).texture);

    if (!info) {
        return gfx::kNullTexture;
    }

    return mgPortRenderTarget(static_cast<uint32_t>(dst.TBP0), static_cast<int>(info->width),
                              static_cast<int>(info->height), static_cast<int>(dst.PSM), true);
}

// Frame-buffer globals are set as retail does; the copy is a plain blit, so the caller's draw
// environment does not apply to it.
void StretchInto(gfx::TextureHandle src, const mgRect<int> &src_rect, const sceGsTex0 &dst_tex0, int dst_height,
                 const mgRect<int> &dst_rect, const mgCTexture *dst_texture) {
    if (src == gfx::kNullTexture) {
        return;
    }

    const int width = static_cast<int>(dst_tex0.TBW) * 64;
    mgSetPkFrameBuffer((dst_tex0.TBP0 / 32), width, (dst_height + 63) & ~63,
                       static_cast<int>(dst_tex0.PSM));

    const gfx::TextureHandle dst = dst_texture != nullptr ? mgPortFindTexture(dst_texture).texture
                                                          : mgPortFindTexture(ToRaw(dst_tex0)).texture;

    // Sprite corners: right and bottom are the far edge, exclusive.
    const auto to_rect = [](const mgRect<int> &rect) {
        return gfx::Rect{.x = rect.left / 16, .y = rect.top / 16, .w = rect.right / 16 - rect.left / 16, .h = rect.bottom / 16 - rect.top / 16};
    };
    const auto is_empty = [](const mgRect<int> &rect) {
        return rect.right <= rect.left || rect.bottom <= rect.top;
    };

    if (dst != gfx::kNullTexture && !is_empty(src_rect) && !is_empty(dst_rect)) {
        const gfx::Rect from = ScaleRectangle(to_rect(src_rect), TextureScale(src));
        const gfx::Rect to = ScaleRectangle(to_rect(dst_rect), TextureScale(dst));
        gfx::BlitTexture(src, from, dst, to, gfx::Filter::Linear);
    }

    mgSetPkFrameBuffer(-1, -1, -1, -1);
}

mgPortExtent ExtentOf(float left, float top, float right, float bottom) {
    const float centre_x = static_cast<float>(mgScreenWidth) / 2.0f;
    const float centre_y = static_cast<float>(mgScreenHeight) / 2.0f;

    mgPortExtent extent;
    extent.left = left;
    extent.top = top;
    extent.right = right;
    extent.bottom = bottom;
    extent.half_width = std::max(centre_x - left, right - centre_x);
    extent.half_height = std::max(centre_y - top, bottom - centre_y);
    extent.gs_left = static_cast<float>(mgScreenOffx) + left;
    extent.gs_top = static_cast<float>(mgScreenOffy) + top;
    extent.gs_right = static_cast<float>(mgScreenOffx) + right;
    extent.gs_bottom = static_cast<float>(mgScreenOffy) + bottom;
    return extent;
}

// Only x and y follow the visible extent; the depth components stay retail's.
void ApplyVisibleBox(mgRENDER_INFO &info) {
    const mgPortExtent extent = mgPortVisibleExtent();
    const float        centre_x = 0.5f * static_cast<float>(mgScreenWidth);
    const float        centre_y = 0.5f * static_cast<float>(mgScreenHeight);
    info.screen_box_min[0] = extent.left - centre_x;
    info.screen_box_min[1] = extent.top - centre_y;
    info.screen_box_max[0] = extent.right - centre_x;
    info.screen_box_max[1] = extent.bottom - centre_y;
}

// Letterboxed, nothing is drawn or cleared past the logical frame, so the bars keep what Fill drew there.
void ClearBars() {
    const gfx::LogicalRect frame = gfx::LogicalFrame();
    const gfx::LogicalRect visible = gfx::VisibleLogicalRect(gfx::kMainTarget);
    const float            right = frame.x + frame.w;
    const float            bottom = frame.y + frame.h;
    const gfx::LogicalRect bars[] = {
        {.x = visible.x, .y = visible.y, .w = frame.x - visible.x,           .h = visible.h                     },
        {.x = right,     .y = visible.y, .w = visible.x + visible.w - right, .h = visible.h                     },
        {.x = frame.x,   .y = visible.y, .w = frame.w,                       .h = frame.y - visible.y           },
        {.x = frame.x,   .y = bottom,    .w = frame.w,                       .h = visible.y + visible.h - bottom},
    };
    const uint8_t black[4] = {0, 0, 0, 0x80};
    for (const gfx::LogicalRect &bar : bars) {
        if (bar.w > 0.0f && bar.h > 0.0f) {
            gfx::Clear(true, black, false, 0.0f, &bar);
        }
    }
}

} // namespace

// Frame

void mgPortSetFrameLayout(const gfx::FrameLayout &layout) {
    // The two main images alternate between ticks, so letterboxing waits until a tick has cleared each.
    constexpr int          required_clears = 2;
    const gfx::FrameLayout current = gfx::CurrentFrameLayout();
    gfx::FrameLayout       applied = layout;
    if (layout.aspect == gfx::AspectMode::Letterbox && current.aspect == gfx::AspectMode::Fill &&
        letterbox_clears < required_clears) {
        letterbox_clears = std::max(letterbox_clears, 0);
        applied.aspect = gfx::AspectMode::Fill;
    } else {
        letterbox_clears = -1;
    }
    if (applied.aspect != current.aspect || applied.ui_scale != current.ui_scale) {
        gfx::SetFrameLayout(applied);
    }
}

bool mgPortRendererReady() {
    return ready;
}

bool mgPortFrameOpen() {
    return frame_open;
}

int mgPortFrameCount() {
    return frame_count;
}

void mgPortExitAfterFrames(int frames, const std::filesystem::path &screenshot) {
    exit_frames = frames;
    screenshot_path = screenshot;
}

void mgPortSetScreenshotOptions(const mgPortScreenshotOptions &options) {
    screenshot_options = options;
}

// Projection

mgPortProjection mgPortCurrentProjection() {
    mgPortProjection projection;
    projection.eye = mgRenderInfo.projection;
    projection.near_z = mgRenderInfo.clip_min[2];
    projection.far_z = mgRenderInfo.clip_max[2];
    projection.aspect_y = mgRenderInfo.aspect[1][1];
    projection.width = static_cast<float>(mgScreenWidth);
    projection.height = static_cast<float>(mgScreenHeight);
    return projection;
}

void mgPortEyeToClip(const mgPortProjection &projection, gfx::TextureHandle target, float out[16]) {
    gfx::LogicalMapping mapping = gfx::GetLogicalMapping(target);
    const float         scale = TextureScale(target);
    mapping.scale_x *= scale;
    mapping.scale_y *= scale;

    if (!(projection.eye > 0.0f) || !(projection.far_z > projection.near_z) || mapping.pixel_width == 0 ||
        mapping.pixel_height == 0) {
        SetIdentity(out);
        return;
    }

    const auto  pixel_width = static_cast<float>(mapping.pixel_width);
    const auto  pixel_height = static_cast<float>(mapping.pixel_height);
    const float depth_span = projection.far_z - projection.near_z;

    std::memset(out, 0, 16 * sizeof(float));
    out[0] = 2.0f * mapping.scale_x * projection.eye / pixel_width;
    out[8] = 2.0f * mapping.scale_x * (projection.width / 2.0f) / pixel_width +
             2.0f * mapping.offset_x / pixel_width - 1.0f;
    out[5] = 2.0f * mapping.scale_y * projection.aspect_y * projection.eye / pixel_height;
    out[9] = 2.0f * mapping.scale_y * (projection.height / 2.0f) / pixel_height +
             2.0f * mapping.offset_y / pixel_height - 1.0f;
    out[10] = -projection.near_z / depth_span;
    out[14] = projection.near_z * projection.far_z / depth_span;
    out[11] = 1.0f;
}

void mgPortWorldToClip(float out[16]) {
    float eye_to_clip[16];
    mgPortEyeToClip(mgPortCurrentProjection(), mgPortCurrentTarget(), eye_to_clip);

    float view[16];
    std::memcpy(view, mgRenderInfo.view, sizeof view);
    MultiplyColumnMajor(eye_to_clip, view, out);
}

gfx::MeshTransform mgPortMeshTransform(const float model[16]) {
    gfx::MeshTransform transform = gfx::IdentityMeshTransform();
    mgPortEyeToClip(mgPortCurrentProjection(), mgPortCurrentTarget(), transform.projection);
    std::memcpy(transform.view, mgRenderInfo.view, sizeof transform.view);
    std::memcpy(transform.model, model, sizeof transform.model);
    return transform;
}

float mgPortDepth(uint32_t gs_z) {
    return std::clamp(static_cast<float>(gs_z) / DepthRange(), 0.0f, 1.0f);
}

uint32_t mgPortGsDepth(float depth) {
    return static_cast<uint32_t>(std::lround(std::clamp(depth, 0.0f, 1.0f) * DepthRange()));
}

float mgPortLogicalX(int gs_x) {
    return static_cast<float>(gs_x) / 16.0f - static_cast<float>(mgScreenOffx);
}

float mgPortLogicalY(int gs_y) {
    return static_cast<float>(gs_y) / 16.0f - static_cast<float>(mgScreenOffy);
}

// Visible extent

// mgPortLogicalX/Y are the identity once the screen offset is removed, so renderer logical units are
// the game's screen units.
mgPortExtent mgPortVisibleExtent(gfx::TextureHandle target) {
    if (mgPortRendererReady()) {
        const gfx::LogicalRect rect = gfx::VisibleLogicalRect(target);

        if (rect.w > 0.0f && rect.h > 0.0f) {
            const float scale = TextureScale(target);
            return ExtentOf(rect.x / scale, rect.y / scale, (rect.x + rect.w) / scale,
                            (rect.y + rect.h) / scale);
        }
    }

    return ExtentOf(0.0f, 0.0f, static_cast<float>(mgScreenWidth), static_cast<float>(mgScreenHeight));
}

mgPortExtent mgPortVisibleExtent() {
    return mgPortVisibleExtent(mgPortCurrentTarget());
}

mgPortExtent mgPortVisibleUiExtent(gfx::TextureHandle target) {
    mgPortExtent extent = mgPortVisibleExtent(target);

    if (mgPortRendererReady()) {
        const gfx::LogicalMapping scene = gfx::GetLogicalMapping(target);
        const gfx::LogicalMapping ui = gfx::GetUiMapping(target);
        const auto                ui_x = [&](float x) { return (x * scene.scale_x + scene.offset_x - ui.offset_x) / ui.scale_x; };
        const auto                ui_y = [&](float y) { return (y * scene.scale_y + scene.offset_y - ui.offset_y) / ui.scale_y; };
        extent = ExtentOf(ui_x(extent.left), ui_y(extent.top), ui_x(extent.right), ui_y(extent.bottom));
    }

    return extent;
}

mgPortScreenClipScope::mgPortScreenClipScope(bool enabled) : saved(screen_clip) {
    screen_clip = screen_clip || enabled;
}

mgPortScreenClipScope::~mgPortScreenClipScope() {
    screen_clip = saved;
}

// GS state

mgPortGsState &mgPortGs() {
    return gs_state;
}

// The state My_dma_start0 leaves the GS in (docs/vu1/dma_start0.md, 8.1).
void mgPortResetGs() {
    gs_state.test = 0x5000B;
    gs_state.zbuf = ToRaw(mgZBUF_1);
    gs_state.alpha = 0x44;
    gs_state.texa = 0x0000008000008080ULL;
    gs_state.clamp = 0;
    gs_state.tex1 = 0x61;
    gs_state.prim_tex0 = 0;
    gs_state.prim_tex1 = 0;
    gs_state.prim_tex_owner = nullptr;
    gs_state.inherit_prim_texture = false;
    gs_state.scissor[0] = 0;
    gs_state.scissor[1] = 0;
    gs_state.scissor[2] = 639;
    gs_state.scissor[3] = 223;
    gs_state.fog_color[0] = 200;
    gs_state.fog_color[1] = 200;
    gs_state.fog_color[2] = 200;
}

gfx::DrawState mgPortDrawState(const mgPortGsState &state) {
    gfx::DrawState draw;
    mgPortApplyTest(draw, state.test);
    mgPortApplyZbuf(draw, state.zbuf);
    mgPortApplyAlpha(draw, state.alpha);
    mgPortApplyTexa(draw, state.texa);
    mgPortApplyScissor(draw, state.scissor);

    for (int channel = 0; channel < 3; ++channel) {
        draw.fog_color[channel] = state.fog_color[channel];
    }

    return draw;
}

gfx::DrawState mgPortDrawState() {
    return mgPortDrawState(gs_state);
}

void mgPortApplyTest(gfx::DrawState &state, uint64_t test) {
    const auto reg = FromRaw<sceGsTest>(test);
    state.alpha_test = reg.ATE != 0;
    state.alpha_func = static_cast<gfx::AlphaFunc>(reg.ATST);
    state.alpha_ref = static_cast<uint8_t>(reg.AREF);
    state.depth_test = reg.ZTE != 0 ? static_cast<gfx::DepthTest>(reg.ZTST) : gfx::DepthTest::Always;

    const gfx::StencilFace date_zero{.compare = gfx::CompareOp::Equal, .fail = gfx::StencilOp::Keep, .pass = gfx::StencilOp::Keep, .depth_fail = gfx::StencilOp::Keep, .reference = 0, .compare_mask = kDestAlphaBit, .write_mask = 0};
    auto                   date_one = date_zero;
    date_one.reference = kDestAlphaBit;
    const gfx::StencilFace date_write{.compare = gfx::CompareOp::Always, .fail = gfx::StencilOp::Keep, .pass = gfx::StencilOp::Replace, .depth_fail = gfx::StencilOp::Keep, .reference = 0, .compare_mask = 0xff, .write_mask = kDestAlphaBit};
    if (!dest_alpha_write && state.stencil_front == date_write && state.stencil_back == date_write) {
        state.color_write_mask = gfx::kWriteRgba;
    }
    if (!dest_alpha_write && (!dest_alpha_valid || reg.DATE == 0) && state.stencil_front == state.stencil_back &&
        (state.stencil_front == date_zero || state.stencil_front == date_one || state.stencil_front == date_write)) {
        state.stencil_test = false;
        state.stencil_front = {};
        state.stencil_back = {};
    }

    if (dest_alpha_write) {
        state.alpha_test = false;
        state.stencil_test = true;
        state.stencil_front = date_write;
        state.stencil_back = date_write;
        state.color_write_mask = 0;
    } else if (dest_alpha_valid && reg.DATE != 0) {
        state.stencil_test = true;
        state.stencil_front = reg.DATM != 0 ? date_one : date_zero;
        state.stencil_back = state.stencil_front;
    }
}

void mgPortBeginDestAlphaMask() {
    if (!gfx_open) {
        return;
    }

    gfx::ClearStencil(kDestAlphaBit, nullptr);
    dest_alpha_valid = true;
    dest_alpha_write = true;
}

void mgPortEndDestAlphaMask() {
    dest_alpha_write = false;
}

void mgPortApplyZbuf(gfx::DrawState &state, uint64_t zbuf) {
    state.depth_write = FromRaw<sceGsZbuf>(zbuf).ZMSK == 0;
}

void mgPortApplyAlpha(gfx::DrawState &state, uint64_t alpha) {
    const auto reg = FromRaw<sceGsAlpha>(alpha);
    state.alpha.a = static_cast<uint8_t>(reg.A);
    state.alpha.b = static_cast<uint8_t>(reg.B);
    state.alpha.c = static_cast<uint8_t>(reg.C);
    state.alpha.d = static_cast<uint8_t>(reg.D);
    state.alpha.fix = static_cast<uint8_t>(reg.FIX);
}

void mgPortApplyTexa(gfx::DrawState &state, uint64_t texa) {
    const auto reg = FromRaw<sceGsTexa>(texa);
    state.texa_aem = reg.AEM != 0;
    state.texa_ta0 = static_cast<uint8_t>(reg.TA0);
}

void mgPortApplyScissor(gfx::DrawState &state, const int scissor[4]) {
    if (screen_clip) {
        // Not carried past the screen's edges, as a scissor that reaches them otherwise is.
        state.extend_scissor = false;
        const int left = std::max(0, scissor[0]);
        const int top = std::max(0, scissor[1]);
        const int right = std::min(mgScreenWidth - 1, scissor[2]);
        const int bottom = std::min(mgScreenHeight - 1, scissor[3]);
        state.scissor = true;
        state.scissor_rect = {.x = static_cast<float>(left), .y = static_cast<float>(top), .w = static_cast<float>(std::max(0, right - left + 1)), .h = static_cast<float>(std::max(0, bottom - top + 1))};
        return;
    }

    if (scissor[0] <= 0 && scissor[1] <= 0 && scissor[2] >= mgScreenWidth - 1 &&
        scissor[3] >= mgScreenHeight - 1) {
        state.scissor = false;
        return;
    }

    state.scissor = true;
    state.scissor_rect = {.x = static_cast<float>(scissor[0]), .y = static_cast<float>(scissor[1]), .w = static_cast<float>(scissor[2] - scissor[0] + 1), .h = static_cast<float>(scissor[3] - scissor[1] + 1)};
}

void mgPortApplyDrawEnv(gfx::DrawState &state, const mgCDrawEnv &env) {
    mgPortApplyTest(state, ToRaw(env.test));
    mgPortApplyZbuf(state, ToRaw(env.zbuf));
    mgPortApplyAlpha(state, ToRaw(env.alpha));
}

gfx::Wrap mgPortWrapU(uint64_t clamp) {
    return FromRaw<sceGsClamp>(clamp).WMS == 0 ? gfx::Wrap::Repeat : gfx::Wrap::Clamp;
}

gfx::Wrap mgPortWrapV(uint64_t clamp) {
    return FromRaw<sceGsClamp>(clamp).WMT == 0 ? gfx::Wrap::Repeat : gfx::Wrap::Clamp;
}

gfx::Filter mgPortFilter(uint64_t tex1) {
    return FromRaw<sceGsTex1>(tex1).MMAG != 0 ? gfx::Filter::Linear : gfx::Filter::Nearest;
}

// Textures

void mgPortSetTextureLookup(mgPortTextureLookup by_texture, mgPortTex0Lookup by_tex0) {
    lookup_texture = by_texture;
    lookup_tex0 = by_tex0;
}

mgPortTexture mgPortFindTexture(uint64_t tex0) {
    const uint32_t tbp0 = static_cast<uint32_t>(FromRaw<sceGsTex0>(tex0).TBP0);

    if (tbp0 == static_cast<uint32_t>(DrawFbp()) << 5) {
        return {.texture = gfx::kMainTarget, .palette = gfx::kNullTexture};
    }

    if (tbp0 == static_cast<uint32_t>(DisplayFbp()) << 5) {
        return {.texture = gfx::kPreviousFrame, .palette = gfx::kNullTexture};
    }

    if (const gfx::TextureHandle target = RenderTargetHandle(tbp0); target != gfx::kNullTexture) {
        return {.texture = target, .palette = gfx::kNullTexture};
    }

    if (lookup_tex0 != nullptr) {
        return lookup_tex0(tex0);
    }

    return {};
}

mgPortTexture mgPortFindTexture(const mgCTexture *texture) {
    if (texture == nullptr) {
        return {};
    }

    if (texture == &frame_tex) {
        return mgPortFindTexture(ToRaw(frame_tex.tex0));
    }

    // A reload is only noticed on lookup: the registry image it left behind no longer seeds this target.
    if (const auto record = registered_targets.find(texture);
        record != registered_targets.end() && lookup_texture != nullptr &&
        lookup_texture(texture).texture != record->second.seeded_from) {
        registered_targets.erase(record);
        texture_targets.erase(texture);
    }

    if (const auto it = texture_targets.find(texture); it != texture_targets.end()) {
        if (const gfx::TextureHandle target = RenderTargetHandle(it->second); target != gfx::kNullTexture) {
            return {.texture = target, .palette = gfx::kNullTexture};
        }
    }

    if (lookup_texture != nullptr) {
        const mgPortTexture found = lookup_texture(texture);

        if (found.texture != gfx::kNullTexture) {
            return found;
        }
    }

    return mgPortFindTexture(ToRaw(texture->tex0));
}

gfx::TextureBinding mgPortBinding(const mgCTexture *texture) {
    if (texture == nullptr) {
        return BindingFor({}, 0, 0);
    }

    return BindingFor(GrabFrameIfSampled(mgPortFindTexture(texture)), ToRaw(texture->tex0), ToRaw(texture->tex1));
}

gfx::TextureBinding mgPortBinding(uint64_t tex0, uint64_t tex1) {
    return BindingFor(GrabFrameIfSampled(mgPortFindTexture(tex0)), tex0, tex1);
}

void mgPortAdoptColorVariant(const mgCTexture *src, mgCTexture *dst) {
    if (src != nullptr && dst != nullptr) {
        MgTextureSelectVariant(dst, MgTextureVariantSelector(src));
    }
}

// Render targets

gfx::TextureHandle mgPortSnapshotFrame() {
    if (!gfx_open) {
        return gfx::kNullTexture;
    }
    int width = 0;
    int height = 0;
    ScreenSizeForMode(mgScreenMode, &width, &height);
    const gfx::TextureHandle grab = gfx::NamedRenderTarget("mglib frame grab", static_cast<uint32_t>(width),
                                                           static_cast<uint32_t>(height), false, false, true);
    return grab != gfx::kNullTexture && gfx::SnapshotFrame(grab) ? grab : gfx::kNullTexture;
}

gfx::TextureHandle mgPortCurrentTarget() {
    return current_target;
}

/**
 * Saves native framebuffer coordinates and render inputs for a scoped auxiliary draw.
 */
struct mgPortRenderStateScope::State {
    mgRENDER_INFO      render = mgRenderInfo;                                                                                             /**< Camera, projection, lighting and clip state. */
    mgPortGsState      gs = gs_state;                                                                                                     /**< Native GS draw state. */
    mgCTexture         frame = frame_tex;                                                                                                 /**< Current framebuffer's native texture descriptor. */
    sceGsFrame         frame_register = mgFRAME_1;                                                                                        /**< Current GS framebuffer register. */
    gfx::TextureHandle target = current_target;                                                                                           /**< Actual render target including registered aliases. */
    std::array<int, 8> screen{mgScreenWidth, mgScreenHeight, mgScreenNX, mgScreenNY, mgScreenMX, mgScreenMY, mgScreenOffx, mgScreenOffy}; /**< Logical framebuffer dimensions and coordinate bounds. */
    bool               alpha_valid = dest_alpha_valid;                                                                                    /**< Whether the current target has a destination alpha mask. */
    bool               alpha_write = dest_alpha_write;                                                                                    /**< Whether draws are writing destination alpha coverage. */
    bool               shadow = in_shadow;                                                                                                /**< Whether draws use shadow-volume state. */
};

mgPortRenderStateScope::mgPortRenderStateScope() : state(std::make_unique<State>()) {}

mgPortRenderStateScope::~mgPortRenderStateScope() {
    mgRenderInfo = state->render;
    gs_state = state->gs;
    frame_tex = state->frame;
    mgFRAME_1 = state->frame_register;
    current_target = state->target;
    mgScreenWidth = state->screen[0];
    mgScreenHeight = state->screen[1];
    mgScreenNX = state->screen[2];
    mgScreenNY = state->screen[3];
    mgScreenMX = state->screen[4];
    mgScreenMY = state->screen[5];
    mgScreenOffx = state->screen[6];
    mgScreenOffy = state->screen[7];
    dest_alpha_valid = state->alpha_valid;
    dest_alpha_write = state->alpha_write;
    in_shadow = state->shadow;
    if (gfx_open) {
        gfx::SetRenderTarget(current_target);
    }
}

float mgPortTextureScale(gfx::TextureHandle texture) {
    return TextureScale(texture);
}

gfx::TextureHandle mgPortRenderTarget(uint32_t tbp0, int width, int height, int psm, bool frame_target) {
    if (const auto it = render_targets.find(tbp0); it != render_targets.end()) {
        const RenderTargetEntry &entry = it->second;

        if (entry.width == width && entry.height == height && entry.psm == psm &&
            entry.frame_target == frame_target) {
            return entry.handle;
        }

        gfx::DestroyTexture(entry.handle);
        std::erase_if(registered_targets, [tbp0](const auto &record) { return record.second.tbp0 == tbp0; });
    }

    const gfx::TextureHandle handle =
        gfx::CreateRenderTarget(static_cast<uint32_t>(width), static_cast<uint32_t>(height),
                                psm != SCE_GS_PSMCT24, false, frame_target);
    render_targets[tbp0] = RenderTargetEntry{.handle = handle, .width = width, .height = height, .psm = psm, .frame_target = frame_target};
    return handle;
}

// Keyed by the texture's TBP0 rather than holding the handle, so a size or format change that
// recreates the target does not leave the texture with a destroyed handle.
gfx::TextureHandle mgPortRenderTarget(const mgCTexture *texture, bool frame_target) {
    if (texture == nullptr) {
        return gfx::kNullTexture;
    }

    // Brings the registry up to date first. A RAM image attached after EnterTexture (the menu grab, the
    // dungeon's cross-fade capture) would otherwise be noticed by the next reload, whose rebuild releases
    // this target and leaves the draw sampling that buffer's stale bytes.
    if (lookup_texture != nullptr) {
        lookup_texture(texture);
    }

    const auto tbp0 = static_cast<uint32_t>(texture->tex0.TBP0);
    texture_targets[texture] = tbp0;
    const auto  physical = MgTexturePhysicalExtent(texture);
    const float scale = static_cast<float>(physical.width) / (1u << texture->tex0.TW);
    const int   width = !frame_target && scale > 1 ? physical.width : texture->width;
    const int   height = !frame_target && scale > 1 ? physical.height : texture->height;
    const auto  handle = mgPortRenderTarget(tbp0, width, height, static_cast<int>(texture->tex0.PSM), frame_target);
    render_targets[tbp0].texture_scale = frame_target ? 1.0f : scale;
    return handle;
}

void mgPortReleaseTextureTarget(uint32_t tbp0) {
    if (const auto it = render_targets.find(tbp0); it != render_targets.end()) {
        gfx::DestroyTexture(it->second.handle);
        render_targets.erase(it);
    }
    std::erase_if(texture_targets, [tbp0](const auto &record) { return record.second == tbp0; });
    std::erase_if(registered_targets, [tbp0](const auto &record) { return record.second.tbp0 == tbp0; });
}

// Submission

void mgPortDraw2D(gfx::Primitive primitive, std::span<const gfx::Vertex2D> vertices,
                  const gfx::TextureBinding &texture, const gfx::DrawState &state,
                  const gfx::Presentation2D *presentation) {
    if (!ready || !gfx_open) {
        return;
    }

    const float source_scale = TextureScale(texture.texture);
    const float target_scale = TextureScale(current_target);
    if (source_scale == 1.0f && target_scale == 1.0f) {
        gfx::Draw2D(primitive, vertices, texture, state, presentation);
        return;
    }
    const std::vector<gfx::Vertex2D> scaled = ScaleVertices(vertices, target_scale, source_scale);
    std::vector<gfx::Vertex2D>       presentation_vertices;
    gfx::Presentation2D              scaled_presentation;
    if (presentation) {
        presentation_vertices = ScaleVertices(presentation->vertices, target_scale, source_scale);
        scaled_presentation.vertices = presentation_vertices;
        scaled_presentation.state = TargetDrawState(presentation->state);
    }
    gfx::Draw2D(primitive, scaled, texture, TargetDrawState(state), presentation ? &scaled_presentation : nullptr);
}

void mgPortDrawMesh(gfx::MeshHandle mesh, uint32_t first_index, uint32_t index_count,
                    const gfx::MeshConstants &constants, const gfx::TextureBinding &texture,
                    const gfx::DrawState &state, const gfx::MeshTransform *transform) {
    if (!ready || !gfx_open) {
        return;
    }

    gfx::DrawMesh(mesh, first_index, index_count, constants, texture, TargetDrawState(state), transform);
}

void mgPortDrawMeshImmediate(std::span<const gfx::Vertex3D> vertices, std::span<const uint32_t> indices,
                             const gfx::MeshConstants &constants, const gfx::TextureBinding &texture,
                             const gfx::DrawState &state, const gfx::MeshTransform *transform) {
    if (!ready || !gfx_open) {
        return;
    }

    gfx::DrawMeshImmediate(vertices, indices, constants, texture, TargetDrawState(state), transform);
}

void mgPortDrawMeshProg0(gfx::MeshHandle mesh, uint32_t first_index, uint32_t index_count,
                         const gfx::MeshConstants &constants, const gfx::Prog0Constants &prog0,
                         const gfx::TextureBinding &texture, const gfx::DrawState &state,
                         const gfx::MeshTransform *transform, const gfx::Prog0Palette *palette) {
    if (!ready || !gfx_open) {
        return;
    }

    gfx::DrawMeshProg0(mesh, first_index, index_count, constants, prog0, texture, TargetDrawState(state), transform,
                       palette);
}

void mgPortDrawMeshImmediateProg0(std::span<const gfx::Vertex3D> vertices, std::span<const uint32_t> indices,
                                  const gfx::MeshConstants &constants, const gfx::Prog0Constants &prog0,
                                  const gfx::TextureBinding &texture, const gfx::DrawState &state,
                                  const gfx::MeshTransform *transform, const gfx::Prog0Palette *palette) {
    if (!ready || !gfx_open) {
        return;
    }

    gfx::DrawMeshImmediateProg0(vertices, indices, constants, prog0, texture, TargetDrawState(state), transform,
                                palette);
}

int mgPortVuProg() {
    return now_prog_id;
}

// Display lists

mgPortInterpScope::mgPortInterpScope(const void *object, float teleport_distance, bool blend_vertices,
                                     bool no_interpolation)
    : previous_key_(gfx::CurrentInterpKey()), previous_no_interpolation_(gfx::CurrentNoInterpolation()) {
    gfx::SetInterpKey(static_cast<gfx::InterpKey>(reinterpret_cast<uintptr_t>(object)), no_interpolation,
                      teleport_distance, blend_vertices);
}

mgPortInterpScope::~mgPortInterpScope() {
    gfx::SetInterpKey(previous_key_, previous_no_interpolation_);
}

void mgPortCutInterpolation() {
    ++camera_generation;
    if (recording) {
        gfx::CutInterpolation();
    } else {
        cut_next_tick = true;
    }
}

unsigned long long mgPortCameraGeneration() { return camera_generation; }

void mgPortCutCameraInterpolation() {
    ++camera_generation;
    if (recording) {
        gfx::CutCameraInterpolation();
    } else {
        cut_camera_next_tick = true;
    }
}

bool mgPortRecording() {
    return recording;
}

const gfx::DisplayList *mgPortLastList() {
    return last_list.get();
}

const gfx::DisplayList *mgPortPreviousList() {
    return previous_list.get();
}

gfx::DisplayListRef mgPortLastListRef() {
    return last_list;
}

gfx::DisplayListRef mgPortPreviousListRef() {
    return previous_list;
}

// Readback

bool mgPortCanonicalReadColor(gfx::TextureHandle target, std::vector<uint8_t> &rgba, uint32_t &width,
                              uint32_t &height) {
    if (!ready || target == gfx::kNullTexture) {
        return false;
    }

    if (!frame_open) {
        return ReadNow(target, rgba, width, height);
    }

    color_marks.insert(target);
    const auto it = color_cache.find(target);

    if (it == color_cache.end()) {
        return false;
    }

    rgba = it->second.rgba;
    width = it->second.width;
    height = it->second.height;
    return true;
}

bool mgPortReadColor(gfx::TextureHandle target, std::vector<uint8_t> &rgba, uint32_t &width, uint32_t &height) {
    return mgPortCanonicalReadColor(target, rgba, width, height);
}

int mgPortQueueDepthRead(float x, float y, float width, float height) {
    if (depth_next >= kDepthSlotCount) {
        return -1;
    }

    const int slot = depth_next++;
    depth_answer[slot].reset();

    if (gfx_open) {
        gfx::ReadDepth(static_cast<uint32_t>(slot), x, y, width, height);
        depth_pending[slot] = true;
    }

    return slot;
}

std::optional<float> mgPortDepthResult(int query) {
    if (query < 0 || query >= kDepthSlotCount) {
        return std::nullopt;
    }

    return depth_answer[query];
}

// Shadows

gfx::TextureHandle mgPortShadowTarget() {
    return in_shadow ? gfx::kMainTarget : gfx::kNullTexture;
}

bool mgPortInShadow() {
    return in_shadow;
}

// definitions replacing ps2/src/mglib.cpp

void mgInit(int screen_mode, int /*video_mode*/) {
    mgScreenMode = ScreenSizeForMode(screen_mode, &mgScreenWidth, &mgScreenHeight);
    mgScreenNX = -(mgScreenWidth >> 1);
    mgScreenNY = -(mgScreenHeight >> 1);
    mgScreenMX = mgScreenWidth + mgScreenNX;
    mgScreenMY = mgScreenHeight + mgScreenNY;
    mgScreenOffx = 0x800 - mgScreenWidth / 2;
    mgScreenOffy = 0x800 - mgScreenHeight / 2;
    mgScreenLeft = mgScreenOffx;
    mgScreenRight = mgScreenOffx + mgScreenWidth;
    mgScreenTop = mgScreenOffy;
    mgScreenBottom = mgScreenOffy + mgScreenHeight;
    mgScreenDepth = 32;
    mgScreenZDepth = 32;

    mgAntialiasing = 1;
    mgClearBackFlag = 1;
    mgFrameRate = 2;
    mgBackColor[0] = 0.0f;
    mgBackColor[1] = 0.0f;
    mgBackColor[2] = 0.0f;
    mgBackColor[3] = 128.0f;

    std::memset(static_cast<void *>(&mgRenderInfo), 0, sizeof(mgRenderInfo));
    mgRenderInfo.Initialize();
    mgDrawManager.texture_manager = &mgTexManager;
    mgDrawManager.render_info = &mgRenderInfo;

    const int aligned_height = (mgScreenHeight + 31) & ~31;
    frame_buf0 = 0;
    frame_buf1 = mgScreenWidth * aligned_height / 2048;
    dbuff_id = 0;

    mgTEX1_1 = FromRaw<sceGsTex1>(0x261);
    mgTEX1_2 = mgTEX1_1;
    mgTEST_1 = FromRaw<sceGsTest>(0x5000B);
    mgTEST_2 = mgTEST_1;
    mgALPHA_1 = FromRaw<sceGsAlpha>(0x44);
    mgALPHA_2 = mgALPHA_1;
    mgTEXA_1 = FromRaw<sceGsTexa>(0x100400000ULL);
    mgTEXA_2 = mgTEXA_1;
    mgZBUF_1 = FromRaw<sceGsZbuf>(static_cast<uint64_t>(frame_buf1 * 2) |
                                  (static_cast<uint64_t>(SCE_GS_PSMZ24 & 0xF) << 24));
    mgZBUF_2 = mgZBUF_1;
    mgRenderInfo.draw_env[0].zbuf = mgZBUF_1;
    mgRenderInfo.draw_env[1].zbuf = mgZBUF_2;

    mgVif1Packet = &vif_packet;
    data_id = 0;
    mgPortResetGs();
    ClockSetTickCallback(dc2::timing::OnVerticalBlank);
    mgSetPkFrameBuffer(-1, -1, -1, -1);
    cut_next_tick = true;
    cut_camera_next_tick = true;
    letterbox_clears = -1;
    ready = true;
}

void mgInitVif1Packet(u_long128 * /*unused*/, u_long128 * /*unused*/, int /*unused*/) {
}

void mgSetPacketBuffer(mgCMemory * /*unused*/, mgCMemory * /*unused*/) {
}

void mgSetDataBuffer(mgCMemory *pool_a, mgCMemory *pool_b, int skip_header) {
    struct ChildBuffer {
        u_long128 *data;
        int        quadwords;
    };

    const auto child_buffer = [skip_header](mgCMemory *pool) -> std::optional<ChildBuffer> {
        if (pool == nullptr || pool->lock != 0) {
            return std::nullopt;
        }
        const auto        available = dc2::memory::RemainingBytes(*pool);
        const auto        remaining = available.size() / sizeof(u_long128);
        const std::size_t reserve = skip_header != 0 ? 0x800 : 0;
        if (remaining <= reserve + 1) {
            return std::nullopt;
        }
        const std::size_t offset = skip_header != 0 ? 0x4000 : 0;
        return ChildBuffer{reinterpret_cast<u_long128 *>(available.data() + offset),
                           static_cast<int>(remaining - reserve)};
    };
    const auto first = child_buffer(pool_a);
    const auto second = child_buffer(pool_b);
    if (!first || !second) {
        throw std::length_error("packet data buffer has insufficient arena storage");
    }
    if (!data_buf[0].stShareBuffer(*pool_a, std::span(first->data, static_cast<std::size_t>(first->quadwords))) ||
        !data_buf[1].stShareBuffer(*pool_b, std::span(second->data, static_cast<std::size_t>(second->quadwords)))) {
        throw std::logic_error("packet data buffer has no live arena backing");
    }
    data_buf[0].stReset();
    data_buf[1].stReset();
}

mgCMemory *mgGetDataBuffer() {
    return &data_buf[data_id];
}

void mgSetRenderInfo(float fov, float clip_near, float clip_far) {
    mgRenderInfo.SetRenderInfo(fov, mgScreenWidth, mgScreenHeight, clip_near, clip_far,
                               mgScreenZDepth, 2096.0f / (3.0f * static_cast<float>(mgScreenWidth)));
    ApplyVisibleBox(mgRenderInfo);
}

void mgBeginFrame(mgCDrawManager *manager) {
    CT_PROFILE_REFRESH();
    if (manager == nullptr) {
        manager = &mgDrawManager;
    }

    manager->texture_manager = &mgTexManager;
    manager->render_info = &mgRenderInfo;
    MgTextureRefreshButtonGlyphs();
    dest_alpha_valid = false;
    dest_alpha_write = false;
    dc2::timing::BeginFrame();
    if (GetNowLoopNo() == LOOP_EDIT) {
        mgRefreshFieldProjection();
    }
    static const CScene    *last_scene = nullptr;
    static const mgCCamera *last_camera = nullptr;
    static int              last_event = 0;
    static const CMap      *last_map = nullptr;
    static bool             last_dungeon_eye = false;
    CScene                 *scene = GetNowLoopNo() == LOOP_DUNGEON ? DngMainScene : GetNowLoopNo() == LOOP_EDIT ? GetMainScene()
                                                                                                                : nullptr;
    auto                   *camera = scene ? scene->GetCamera(scene->active_camera) : nullptr;
    const int               event = scene ? scene->event_run : 0;
    const auto             *map = scene ? scene->GetMap(scene->active_map) : nullptr;
    const bool              dungeon_eye = GetNowLoopNo() == LOOP_DUNGEON && DngStatus.eye_view;
    if (scene != last_scene || camera != last_camera || event != last_event || map != last_map || (dungeon_eye && !last_dungeon_eye)) {
        mgPortCutCameraInterpolation();
        last_scene = scene;
        last_camera = camera;
        last_event = event;
        last_map = map;
    }
    // Entry takes its eye pose on the following logic tick; exit cuts at ResetEyeView in the tick that
    // restores the follow pose.
    last_dungeon_eye = dungeon_eye;

    if (!frame_open) {
        if (ready && !gfx::InFrame()) {
            gfx::BeginRecording();
            recording = true;
            gfx_open = true;

            if (cut_next_tick) {
                gfx::CutInterpolation();
                cut_next_tick = false;
            }

            if (cut_camera_next_tick) {
                gfx::CutCameraInterpolation();
                cut_camera_next_tick = false;
            }
        }

        frame_open = true;
    }

    mgBeginPacket(manager);
    mgSetPkTextureRepeat(1);
    mgSetPkFrameBuffer(-1, -1, -1, -1);
    // The window can change shape between ticks; SetRenderInfo only runs once per scene.
    if (manager->render_info != nullptr) {
        ApplyVisibleBox(*manager->render_info);
    }

    mgSetPkClearScreen(BackColorByte(0), BackColorByte(1), BackColorByte(2), BackColorByte(3));
}

void mgBeginPacket(mgCDrawManager *manager) {
    if (manager == nullptr) {
        manager = &mgDrawManager;
    }

    mgVif1Packet = &vif_packet;
    // Every manager uses the same per-frame data arena. Reset its callbacks with the packet quadwords,
    // releasing their face owners before an address can name another mode's packet.
    mgPortClearPacketDraws();
    data_buf[data_id].stReset();
    // BeginDraw falls back to packet_memory when handed no memory; the PC packet has none of its own.
    manager->packet_memory = &data_buf[data_id];
    manager->data_memory = &data_buf[data_id];
    manager->SetSortTable(1);
}

void mgEndFrame(mgCDrawManager *manager) {
    const auto update_end = std::chrono::steady_clock::now();
    bool       queued[4] = {};
    // The tick's canonical render and publication, when the render thread takes them after the lease.
    std::function<void()> queued_render;

    {
        // The tick's device work runs under the lease; an Async render thread draws no display frame until it ends.
        gfx::RenderLease lease;
        bool             tick_rendered = false;
        bool             canonical_endpoint_allowed = true;
        mgVisualPortFlushUploads();

        for (int slot = 0; slot < 4; ++slot) {
            MG_PICKZ &pick = mgPickZBuff[slot];

            if (pick.enable == 0) {
                continue;
            }

            if (pick.x < 4 || pick.x > mgScreenWidth - 4 || pick.y < 4 || pick.y > mgScreenHeight - 4) {
                pick.z = -1;
            } else if (gfx_open) {
                gfx::ReadDepth(static_cast<uint32_t>(slot), static_cast<float>(pick.x - 4),
                               static_cast<float>(pick.y - 4), 8.0f, 8.0f);
                queued[slot] = true;
            } else {
                pick.z = -1;
            }
        }

        if (gfx_open) {
            gfx::SetRenderTarget(gfx::kMainTarget);
            const bool clear_bars = letterbox_clears >= 0;
            if (clear_bars) {
                ClearBars();
                ++letterbox_clears;
            }
            gfx::DisplayListRef list = gfx::EndRecording();
            recording = false;
            // An async render thread renders the canonical list while this thread starts its next tick. A pause
            // picture, letterbox clear, colour capture or exit screenshot needs the render before the tick ends.
            const bool queue_render = list && gfx::ActiveRenderThreadMode() == gfx::RenderThreadMode::Async && !clear_bars &&
                                      color_marks.empty() && !menuworld::PauseFrameWanted() &&
                                      (exit_frames <= 0 || frame_count + 1 != exit_frames);

            if (list && !queue_render) {
                CT_PROFILE_ZONE("Canonical scene render");
                dc2::presentation::BeforeCanonical();
                const bool pause_frame = menuworld::RenderPauseFrame(*list);
                canonical_endpoint_allowed = !clear_bars && !pause_frame;
                if (!pause_frame) {
                    gfx::RenderList(*list, 1.0f, gfx::RenderOptions{.canonical = true});
                }
            }

            previous_list = std::move(last_list);
            last_list = std::move(list);
            if (queue_render) {
                queued_render = [render = last_list, before = previous_list, frames = std::max(mgFrameRate, 1),
                                 publish = PresentPrepareTick(old_vcount, mgFrameRate, true)] {
                    CT_PROFILE_ZONE("Canonical scene render");
                    gfx::PrepareInterpolation(render, before, 1.0f / static_cast<float>(frames));
                    if (!dc2::presentation::TryRenderCanonicalBeforeEndpoint(*render)) {
                        dc2::presentation::BeforeCanonical();
                        gfx::RenderList(*render, 1.0f, gfx::RenderOptions{.canonical = true});
                    }
                    if (publish) {
                        publish();
                    }
                };
            }
            // The display image keeps its own bars, and no display frame need run before letterboxing.
            if (clear_bars && last_list) {
                CT_PROFILE_ZONE("Letterbox display render");
                gfx::RenderList(*last_list, 1.0f, gfx::RenderOptions{});
            }
            PresentTickRendered();
            tick_rendered = last_list != nullptr;

            {
                CT_PROFILE_ZONE("Canonical readbacks");
                CacheMarkedColors();
                AnswerDepthQueries();
            }
        }

        gfx_open = false;

        for (int slot = 0; slot < 4; ++slot) {
            if (!queued[slot]) {
                continue;
            }

            const auto depth = gfx::DepthResult(static_cast<uint32_t>(slot));
            mgPickZBuff[slot].z = depth ? static_cast<int>(mgPortGsDepth(*depth)) : -1;
        }

        if (tick_rendered && !queued_render) {
            PresentPublishTick(old_vcount, mgFrameRate, canonical_endpoint_allowed);
        }
    }
    if (queued_render) {
        gfx::RunOnRenderThreadAsync(std::move(queued_render));
    }

    depth_next = kFirstAllocatedDepthSlot;
    frame_open = false;
    ++frame_count;
    CT_PROFILE_FRAME("Game");
    CT_PROFILE_MAIN_FRAME();
    CrashFrameEnd(frame_count);

    if (exit_frames > 0 && frame_count == exit_frames) {
        int status = kExitOk;

        if (!screenshot_path.empty()) {
            std::vector<uint8_t> rgba;
            uint32_t             width = 0;
            uint32_t             height = 0;
            bool                 written = screenshot_options.fps ? PresentScreenshotFps(rgba, width, height)
                                                                  : ReadNow(gfx::kMainTarget, rgba, width, height);
            written = written && gfx::WritePng(screenshot_path, rgba.data(), width, height);

            if (written) {
                CT_LOG_INFO(Gfx, "mglib: frame {} written to {}", frame_count,
                            PathsDisplay(screenshot_path));
            } else {
                CT_LOG_ERROR(Gfx, "mglib: frame {} could not be written to {}", frame_count,
                             PathsDisplay(screenshot_path));
                status = kExitScreenshotFailed;
            }

            if (written && screenshot_options.display_frames > 0 && !WriteScreenshotDisplayFrames()) {
                status = kExitScreenshotFailed;
            }
        }

        std::exit(status);
    }

    if (GamePerfEnabled()) {
        const auto busy_end = std::chrono::steady_clock::now();
        GamePerfTickTimes(std::chrono::duration<double, std::milli>(update_end - tick_start).count(),
                          std::chrono::duration<double, std::milli>(busy_end - tick_start).count());
    }
    PresentWaitFrame(old_vcount, mgFrameRate);
    tick_start = std::chrono::steady_clock::now();
    old_vcount = mgGetVSyncCount();
    PresentTickEnd();
    mgNowFrameRate = dc2::timing::FrameFields();

    if (!(mgNowFrameRate - static_cast<float>(mgFrameRate) <= 1.0f)) {
        mgNowFrameRate = 1.0f + static_cast<float>(mgFrameRate);
    }

    mgSendPacket(manager);
    dbuff_id ^= 1;
}

void mgSendPacket(mgCDrawManager * /*manager*/) {
    data_id ^= 1;
}

void mgEndPacket(mgCDrawManager *manager) {
}

void mgWaitFrame() {
}

void mgFlushRenderInfo() {
}

int mgDrawDirect(mgCFrame *frame) {
    if (frame == nullptr) {
        return 0;
    }

    return frame->Draw(direct_tag);
}

int mgDrawDirect(mgCVisual *visual, float (*matrix)[4]) {
    if (visual == nullptr) {
        return 0;
    }

    return visual->Draw(direct_tag, matrix, nullptr);
}

void mgDrawDirectStart() {
    ddraw_size = 0;
}

int mgDrawDirect2(mgCFrame *frame) {
    if (frame == nullptr) {
        return 0;
    }

    const int size = frame->Draw(direct_tag);
    ddraw_size += size;
    return size;
}

void mgDrawDirectEnd() {
}

void StoreImage(int /*front_buffer*/) {
    if (frame_open) {
        return;
    }

    std::vector<uint8_t> rgba;
    uint32_t             width = 0;
    uint32_t             height = 0;

    if (!ReadNow(gfx::kMainTarget, rgba, width, height)) {
        return;
    }

    char name[32];
    std::snprintf(name, sizeof name, "i%05d.png", store_count++);
    gfx::WritePng(PathsSaveRoot() / name, rgba.data(), width, height);
}

void mgSetPkTextureRepeat(int mode) {
    mgPortGs().clamp = mode == 0 ? kClampBoth : 0;
}

void mgSetPkTextureRepeat(sceGsClamp clamp) {
    mgPortGs().clamp = ToRaw(clamp);
}

namespace {

gfx::TextureHandle RegisteredFrameTarget(const mgCTexture *texture) {
    if (lookup_texture == nullptr) {
        return gfx::kNullTexture;
    }

    const gfx::TextureHandle image = lookup_texture(texture).texture;

    if (image == gfx::kNullTexture) {
        return gfx::kNullTexture;
    }

    const std::optional<gfx::TextureInfo> info = gfx::GetTextureInfo(image);

    if (!info) {
        return gfx::kNullTexture;
    }

    if (info->render_target) {
        return image;
    }

    if (info->format != gfx::TextureFormat::Rgba8) {
        return gfx::kNullTexture;
    }

    if (const gfx::TextureHandle grab = FrameGrabAt(static_cast<uint32_t>(texture->tex0.TBP0));
        grab != gfx::kNullTexture) {
        return grab;
    }

    const gfx::TextureHandle target = mgPortRenderTarget(texture);
    const auto               record = registered_targets.find(texture);

    if (record == registered_targets.end() || record->second.seeded_from != image) {
        const int       scale = MgTexturePhysicalExtent(texture).width / (1u << texture->tex0.TW);
        const gfx::Rect whole{.x = 0, .y = 0, .w = texture->width * scale, .h = texture->height * scale};
        gfx::BlitTexture(image, whole, target, whole, gfx::Filter::Nearest);
        registered_targets[texture] = RegisteredTarget{.tbp0 = static_cast<uint32_t>(texture->tex0.TBP0), .seeded_from = image};
    }

    return target;
}

// tbp0 is the frame's key: the frame address shifted up, or a registered texture's full registry key.
// target_override, when set, is drawn into instead of the target the frame address selects.
void SetFrameBuffer(uint32_t tbp0, int width, int height, int psm, gfx::TextureHandle target_override) {
    int screen_width = 0;
    int screen_height = 0;
    ScreenSizeForMode(mgScreenMode, &screen_width, &screen_height);

    if (width < 0) {
        width = screen_width;
    }

    if (height < 0) {
        height = screen_height;
    }

    mgScreenWidth = width;
    mgScreenHeight = height;
    mgScreenNX = -width / 2;
    mgScreenNY = -height / 2;
    mgScreenMX = mgScreenNX + width;
    mgScreenMY = mgScreenNY + height;
    mgScreenOffx = 0x800 - width / 2;
    mgScreenOffy = 0x800 - height / 2;

    const int aligned_width = (width + 63) & ~63;
    auto      frame = FromRaw<sceGsFrame>(0);
    frame.FBP = tbp0 >> 5;
    frame.FBW = aligned_width / 64;
    frame.PSM = psm;
    frame.bits.fbmsk = 0;
    mgFRAME_1 = frame;

    gs_state.scissor[0] = 0;
    gs_state.scissor[1] = 0;
    gs_state.scissor[2] = width - 1;
    gs_state.scissor[3] = height - 1;

    const int bpp = BytesPerTexel(psm) * 8;

    frame_tex.Initialize();
    frame_tex.width = static_cast<short>(width);
    frame_tex.height = static_cast<short>(height);
    frame_tex.bpp = static_cast<short>(bpp);
    frame_tex.vram_size = bpp * (width * height) / 8 / 256;
    frame_tex.clut_size = 0;
    frame_tex.image_blocks = frame_tex.vram_size;
    frame_tex.tex0 = FromRaw<sceGsTex0>(0);
    frame_tex.tex0.TBP0 = tbp0;
    frame_tex.tex0.TBW = width / 64;
    frame_tex.tex0.PSM = psm;
    frame_tex.tex0.TW = CeilLog2(width);
    frame_tex.tex0.TH = CeilLog2(height);
    frame_tex.tex0.TCC = 1;
    frame_tex.tex0.TFX = 0;
    frame_tex.tex1 = FromRaw<sceGsTex1>(SCE_GS_SET_TEX1(1, 0, 1, 1, 1, 0, 0));

    if (target_override != gfx::kNullTexture) {
        current_target = target_override;
    } else if (tbp0 == static_cast<uint32_t>(DrawFbp()) << 5) {
        current_target = gfx::kMainTarget;
    } else if (const gfx::TextureHandle grab = FrameGrabAt(tbp0); grab != gfx::kNullTexture) {
        current_target = grab;
    } else {
        current_target = mgPortRenderTarget(tbp0, width, height, psm);
    }

    if (gfx_open) {
        gfx::SetRenderTarget(current_target);
    }
}

} // namespace

// A registered texture is keyed by its full TBP0; the frame-address key drops the low five bits and
// would collide with other keys.
void mgSetPkFrameBuffer(mgCTexture *texture) {
    if (texture == nullptr) {
        mgSetPkFrameBuffer(-1, -1, -1, -1);
        return;
    }

    const int psm = static_cast<int>(texture->tex0.PSM);

    if (const gfx::TextureHandle target = RegisteredFrameTarget(texture); target != gfx::kNullTexture) {
        SetFrameBuffer(static_cast<uint32_t>(texture->tex0.TBP0), texture->width, texture->height, psm, target);
        return;
    }

    mgSetPkFrameBuffer((texture->tex0.TBP0 / 32), (texture->tex0.TBW << 6),
                       texture->height, psm);
}

void mgSetPkFrameBuffer(int fbp, int width, int height, int psm) {
    if (fbp < 0) {
        fbp = DrawFbp();
    }

    psm = std::max(psm, 0);

    SetFrameBuffer(static_cast<uint32_t>(fbp) << 5, width, height, psm, gfx::kNullTexture);
}

void mgGetFrameBuffer(mgCTexture *texture) {
    *texture = frame_tex;
}

void mgGetFrameBackBuffer(mgCTexture *texture) {
    *texture = frame_tex;
    texture->tex0.TBP0 = DisplayFbp() << 5;
}

void mgSetPkClearScreen(u_char red, u_char green, u_char blue, u_char alpha) {
    if (!gfx_open) {
        return;
    }

    const uint8_t color[4] = {red, green, blue, alpha};
    gfx::Clear(true, color, true, 0.0f, nullptr);
}

u_long128 *mgGetVuProgPacket(int id) {
    if (!VuProgIdValid(id)) {
        return nullptr;
    }

    if (id < MG_VU_PROG_USER) {
        return prog_adr[id];
    }

    return user_prog_adr[id - MG_VU_PROG_USER];
}

int mgSendVuProg(u_int * /*tag*/, int id) {
    now_prog_id = VuProgIdValid(id) ? id : -1;
    return 0;
}

void mgSetUserVuProg(u_long128 **table, int count) {
    user_prog_adr = table;
    user_prog_num = count;
}

void mgSetUserVuProgAdr(int index, u_long128 *adr) {
    if (index < 0 || index >= user_prog_num) {
        return;
    }

    user_prog_adr[index] = adr;
}

int mgInitFont() {
    return 0;
}

void mgCloseFont() {
}

void mgSetPkMoveImage(mgCTexture *source, mgRect<int> rect, mgCTexture *destination, int dst_x,
                      int dst_y, int /*direction*/) {
    if (source == nullptr || destination == nullptr) {
        return;
    }

    const gfx::TextureHandle frame = mgPortFindTexture(source).texture;
    // Pause captures the completed display buffer; both buffers need the wide frame mapping.
    if (frame == gfx::kMainTarget || frame == gfx::kPreviousFrame) {
        CopyFrameInto(frame, rect, dst_x, dst_y, mgPortRenderTarget(destination, true));
        return;
    }

    CopyRectangle(frame, rect, mgPortFindTexture(destination).texture, dst_x, dst_y);
}

void mgSetPkMoveImage(sceGsTex0 *src, mgRect<int> src_rect, sceGsTex0 *dst, int dst_x, int dst_y,
                      int /*direction*/) {
    if (src == nullptr || dst == nullptr) {
        return;
    }

    const gfx::TextureHandle frame = mgPortFindTexture(ToRaw(*src)).texture;
    if (frame == gfx::kMainTarget || frame == gfx::kPreviousFrame) {
        CopyFrameInto(frame, src_rect, dst_x, dst_y, FrameTargetFor(*dst));
        return;
    }

    CopyRectangle(frame, src_rect, mgPortFindTexture(ToRaw(*dst)).texture, dst_x, dst_y);
}

void mgSetPkMoveImage(mgCTexture *source, mgRect<int> source_rect, mgCTexture *destination,
                      mgRect<int> destination_rect, mgCDrawEnv * /*draw_env*/) {
    if (source == nullptr || destination == nullptr) {
        return;
    }

    StretchInto(mgPortFindTexture(source).texture, source_rect, destination->tex0, destination->height,
                destination_rect, destination);
}

void mgSetPkMoveImage(sceGsTex0 *src, mgRect<int> src_rect, sceGsTex0 *dst, int dst_height,
                      mgRect<int> dst_rect, mgCDrawEnv * /*env*/) {
    if (src == nullptr || dst == nullptr) {
        return;
    }

    StretchInto(mgPortFindTexture(ToRaw(*src)).texture, src_rect, *dst, dst_height, dst_rect, nullptr);
}

int mgStoreImage(mgCTexture *texture, std::span<std::byte> buffer) {
    if (texture == nullptr || buffer.empty()) {
        return 0;
    }

    const int width = texture->width;
    const int height = texture->height;
    const int psm = static_cast<int>(texture->tex0.PSM);
    const int bytes_per_texel = BytesPerTexel(psm);
    if (width <= 0 || height <= 0 || bytes_per_texel <= 0 || texture->bpp <= 0 ||
        static_cast<std::size_t>(height) > std::numeric_limits<std::size_t>::max() / static_cast<std::size_t>(width)) {
        return 0;
    }
    const auto pixels = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
    if (pixels > buffer.size() / static_cast<std::size_t>(bytes_per_texel) ||
        pixels > static_cast<std::size_t>(std::numeric_limits<int>::max()) / static_cast<std::size_t>(texture->bpp)) {
        return 0;
    }
    const auto bytes = pixels * static_cast<std::size_t>(bytes_per_texel);
    auto      *out = reinterpret_cast<uint8_t *>(buffer.data());
    std::memset(out, 0, bytes);

    std::vector<uint8_t> rgba;
    uint32_t             src_width = 0;
    uint32_t             src_height = 0;
    const auto           source = mgPortFindTexture(texture).texture;
    const bool           has_source = bytes > 0 &&
                                      mgPortReadColor(source, rgba, src_width, src_height) &&
                                      src_width > 0 && src_height > 0 &&
                                      static_cast<std::size_t>(src_height) <= std::numeric_limits<std::size_t>::max() / src_width &&
                                      rgba.size() / 4 >= static_cast<std::size_t>(src_width) * src_height;

    if (has_source) {
        uint32_t    content_width = src_width;
        uint32_t    content_height = src_height;
        const auto  info = gfx::GetTextureInfo(source);
        const float scale = TextureScale(source);
        if (info && std::isfinite(scale) && scale > 1.0f && info->width > 0 && info->height > 0) {
            content_width = static_cast<uint32_t>(std::clamp(static_cast<double>(width) * scale * src_width / info->width,
                                                             1.0, static_cast<double>(src_width)));
            content_height = static_cast<uint32_t>(std::clamp(static_cast<double>(height) * scale * src_height / info->height,
                                                              1.0, static_cast<double>(src_height)));
        }
        for (int y = 0; y < height; ++y) {
            const auto sy = static_cast<uint32_t>((2 * static_cast<std::uint64_t>(y) + 1) * content_height /
                                                  (2 * static_cast<std::uint64_t>(height)));

            for (int x = 0; x < width; ++x) {
                const auto     sx = static_cast<uint32_t>((2 * static_cast<std::uint64_t>(x) + 1) * content_width /
                                                          (2 * static_cast<std::uint64_t>(width)));
                const uint8_t *pixel = &rgba[(static_cast<size_t>(sy) * src_width + sx) * 4];
                WriteTexel(out + (static_cast<size_t>(y) * width + x) * bytes_per_texel, psm, pixel);
            }
        }

        // The camera's capture: keep a sharper copy of the shot beside the retail 64x64 picture.
        if (PhotoHdIsWorkTexture(texture->name) && width == 64 && height == 64 && bytes_per_texel == 2) {
            std::vector<uint8_t> hd(static_cast<size_t>(kPhotoHdSize) * kPhotoHdSize * 4);
            for (uint32_t y = 0; y < kPhotoHdSize; ++y) {
                const uint32_t y0 = y * content_height / kPhotoHdSize;
                const uint32_t y1 = std::max(y0 + 1, (y + 1) * content_height / kPhotoHdSize);
                for (uint32_t x = 0; x < kPhotoHdSize; ++x) {
                    const uint32_t x0 = x * content_width / kPhotoHdSize;
                    const uint32_t x1 = std::max(x0 + 1, (x + 1) * content_width / kPhotoHdSize);
                    uint32_t       sum[3] = {};
                    for (uint32_t sy = y0; sy < y1; ++sy) {
                        for (uint32_t sx = x0; sx < x1; ++sx) {
                            const uint8_t *pixel = &rgba[(static_cast<size_t>(sy) * src_width + sx) * 4];
                            sum[0] += pixel[0];
                            sum[1] += pixel[1];
                            sum[2] += pixel[2];
                        }
                    }
                    const uint32_t count = (y1 - y0) * (x1 - x0);
                    uint8_t       *texel = &hd[(static_cast<size_t>(y) * kPhotoHdSize + x) * 4];
                    texel[0] = static_cast<uint8_t>(sum[0] / count);
                    texel[1] = static_cast<uint8_t>(sum[1] / count);
                    texel[2] = static_cast<uint8_t>(sum[2] / count);
                    texel[3] = 0xFF;
                }
            }
            PhotoHdRemember(out, static_cast<size_t>(bytes), std::move(hd));
        }
    }

    return static_cast<int>(pixels * static_cast<std::size_t>(texture->bpp));
}

int mgStoreZBuffImage(const mgRect<int> &rect, std::span<std::byte> buffer) {
    const auto raw_width = static_cast<std::int64_t>(rect.right) - rect.left + 1;
    const auto raw_height = static_cast<std::int64_t>(rect.bottom) - rect.top + 1;
    if (raw_width <= 0 || raw_height <= 0 || raw_width > std::numeric_limits<int>::max() ||
        raw_height > std::numeric_limits<int>::max()) {
        return 0;
    }
    const auto width = static_cast<int>(raw_width / 8 * 8);
    const auto height = static_cast<int>(raw_height / 8 * 8);
    if (width <= 0 || height <= 0 || height > std::numeric_limits<int>::max() / width) {
        return 0;
    }
    const auto pixels = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
    if (pixels > buffer.size() / sizeof(u_int)) {
        return 0;
    }

    const DepthRect            query{.x = rect.left, .y = rect.top, .width = width, .height = height};
    const std::optional<float> depth = query == depth_answered_rect ? depth_answer[kStoreDepthSlot] : std::nullopt;
    const uint32_t             value = depth ? mgPortGsDepth(*depth) : 0;

    if (gfx_open) {
        gfx::ReadDepth(static_cast<uint32_t>(kStoreDepthSlot), static_cast<float>(rect.left),
                       static_cast<float>(rect.top), static_cast<float>(width), static_cast<float>(height));
        depth_pending[kStoreDepthSlot] = true;
        depth_queued_rect = query;
    }

    for (std::size_t pixel = 0; pixel < pixels; ++pixel) {
        std::memcpy(buffer.data() + pixel * sizeof(value), &value, sizeof(value));
    }

    return static_cast<int>(pixels / 4);
}

void mgBeginDrawShadow(mgCTexture *shadow, mgCTexture * /*unused*/) {
    if (shadow == nullptr) {
        return;
    }

    // The counts live in the main target's stencil, which the renderer does not clear per frame.
    // They take the stencil over from a destination alpha mask.
    dest_alpha_valid = false;
    dest_alpha_write = false;
    if (gfx_open) {
        gfx::ClearStencil(0, nullptr);
    }

    in_shadow = true;
}

void mgEndDrawShadow(mgCTexture *shadow, mgCTexture * /*unused*/) {
    if (shadow == nullptr || !in_shadow) {
        return;
    }

    // Any non-zero count darkens the pixel once and zeroes it: union, as retail's AEM composite.
    gfx::DrawState state = mgPortDrawState();
    state.blend = true;
    state.alpha = gfx::GsBlend{.a = 2, .b = 1, .c = 0, .d = 1, .fix = 0x80};
    state.depth_test = gfx::DepthTest::Always;
    state.depth_write = false;
    state.alpha_test = false;
    state.cull = gfx::CullMode::None;
    state.stencil_test = true;
    const gfx::StencilFace composite_face{.compare = gfx::CompareOp::NotEqual, .fail = gfx::StencilOp::Keep, .pass = gfx::StencilOp::Zero, .depth_fail = gfx::StencilOp::Keep};
    state.stencil_front = composite_face;
    state.stencil_back = composite_face;
    state.color_write_mask = gfx::kWriteRgba;

    // Alpha 48 is retail's TEXA TA0 for the composite.
    const uint8_t      colour[4] = {0, 0, 0, 48};
    const mgPortExtent extent = mgPortVisibleExtent();
    const float        corners[4][2] = {
        {extent.left,  extent.top   },
        {extent.right, extent.top   },
        {extent.right, extent.bottom},
        {extent.left,  extent.bottom}
    };
    gfx::Vertex2D quad[4]{};
    for (int i = 0; i < 4; ++i) {
        quad[i].x = corners[i][0];
        quad[i].y = corners[i][1];
        std::memcpy(quad[i].color, colour, sizeof colour);
    }
    mgPortDraw2D(gfx::Primitive::Quads, quad, gfx::TextureBinding{}, state);

    auto texa = FromRaw<sceGsTexa>(0);
    texa.TA0 = 0;
    texa.TA1 = 128;
    texa.AEM = 1;
    gs_state.texa = ToRaw(texa);

    in_shadow = false;
}
