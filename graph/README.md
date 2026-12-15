# GRAPH

Plot up to three functions on a TI-84 Plus CE. Pan, zoom, trace, inspect zeros and intersections, and add optional axis names or pinned notes.

![GRAPH running in CEmu](docs/screenshots/graph.png)
![Tracing a function](docs/screenshots/trace.png)
![Optional labels](docs/screenshots/labels.png)
![MathPrint-style fraction editor](docs/screenshots/mathprint-fraction.png)
![MathPrint-style exponent editor](docs/screenshots/mathprint-exponent.png)
![MathPrint-style square-root editor](docs/screenshots/mathprint-radical.png)

These are CEmu captures, not photographs of the calculator.

## Build and install

Install CEdev v15.0 and put its `bin` directory on your PATH. From this folder, run

```sh
make
```

Send `bin/GRAPH.8xp` to your calculator with TI Connect CE's Calculator Explorer. Choose Archive, then open PRGM and run `GRAPH`. The build already marks the program archived.

If the calculator reports a missing shared library, transfer the files in `assets/clibs/` ending in `.8xv` as well. GRAPH and [SOLVE](../solve/) are separate programs; neither needs the other installed.

## Controls

| Key | Action |
| --- | --- |
| Arrows | Pan, with hold acceleration |
| + / - | Zoom around the center or traced point |
| Y= | Edit the three functions |
| WINDOW | Set bounds |
| TRACE | Toggle tracing |
| Left / right while tracing | Move along the curve |
| Up / down while tracing | Select a function |
| ENTER | Open zeros, intercepts, intersections, and extrema |
| MODE or ZOOM | Window presets, fit, box zoom, table, analysis, and labels |
| STAT | Toggle the function legend |
| CLEAR | Leave tracing, then exit |

## Structured equation editor

GRAPH uses a custom, bounded 2D MathPrint-style editor. It accepts native TI tokens, uses OS math menus and safe OS font calls, but does not enter or hand off to the OS MathPrint editor; no TI ROM code or native OS font bitmaps are bundled. Press ALPHA, then Y=, and choose item 1 for a fraction. The / key wraps the previous operand into a fraction, ^ inserts a power, and 2nd + x² inserts a square-root template. Arrows navigate the 2D structure. Editing starts in overwrite mode; 2nd + DEL toggles insert mode. DEL follows TI-style leaf and template deletion. CLEAR clears the current leaf first, then the whole expression. A right parenthesis exits a square-root or power when no parenthesis is open. ENTER validates and saves; 2nd + MODE cancels. 2nd MATH then 1 inserts equals, X,T inserts Cartesian X, and ALPHA keys insert variables.

The editor allows 96 nodes, depth 6, and at most four nested fractions. Input is limited to 120 token bytes and 120 expanded parser characters. Unsupported OS commands and tokens are rejected by the app's parser; input is never passed to arbitrary OS evaluation.

GRAPH reads OS Y1 through Y3 on launch. ENTER in a function edit saves that specific OS equation. Other Y variables are unchanged; unsupported equations are skipped without modifying them.

Functions use radians. Settings and annotations last only for the current session. Calculations use single-precision floats; numerical analysis can miss roots and extrema.

## Source and tests

This folder holds the shared expression engine and both program entry points. `make APP=SOLVE` builds SOLVE from the same source; [solve/makefile](../solve/makefile) is a convenience wrapper.

Host checks require a C compiler.

```sh
cc -std=c11 -Wall -Wextra -fsanitize=address,undefined -g tests/test_core.c src/expr.c src/solve.c src/format.c -lm -o /tmp/tiapps-core
/tmp/tiapps-core
cc -std=c11 -Wall -Wextra -fsanitize=address,undefined -g tests/stress.c src/expr.c src/solve.c src/format.c -lm -o /tmp/tiapps-stress
/tmp/tiapps-stress
cc -std=c11 -Wall -Wextra -fsanitize=address,undefined -g tests/test_tokens.c src/tokens.c src/expr.c -lm -o /tmp/tiapps-tokens
/tmp/tiapps-tokens
cc -fsanitize=address,undefined -g tests/test_mp.c src/mp.c src/tokens.c src/expr.c -lm -o /tmp/tiapps-mp
/tmp/tiapps-mp
# On Linux (maps 0xD40000 for simulated CE LCD VRAM):
cc -g -O1 -fno-omit-frame-pointer -fsanitize=address,undefined -Itests/renderer_stubs tests/test_mprender.c src/mprender.c src/mp.c src/tokens.c src/expr.c -lm -o /tmp/tiapps-mprender
/tmp/tiapps-mprender
```

The [full guide](GUIDE.md) covers expression input, limits, native eZ80 tests, and emulator benchmarks, and [docs/editor-polish-qa.md](docs/editor-polish-qa.md) records the MathPrint editor redraw/input polish QA (canonical `cegraph` commit `c079414`). Host sanitizer checks pass 105 core checks, 1,162 token checks plus 100,000 malformed token inputs, 924,266 expression model checks, 5,276 deterministic incremental/full-frame renderer checks, and the parser/system/format stress fixtures. In the validated 48 MHz panel-accurate CEmu setup, `tools/check_editor_pixels.py` reports zero raw and zero noncursor differences across all eight fixed-origin equation fixtures, and simulated append latency is 58/56/88 ms at 1/10/30 existing digits (CEmu-only measurements, not a general hardware guarantee). Emulator tools require Pillow and explicit `CEMU_HEADLESS` and `CEMU_STATE` paths to your own compatible launcher and calculator state. No ROM, private state, or native screenshots are included.

Original code is [MIT licensed](../LICENSE). Font and runtime [notices](../THIRD_PARTY.md) are preserved.
