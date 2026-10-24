#pragma once

// The monster slot limits of the current floor (port/src/monster.cpp).
int PortMonsterLatchLimits();
int PortMonsterActiveLimit();

// game.monster_clip_scale: multiplies every monster's draw distance.
float PortMonsterClipScale();
