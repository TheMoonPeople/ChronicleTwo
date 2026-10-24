#pragma once

struct NowLoadingInfo;
extern NowLoadingInfo LoadInfo asm("NowLoad_LoadInfo");
extern int            ProgBarCnt asm("NowLoad_ProgBarCnt");
extern float          ProgBarWidthStep asm("NowLoad_ProgBarWidthStep");

// game.skip_intro, which SCElogoFade's fade loop checks.
bool PortSkipIntro();
// game.rea_red_loadbar, which NowLoadingLoop's bar colours check.
bool PortReaRedLoadBar();
bool ReaRoguelikePauseActive();
void ReaRoguelikePauseDraw();
bool ReaRoguelikePausePad();
