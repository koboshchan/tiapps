# GRAPH

Plot up to three functions on a TI-84 Plus CE. Pan, zoom, trace, inspect zeros and intersections, and add optional axis names or pinned notes.

![GRAPH running in CEmu](docs/screenshots/graph.png)
![Tracing a function](docs/screenshots/trace.png)
![Optional labels](docs/screenshots/labels.png)
![Native TI token input](docs/screenshots/native-editor.png)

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

Equation input uses native TI keys, math menus, and the Classic token font, with a bounded safe editor rather than the full MathPrint editor. Use 2nd MATH, then 1, for equals. Arrows move by token, DEL deletes under the cursor, and 2nd MODE cancels.

GRAPH reads OS Y1 through Y3 on launch. ENTER in a function edit saves that specific OS equation. Other Y variables are unchanged; unsupported equations are skipped without modifying them. Use the built-in Y= editor outside GRAPH for full MathPrint input.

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
```

The [full guide](GUIDE.md) covers expression input, limitations, native eZ80 tests, and emulator benchmarks. Emulator tools require Pillow and explicit `CEMU_HEADLESS` and `CEMU_STATE` paths to your own compatible launcher and calculator state. No ROM or state is included.

Original code is [MIT licensed](../LICENSE). Font and runtime [notices](../THIRD_PARTY.md) are preserved.
