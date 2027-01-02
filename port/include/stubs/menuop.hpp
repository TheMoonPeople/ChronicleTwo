#pragma once
#include <menuop.hpp>

extern CSaveMenuClass *SaveMenuPtr asm("MenuMouse_Save");
/** Active Options menu and its pending save settings. */
extern CMenuOption *CMenuOptionPtr asm("MenuOption_Current");
/** Active Help menu used for mouse scrolling. */
extern CManualMenu *CManualPtr asm("MenuMouse_Manual");
