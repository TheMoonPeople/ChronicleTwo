# AGENTS.md - ChronicleTwo (Dark Cloud 2 mod: PC port + PS2 ISO mod)

Recovered 2026-12-15 from Tornel's (REA bot) working copy on Xenomecca:
`K:\Self Actus Studios\GAME PROJECT RELATED\Dark Cloud 2\Docs\REA\PC Port\ChronicleTwo` (branch `rea-0035`)
and its worktree `ChronicleTwo-rea-mods` (branch `rea-mods`). Neither had a git remote before this.

## Standing rules
Rick's standing rules for every Dark Cloud mod are in [docs/rea/REA_RULES.md](docs/rea/REA_RULES.md). Short version:
- Two lanes: the PS2 ISO mod (patched disc, PCSX2) and the PC port. Always say which lane you mean.
- Each change ships in both lanes at once where possible; drop it for a lane rather than delay it.
- Version numbers: next whole number for new systems, letter suffix only for fixes. Separate number tracks per lane.
  Each version gets a short changelog (CHANGELOG_<ver>.md), a git tag and a TEST shortcut in
  `C:\Users\rickf\Self Actus Studios\` (never on the desktop).
- Audio standard: PS2 mod audio at 1.1x with time-stretch (original pitch and tempo). Never regress pitch or song speed.
- Read-only: everything on K:, everything under C:\REA*. Never delete anything on K:.

## Local tools (save tokens)
See [docs/rea/REA_LOCAL_BOTS.md](docs/rea/REA_LOCAL_BOTS.md): `rea.cmd` (Ghidra CLI, no GPU) and `rea-ask.cmd`
(local Ollama gpt-oss:20b behind the Kinesis GPU lease on Modiasys :8112) on Xenomecca.

## Change history
- Per-version PC port changelogs: `CHANGELOG_0.0.0.*.md` in the repo root.
- Full mod changelog (both lanes): [docs/rea/DC2_MOD_CHANGELOG.md](docs/rea/DC2_MOD_CHANGELOG.md).
