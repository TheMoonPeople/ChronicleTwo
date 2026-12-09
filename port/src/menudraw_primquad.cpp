#include "common.h"

#include <algorithm>
#include <vector>

#include "mainloop.hpp"
#include "menu_mouse.hpp"
#include "menudraw.hpp"
#include "mg_drawprim.hpp"
#include "mg_texture.hpp"
#include "mglib.hpp"
#include "render/primitive_submission.hpp"
#include "render/renderer.hpp"
#include "text/menu_label.hpp"

namespace {

bool IsBackdrop(mgCDrawPrim *prim, mgRect<int> uv, char *name, int width, int height, int top = 0) {
    if (!prim || !prim->prim.TME || uv.left != 0 || uv.top != top ||
        uv.right != width || uv.bottom != height) {
        return false;
    }
    const auto *texture = mgTexManager.GetTexture(name, -1);
    return texture && prim->texture.tex0_bits == texture->tex0_bits;
}

/**
 *
 * Span the main frame's (bg16) artwork covers in one frame, beside which the Character page slides.
 *
 */
struct MainFrameArt {
    int   frame = -1;    /**< Frame count the span was drawn in, or -1. */
    float left = 0.0f;   /**< Left edge of the artwork, in logical units. */
    float right = 0.0f;  /**< Right edge of the artwork, in logical units. */
    float top = 0.0f;    /**< Top edge of the artwork, in logical units. */
    float bottom = 0.0f; /**< Bottom edge of the artwork, in logical units. */
};

MainFrameArt main_frame_art; /**< The main frame's artwork as last drawn. */

void DrawBackdrop(mgCDrawPrim &prim, mgRect<float> rect, mgRect<int> uv, float artwork_width, bool main_frame) {
    const auto extent = mgPortVisibleExtent();
    const bool wide = extent.left < 0 || extent.right > mgScreenWidth;
    uint8_t    color[4];
    mgPortPrimColor(prim, color);
    std::vector<gfx::Vertex2D> vertices;
    const int                  corners[6][2] = {
        {0, 0},
        {1, 0},
        {1, 1},
        {0, 0},
        {1, 1},
        {0, 1}
    };
    const auto append = [&](float left, float right, float u0, float u1) {
        // Linear filtering must stay inside the artwork at a reflection seam;
        // otherwise its transparent padding leaves a dark hairline.
        if (wide) {
            u0 = std::clamp(u0, 0.5f, artwork_width - 0.5f);
            u1 = std::clamp(u1, 0.5f, artwork_width - 0.5f);
        }
        for (const auto &corner : corners) {
            vertices.push_back(mgPortPrimVertex(prim,
                                                corner[0] ? right : left, corner[1] ? rect.top + rect.bottom : rect.top, 0,
                                                corner[0] ? u1 : u0, corner[1] ? uv.top + uv.bottom : uv.top, color));
        }
    };
    const float left = rect.left;
    const float right = left + rect.right;
    // bg16's last four columns and chr_bg's extra source column are transparent
    // padding. At wide aspects join the reflection to the artwork, not padding.
    const float u_end = wide ? artwork_width : uv.right;
    const float span = rect.right * u_end / uv.right;
    append(left, left + span, 0, u_end);
    if (main_frame) {
        main_frame_art = {mgPortFrameCount(), left, left + span, rect.top, rect.top + rect.bottom};
    }
    // A page that has slid away from a flank leaves it to the main frame's artwork when that artwork, drawn earlier
    // in the frame, fills it: the page's reflection would cover it and cut it off at the retail frame's edge.
    const auto yields_to_main_frame = [&](bool slid_away, float from, float to) {
        return slid_away && !main_frame && main_frame_art.frame == mgPortFrameCount() && main_frame_art.left <= from &&
               to <= main_frame_art.right && main_frame_art.top <= std::max(rect.top, extent.top) &&
               std::min(rect.top + rect.bottom, extent.bottom) <= main_frame_art.bottom;
    };

    if (wide && rect.right > 0 && rect.bottom > 0 && right > 0 && left < mgScreenWidth) {
        // Keep the reflection phase attached to the moving artwork. During a
        // horizontal slide extend only into the flanks, preserving the field
        // revealed inside the retail frame. Include the authored edge padding
        // at the settled joins (Make starts at 1, Character ends at 511).
        const float left_join = left <= 2 ? std::max(0.0f, left) : 0.0f;
        bool        reflected = true;
        for (float edge = left; extent.left < edge; edge -= span, reflected = !reflected) {
            const float end = std::max(extent.left, edge - span);
            const float start = std::min(left_join, edge);
            if (start <= end || yields_to_main_frame(left > 2, end, start)) {
                continue;
            }
            const float start_u = reflected ? 0 : u_end;
            const float rate = (reflected ? 1 : -1) * uv.right / rect.right;
            append(end, start, start_u + (edge - end) * rate, start_u + (edge - start) * rate);
        }
        const float right_join = right >= mgScreenWidth - 2 ? std::min<float>(mgScreenWidth, left + span) : mgScreenWidth;
        reflected = true;
        for (float edge = left + span; extent.right > edge; edge += span, reflected = !reflected) {
            const float end = std::min(extent.right, edge + span);
            const float start = std::max(right_join, edge);
            if (start >= end || yields_to_main_frame(right < mgScreenWidth - 2, start, end)) {
                continue;
            }
            const float start_u = reflected ? u_end : 0;
            const float rate = (reflected ? -1 : 1) * uv.right / rect.right;
            append(start, end, start_u + (start - edge) * rate, start_u + (end - edge) * rate);
        }
    }
    mgPortPrimSubmit(prim, gfx::Primitive::Triangles, vertices);
}

} // namespace

