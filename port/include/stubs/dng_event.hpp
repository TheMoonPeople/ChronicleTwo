#pragma once

// The monster slot limits of the current floor (port/src/monster.cpp).
int PortMonsterLatchLimits();
int PortMonsterActiveLimit();

// Logs the monsters a floor placed against its slot limit.
void PortMonsterLogPlaced(int requested);
