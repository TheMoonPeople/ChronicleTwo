#include "common.h"

#include "nowload.hpp"
#include "nowload_port.hpp"
#include "platform/config.hpp"
#include "rea_mod.hpp"
#include "test_hooks.hpp"

PORT_OVERRIDE void NowLoadingBarSteEnd() {
    PortProgBarCnt = PortLoadInfo.step_count;
    PortProgBarWidthStep = GameFastLoad() ? 1.0f : 0.05f;
}

bool PortSkipIntro() { return ConfigGet().skip_intro; }

bool PortReaRedLoadBar() { return ReaMod(&Config::rea_red_loadbar); }
