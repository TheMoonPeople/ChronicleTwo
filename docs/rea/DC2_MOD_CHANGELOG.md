# Dark Cloud 2 Mod Changelog

Versioning: gamma.beta.alpha.prealpha. The mod is in pre-alpha, so the last digit goes up with each update. An r after the number (for example 0.0.0.13r) marks a rollback rebuild of that version, not a new version. Each entry lists the date and time the ISO was built, in Eastern Time (ET), taken from the ISO file's timestamp in build\.
PC Port entries have no ISO, MD5 or CRC; their times are git tag times in ET. Everything is untested unless noted.

# PC Port

Folders are under C:\Users\rickf\Self Actus Studios\Dark Cloud 2 PC Port\. Shortcuts marked PC\ are under C:\Users\rickf\Self Actus Studios\Dark Cloud 2 PC Port\.

## 0.0.0.27a (Oct 24, 2026, 8:59 PM ET) - current PC build
- What changed: monsters can hit each other but never switch targets (fixes the backwards friendly fire in 0.0.0.27).
- Known issue: a paired idle 8BitDo pad can take Player 1, so the Xbox pad seems dead. A fix is planned for 0.0.0.28.
- Files: folder '0.0.0.27a friendly fire fix'. Shortcut (Self Actus Studios root): 'Dark Cloud 2 PC Port 0.0.0.27a (TEST) - Friendly fire fix, camera collision'
- Test status: untested

## 0.0.0.27 (Oct 24, 2026, 8:36 PM ET)
- What changed: the camera collides with everything at every zoom. RSF Joker renamed Jester Reaper.
- Known issue: friendly fire was implemented backwards (fixed in 0.0.0.27a).
- Files: folder '0.0.0.27 camera friendly fire'. Shortcut in 0.0.0.27\: 'Dark Cloud 2 PC Port 0.0.0.27 (TEST) - Camera collision, no friendly fire'
- Test status: untested

## 0.0.0.26 (Oct 24, 2026, 8:14 PM ET)
- What changed: sewer water is wadeable (splash and water footsteps). L3 rotates the minimap through 7 steps. Select opens the fullscreen map. L3 quick-change is now an option. The 'REA' label prefix is removed, and settings help text wraps.
- Files: folder '0.0.0.26 water L3 map'. Shortcut in 0.0.0.26\: 'Dark Cloud 2 PC Port 0.0.0.26 (TEST) - Water, L3 map rotation'
- Test status: untested

## 0.0.0.25a (Oct 24, 2026, 7:50 PM ET)
- What changed: coins and items that fall below the map in the sewer channels are rescued.
- Files: folder '0.0.0.25a sewer drop rescue'. Shortcut in 0.0.0.25a\: 'Dark Cloud 2 PC Port 0.0.0.25a (TEST) - Sewer drop rescue'
- Test status: played by Rick

## 0.0.0.25 (Oct 24, 2026, 7:34 PM ET)
- What changed: mob classes are on by default (Epic, Spectral and others), with class icons and hues and a rainbow minimap dot. Attack Power is added as a roguelike choice. Jester Reaper. Foreign respawns are more varied. Sewer drop rescue.
- Files: folder '0.0.0.25 mob classes'. Shortcut in PC\0.0.0.25\: 'Dark Cloud 2 PC Port 0.0.0.25 (TEST) - Mob classes + 3rd roguelike choice'
- Test status: untested

## 0.0.0.24b (Oct 24, 2026, 7:07 PM ET)
- What changed: fixes the effect-lookup crash.
- Files: folder '0.0.0.24b roguelike crashfix'. Shortcut in Earlier Game Versions: 'Dark Cloud 2 PC Port 0.0.0.24b (TEST) - Roguelike menu + crash fix'
- Test status: untested

## 0.0.0.23b (Oct 24, 2026, 6:56 PM ET)
- What changed: sewer walls pack, audio pitch fix, effect crash fix, difficulty port, the roguelike menu pauses the game, R3 zoom unbound, spawn daze 1 s / 0.5 s.
- Files: folder '0.0.0.23b sewer walls'. Shortcut in PC\0.0.0.23b\: 'Dark Cloud 2 PC Port 0.0.0.23b (TEST) - Sewer walls'
- Test status: untested

## 0.0.0.23 (Oct 24, 2026, 5:45 PM ET)
- What changed: 1.1x speed, logo and outfit packs, respawns, foreign respawns with blue markers, mob classes (off by default).
- Known issue: crashes mid-fight (fixed in 0.0.0.23b).
- Files: folder '0.0.0.23'. Shortcut in PC\0.0.0.23\: 'Dark Cloud 2 PC Port 0.0.0.23 (TEST)'
- Test status: untested

## 0.0.0.24 roguelike test (Oct 24, 2026, 4:51 PM ET)
- What changed: roguelike level-up menu (Throw Speed placeholder, Attack Range).
- Files: folder '0.0.0.24 roguelike test'. Shortcut in PC\0.0.0.24\: 'Dark Cloud 2 PC Port 0.0.0.24 (TEST) - Roguelike menu'
- Test status: untested
# PS2

The PS2 ISO mod versions 0.0.0.23 and later are a separate lane from the PC Port's 0.0.0.23 through 0.0.0.27a. The numbers overlap, but they are different builds. CRC is the ELF CRC. ISOs are on Xenomecca in D:\Master Media Archive\Games\Iso's\Console ISOs\PS2 ISOs\Dark Cloud 2 Mods\. EGV = C:\Users\rickf\Self Actus Studios\Earlier Game Versions\mods\Dark Cloud 2; Archive = C:\Users\rickf\Self Actus Studios\Dark Cloud 2 Mod\Archive.