void PrimQuad(mgCTexture *texture, float x, float y, mgRect<int> uv,
              int alpha, int red, int green, int blue) {
    // The title and language menus use their own atlas rather than MenuCursorDraw.
    const bool         cursor = uv.right == 40 && uv.bottom == 24 &&
                                ((uv.left == 0 && uv.top == 40 && GetNowLoopNo() == LOOP_TITLE &&
                                  texture == mgTexManager.GetTexture("moji", -1)) ||
                                 (uv.left == 216 && uv.top == 360 && texture == mgTexManager.GetTexture("lang_select", -1)));
    gfx::Interp2DScope tag(cursor ? gfx::Interp2D{.key = MenuMouseNextHandKey(), .generation = static_cast<uint64_t>(mgPortFrameCount())} : gfx::CurrentInterp2D());
    if (cursor) {
        MenuMouseNoteHand(mgPortBinding(texture),
                          {.x = static_cast<float>(uv.left), .y = static_cast<float>(uv.top), .w = static_cast<float>(uv.right), .h = static_cast<float>(uv.bottom)},
                          0, alpha);
    }
    mgCDrawPrim prim;
    SetSpriteEnv(&prim, MENU_SPRITE_ENV_TEXTURE);
    prim.Begin(MG_PRIM_SPRITE);
    prim.Texture(texture);
    prim.Color(red, green, blue, alpha);
    PrimQuad(&prim, x, y, uv);
    prim.End();
}

// Host specializations of the rectangle helper declared by menudraw.hpp.
template <>
void PrimQuad<float>(mgCDrawPrim *prim, mgRect<float> put_rect, mgRect<int> tex_rect) {
    if (prim != nullptr && dc2::text::DrawMenuLabel(*prim, put_rect, tex_rect)) {
        return;
    }
    static char character_name[] = "chr_bg";
    static char invent_name[] = "inv_bg";
    static char options_name[] = "op_bg";
    const auto  extent = mgPortVisibleExtent();
    const bool  wide = extent.left < 0 || extent.right > mgScreenWidth;
    const bool  tall = extent.top < 0 || extent.bottom > mgScreenHeight;
    // Keep the authored crop at 4:3 and let the sprite cover path fill taller windows.
    if ((wide || !tall) &&
        (IsBackdrop(prim, tex_rect, character_name, 513, 768) ||
         IsBackdrop(prim, tex_rect, invent_name, 512, 416, 48) ||
         IsBackdrop(prim, tex_rect, options_name, 512, 448, 46))) {
        DrawBackdrop(*prim, put_rect, tex_rect, 512, false);
        return;
    }
    PrimQuad_f_(prim, mgRect_f_{.left = put_rect.left, .top = put_rect.top, .right = put_rect.right, .bottom = put_rect.bottom},
                mgRect_i_{.left = tex_rect.left, .top = tex_rect.top, .right = tex_rect.right, .bottom = tex_rect.bottom});
}

template <>
void PrimQuad<int>(mgCDrawPrim *prim, mgRect<int> put_rect, mgRect<int> tex_rect) {
    if (prim != nullptr && dc2::text::DrawMenuFigure(*prim, put_rect, tex_rect)) {
        return;
    }
    static char frame_name[] = "bg16";
    if (IsBackdrop(prim, tex_rect, frame_name, 704, 416)) {
        // Preserve the authored lens position. Full-frame sprite cover scaling
        // moves its alpha mask away from the model camera, even at 4:3.
        DrawBackdrop(*prim, mgRect<float>(put_rect.left, put_rect.top, put_rect.right, put_rect.bottom), tex_rect, 700, true);
        return;
    }
    PrimQuad_i_(prim, mgRect_i_{.left = put_rect.left, .top = put_rect.top, .right = put_rect.right, .bottom = put_rect.bottom},
                mgRect_i_{.left = tex_rect.left, .top = tex_rect.top, .right = tex_rect.right, .bottom = tex_rect.bottom});
}
