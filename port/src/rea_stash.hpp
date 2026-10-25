#pragma once

#include "gamedata.hpp"

struct SaveDocument;

// REA 0.0.0.34 train stash: 150 places kept apart from the bag, saved as pc.rea_stash. Opened at the storage seat of
// the Blackstone train (seat 11 of _GET_TRAIN_NPC_POS, x 40 z -170, a seat no villager is ever given) in town mode.
// Back-floor death loss only walks the bag, so the stash is never lost.
constexpr int kReaStashSize = 150;
constexpr int kReaStashSeat = 11;

// Takes everything from the inventory except key items. Equipped gear lives in CHARA_DATA::equip, not the bag, so it
// can never be deposited and both characters keep their equipped weapons.
bool ReaStashAllowedType(int item_data_type);

// Pure move core (tests): moves src into dst[0..dst_count). Stackable items (cap > 1) top up same-item places to cap
// first, then fill empty places cap at a time; anything else takes one empty place whole. limit caps the moved count.
// Returns the count moved; src is emptied when all of it moved.
int ReaStashMove(CGameDataUsed &src, CGameDataUsed *dst, int dst_count, int cap, int limit);

// Pure (tests): whether an x/z position stands at the storage seat.
bool ReaStashNearSeat(float x, float z);

CGameDataUsed *ReaStashData(); // kReaStashSize places
void ReaStashClear();
int  ReaStashCount(); // places in use

void ReaStashBeforeLoopInit(int loop_no); // the title clears the stash and the roguelike levels: a new game starts empty
void ReaStashPad();
void ReaStashDraw();
bool ReaStashMenuOpen();

// Save glue (memcard.cpp): writes the roguelike levels and the stash into the document's pc blocks, and restores them
// (a document without the blocks gives no picks and an empty stash).
void ReaPcExport(SaveDocument &document);
void ReaPcImport(const SaveDocument &document);
