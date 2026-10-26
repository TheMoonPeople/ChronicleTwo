#pragma once
// REA 0.0.0.35a: the Options screen's UNSTUCK button, and the climb-out jump (Rick, Oct 25).

// Moves the player to a walkable point: in a dungeon the centre of the nearest room piece (snapped to its
// floor), in a town the nearest walkable point around them. Returns true when the player was moved.
bool ReaUnstuck(bool dungeon);
// Jump launch speed for a dungeon jump from pos facing yaw: a floor ledge 30..95 units above within reach
// in front gets enough speed to climb onto it; 0 when there is none (the normal jump is used).
float ReaJumpClimbVy(const float *pos, float yaw);
// Pure helper: launch speed that clears a ledge `height` above under 0.5/frame gravity.
float ReaClimbVyFor(float height);
