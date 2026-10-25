#include "common.h"

#include "mainloop.hpp"
#include "menu_mouse_item.hpp"
#include "menuchr_port.hpp"
#include "padcontrol.hpp"
#include "platform/input.hpp"
#include "mainloop_port.hpp"
#include "rea_map_rotation.hpp"

PORT_OVERRIDE void CPadControl::Update(CGamePad *pad) {
    // Latch the mouse with the once-per-frame pad read, even while menus own input, so motion during a
    // paused or scripted camera cannot queue up for gameplay.
    if (pad == &GamePad__2) {
        InputLatchPad(0);
        MenuMousePadTick();
    }
    rx = pad->GetRXf();
    ry = pad->GetRYf();
    lx = pad->GetLXf();
    ly = pad->GetLYf();
    for (auto &entry : btn) {
        if (!entry.config) {
            continue;
        }
        const int button = entry.config & 0xFFFF;
        switch (entry.config & PAD_CTRL_TRIGGER_MASK) {
            case PAD_CTRL_TRIGGER_ON:
                entry.value = pad->On(button);
                break;
            case PAD_CTRL_TRIGGER_DOWN:
                entry.value = pad->Down(button);
                break;
            case PAD_CTRL_TRIGGER_UP:
                entry.value = pad->Up(button);
                break;
        }
    }
    // game.rea_map_rotation (0.0.0.26): in a dungeon, a stock-bound L3 tap cycles the minimap; the quick change
    // moves to game.rea_l3_snap (hold L3 by default, same press, or L1+L3).
    if (pad == &GamePad__2 && ReaMapRotationOn() && (btn[PAD_BTN_QUICK_CHANGE].config & 0xFFFF) == PAD_L3 && PortDungeonFieldControl()) {
        btn[PAD_BTN_QUICK_CHANGE].value = ReaL3Frame(pad->On(PAD_L3), pad->On(PAD_L1));
    } else if (pad == &GamePad__2) {
        ReaL3Reset();
    }
    // Town quick changes wait for the last one's effect, as dungeon ones do in ChangeSetUnit.
    if (PortQuickChangeCoolingDown()) {
        btn[PAD_BTN_QUICK_CHANGE].value = 0;
    }
    for (auto &entry : analog) {
        switch (entry.axis) {
            case PAD_CTRL_AXIS_LX:
                entry.value = lx;
                break;
            case PAD_CTRL_AXIS_LY:
                entry.value = ly;
                break;
            case PAD_CTRL_AXIS_RX:
                entry.value = rx;
                break;
            case PAD_CTRL_AXIS_RY:
                entry.value = ry;
                break;
            case PAD_CTRL_AXIS_NONE:
                break;
        }
    }
}
