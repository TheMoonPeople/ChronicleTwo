#!/usr/bin/env python3
"""Replay the Options menu and assert the settings it actually saved."""

import argparse
import json
import math
import os
from pathlib import Path
import subprocess
import tempfile


def published_data_available(data: Path, expected: dict) -> bool:
    """Checks the publication version and the archive or extracted trees required by the game."""
    try:
        marker = json.loads((data.parent / "data.json").read_text(encoding="utf-8"))
        if (not isinstance(marker, dict) or
                type(marker.get("schema_version")) is not int or marker["schema_version"] != 1 or
                type(marker.get("data_version")) is not int or
                marker["data_version"] != expected["data_version"]):
            return False
        if marker.get("layout") == "zip":
            archive = data.parent / "data.zip"
            size = marker.get("archive_size")
            return type(size) is int and size >= 0 and archive.is_file() and archive.stat().st_size == size
        return (data / "manifest.json").is_file() and (data.parent / "port_data/manifest.json").is_file()
    except (OSError, ValueError):
        return False


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--exe", type=Path, required=True)
    parser.add_argument("--work", type=Path, required=True)
    parser.add_argument("--case", choices=("pad", "mouse", "wheel"), required=True)
    args = parser.parse_args()
    data = Path(os.environ.get("DC2_DATA", "data")).resolve()
    source = Path(__file__).resolve().parents[2]
    expected = json.loads((source / "tools/kazarov/data_version.json").read_text())
    if not published_data_available(data, expected):
        print("SKIP: no current published game data; set DC2_DATA")
        return 77
    args.work.mkdir(parents=True, exist_ok=True)
    run = Path(tempfile.mkdtemp(prefix=args.case + "-", dir=args.work.resolve()))
    script = {"pad": "pc-settings.input", "mouse": "pc-settings-mouse.input", "wheel": "pc-settings-wheel.input"}[args.case]
    command = [
        str(args.exe.resolve()), "--headless", "--window", "1280x960",
        "--run-dir", str(run), "--data", str(data), "--save", str(run / "save"), "--jump", "town:10", "--fast-load",
        "--input", str(source / "tools/input" / script),
        "--frames", {"pad": "1560", "mouse": "1000", "wheel": "960"}[args.case],
        "--screenshot", str(run / "screen.png"), "--screenshot-display", "2",
    ]
    env = {name: value for name, value in os.environ.items() if not name.startswith("DC2_")}
    for name in ("HIDAPI", "RAWINPUT", "WGI", "DIRECTINPUT"):
        env["SDL_JOYSTICK_" + name] = "0"
    with (run / "game.log").open("wb") as log:
        result = subprocess.run(command, stdout=log, stderr=subprocess.STDOUT, env=env, timeout=90)
    if result.returncode:
        raise AssertionError(f"game exited {result.returncode}; see {run / 'game.log'}")
    config = json.loads((run / "config.json").read_text(encoding="utf-8"))
    expected = {
        "audio": {"master_volume": .95, "soundtrack": "ps2"},
        "input": {"bindings": {"up": ["Mouse3"]}},
    }
    if args.case == "pad":
        expected.update({
            "game": {"spheda_handicap": 1},
            "video": {"max_fps": 30, "interpolation": False},
            "input": {"mouse_sensitivity": .15, "mouse_invert_y": True, "glyph_device": "ps3",
                      "bindings": {"up": ["K"], "down": ["L"]}},
        })
    if args.case == "wheel":
        expected = {"video": {"show_fps": True}}
    for section, entries in expected.items():
        for key, value in entries.items():
            actual = config[section][key]
            equal = math.isclose(actual, value, rel_tol=1e-5) if isinstance(value, float) else actual == value
            if not equal:
                raise AssertionError(f"{section}.{key}: expected {value!r}, got {actual!r}; receipts: {run}")
    if not (run / "screen-display-1.png").is_file():
        raise AssertionError(f"missing display capture: {run}")
    print(f"PASS: {args.case} Options replay and saved configuration; receipts: {run}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
