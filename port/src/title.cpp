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

// REA: "Rechronicled" (larger, gold) then "PC Edition" centred under the logo, so the title reads
// "Demetari's Dark Cloud 2 Rechronicled PC Edition" ("Demetari's" is already in the logo art). The logo is drawn
// at y 24 and its swirl/meteor tail ends near texture row 240, so the lines start at y 270, above PUSH START (338).
PORT_OVERRIDE void TitleModeDraw() {
    PortRetailTitleModeDraw();
    if (TitleInfo == nullptr) {
        return;
    }
    mgTexManager.ReloadTexture(0x46, static_cast<sceVif1Packet *>(nullptr));
    static char lines[2][16] = {"Rechronicled", "PC Edition"};
    const int   sizes[2][2] = {{28, 32}, {22, 26}};
    int         y = 24 + 246;
    for (int n = 0; n < 2; n++) {
        CMenuFont font;
        font.SetDrawSize(sizes[n][0], sizes[n][1]);
        font.SetClearance(sizes[n][0], sizes[n][1]);
        font.SetFuchi(FUCHI_OUTLINE_THICK);
        font.SetColor(0x80, 0x68, 0x1C, static_cast<int>(TitleInfo->title_alpha));
        int w = 0;
        int h = 0;
        font.CalcDrawWH(lines[n], &w, &h);
        font.SetStr(lines[n]);
        font.SetPos((mgScreenWidth - w) / 2, y);
        font.DrawDirect(font.str, font.pos_x, font.pos_y);
        y += sizes[n][1] + 2;
    }
    mgTexManager.ReloadTexture(0x40, static_cast<sceVif1Packet *>(nullptr));
}
