# Editor redraw and input polish

These measurements use CEmu at a configured virtual CPU frequency of 48 MHz.
They are not physical calculator LCD or input latency measurements.

## Changes

The expression renderer stages monochrome ink in ordinary RAM and writes changed
LCD pixels only. Ordinary key edits retain the surrounding editor chrome.
Glyph masks are generated at startup through public OS font calls, not embedded
TI font data. The cursor blinks while GetKey waits, using a transient GetCSC hook.
Existing active hooks are left untouched; the inactive pointer is restored when
our hook is removed. OS input errors also remove our hook.

OS menus keep control until selection or cancellation. Their return invalidates
editor chrome so menu contents cannot remain over the expression.

## Measured append latency

Final measurements are simulated time from keydown to the last changed
expression pixel in the sampled window.

| Existing digits | Previous build | Updated build |
| --- | --- | --- |
| 1 | 136 ms | 58 ms |
| 10 | 164 ms | 56 ms |
| 30 | 194 ms | 88 ms |

Native OS measurements were approximately 20 to 66 ms depending on fixture and
context. Long custom expressions therefore remain noticeably slower. The previous
whole-expression blank interval was not observed in the final append fixtures.

Idle cursor transitions occurred about 325 to 350 ms apart. Held LEFT produced
the initial movement at 10 ms, first repeat at 512 ms, then roughly 96 ms cadence.

## Checks

Both GRAPH and SOLVE build. Host sanitizer suites pass 105 core checks,
1,162 token checks plus 100,000 malformed token inputs, 924,266 expression model
checks, and the existing parser/system/format stress fixtures.

Emulator checks retain 30 digits typed at 5 Hz and 10 digits typed at 6 Hz.
Menu cancellation, inverse trig/ALPHA, insert cursor, fraction leaf cursor, and
GetCSC flag/pointer restoration pass the focused regression fixtures.

This is not a claim of universal native layout, scrolling, animation, or hardware
display parity. The build has not been installed on a physical calculator.

## Pixel comparison follow-up

The previously reported 85 to 368 differing pixels were invalid capture results,
not demonstrated equation layout defects. The old emulator/capture setup produced
blank or mismatched equation images. Repeating captures with the validated
panel-accurate emulator, fixed viewport origins and matching input states gives
zero raw differences and zero noncursor differences in all eight fixtures:
fraction, fraction-exit, exponent, exponent-exit, radical, radical-exit,
nested-fraction and fraction-in-exponent. No per-fixture best-fit translation
or broad cursor mask is used to obtain this result.

`tools/check_editor_pixels.py` reproduces comparisons against private native
screenshots and rejects blank equations. It records program/reference hashes,
fixed crop geometry and the actual cursor rectangle. Native ROM screenshots and
font bitmaps are not included in this repository.

The follow-up renderer caches immutable token spellings and per-frame subtree
boxes, caches shifted glyph bytes, and copies changed interior LCD bytes in
short runs. Dirty bounds include actual glyphs and radical hooks, not just
logical expression boxes. This fixes a potential incremental redraw clipping
edge independently of the eight native comparison fixtures.

The append latency table above is the final follow-up result. The earlier local
polish commit measured 58/66/142 ms; the intermediate renderer measured
58/56/108 ms. All are CEmu-only measurements, not physical hardware results.

The deterministic host renderer regression passes 5,276 incremental/full-frame
comparisons, including long-line pan, packed-cache eviction, nested structures,
cursor modes and scratch-region preservation. Its fake glyphs are test data,
not TI fonts. Reproduce it with

```sh
cc -g -O1 -fno-omit-frame-pointer -fsanitize=address,undefined \
  -Itests/renderer_stubs tests/test_mprender.c src/mprender.c src/mp.c \
  src/tokens.c src/expr.c -lm -o /tmp/cegraph-render-test
/tmp/cegraph-render-test
```

No calculator installation or remote push was performed.
