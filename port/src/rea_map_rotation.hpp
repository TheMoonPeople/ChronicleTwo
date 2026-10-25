#pragma once

// REA mod (PC port) 0.0.0.26, game.rea_map_rotation: L3 taps cycle the dungeon minimap through 7 steps:
// normal size at 100% / 50% / 25% opacity (75% dimmed), 1/3 size at the same three, then hidden, then loop.
// Select still opens the large (fullscreen) map from any step and uses the step's opacity (100% when hidden).
// game.rea_l3_snap picks how the stock L3 action (quick character change) still fires:
//   0 = hold L3 (default until Rick picks), 1 = same press as the map cycle, 2 = L1+L3.
enum ReaL3SnapMode { REA_L3_SNAP_HOLD = 0, REA_L3_SNAP_SAME = 1, REA_L3_SNAP_L1 = 2 };

constexpr int kReaMapSteps = 7;
constexpr int kReaL3HoldFrames = 18; // 0.3 s at 60 Hz

bool  ReaMapRotationOn();
int   ReaMapStep();
void  ReaMapStepSet(int step);
void  ReaMapStepNext();
float ReaMapScale();             // 1 or 1/3 for the small map
bool  ReaMapHidden();            // small map hidden (step 7)
int   ReaMapAlpha(int alpha, bool large); // scales a retail alpha by the step's opacity
// Feeds one pad frame; returns true when the stock L3 action (quick change) should fire this frame.
bool  ReaL3Frame(bool l3_on, bool l1_on);
bool  ReaL3FrameMode(int mode, bool l3_on, bool l1_on); // the same with an explicit snap mode (tests)
void  ReaL3Reset();
// Keeps Select a toggle between the small and large map while the rotation is on (no OFF stop).
int   ReaMapConfigFix(int map_config);
