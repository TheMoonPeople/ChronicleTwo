"""Writes a test datapack whose dungeon 0 (Underground Water Channel) floor 1 places N monsters.

Uses only the floor's own three retail kinds (ids 0, 8, 36) and params, cycled, so no new kinds load.
Usage: python tools/datapacks/make_crowded_floor.py [N=104] [out=port/run/datapacks/mm104-test]
Then put {"schema_version":1,"load_order":["mm104-test"]} in port/run/datapacks/datapacks.json.
"""
import json, pathlib, sys
root = pathlib.Path(__file__).resolve().parents[2]
count = int(sys.argv[1]) if len(sys.argv) > 1 else 104
out = pathlib.Path(sys.argv[2]) if len(sys.argv) > 2 else root / "port/run/datapacks/mm104-test"
src = json.loads((root / "port/gameplay/dungeon/cfg_file/mos_place0.cfg.json").read_text(encoding="utf-8"))
for floor in src["floors"]:
    if floor["floor"] == 1:
        base = floor["monsters"]
        floor["monsters"] = [base[i % len(base)] for i in range(count)]
        break
dest = out / "gameplay/dungeon/cfg_file/mos_place0.cfg.json"
dest.parent.mkdir(parents=True, exist_ok=True)
dest.write_text(json.dumps(src, indent=2) + "\n", encoding="utf-8")
print(f"{dest}: floor 1 holds {count} monsters")
