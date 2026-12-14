#!/usr/bin/env python3
"""Capture the real viewer in headless CEmu using a user's existing arTIfiCE state.
Never connects a physical USB device. Requires a home-screen state with shell
launcher prgmA (as used for this project's local QA), not a distributed ROM.
"""
import argparse, subprocess
from pathlib import Path
from PIL import Image
ap=argparse.ArgumentParser(description=__doc__)
ap.add_argument("--emulator",type=Path,required=True)
ap.add_argument("--state",type=Path,required=True)
ap.add_argument("--notes",type=Path,required=True)
ap.add_argument("--program",type=Path,required=True)
ap.add_argument("--libraries",type=Path,help="Optional runtime AppVars to transfer into the emulator")
ap.add_argument("--output",type=Path,required=True)
a=ap.parse_args();a.output.mkdir(parents=True,exist_ok=True)
log=(a.output/"emulator.log").open("w")
p=subprocess.Popen([str(a.emulator.resolve()),"--image",str(a.state.resolve())],
                   stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=log,text=True,bufsize=1)
def read_response():
    while True:
        line=p.stdout.readline()
        if not line:raise RuntimeError("Emulator exited unexpectedly")
        log.write(line);log.flush()
        if line.startswith(("OK ","OK\n","ERR ","CEMU_HEADLESS_READY")):return line.strip()
def cmd(s):
    if "\n" in s or "\r" in s:raise ValueError("Invalid emulator command")
    p.stdin.write(s+"\n");p.stdin.flush()
    r=read_response()
    if r.startswith("ERR"):raise RuntimeError(r)
    return r
def key(name,hold=200):
    cmd(f"key {name} {hold}");cmd("run 1800")
def shot(name):
    bmp=(a.output/(name+".bmp")).resolve()
    cmd("screenshot "+str(bmp))
    with Image.open(bmp) as im:im.save(a.output/(name+".png"))
    bmp.unlink()
try:
    read_response()
    cmd("panel-accurate")
    if a.libraries:
        for path in sorted(a.libraries.glob("*.8xv")):cmd("send-file archive "+str(path.resolve()))
    cmd("send-file archive "+str(a.program.resolve()))
    for path in sorted(a.notes.glob("*.8xv")):cmd("send-file archive "+str(path.resolve()))
    key("clear");key("prgm");key("1");key("enter")
    key("enter");cmd("run 2000");shot("01-library")
    key("enter");cmd("run 8000")
    # Move 96px down to show a complete code block.
    for _ in range(6):key("down")
    shot("02-code")
    key("right",350);shot("03-code-pan")
    key("clear");key("down");key("enter");cmd("run 8000");shot("04-inline-math")
    key("add");shot("05-math-and-lists")
    key("add");shot("06-table")
    for _ in range(15):key("right")
    shot("07-table-pan")
    for _ in range(15):key("left")
    key("add");shot("08-graph")
    key("add");shot("09-graph-bottom")
    key("mode");cmd("run 2500");shot("10-display-math")
    key("clear");shot("11-return-library")
    key("clear");shot("12-exit")
    cmd("quit")
finally:
    p.terminate();p.wait(timeout=5);log.close()
print("Screenshots written to",a.output)
