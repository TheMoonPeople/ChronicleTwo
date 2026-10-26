#include "common.h"

#include "mg_texture.hpp"
#include "menucls1.hpp"
#include "menucommon.hpp"
#include "menudraw.hpp"
#include "mglib.hpp"
#include "nd_meswin.hpp"
#include "nowload_port.hpp"
#include "title.hpp"

extern ClsMes *TitleMCCheckMes asm("Title_MCCheckMes");
int            PortRetailTitleCopyRightStep() asm("Title_TitleCopyRightStep");
void           PortRetailTitleModeDraw() asm("Title_TitleModeDraw");
extern TITLE_INFO *TitleInfo asm("MenuMouse_Title");

namespace {
// System message 102, "Reading memory card (PS2).", which retail shows while it scans both cards at boot.
constexpr int kReadingCardMessage = 0x66;
} // namespace

// The PC save folder needs no boot scan notice. The no-space and no-card notices still draw.
PORT_OVERRIDE void TitleMCCheckDraw() {
    if (TitleMCCheckMes != nullptr && TitleMCCheckMes->mes_no != kReadingCardMessage) {
        mgTexManager.ReloadTexture(0x46, static_cast<sceVif1Packet *>(nullptr));
        TitleMCCheckMes->Step();
        TitleMCCheckMes->DrawMesWin();
    }
}

// The copyright notice and the Level-5 logo movie, which game.skip_intro passes straight by.
PORT_OVERRIDE int TitleCopyRightStep() {
    return PortSkipIntro() ? 1 : PortRetailTitleCopyRightStep();
}

// REA 0.0.0.35a: "Rechronicled" / "PC Edition" are no longer drawn here with the bitmap menu font. They are
// baked into the logo texture (rea_packs/logo_colors/textures/title/title1_0.png) with the same Cinzel Decorative
// gold-gradient pipeline as "DEMETARI'S" and the PS2 mod's subtitle, so retail's Tex_Chronicle quad draws them at
// title_alpha: they fade in with the logo and leave with it when START opens the menu.