## 0.0.0.32 (Oct 25, 2026, 12:05 AM ET) - current PS2 build
- What changed: back floors now open in every dungeon (non-boss maps), not only the Underground Water Channel. A gold "Back Floor N" plate shows at the top centre while you're exploring. On every second back-floor depth, the first ordinary chest becomes a 2-item jester chest. Mirrors PC port 0.0.0.31. ELF only; DATA.DAT is unchanged.
- Rolled to 0.0.0.33: saving the back-floor depth (no proven spare save bytes yet) and the texture shuffle fallback.
- Files: DC2_mod_0.0.0.32_backfloors_all.iso (MD5 0782A4912DCE1B452F4F081719207C84, CRC B24A561D). Shortcut at the Self Actus Studios root.
- Test status: untested
- Build notes (from REA's entry):
  - Built from PS2 ISO mod 0.0.0.31, mirroring PC port 0.0.0.31 (tag pc-0.0.0.31). ELF only, DATA.DAT unchanged.
  - Back floors now open in every dungeon (non-boss maps), not only the Underground Water Channel. The chain origin is floor_id[stage] and the re-entry/exit use the current stage (map_no == stage_id, as on PC).
  - "Back Floor N" plate top-centre (retail CMenuFont, gold 0x80/0x68/0x28, dark box alpha 0x60), drawn after DrawStatusBord; hidden unless DngStatus.mode is FIELD and the pause flags (PLAYER_STEP|FIELD_STEP) are clear.
  - Jester chest: on even back-floor depths the first ordinary chest (item0>0, not flag 1/0x100/mimic 0x80) becomes a 2-item chest with flag 0x80 (flags &= ~0x2C0); item1 = item0, num1 = max(1,num0). Resets each dungeon loop.
  - Rolled to 0.0.0.33: depth save (no proven spare PS2 save bytes) and the mgLoadTextureZ shuffle fallback.
  - ISO: DC2_mod_0.0.0.32_backfloors_all.iso, MD5 0782a4912dce1b452f4f081719207c84, 4438511616 bytes, CRC B24A561D. ELF MD5 3441f4fdea3c171a7eb00e081e30045a.

## 0.0.0.31 (Oct 24, 2026, 11:52 PM ET)
- What changed: Underground Water Channel back floors, on by default, mirroring PC port 0.0.0.30. Falling 200+ units off an opened sewer drop-off loads a deeper back floor (up to depth 99). Each depth adds 10% to non-boss monster HP and attack, stacking with Brute and Fury, and chests use the deeper floor's loot table. Taking the floor exit returns you to the floor where the chain started. Going to town, dying or using an Escape Powder resets the chain. ELF only; DATA.DAT is unchanged.
- Known limits: the depth is not saved, so saving and loading mid-chain puts you back at depth 0. A rage ending may reset a monster's attack to its normal value. Any big drop in the sewer counts as a fall.
- Files: DC2_mod_0.0.0.31_backfloors.iso (MD5 4538A715C0A5396D00C9506A3B27D5B3, CRC 56D9E95A). Shortcut moved to Archive\31\.
- Test status: untested
- Build notes (from REA's entry):
  - New (ON by default): Underground Water Channel back floors, mirroring PC port 0.0.0.30 (tag pc-0.0.0.30, port/src/rea_backfloor.cpp). This is ELF-only; DATA.DAT is unchanged. It relies on the sewer invisible-wall removal (d01f01/d01f09), which has been in since 22f.
    - Fall tick: LoopDungeonMain at 0x1CEFAC (just before the DNG_STATUS_EXIT check) now jumps to 0x1AA780, in the retired EditInit space. The state lives at 0x1AA700.
      - It runs only when all of these hold: DngStatus.mode (0x1E9F6E0) is FIELD, BattleAreaScene->boss_map (+0x58) is 0, DngSaveDataDungeon->stage_id is 0 (sewer), and MainChara exists.
      - It tracks MainChara y (mgCObject pos +0x14) with the same rules as PC: a still frame (|dy| < 1.5) resets the reference, rising resets the count, and a fall triggers after 20+ frames with reference - y >= 200.
      - On a trigger below the depth cap of 99, it does these steps:
        - Saves the chain origin floor (floor_id[0]) if the depth is 0.
        - Calls NextLoop(LOOP_DUNGEON, {map 0, floor = current, event -1}).
        - Sets pause_flag |= 0x800 (DNG_PAUSE_EXIT_HEAL), so PlayerPartyCure is skipped.
        - Sets DngStatus.mode = EXIT. This is the same exit path the floor's own exit and _GOTO_DNG use.
    - Chain bookkeeping: NextLoop's entry (0x190900) goes to 0x1AA900, then on to v22's 0x245BB8 hook.
      - LOOP_MENU is ignored.
      - The fall's own request does depth++.
      - Any other non-dungeon mode (town, title, death, Escape Powder) resets the chain.
      - Any other dungeon entry while deep (the floor exit) is redirected to the chain's origin floor, and then the chain resets.
    - Monster stats: SetActiveMonster's max_life store (0x1DC428) goes to 0x1AA9C0. For non-boss monsters (tbl+0x6A == 0), life and max_life become life x (100 + 10 x depth)/100, capped at 999999. Attack (+0x1318) is scaled the same way, capped at 0x7FFF. The scaling stacks on top of the Brute and Fury variants. Depth 0 behaves exactly as in 30.
    - Chests: PickupRandomItemCheckMax (0x28DF90) and PickupRandomItem (0x28E070) entries go through 0x1AAA80. That routine moves the floor index to the highest floor at or below floor + depth (max 127) that has chest groups, so loot comes from the deeper floor's table.
  - ELF MD5 ac4d86bfc27cf8d7d9ccb439da97cfb3, PCSX2 CRC 56D9E95A (ini copied from 0AC4ACEB).
  - ISO DC2_mod_0.0.0.31_backfloors.iso, MD5 4538a715c0a5396d00c9506a3b27d5b3, 4438511616 bytes.
  - Rolled to 32: the mgLoadTextureZ shuffle fallback. It isn't needed unless 30's shuffle fails in game, which hasn't been tested yet.
  - Known limits: untested.
    - The depth is held in RAM only. It is not saved, so a save and load mid-chain is depth 0.
    - Stat scaling applies at spawn. A rage end may reset attack to the table value (PC re-applies it every frame; PS2 does not).
    - Fall detection uses the player's raw y. Big drops elsewhere in the sewer (not just the opened back-wall drop-offs) also count.

## 0.0.0.30 (Oct 24, 2026, 11:33 PM ET)
- What changed: Max's vest is now black and white to match his pants. Each run randomly picks Max's hat colour (none, white, or green and purple) and boot colour (none, green, or purple). Back floors moved to 0.0.0.31.
- Files: DC2_mod_0.0.0.30_maxrecolour_hatshoeshuffle.iso (MD5 CC519817DAC2FD5ADB72680AF27D62D5, CRC 0AC4ACEB). Shortcut moved to Archive\30\.
- Test status: untested
- Build notes (from REA's entry):
  - New (ON by default): Max outfit recolour, PC port parity.
    - DATA.DAT mainchr\c01fuku1.chr and c01fuku1t.chr (Max's default outfit) are edited in place. The edit preserves size: each file keeps its size and HD2 entry, and only the TIM2 pixel indices and CLUTs change. The vest is now black over white, matching the pants (scheme C, the same as PC max_outfit_C).
    - Hat pixels (texture page 1) and boot pixels (page 3) get their own CLUT slots: 28 to 32 per page. To make room, the nearest-colour non-hat entries were merged (mean error under 2.5/255 per channel). CLUT index 255 holds a marker (RGBA 13 37 C0 <page id 1-4>).
    - ELF hook: the entry of mgCTextureManager::ReloadCLUT (0x12ED90) now jumps to a new routine at 0x1A9F40, in the retired EditInit space (its only slot was repointed in v28).
      - When the texture's CLUT (mgCTexture+0x60) carries the marker, the routine picks a hat and a boot colour once per run from COP0 Count mod 3 and stores them at 0x1AA100.
      - Hat: none (black) / white / green+purple. Boots: none (black) / green / purple.
      - It writes that variant's palette entries (tables at 0x1AA110), clears the marker, then runs the original function.
  - ELF MD5 3e887244cf644498223ae67169641852, PCSX2 CRC 0AC4ACEB (ini copied from BB6017EA).
  - ISO DC2_mod_0.0.0.30_maxrecolour_hatshoeshuffle.iso, MD5 cc519817dac2fd5adb72680af27d62d5, 4438511616 bytes. DATA.DAT members: c01fuku1 -> 932401ab9c5a823090f34c6f2e0b1896, c01fuku1t -> 873f780d44967ebe904f16800bc957aa.
  - Rolled to 31: back floors. The sewer back-floor research is static only, and the dungeon fall handler is not located yet. No R8 PS2 spec was found (backfloor/RESEARCH.md has sections 1-7 only).
  - Known limits: untested.
    - If the game never re-uploads Max's CLUT through ReloadCLUT, the shuffle won't fire. Max then shows the C scheme (black hat and boots), which is still the correct vest.
    - Other costumes are unchanged.

## 0.0.0.29 (Oct 24, 2026, 11:17 PM ET)
- What changed: locking on to a tougher variant now shows an icon before its name (a shield for Brute, a sword for Fury). The gold "+N Gilda" total now sits flush in the top-right corner. Max outfit recolour moved to 0.0.0.30.
- Files: DC2_mod_0.0.0.29_lockongaiji_hudalign.iso (MD5 FAA62C5B4C2DF2B79CE4569463FE9AE6, CRC BB6017EA). Shortcut moved to Archive\29\.
- Test status: untested
- Build notes (from REA's entry):
  - New (ON by default): graphic icons on the lock-on name of tougher variants, replacing 27's "[Brute]"/"[Fury]" text tags.
    - ClsMes::MakeMesWinTbl_str (the text path behind CLockOnModel::DrawMess -> MakeAnd3DPosSet -> MakeMesWin) calls CFont::GetGaijiFontNo at every character, so the font's built-in gaiji tokens (table 0x356B60) are drawn as icons.
    - Brute (2x HP) shows the [protector] shield icon; Fury (1.5x ATK) shows the [weapon] sword icon, then a space and the name.
    - The jal at 0x1CB4D8 now calls a new routine at 0x1ABE00 (EditLoop cave). It copies a null-terminated prefix (0x1ABE80 / 0x1ABEA0) plus the name, capped, into a 128-byte buffer at 0x1ABF00. The old 27 routine at 0x1D43BC is now unused.
  - Changed: Gilda HUD position checked against the game's real 2D space. Retail DrawMenuFillBox / DrawDirect constants reach x=610 and y=410, so menus use a 640x448 space (28's x=430 sat left of the corner).
    - The HUD now calls CFont::CalcDrawWH (0x2D57E0) on the "+N Gilda" string and draws at x = 608 - width (clamped, falls back to width 178), y=28: right-aligned with a 32 px margin.
  - ELF MD5 ccd55d21d8eeb8b09ee1481cb054037c, PCSX2 CRC BB6017EA (ini copied from DF1E0E11). DATA.DAT is unchanged.
  - ISO DC2_mod_0.0.0.29_lockongaiji_hudalign.iso, MD5 faa62c5b4c2df2b79ce4569463fe9ae6, 4438511616 bytes.
  - PC port parity: the title is already done. Max outfit recolour (vest black-and-white, per-run hat/shoe colour shuffle) is rolled to 30: it needs Max's texture/CLUT located in DATA.DAT or a runtime palette hook.
  - Known limits: untested. The icon glyph choice ([protector]/[weapon]) is based on token names, not seen on screen yet.

## 0.0.0.28 (Oct 24, 2026, 10:57 PM ET)
- What changed: the Brute and Fury class colours now come back after poison or other status flashes end. Picking up Gilda now shows a gold "+N Gilda" running total at the top right, replacing the message-line popup.
- Files: DC2_mod_0.0.0.28_huerestoregildahud.iso (MD5 18878546F1C260BD41F231B7378BACED, CRC DF1E0E11). Shortcut moved to Archive\28\.
- Test status: untested
- Build notes (from REA's entry):
  - Code space: the debug Edit mode (game-mode slot 1) can't be reached in retail. Its Init/Loop/Exit entries in the mode table (0x335124/0x335154/0x335184) now point at TitleInit/TitleLoop/TitleExit, so even if mode 1 were ever entered it would land on the title screen.
    - That leaves EditLoop__Fv (0x1ABCF0, 8908 B) with nothing outside it that branches, jumps or points into it, and its bytes are still identical to retail. New code lives at 0x1ABCF0-0x1ABDCF, with vars at 0x1ABEF0/0x1ABEF4. About 8.4 KB is still free for 29+.
    - Checked and rejected: the 600-byte zero run at 0x246C10. It is the 150-entry runtime table of an earlier mod (MenuItemDebugKey chain).
  - New (ON by default): class hue comes back after status tints. CheckStatusAttr__14CActiveMonster's epilogue (0x1D9D50) now jumps to 0x1ABCF0.
    - Each frame, for a Brute or Fury (+0x1359 = 1/2) whose pallet anime has finished (frames at +0x73E <= 0), it re-issues the 27 class pulse: Brute red / Fury orange, 60 frames, repeating forever.
    - Poison, damage and other flashes still win while they play. The class colour comes back as soon as each one finishes.
  - New (ON by default): top-right Gilda HUD popup with a running total. It replaces 27's message-line popup, so MessageTaskManager::Print is no longer called.
    - The AddMoney wrapper at 0x1D4750 now adds the amount to a running total, re-arms a 150-frame (~2.5 s) timer, and tail-calls AddMoney.
    - In DngMainDraw, the jal ClsMes::Step at 0x1D04B4 now goes to 0x1ABD40 first. While the timer runs, that code builds a CMenuFont, sprintf's "+<total> Gilda", sets the colour to gold (0x80,0x70,0x20) and calls CFont::DrawDirect at x=430,y=24. When the timer runs out, the total resets.
  - ELF MD5 3f6caa2626cfea811b2804d028ba3d96, PCSX2 CRC DF1E0E11 (ini copied from FB30F24A). DATA.DAT is unchanged.
  - PC 0.0.0.28 parity: no PC 0.0.0.28 spec was found. The PS2 ISO mod's REA gameplay mods (3x ABS, mob classes/variants, loot etc.) are already hardcoded ON at Rick's values, and 1.1x speed comes from the per-game ini.
  - Rolled to 29: a graphic icon (not the text tag) before the lock-on name of a tougher variant.
  - Known limits:
    - Untested.
    - The HUD x/y assumes 640-wide menu coordinates.
    - The popup only draws in dungeon main draw.

## 0.0.0.27 (Oct 24, 2026, 10:42 PM ET)
- What changed: tougher variants now pulse a class colour (Brute red, Fury orange). Locking on to one shows "[Brute]" or "[Fury]" before its name. Picking up Gilda shows a "+N Gilda" message. The variant is now stored per monster, with no 14-monster limit.
- Files: DC2_mod_0.0.0.27_varianthuelabelgilda.iso (MD5 A6F141AF53CC2A55DD859CF6718EBDA2, CRC FB30F24A). Shortcut moved to Archive\27\.
- Test status: untested
- Build notes (from REA's entry):
  - Code space secured first, with no extended section, because no free RAM is loaded: the PT_LOAD ends at 0x376C00 and bss and the heap fill everything up to the stack. Space came from three places:
    - CActiveMonster byte +0x1359 has no references in retail. The variant now lives there per monster, so 26's 14-entry ring is gone and has no limit any more.
    - That shrinks the recorder at 0x107AC0 and the minimap lookup at 0x1D4674, and frees 0x247FB0-0x247FEF.
    - The never-reached stock tail of DebugMainDraw, 0x1D43BC-0x1D43FF (17 words), is reused. It is dead because the gate at 0x1D427C always branches past it, and nothing outside branches or jumps into it.
  - New (ON by default): class model hue. At spawn, the recorder at 0x107AC0 starts a looping pallet pulse on the monster's CPalletAnime (+0x734). It calls SetAnim, the same retail path that poison and other status tints use.
    - Brute (idx1, 2x HP) pulses red: 0xA0,0x30,0x30.
    - Fury (idx2, 1.5x ATK) pulses orange: 0xA0,0x70,0x30.
    - The pulse runs over 60 frames and repeats forever.
  - New (ON by default): lock-on label and icon. CLockOnModel::Draw at 0x1CB4D8 (the name pointer store) now calls 0x1D43BC.
    - For a locked Brute or Fury, the floating lock-on name reads "[Brute] Name" or "[Fury] Name".
    - The text is built in a buffer at 0x247FC0; the prefixes are at 0x247FB0.
  - New (ON by default): Gilda pickup popup. The jal AddMoney at 0x1B8804 in CPullItem::Step now goes to a wrapper at 0x1D4750, which continues at 0x107B1C.
    - The wrapper calls AddMoney, then sprintf "+%d Gilda" (format string at 0x107B10).
    - It then calls MessageTaskManager::Print(0x1E9FF90, buf, 60, 8, 0). That is the same retail routine and arguments the item-get messages use, so timing and fade come from the game's message system.
  - Changed: the minimap rainbow dot reads +0x1359 directly. The dot colour routine moved to 0x1D46C4; the jal at 0x1D4DEC was retargeted.
  - ELF MD5 25022fdcf2010b56ac79677eeb0a7922, PCSX2 CRC FB30F24A (ini copied from 1FEACA48). DATA.DAT is unchanged.
  - Known limits:
    - A poison or other status flash replaces the class pulse, and the pulse does not come back afterwards.
    - The popup uses the dungeon message line (bottom), not a top-right HUD element.
    - The lock-on label assumes the target is a CActiveMonster.

## 0.0.0.26 (Oct 24, 2026, 10:23 PM ET)
- What changed: each monster now remembers its spawn variant. Tougher variants (2x HP or 1.5x ATK) show a rainbow-cycling dot on the minimap. Model hue, lock-on label and the Gilda pickup popup moved to 0.0.0.27.
- Files: DC2_mod_0.0.0.26_variantrainbowdot.iso (MD5 50AF7E15650984B83932E0DD3F8013CD, CRC 1FEACA48). Shortcut moved to Archive\26\.
- Test status: untested
- Build notes (from REA's entry):
  - New (ON by default): per-monster variant record. When a monster spawns (SetActiveMonster, through 15's variant cave), its variant is now remembered per monster. The variant cave's tail at 0x247F7C now jumps to a recorder at 0x107AC0, which reuses 22e's dead MZ wrapper (nothing calls it since 25). The recorder first clears any stale entry for the same object, then, if the variant is a tougher one (idx1 2x HP or idx2 1.5x ATK, read from cfg+0x58), stores (monster ptr | variant) in a 14-entry ring at 0x247FB4 (index at 0x247FB0, in the zero padding of the variant cave).
  - New (ON by default): rainbow minimap dot as the tougher-variant marker. DrawMiniMapSymbol's call at 0x1DC744 now goes to a wrapper at 0x1D4674. The wrapper looks the slot's monster up in the ring and sets a flag at 0x247FF0 (variant number) during the 0x246B50 purple-ring call, then clears it. The colour call at 0x1D4DEC now goes to 0x1D46EC: it scales alpha like 25's WB, and when the flag is set it gives the dot a cycling rainbow colour from triangle waves on a counter at 0x247FF4 (+2 per tougher dot drawn, so the cycle runs faster when more tougher monsters are on the map). Otherwise it continues to 0x246BA8 (blue for respawned monsters, stock otherwise). The code fills the dead DebugMainDraw body exactly to 0x1D477F; the epilogue at 0x1D4780 is kept.
  - ELF MD5 1f4f3fdc82ecadbbfbd30113ba74f5aa, PCSX2 CRC 1FEACA48 (ini copied from B1A036FB). DATA.DAT is unchanged.
  - Not built, rolled to 0.0.0.27: model hue tint per class, icon before the name / lock-on label for tougher variants (needs the lock-on name draw hook), and the Gilda pickup popup (AddMoney 0x19EAF0 hook plus a HUD text element with fades; no retail-safe text draw path is confirmed yet, since dbgCJISFont::PrintDirect 0x186830 may be debug-only). Known limit: the ring holds 14 tougher monsters; older ones lose the rainbow dot (stats unaffected).

## 0.0.0.25 (Oct 24, 2026, 10:10 PM ET)
- What changed: tapping L3 now steps the minimap through 7 states: normal, 50% dim, 75% dim, 1/3 size at the same three dims, then hidden. Holding L3 snaps the camera. The Select fullscreen map uses the same dimming. The default map is now normal size. Mob class markers and the Gilda popup moved to 0.0.0.26.
- Files: DC2_mod_0.0.0.25_l3map7step.iso (MD5 247B7D29C9C65813203AC95CE7A0B317, CRC B1A036FB). Shortcut moved to Archive\25\.
- Test status: untested
- Build notes (from REA's entry):
  - New (ON by default): L3 7-step map rotation, replacing 22e's 2-state toggle. Tap L3 to step through: 1 normal size, full opacity; 2 normal, 50% dim; 3 normal, 75% dim; 4 1/3 size, full; 5 1/3 size, 50% dim; 6 1/3 size, 75% dim; 7 hidden; then back to 1. Holding L3 for about 18 frames snaps the camera once, and releasing a hold doesn't advance the step. The Select fullscreen map (CDngFreeMap) uses the same dimming, but is drawn at full opacity when the step is "hidden".
  - How: the MoveCamera L3 call at 0x2EC2F8 now goes to a new cave at 0x1D44B0 instead of 22e's wrapper at 0x107AC0. The cave uses Btn 0x17 for the press and CGamePad::On 0x200 for the hold, reuses 22e's size table at 0x107968 (it rewrites only when the size changes, then calls FlushCache), and sets the alpha multipliers. The cave sits in the gated, dead DebugMainDraw body (0x1D4480-0x1D4673, outside the reserved 0x1D4400-0x1D447F). Alpha wrappers scale the Color t0 alpha by mult/128: 0x1D4608 for the minimap Color sites 0x1D4B64/0x1D4FA4/0x1D536C/0x1D5510/0x1D5534/0x1D5558, 0x1D462C for the purple/blue cave call 0x1D4DEC (then j 0x246BA8), and 0x1D4650 for the 21 DngFreeMap Color sites.
  - Note: step 1 is stock zoom (16.0), so the default minimap is now normal size. In 22e-24 it started at 1/3 size.
  - ELF MD5 ecc832807632d301aacc3eeb4b623a55, PCSX2 CRC B1A036FB (ini copied from 354E0004). DATA.DAT is unchanged.
  - Not built, rolled to 0.0.0.26: mob class hue/icon/rainbow minimap dot plus the tougher-variant marker (spawn variants are only stored globally at cfg+0x58, so a per-monster class field and a lock-on label hook are needed), and the Gilda pickup popup (hook candidate AddMoney 0x19EAF0; needs a new HUD text element with fades).

## 0.0.0.24 (Oct 24, 2026, 9:53 PM ET)
- What changed: the title screen now reads "Demetari's Dark Cloud 2 Rechronicled PS2 Edition", with "Rechronicled" and a smaller "PS2 Edition" in gold below the logo, clear of the meteor tail. The monster name text in DATA.DAT now says "Jester Reaper" instead of "RSF Joker". The ELF is unchanged from 0.0.0.23. The L3 map rotation, mob class markers and Gilda popup moved to 0.0.0.25.
- Files: DC2_mod_0.0.0.24_rechronicled_jesterreaper.iso (MD5 F207964EF56DF74F92D7C30D28CDD284, CRC 354E0004; a superseded first build had MD5 726D704B0872906A6674715486D9CC72). Shortcut moved to Archive\24\.
- Test status: untested
- Build notes (from REA's entry):
  - Fix: monster name text in DATA.DAT now says "Jester Reaper" (full name) instead of "RSF Joker" (NAME 243). The name table file has zero padding in its last sector (7851 bytes used of 8192), so the text grows by 4 bytes to 7855 and the file's size is updated in both DATA.HD2 (entry at 0x2FDB4) and DATA.HD3 (0x17ED4). DATA.DAT layout and ISO size are unchanged.
  - Change: title screen now reads "Demetari's Dark Cloud 2 Rechronicled PS2 Edition". "Demetari's" (small, gold) was already above the logo. Below the logo: "Rechronicled" (gold, brown outline, Cinzel Decorative Bold 40, y 247) and "PS2 Edition" under it (size 24, y 292), both below the red meteor tail. title\title1.img, size unchanged.
  - ELF unchanged from 23: MD5 6c1e302d619686b2c699a232b740bdf0, PCSX2 CRC 354E0004 (110% ini already there). title1.img 7f9b63436a4e5628b9012e8adae2b525.
  - Not built, carried to 0.0.0.25: L3 7-step map rotation (tap cycle / hold snap / Select fullscreen keeps dimming), mob class hue/icon/rainbow minimap dot + tougher-variant marker, Gilda pickup popup. Each needs new reverse-engineering (minimap draw scale/alpha and L3 hold timing; per-monster name/colour draw path; a new HUD text element) that wasn't done in this pass.
  - Final ISO: DC2_mod_0.0.0.24_rechronicled_jesterreaper.iso, MD5 f207964ef56df74f92d7c30d28cdd284, ELF CRC 354E0004

## 0.0.0.23 (Oct 24, 2026, 9:34 PM ET)
- What changed: the title screen now says "PS2 Edition" in gold under the Dark Cloud 2 logo. Monster attacks can hurt other monsters (friendly fire), but a monster that gets hit keeps its current target. The Jester Reaper rename is in the ELF, but a DATA.DAT text table still said RSF Joker (fixed in 0.0.0.24).
- Files: DC2_mod_0.0.0.23_ps2edition_friendlyfire.iso (MD5 2C5B2900CE0A48F53B3D6FE80CE1632C, CRC 354E0004). Shortcut moved to Archive\23\.
- Test status: untested
- Build notes (from REA's entry):
  - New: title screen says "PS2 Edition" in gold (Cinzel Decorative Bold, gold gradient, brown outline) directly below the Dark Cloud 2 logo. DATA.DAT title\title1.img (512x448 8-bit TIM2, palette-quantized, size unchanged). It renders as small caps "PS2 EDITION" and slightly overlaps the meteor tail.
  - New: monster friendly fire. Monster attack hitboxes now also hit other monsters (ThinkHost hitbox creation hook 0x1E00B4 -> cave 0x105B08 ORs colprim+0x80 with 4 and sets the attacker's own bit in the hit-once mask +0x18, so a monster can't hit itself). Ally/guest hitboxes that only hit monsters are unchanged (they still don't hit Max). Targeting never changes: CMonsterMan CheckDamage saves the hit monster's target_no (+0x12E2) to a free field (+0x135C) after CheckHit when the hitter is a monster hitbox (hook 0x1DE204 -> 0x105B34) and restores it at the end of that slot's loop (hook 0x1DF4C0 -> 0x105B74). Caves sit in the unused sceDevConsMessage/Frame bodies.
  - Checked: the "Jester Reaper" rename (22h) is in the ELF monster name table (ISO 0x2FE10C). DATA.DAT still has a text table with NAME 243,"RSF Joker" (and 240-242 Joker/S. Joker/R. Joker). It wasn't patched because the new name is longer and would change the file size. Rolled to 0.0.0.24.
  - Rolled to 0.0.0.24: L3 7-step map rotation (tap cycle / hold snap), mob class hue/icon/rainbow dot and guest marker, Gilda pickup popup, DATA.DAT Jester Reaper text.
  - ELF MD5 6c1e302d619686b2c699a232b740bdf0, PCSX2 CRC 354E0004 (110% ini copied from 9DEA8983). title1.img MD5 276a46a131b592aa7461b88464556606. ISO DC2_mod_0.0.0.23_ps2edition_friendlyfire.iso, MD5 2c5b2900ce0a48f53b3d6fe80ce1632c, 4,438,511,616 bytes. No save format change. Untested. Watch for: monsters hurting each other (and not switching targets to each other), allies/guests behaving the same as 22i, crashes in big fights, the title screen text.

## 0.0.0.22i (Oct 24, 2026, 8:04 PM ET)
- What changed: drops from kills in sewer water no longer fall under the map, and the sewer pools wade like spring water.
- Files: DC2_mod_0.0.0.22i_droplanding_poolwading.iso (MD5 60A3AEAD82B3A5D484C5A4AE9A6AC896, verified; CRC 9DEA8983). The build that shipped as the TEST shortcut is the _droplanding_wading.iso, with the same MD5 60A3AEAD82B3A5D484C5A4AE9A6AC896. Shortcut (Self Actus Studios root): 'Dark Cloud 2 Mod 0.0.0.22i (TEST) - Drop Landing Fix, Sewer Pool Wading'
- Test status: untested
- Build notes (from the original entry):
  - Fix: drops (ABS, items) from enemies killed in sewer water channels no longer fall below the map. The drop poly gather cap goes from 128 to 512 polys (0x1B8360/0x1B83D4). SetItem saves the spawn height (hook 0x10657C via 0x1B91E4). A fall rescue in CPullItem::Step (hook 0x10658C via 0x1B8580) snaps a drop that falls 40+ units below min(spawn height, player feet) back to spawn height and lands it. The drop ground ray mask stays 4, so drops pass through the water surface and land on the pool bed, like Max does.
  - Fix: the larger sewer pools opened by 22f now wade like Butterfly Forest's spring water (Max walks on the bed, partly submerged, with the game's own splash and water footsteps). Cause: d01 channels/pools had a hidden "lid" floor (surface type 5, y -2) above the water zone (type 1, y -10), so Max stood above the water. The pa* pools had no bed under the lid at all, which is also why drops fell through. DATA.DAT d01f01/d01f09: all 86 lid tris per floor lowered to the bed (y -20) and retyped to stone floor (type 6). 526 bytes per mpk, sizes unchanged. Wade depth is 10 units (spring: 20), kept at the visual water level, so it looks shallower.
  - ELF MD5 3dff76f0b58a614fdfbdd40e42167a4b, PCSX2 CRC 9DEA8983 (110% ini copied). d01f01 35695de2269a0f87f587f9038b242658, d01f09 4d8c04871f95ad19d5723456eb16427c. ISO DC2_mod_0.0.0.22i_droplanding_poolwading.iso, MD5 60a3aead82b3a5d484c5a4ae9a6ac896, 4,438,511,616 bytes. No save format change. Untested.

## 0.0.0.22i interim (Oct 24, 2026, 7:47 PM and 7:55 PM ET) - superseded
- What changed: early builds of the 22i drop landing fix, superseded by 22i final.
- Files: DC2_mod_0.0.0.22i_droplanding.iso (MD5 0204B907C0F793AA42FCD953BDAFB962, CRC unknown) and DC2_mod_0.0.0.22i_droplanding_wading.iso (MD5 60A3AEAD82B3A5D484C5A4AE9A6AC896, CRC unknown; this is the build that shipped as the 22i TEST shortcut). Shortcut in Archive\22i-interim\: 'Dark Cloud 2 Mod 0.0.0.22i (TEST) - Drop Landing Fix'
- Test status: untested

## 0.0.0.22h (Oct 24, 2026, 7:23 PM ET)
- What changed: a fair 25% synth +4 roll, a steady spectrumize preview, up to 6 guest species per floor with floor-matched stats, and RSF Joker renamed Jester Reaper.
- Files: DC2_mod_0.0.0.22h_fairsynth_guestvariety.iso (MD5 a9b63e0f0c1cde5ea83ebd6141944f7c, CRC 4D507295). Shortcut in Archive\22h\
- Test status: untested
- Build notes (from the original entry):
  - Fix: the synth +4 bonus roll is now a fair, independent 25%: ((rand()>>16)&3)==0 via a helper at 0x10652C (call at 0x245D50). The old roll used rand()'s low 2 bits, which just step +1 per call, so it was predictable and not independent.
  - Change: the spectrumize preview no longer blinks 2<->4. It stays on a steady, highlighted 2 (counter increments at 0x245DC4/0x245EE0 are nopped). There's no literal "+2 (+4?)" text yet.
  - Fix: rare blue (foreign) respawns now pick from up to 6 non-boss guest species from other dungeons per floor (was 1). The guest index and gload rolls use a better-mixed RNG (rand()>>8 ^ COP0 Count). The guest id list moved to STATE+0x28 and MAX_GUEST went 1 -> 6. The limit is the stack-3 memory margin (128 KB) and free refer slots, so some floors may get fewer.
  - Fix: foreign guests now copy base stats from the floor's first species (refer 0) instead of a random host species (0x20AA70/74). That random host was why identical guests (e.g. the sewer RSF Joker) ranged from 5-shot kills to near-unkillable.
  - Rename: "RSF Joker" -> "Jester Reaper" in the ELF name table (0x34888C). Text in DATA.DAT may still say RSF Joker.
  - Not done: the 0.5 s idle for mimic/chest/summon spawns (no idle action id found yet).
  - ELF MD5 b9a361d895c6a375621b73d2091532fe, PCSX2 CRC 4D507295. ISO DC2_mod_0.0.0.22h_fairsynth_guestvariety.iso, MD5 a9b63e0f0c1cde5ea83ebd6141944f7c, 4,438,511,616 bytes. No save format change. Untested.

## 0.0.0.22g (Oct 24, 2026, 6:49 PM ET)
- What changed: Square jump fixed, camera wall collision at 1x/2x/3x, spawn stun cut to 1 s, no stun for script/mimic/summon spawns, L2 throw fix.
- Known issue: the Jump blessing does nothing for now.
- Files: DC2_mod_0.0.0.22g_jumpfix_camwalls_spawnstun.iso (MD5 48ee89fba027e6313a3810f1769c0c44, CRC 1D242767). Shortcut in Archive\22g\: 'Dark Cloud 2 Mod 0.0.0.22g (TEST) - Jump Fix, Camera Wall Collision, Spawn Stun 1s'
- Test status: untested
- Build notes (from the original entry):
  - ISO: DC2_mod_0.0.0.22g_jumpfix_camwalls_spawnstun.iso (MD5 48ee89fba027e6313a3810f1769c0c44, 4438511616 bytes). ELF MD5 71d398e2a3adb2e099086cf81edf1f78, PCSX2 CRC 1D242767 (per-game ini copied from 22f EFF47091, 110%). DATA.DAT is the same as 22f (sewer d01 wall removal and stock Butterfly Forest kept).
  - Fix: Square jump. Cause: 22e was built from 22c and dropped the 22d jumpfix. The 22b hooks in HumanMoveIF were back: `jal AIR 0x1160B4` at 0x16D4F0 sits between `lw v0,0x918` (grounded) and the `beqz v0` test, so the test used AIR's return value instead of the grounded flag, and `jal JL 0x116024` ran after the launch. The jump started and was cancelled at once. Patch: the 4 words from 22d (0x16D4F0 nop; 0x16D510-518 store 0x6F0 to 0x246800 directly), so it is the 0.0.0.22 instant jump again. Side effect: the Jump blessing level does nothing for now (same as 22/22d).
  - Fix: camera wall collision at all zoom levels (1x/2x/3x). Stock CheckCollision only casts two rays to points 5 units beside the camera, against a poly list built from a small box. New: after stock CheckCollision, a centre ray from the look-at point to the camera (CheckHit 0x14DE50, nearest hit). On a hit the camera is pulled to 8 units in front of the wall (cave 0x105230, hooked at 0x2EC6AC/0x2EC6C4). The dungeon camera poly box is widened by 30 (cave 0x1064F0, hook 0x1D2450) and the town box XZ margin goes from 20 to 40 (0x1A53F4), so walls stay in the list while the camera swings at 3x zoom. The floor camcol from 22e is unchanged. Limits: only the game's collision polys count (doodads and props without collision are not hit), and there is a 512-poly cap per frame.
  - Change: spawn stun (from 0.0.0.20) cut from 180 to 60 frames (about 1 s) for respawn-wave monsters (0x24670C).
  - Change: monsters created by script, which covers chest mimics and enemies summoned by other enemies (CREATE_MONSTER 0x1E641C, AUTO_SET_MONSTER 0x28F2F4), get no stun now. The 0.5 s idle Rick asked for is NOT done yet, because no safe non-stun idle timer has been found.
  - Fix: L2 throw wrapper (22e, 0x107A70) left a1=4 for HumanShrowMoveIF. It now restores a1=sp+0x40 (tail at 0x106518).
  - Untested in-game. Watch for: jumps (Square, R1 backflip), camera snapping in tight rooms, camera stutter at walls, throws on L2, spawn behaviour, and crashes.

## 0.0.0.22f (Oct 24, 2026, 5:44 PM ET)
- What changed: the real sewer invisible walls are removed, Butterfly Forest collision is back to stock, and the spectrumize blink is fixed. 22c and 22e saves load.
- Files: DC2_mod_0.0.0.22f_sewerwalls_butterflyrestore_synthblink.iso (MD5 2D8FB682C960BE410442DBCCDDFB25B9, CRC EFF47091). Shortcut in Archive\22f\: 'Dark Cloud 2 Mod 0.0.0.22f (TEST) - Sewer No Walls, Butterfly Forest Restored, Synth Blink Fix'
- Test status: played by Rick. Sewer water access works. He found a jump cancel, the camera going through walls, drops falling under the map, and floating on water (fixed in 22g/22i).
- Build notes (from the original entry):
  - Fix: invisible walls are now removed on the real sewer floors (Underground Channel/Aqueduct, d01f01 and d01f09). Same method and tolerance as before (wall pass tol20 + half-wall quad pass): 880 / 849 collision triangles removed, 0 floor triangles touched, file sizes unchanged.
  - Fix: Rainbow Butterfly Wood (Butterfly Forest, d02f01/f01r/f01s/f09/f01r2) collision is restored to stock. Earlier "sewer" wall patches (0.0.0.19b, 0.0.0.20b, 22d, 22e) had been applied to d02 by mistake.
  - Fix: spectrumize (Synthesphere break) preview now blinks 2 <-> 4 for stats worth exactly 2 (the ones the 25% +4 synth roll can hit), e.g. Unknown Bone 1 -> Exorcism 2. Cause: the info panel (UpdataInfoSpectolBreakItem, 0x238EF0) was only redrawn when the quantity changed, so the spectrum_preview blink counter never advanced. Patch: VA 0x2392BC beqz v0 (10400006) -> nop, so the panel redraws every frame.
  - Everything else from 22e is unchanged (ELF = 22e + that 1 word; ELF MD5 33bc48db3d1592b1d7e68ae829e0a646).
  - Saves: no save format change, so 22c/22e saves load. Back up the memory card first anyway.
  - Untested in-game. Watch for: spectrumize screen flicker/slowdown or quantity selector oddities, falling out of the sewer at channel edges and pits, monsters wandering into the channels, crashes on floor load.

## 0.0.0.22e (Oct 24, 2026, 4:10 PM ET), built on 22c
- What changed: freeze fix, chests give loot again, camera floor collision, guard HP fix, foreign respawns, blue markers, L2 throw, L3 minimap zoom.
- Known issue: Square jump is broken (fixed in 22g).
- Files: DC2_mod_0.0.0.22e_freezefix_chestloot_camfloor_guardhp_foreignrespawn_bluemarker_l2throw_l3mapzoom.iso (MD5 C4722C1A8BE3BE634C4A4CB52563E1F4, CRC unknown). EGV shortcut: 'Dark Cloud 2 Mod 0.0.0.22e (TEST) - Freeze Fix, ..., L3 Map Zoom'
- Test status: untested
- Build notes (from the original entry):
  - Fixed the 22d boot freeze: the bad R5900 float compares (c.lt.s) are now valid, and the swapped camera-collision args are fixed.
  - Chests give loot again (22d chest fix carried over).
  - The camera no longer clips through the floor when tilted low (camera collision).
  - Removed invisible barriers on the sewer (d02) floors.
  - Guarding no longer drops HP to 1.
  - Respawn-marker monsters come only from other dungeons' pools.
  - The respawn marker on the map is now blue instead of pinkish-purple.
  - L2 now throws a held item.
  - L3 still snaps the camera behind you, and now also switches the minimap between the mod's small zoom and the game's original zoom.
  - Not included: Throw Speed level-up choice (deferred to a later version).

## 0.0.0.22d (Oct 24, 2026, 1:56 AM ET) - shelved
- What changed: chest fix, water edge, camera floor collision, jump restored, guard fix.
- Known issue: freezes at the first-fight tutorial and on memory card load. Shelved.
- Files: DC2_mod_0.0.0.22d_chestfix_water_camcol_jump.iso (MD5 0E09694FA8379443C532C499A5F72C97, CRC unknown). EGV shortcut: 'Dark Cloud 2 Mod 0.0.0.22d (TEST) - Chest Fix, Water Edge, Camera Floor, Jump Restored, Guard Fix'
- Test status: untested

## 0.0.0.22c (Oct 24, 2026, 1:33 AM ET)
- What changed: shop sort, shop unload, red loading screen.
- Files: DC2_mod_0.0.0.22c_shopsort_loadlogo.iso (MD5 5795E3D64F3FDC2C5D925082194A5D8A, CRC unknown). EGV shortcut: 'Dark Cloud 2 Mod 0.0.0.22c (TEST) - Shop Sort, Shop Unload, Red Loading Screen'
- Test status: PLAYABLE (play-tested by Rick)

## 0.0.0.22b (Oct 24, 2026, 1:16 AM ET)
- What changed: jump upgrade, pickup range, drops last 60 s.
- Files: DC2_mod_0.0.0.22b_jump_pickup60.iso (MD5 59C01635A385AB92AEA4E0793ECCDC4F; an earlier DC2_mod_0.0.0.22b_jump.iso from 1:07 AM ET has MD5 F1FB6E607315E804DF32EC72761D0531, CRC unknown). EGV shortcut: 'Dark Cloud 2 Mod 0.0.0.22b (TEST) - Jump Upgrade, Pickup Range, 60s Drops'
- Test status: untested

## 0.0.0.22 (Oct 24, 2026, 12:51 AM ET)
- What changed: Blessing chest, guard block, pitch 85, map 3x.
- Files: DC2_mod_0.0.0.22_blessing.iso (MD5 2F380004D6D39409F4CDB4A441A22078, CRC unknown). EGV shortcut: 'Dark Cloud 2 Mod 0.0.0.22 (TEST) - Blessing Chest, Guard Block, Pitch 85, Map 3x'
- Test status: untested

## 0.0.0.21 (Oct 23, 2026, 9:25 PM ET)
- What changed (from the shortcut name): water channels, map 25%, loot stacks to 255.
- Files: DC2_mod_0.0.0.21_water_map25_lootstack255.iso (MD5 C779EF29DA5C32E499BF59CE301AA6EB, CRC unknown). EGV shortcut: 'Dark Cloud 2 Mod 0.0.0.21 (TEST) - Water Channels, Map 25%, Loot Stacks 255'
- Test status: untested

## 0.0.0.20c (Oct 23, 2026, 9:17 PM ET) - never completed
- The build never finished; only a .partial file exists. No shortcut.

## 0.0.0.20b (Oct 23, 2026, 7:10 PM ET)
- What changed: everything in 0.0.0.20, plus the same invisible-wall removal as 19b (it also hit Butterfly Forest instead of the sewer).
- Files: DC2_mod_0.0.0.20b_sewer_nowalls.iso (MD5 4A85DDF8B54D40D411ED3824021A8876, CRC C42D502A). EGV shortcut: 'Dark Cloud 2 Mod 0.0.0.20b (TEST) - All 20 Changes + Sewer Walls Removed'
- Test status: untested

## 0.0.0.20 (Oct 23, 2026, 6:49 PM ET)
- What changed: no one-shots, spawn grace, double i-frames, pop-in/follow fix, the air-attack arc is kept, auto-equip, purple orbs and dots, a 20x16 grid, and respawns every 30 s (cap 80).
- Files: DC2_mod_0.0.0.20_noshot_grace_purple.iso (MD5 297F29913ED4D1EB7ADD77D0992B5F8B, CRC C42D502A). EGV shortcut: 'Dark Cloud 2 Mod 0.0.0.20 (TEST) - No One-Shots, Spawn Fix, Purple, Bigger Floors'
- Test status: untested

## 0.0.0.19b (Oct 23, 2026, 6:32 PM ET)
- What changed: invisible-wall removal.
- Known issue: wrong dungeon. It hit Butterfly Forest instead of the sewer.
- Files: DC2_mod_0.0.0.19b_sewer_nowalls.iso (MD5 307DCE13CABC29EEBA979BED44921863, CRC 0A252FEE). EGV shortcut: 'Dark Cloud 2 Mod 0.0.0.19b (TEST) - Sewer Invisible Walls Removed'
- Test status: untested

## 0.0.0.19 (Oct 23, 2026, 6:09 PM ET)
- What changed: instant jump, landing no longer cancels air attacks, and the triple Bomb Nut blast does 50 damage.
- Files: DC2_mod_0.0.0.19_jump_airatk_bn3x.iso (MD5 64F3D21C8541FB12E9E8E6A1BF2F6823, CRC 0A252FEE). EGV shortcut: 'Dark Cloud 2 Mod 0.0.0.19 (TEST) - Instant Jump, Air Attack, Triple Bomb Nut'
- Test status: untested

## 0.0.0.18 (Oct 23, 2026, 5:43 PM ET)
- What changed: Bomb Nut drops 3x.
- Files: DC2_mod_0.0.0.18_bombnut3x.iso (MD5 871B54B16C9A90788F4093D7EBE6DBA0, CRC BC247080). EGV shortcut: 'Dark Cloud 2 Mod 0.0.0.18 (TEST) - Bomb Nut 3x'
- Test status: untested

## 0.0.0.17 (Oct 23, 2026, 4:32 PM ET)
- What changed: trapped-chest crash fix, R3 zoom, the landing knee-bend is skipped, clowns 2x, 'doom trap' text.
- Files: DC2_mod_0.0.0.17_chestfix_zoom_land_clowns.iso (MD5 2A7EC23425E78D74B48D819787A535BE, CRC FD06A53C). EGV shortcut: 'Dark Cloud 2 Mod 0.0.0.17 (TEST) - Chest Fix, Zoom, Landing, Clowns, Doom Trap'
- Test status: untested

## 0.0.0.16 (Oct 23, 2026, 2:30 AM ET, updated in place at 12:54 PM ET)
- What changed: logo recolor, Max outfits, guard gap fix, foreign monsters never carry the key and give 3x ABS, respawn v4.
- Files: DC2_mod_0.0.0.16_titlelogo.iso (MD5 0DA38BB1D5AF6906CDC6FB89E8B067E3, last documented, re-verify pending; CRC 6775EB4C). EGV shortcut: 'Dark Cloud 2 Mod 0.0.0.16 (TEST) - Logo, Outfits, Respawn v4'
- Note: the ISO was rebuilt in place between 2:30 AM and 12:54 PM ET. The first build's MD5 was D26AB7BA1BE14786A2C82DC750E4638A, and a later one was 409C4679F4BF8D0864250473D3A3AFA5. The old CRC A6955F41 in the build notes was a copy error (it is the 15 spec CRC).
- Test status: untested
- Build notes (from the original entry):
  - Base: 0.0.0.15 _spec ISO. Change: only the DATA.DAT entry title\title1.img was replaced (same size, 511376 bytes, SHA1 D5CC7FBA11F8E42805E85DD8BA4E4C815B80AC94). It now has a "Demetari's" signature in gold Cinzel Decorative Bold 28 at (64,24), the meteorite and flames recolored green, and the DARK CLOUD 2 lettering recolored purple. Rocks are unchanged. Palette indices were remapped and duplicated within the 256-entry palette; near-duplicate colors were merged to free slots.
  - Injected at DATA.DAT offset 11280384 (ISO offset 17072128, DATA.DAT LBA 2828). The brief's 11792384 held a different IM3 image; the original title1.img matched exactly and only once at 11280384. Original bytes were verified before writing, and the readback matched.
  - ELF SCUS_972.13 is byte-identical. Save tag: dc2VerR (unchanged).
  - File: DC2_mod_0.0.0.16_titlelogo.iso, in the same Dark Cloud 2 Mods folder (MD5 D26AB7BA1BE14786A2C82DC750E4638A, CRC A6955F41, the same as 15spec, so both share the ini SCUS-97213_A6955F41.ini). Build script: Xenomecca ~\mk16.py. Logo regen: box /workspace/dc2/title_logo/regen_logo.sh "<text>".
  - Not tested in-game.

## 0.0.0.15 spec (Oct 23, 2026, 2:09 AM ET)
- Time: 2:09 AM ET is the ISO timestamp. The 2:06 AM ET in the build notes was probably when the build started.
- What changed: everything in 0.0.0.15, plus the spectrumize preview.
- Files: DC2_mod_0.0.0.15_14r_rescale_backstab_variants_guestnokey_crossitems_trapfix_no25kill_spec.iso (MD5 120CAD0B2231E32E0A538121C484865F, CRC A6955F41). No shortcut.
- Test status: untested
- Build notes (from the original entry):
  - Same as 0.0.0.15, plus the spectrum_preview patch. Hook at 0x245DAC: 1200003B -> 12000044. Cave: 34 words at 0x245EC0-0x245F47. The screen check compares against return address 0x238F74 (UpdataInfoSpectolBreakItem), using word 2 = 3C0F0023 as confirmed. The cave calls SetNumber (0x225CA0). The conflict check against all 703 words of 0.0.0.15 found no overlaps, and every old word matched the base.
  - Save tag: dc2VerR (unchanged).
  - Files: DC2_mod_0.0.0.15_14r_rescale_backstab_variants_guestnokey_crossitems_trapfix_no25kill_spec.iso, in the same Dark Cloud 2 Mods folder (MD5 120CAD0B2231E32E0A538121C484865F, CRC A6955F41, ELF MD5 ED2087DADDD4AF134E1F24D2B1B8FA4D, ini SCUS-97213_A6955F41.ini). The first 0.0.0.15 ISO is kept. Patches: mods\v0015\elf_patches_0015_spectrum_preview.json.
  - Test status: untested. 14r and the shortcuts are unchanged.

## 0.0.0.15 (Oct 23, 2026, 2:04 AM ET)
- What changed: damage rescale, 1.2x backstab, spawn variants, guests need no key, a 153-item cross-dungeon chest pool, trap chest fix, and the 25-kill floor clear is removed.
- Files: DC2_mod_0.0.0.15_14r_rescale_backstab_variants_guestnokey_crossitems_trapfix_no25kill.iso (MD5 439A31FC1B7AF0724216754A2469E04C, CRC FE5AE795). No shortcut.
- Clarification: 0.0.0.15 and later were built from the 14r guard-respin file (.iso.staged-guard, dc2VerR), which was never promoted to the live 14r.
- Test status: untested
- Build notes (from the original entry):
  - Built on 0.0.0.14r (dc2VerR guard respin). The save tag stays **dc2VerR**, so 0.0.0.13r and 0.0.0.14r saves load.
  - What changed:
  - Damage rescale: base = max(ATK-DEF, ceil(ATK*100/(100+DEF))), minimum 1 unless monster+0x768>0. Hook at 0x1DE32C, cave 0x1D4400-0x1D444F. The DebugMainDraw call at 0x1D0674 is NOPed.
  - Backstab x1.2 inside a 120 deg rear arc, player hits only (attacker index at hit+0x2C must be 0 or 1). Hook 0x1DEC98, cave 0x1BB860-0x1BB95B.
  - Spawn variants, including the guest HP words (0x247E00-0x247FFF).
  - Guests no longer need a key (0x248000-0x24807F).
  - Cross-dungeon chest items: 153-item pool, checked against DATA.DAT (0x2475A0-0x247C7F).
  - Trap chest fix (5 words).
  - The 25-kill floor clear is removed (0x1BB308: 0x19 -> 0x10000000). The stale debug call 0x24F0D0 is blanked.
  - Left out: spectrum_preview (no patch source found). Nesting-doll caves 0x247440-0x2475A0 (no spec or words exist).
  - Files: DC2_mod_0.0.0.15_14r_rescale_backstab_variants_guestnokey_crossitems_trapfix_no25kill.iso, on Xenomecca in the Dark Cloud 2 Mods folder (MD5 439A31FC1B7AF0724216754A2469E04C, CRC FE5AE795, ELF MD5 3D8F695AFA8389E54A0A594A13EC4246). Patches: mods\v0015\.
  - Test status: untested. It's staged: 14r and the shortcuts are unchanged.

## 0.0.0.14r (Oct 23, 2026, 12:16 AM ET)
- What changed: the same as 0.0.0.14 (1.5x dungeons, back flip, crouch before the jump, no spring cooldown, air-steering fix), but with the 10x inventory removed. That fixes the freeze in the Monica cutscene and the inventory and equipment bugs.
- Live build: the FIRST build went live (MD5 1BF19D4E6DEC90B1B0327641F1577630, CRC 60F63C89). The guard respin (dc2VerR save tag, guard blocks everything; MD5 C4CAF81B96395A2679DC6BE99E27DCF6, CRC 6250398B) was never promoted and is still sitting as .iso.staged-guard.
- Files: DC2_mod_0.0.0.14r_respawnv3_runjump_squarejump_ltitems_l3cam_stats_minimap_synthroll_lostmonster_guests_40mons_bigfloors_backflip_squat_springs.iso, on Xenomecca in D:\Master Media Archive\Games\Iso's\Console ISOs\PS2 ISOs\Dark Cloud 2 Mods\ (MD5 1BF19D4E6DEC90B1B0327641F1577630, verified; CRC 60F63C89)
- Test status: untested

## 0.0.0.13r (Oct 23, 2026, about 12:32 AM ET)
- What changed: the same as 0.0.0.13 (40 monsters per floor), but with the stock inventory. The 10x inventory has been removed.
- Respin (Oct 23, 2026, about 1:20 AM ET): it uses a new save tag, dc2VerR, so all older saves (stock and 0.0.0.1 to 0.0.0.14) are hidden. Start a new save. It's live now.
- Files: DC2_mod_0.0.0.13r_respawnv3_runjump_squarejump_ltitems_l3cam_stats_minimap_synthroll_lostmonster_guests_40mons.iso, on Xenomecca in the same folder (respin: MD5 84D4998B3F14F7901510AF404D9147A6, CRC C0DC469D; first build was MD5 F4732D1B291E03FD96E92BBB7D8F4559, CRC C0BA469D)
- Test status: untested
- Also: the archived builds 0.0.0.11 through 0.0.0.14 and their repointing targets all exist. The shortcuts are in Earlier Game Versions\mods\Dark Cloud 2 (not the Archive folders). The archived 12, 13 and 14 are the old 10x-inventory versions. 0.0.0.11 and 0.0.0.12 both launch the 0.0.0.11 ISO, 0.0.0.13 and 0.0.0.13r launch 0.0.0.13r, and 0.0.0.14 and 0.0.0.14r launch 0.0.0.14r.

## 0.0.0.14 (Oct 22, 2026, 11:47 PM ET)
- What changed: everything in 0.0.0.13, plus:
  - Dungeon floors are about 1.5x bigger. The grid goes from 14x14 to 17x17, with 6-8 rooms. 4x was blocked by the game's fixed room and part buffers.
  - A quick crouch before the jump.
  - A fix for steering in the air during a running jump.
  - A back flip with its own animation (R1 guard plus Square).
  - Water springs heal with no cooldown.
- Saves: it uses the same Mcd_DC2_inv10x.ps2 card as 0.0.0.12, and 0.0.0.12 saves still load.
- Files: DC2_mod_0.0.0.14_respawnv3_runjump_squarejump_ltitems_l3cam_stats_minimap_synthroll_lostmonster_guests_inv10x_40mons_bigfloors_backflip_squat_springs.iso, on Xenomecca only, in D:\Master Media Archive\Games\Iso's\Console ISOs\PS2 ISOs\Dark Cloud 2 Mods\. The build files are in mods\v0014 on FrankenPuter. (MD5 4588EE5AD036BA77814BF60ECB4118FC, CRC ADA2A677). Xenomecca shortcut: 'Dark Cloud 2 Mod 0.0.0.14 - 1.5x Dungeons + Back Flip'
- Test status: untested

## 0.0.0.13 (Oct 22, 2026, 11:28 PM ET)
- What changed: everything in 0.0.0.12, plus up to 40 monsters per floor. The goal was 75, but 40 is what fit safely.
- Saves: it uses the same Mcd_DC2_inv10x.ps2 card as 0.0.0.12, and 0.0.0.12 saves still load.
- Files: DC2_mod_0.0.0.13_respawnv3_runjump_squarejump_ltitems_l3cam_stats_minimap_synthroll_lostmonster_guests_inv10x_40mons.iso, on Xenomecca only, in D:\Master Media Archive\Games\Iso's\Console ISOs\PS2 ISOs\Dark Cloud 2 Mods\. The build files are in mods\v0013 on FrankenPuter. (MD5 E176C9F04FF75758D31AC9B1031A2F94, CRC 0DEEDC63). Xenomecca shortcut: 'Dark Cloud 2 Mod 0.0.0.13 - 40 Monsters'
- Test status: untested

## 0.0.0.12 (Oct 22, 2026, 11:01 PM ET) - replaced by 0.0.0.13r and 0.0.0.14r
- Known issue: the 10x inventory caused a freeze in the Monica cutscene and bugs with inventory and equipment. It was removed in the r builds.
- What changed: everything in 0.0.0.11, plus inventory raised to 10x (a 276-word patch).
- Breaks saves: the save format changed from dc2Ver4 to dc2VerX, so saves from earlier builds won't load. Start a new playthrough.
- Memory card: it uses its own card, Mcd_DC2_inv10x.ps2, in slot 1. PCSX2 should create it on first boot, and the game will likely ask to format it.
- Known risk: guest monsters might push memory use too high.
- Files: build\DC2_mod_0.0.0.12_respawnv3_runjump_squarejump_ltitems_l3cam_stats_minimap_synthroll_lostmonster_guests_inv10x.iso (MD5 C39B1A6C5833434DE129DB2E26F2E09D, CRC 2EB9AD7A). Xenomecca shortcut: 'Dark Cloud 2 Mod 0.0.0.12 - 10x Inventory (New Save)'
- Test status: untested

## 0.0.0.11 (Oct 22, 2026, 10:56 PM ET)
- What changed: everything in 0.0.0.10, plus:
  - Respawn v3 fixes monsters spawning in the player's room. Nothing spawns when the game can't tell which room the player is in. The minimum spawn distance is 800 and is never relaxed. Spawns happen only in nearby rooms, and spawn points inside the map piece the player is standing on are rejected.
  - Guest monsters: when a floor loads, one random non-boss species from another dungeon is preloaded if there's enough memory. Each spawn then has a 2% chance to be that guest, with its stats matched to the floor.
- Outside the ISO: PCSX2 now has a custom title for each mod ISO, so the window shows the mod version. The titles appear after one normal rescan of the PCSX2 game list.
- Files: build\DC2_mod_0.0.0.11_respawnv3_runjump_squarejump_ltitems_l3cam_stats_minimap_synthroll_lostmonster_guests.iso (MD5 36FB2914827B73B1BE3C00B7A532B619, CRC E3ED3784). Xenomecca shortcut: 'Dark Cloud 2 Mod 0.0.0.11 - Respawn Fix, Guest Monsters'
- Test status: untested

## 0.0.0.10 (Oct 22, 2026, 10:47 PM ET)
- What changed: everything in 0.0.0.9, plus a lost-monster rescue. Once a second on random floors (boss floors are skipped), it checks every live monster. A monster that fell far below the player, left the map grid, or has an invalid position on two checks in a row is moved back to a valid spot on the floor, keeping its HP and any key item it carries. This prevents the stock game's soft-locks from monsters knocked out of bounds.
- Files: build\DC2_mod_0.0.0.10_respawnv2_runjump_squarejump_ltitems_l3cam_stats_minimap_synthroll_lostmonster.iso (MD5 559F72A58D02FA5B2114D2497D813A4B, CRC EFFFDF9A). Xenomecca shortcut: 'Dark Cloud 2 Mod 0.0.0.10 - Lost Monster Rescue'
- Test status: untested

## 0.0.0.9 (Oct 22, 2026, 10:35 PM ET)
- What changed: everything in 0.0.0.8, plus a synth bonus roll. When a synth or spectrumize would give exactly +2 to a weapon stat, that stat rolls when you confirm, with a 25% chance of giving +4 instead. Attack isn't rolled for spheres made from weapons. On the confirmation screen, each +2 stat cycles between 2, 4 and its current value, half a second each.
- Files: build\DC2_mod_0.0.0.9_respawnv2_runjump_squarejump_ltitems_l3cam_stats_minimap_synthroll.iso (MD5 5AE414FC05231F8F71D0D04D43C09DE6, CRC EAA7D1B5). Xenomecca shortcut: 'Dark Cloud 2 Mod 0.0.0.9 - Synth +4 Chance'
- Test status: untested

## 0.0.0.8 (Oct 22, 2026, 10:25 PM ET)
- What changed: everything in 0.0.0.7, plus new controls:
  - Jump moved from Circle to Square (X on an Xbox controller). Circle (Xbox B) is back to the stock lock-on and targeting.
  - Using the selected item-bar item, and events that Square used to trigger, moved to L2 (Xbox LT).
  - Camera reset and snap-behind moved to L3. L3 no longer does the quick change, but R3 still does.
- Files: build\DC2_mod_0.0.0.8_respawnv2_runjump_squarejump_ltitems_l3cam_stats_minimap.iso (MD5 A3C5D30EA4750EB53C255F41789123EC, CRC C778E5BB). Xenomecca shortcut: 'Dark Cloud 2 Mod 0.0.0.8 - Square Jump, LT Items, L3 Camera'
- Test status: untested

## 0.0.0.7 (Oct 22, 2026, 10:13 PM ET)
- What changed: everything in 0.0.0.6, plus:
  - Respawn v2: enemies keep respawning in nearby rooms until the floor is clear. A floor is clear once you have the gate key items and 25 kills, with a 75-kill failsafe.
  - Running jump: takeoff is boosted 1.4x, your momentum carries through the air, and you keep 40% steering. A standing jump is still a straight-up hop. The jump settings can be tuned at 0x1A7F30.
- Known issue: R3 may also trigger the Ridepod switch in dungeons.
- Patch: 453 words, generated by mods\v0007\gen7.py.
- Files: build\DC2_mod_0.0.0.7_respawnv2_runjump_circlejump_stats_minimap.iso (MD5 BA735563600EBC8CDDCE923B8D1254F8, CRC F8D844D7). Xenomecca shortcut: 'Dark Cloud 2 Mod 0.0.0.7 - Respawns + Running Jump'
- Test status: untested

## 0.0.0.6 (Oct 22, 2026, 10:04 PM ET)
- What changed: everything in 0.0.0.5, plus:
  - Jump moved to Circle (B on an Xbox controller), with a 5-frame crouch first. Cross only attacks now.
  - Camera reset and lock-on moved from Circle to L2. R3 switches the camera distance between 1x, 2x and 3x.
  - Enemies, bosses included, have 25% more HP, attack and defense.
  - The minimap is zoomed out 50%, with its tiles at half opacity.
  - Borderless fullscreen and DX11, so Lossless Scaling works, plus a script that carries save states over.
- Files: build\DC2_mod_0.0.0.6_x3_autoescape_respawnfix_fullstart_circlejump_stats_minimap.iso (MD5 729E9DD1B4A0C030AA46957E1D9B6540, CRC 8AB1C9DB). Xenomecca shortcut: 'Dark Cloud 2 Mod 0.0.0.6 - Circle Jump, Enemies +25%, Map'
- Test status: untested. Rick's first boot crashed because the file was only half copied, not because of the build. Uploads are now verified before they appear.
- Planned for 0.0.0.7:
  - Respawn v2: enemies keep topping up in nearby rooms with no lifetime cap. A floor counts as cleared at the gate key plus 25 kills, with a 75-kill failsafe.
  - A running jump that keeps your momentum.

## 0.0.0.5 (Oct 22, 2026, 9:29 PM ET)
- Test status: Rick play-tested it, and the jump and landing feel great.
- What changed: everything in 0.0.0.4, plus a jump on X. It re-enables the developers' leftover debug jump, only while on the ground, and uses the game's own gravity, fall and land animations. Camera snap-behind moved to R3, and L2 still does it too.
- Known issues: X still uses items too, and there's no crouch before the jump.
- Files: build\DC2_mod_0.0.0.5_x3_autoescape_respawnfix_fullstart_jump.iso (MD5 7E52EF681384C82513BB7145E7BF5A56, CRC ABE3444F), on Xenomecca. Xenomecca shortcut: 'Dark Cloud 2 Mod 0.0.0.5 - Jump'


## 0.0.0.4 (Oct 22, 2026, 9:12 PM ET)
- What changed: everything in 0.0.0.3, plus each floor's first spawn is padded to 22 of the 24 monster slots, using that floor's own monsters. The shortcut is named for the goal of 75 enemies, but the real cap is 22. Reaching 75 is blocked by the game's fixed 24-slot monster array, which needs runtime checks before it can be moved.
- Performance: the per-game settings for 0.0.0.1 through 0.0.0.4 now use GameDB fixes, EE cycle rate +1, MTVU, Vulkan and 2x upscaling.
- Files: build\DC2_mod_0.0.0.4_x3_autoescape_respawnfix_fullstart.iso (MD5 2F50A1B0598433DDCBA877949C70FCC4, CRC B9C0CC06), on Xenomecca in 'Dark Cloud 2 Mods'. Xenomecca shortcut: 'Dark Cloud 2 Mod 0.0.0.4 - 75 Enemies'
- Test status: Rick play-tested it with issues. He saw about 20 enemies and no respawns, because a wave only came once every monster was dead.

## 0.0.0.3 (Oct 22, 2026, 1:19 PM ET)
- What changed: everything in 0.0.0.2, plus:
  - Respawn fix: a broken 6-instruction check had blocked every respawn wave in 0.0.0.1 and 0.0.0.2. It has been removed.
  - Bigger stacks: 42 consumables, including bread, repair powder and escape powder, now stack to 99. Most of them used to stop at 20.
- Files: build\DC2_mod_0.0.0.3_x3_autoescape_respawnfix.iso (MD5 86BFEC56B9A97A9EF1FF492802BCF2FF, CRC DE9E8FA3). The same copy is on Xenomecca in 'Dark Cloud 2 Mods'. Xenomecca shortcut: 'Dark Cloud 2 Mod 0.0.0.3 - x3 + Auto Escape + Respawn Fix'
- Also: 0.0.0.1, 0.0.0.2 and 0.0.0.3 all start at 110% emulator speed now, through per-game PCSX2 settings. The missing 0.0.0.1 shortcut was recreated.
- Test status: Rick play-tested it, and it works well.
- Findings:
  - The angel and devil coin spaces are in the stock game. The mod didn't add them.
  - The coin odds are set in the dungeon scripts, not in the game program, and haven't been found yet.
  - 24 live enemies at once is a hard cap, so getting more enemies means more respawn waves.

## 0.0.0.2 (Oct 22, 2026, 12:28 PM ET)
- What changed: everything in 0.0.0.1, plus Auto Escape. If you take fatal damage with an Escape Powder (item 0x125) in one of the 3 active item slots, your HP is held at 1 and one powder is used through the game's own menu path, with the usual sound, fade and loading screen back to town. Only the menu's Yes/No prompt is skipped. The game has no character animation for the powder. A random half of the items picked up this run is then lost. Without a powder, death works as normal.
- Patch: 686 words, all verified.
- Files: build\DC2_mod_0.0.0.2_x3_autoescape.iso (MD5 DB1005465F47BC9C5A19598BCCC5546F, CRC D814378A), with the same copy on Xenomecca. Xenomecca shortcut: 'Dark Cloud 2 Mod 0.0.0.2 - x3 + Auto Escape.lnk'
- Test status: Rick play-tested it with issues (Oct 22, 2026, about 1 PM ET). Auto Escape itself hasn't been tested yet. The test checklist is in mods\death_escape\README.md, and riding the Ridepod is the main risk to test.
- Playtest notes:
  - The x3 enemies and items feel right. Rick wants to try an even higher enemy count.
  - Issue: enemies never respawned after a floor was cleared. This was fixed in 0.0.0.3.
  - Issue: the game felt slightly slow and choppy. The shortcuts start the emulator at 110% speed now.
  - Rick liked the angel and devil coin spaces. These turned out to be in the stock game.
- Roadmap ideas from this playtest:
  - The coin spaces become an optional roguelike stat choice. An angel coin gives +1 and a devil coin gives -1 to health, defense, move speed or attack speed.
  - Coin odds become 80% angel and 20% devil.

## 0.0.0.1 (Oct 22, 2026, 1:51 AM ET)
- Enemies: once the first wave is cleared, enemies respawn in groups of 4 every 30 seconds, up to 3x the floor's lifetime total. At most 24 can be alive at once, and they spawn at least 640 units from the player. Boss, event and fixed floors are skipped. Respawns didn't actually work until 0.0.0.3.
- Loot: random chests go from 8 to up to 24 per floor, with 4 slots kept for key chests. The chance of a kill dropping an item goes from 1 in 6 to 1 in 2.
- Files: build\DC2_mod_0.0.0.1_x3.iso (MD5 not recorded, CRC AA54A15E), with the same name on Xenomecca. There is also a loot-only variant, DC2_mod_loot_only.iso. Xenomecca shortcut: 'Dark Cloud 2 Mod 0.0.0.1 - x3.lnk'
- Test status: untested

Note: an earlier instant-warp test build was deleted. It never shipped and has no version number.
