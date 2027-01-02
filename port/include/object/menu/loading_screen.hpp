#pragma once
#include "nowload.hpp"

// Retail loading-bar state shared by the native loading hook and its callers.
extern NowLoadingInfo PortLoadInfo asm("NowLoad_LoadInfo");
extern int            PortProgBarCnt asm("NowLoad_ProgBarCnt");
extern float          PortProgBarWidthStep asm("NowLoad_ProgBarWidthStep");

/**
 * Starts a new intro and ignores buttons still held from language selection.
 */
void BeginIntro(bool skip);

/**
 * Checks for Cross, Circle or Start and remembers a skip request for the rest of the intro.
 */
bool PollIntroSkip();
