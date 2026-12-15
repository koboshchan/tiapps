#!/usr/bin/env python3
"""Private-reference pixel regression. Native screenshots are not bundled.

Set CEMU_HEADLESS to a panel-accurate CEmu build supporting clock-rate, and
CEMU_STATE to a private ROM state. --references points to native fixture folders
containing 01-expression.png. No USB hardware is accessed.
"""
import argparse
import hashlib
import json
import re
from pathlib import Path

import numpy as np
from PIL import Image

from emulator import Emulator

CASES = {
    "fraction": "alpha,yequ,1,1,down,2",
    "fraction-exit": "alpha,yequ,1,1,down,2,right,add,3",
    "exponent": "xtn,pow,2",
    "exponent-exit": "xtn,pow,2,right,add,1",
    "radical": "2nd,sq,xtn,add,1",
    "radical-exit": "2nd,sq,xtn,add,1,right,add,2",
    "nested-fraction": "alpha,yequ,1,1,down,alpha,yequ,1,2,down,3",
    "fraction-in-exponent": "xtn,pow,alpha,yequ,1,1,down,2",
}
# Fixed viewport origins, not best-fit alignment per capture.
APP_X, APP_Y = 2, 37
REF_X, REF_Y = 61, 57
WIDTH, HEIGHT = 198, 46


def ink(path):
    image = Image.open(path).convert("L")
    if image.size != (320, 240):
        raise AssertionError("Expected 320x240 screenshot")
    return np.asarray(image) < 110


def symbol_address(mapping, symbol):
    match = re.search(r"\.bss\._" + symbol + r"\s+0x([0-9a-f]+)", mapping)
    if not match:
        raise AssertionError("Missing cursor symbol " + symbol)
    return int(match[1], 16)


def signed24(e, address):
    reply = e.cmd("peek " + format(address, "X") + " 3").strip().split()
    raw = bytes.fromhex(reply[-1])
    if len(raw) != 3:
        raise AssertionError("Invalid cursor memory read")
    return int.from_bytes(raw, "little", signed=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--references", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--program", type=Path,
                        default=Path(__file__).resolve().parents[1] / "bin/SOLVE.8xp")
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    mapping = args.program.with_suffix(".map").read_text()
    cursor_symbols = {n: symbol_address(mapping, "cursor_" + n) for n in "xywh"}
    report = {"sha256": hashlib.sha256(args.program.read_bytes()).hexdigest(),
              "reference_origin": [REF_X, REF_Y], "app_origin": [APP_X, APP_Y],
              "crop_size": [WIDTH, HEIGHT], "cases": {}}
    for name, sequence in CASES.items():
        e = Emulator(args.output / name)
        try:
            clock = e.cmd("clock-rate").strip()
            if clock != "OK cpu-hz=48000000":
                raise AssertionError("Requires validated 48MHz CEmu capture, got " + clock)
            e.launch(args.program)
            e.key("enter", wait=7000)
            e.key("y=")
            e.key("clear")
            for key in sequence.split(","):
                e.key(key, wait=400)
            e.shot("expression")
            cursor = {n: signed24(e, addr) for n, addr in cursor_symbols.items()}
        finally:
            e.close()
        ref_path = args.references / name / "01-expression.png"
        ref = ink(ref_path)[REF_Y:REF_Y+HEIGHT, REF_X:REF_X+WIDTH]
        app = ink(args.output / name / "expression.png")[
            APP_Y:APP_Y+HEIGHT, APP_X:APP_X+WIDTH]
        mask = np.ones(ref.shape, dtype=bool)
        x, y = cursor["x"]-APP_X, cursor["y"]-APP_Y
        w, h = cursor["w"], cursor["h"]
        if not (w in (8, 10) and h in (10, 14)):
            raise AssertionError("Unexpected cursor size")
        mask[max(0,y):min(HEIGHT,y+h), max(0,x):min(WIDTH,x+w)] = False
        # Blank captures used to be misreported as small layout differences.
        if not app[mask].any() or not ref[mask].any():
            raise AssertionError("Empty equation capture in " + name)
        delta = ref != app
        differing = int(np.count_nonzero(delta & mask))
        report["cases"][name] = {
            "raw_diff": int(delta.sum()), "noncursor_diff": differing,
            "cursor": cursor,
            "reference_sha256": hashlib.sha256(ref_path.read_bytes()).hexdigest(),
        }
        print(name, json.dumps(report["cases"][name]), flush=True)
    (args.output / "report.json").write_text(json.dumps(report, indent=2) + "\n")
    if any(c["noncursor_diff"] for c in report["cases"].values()):
        raise AssertionError("Native equation pixel regression")


if __name__ == "__main__":
    main()
