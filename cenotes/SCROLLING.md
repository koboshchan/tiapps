# Scrolling verification

Measured in native CEmu with the same private home-screen state, libraries, and four note AppVar sets. Each run warms the viewer, then times 100 rendered frames at vertical offsets 4 through 400, including the framebuffer wait after each swap. CE clock ticks are 1/32768 second. These are emulated render costs, not a measurement of physical LCD response.

| Note | Before, ticks / 100 frames | After, ticks / 100 frames | After, ms / frame | Render speedup |
| --- | ---: | ---: | ---: | ---: |
| AP CSA Cheat Sheet | 1120665 | 108860 | 33.22 | 10.29x |
| Codebook | 1164356 | 83737 | 25.55 | 13.90x |
| Field Notes | 1621470 | 112683 | 34.39 | 14.39x |
| Physics Kinematic Graphs | 934434 | 108859 | 33.22 | 8.58x |

The original arrow path also blocked for 70 ms after an input. The new path uses wrap-safe nonblocking deadlines, starts at 4 pixels, and accelerates while held. Render timings above exclude the old input delay.

Validated operation bounds are cached, with a streaming fallback above 2048 records. Small vertical moves shift the visible framebuffer into the backbuffer and redraw only exposed rows. New notes, horizontal pans, and large jumps use a full redraw. Glyph and bitmap drawing writes directly to the backbuffer after waiting for an outstanding swap.

Pixel comparison against the original full-redraw renderer passed for all 160 native CEmu screenshots across four notes. Cases include small steps, direction reversals, page-sized moves, large jumps, document ends, and horizontal pans. Partial glyphs at viewport edges are expected and match the original exactly.

All 31 automated tests pass, including ASan/UBSan tests of native validation, clipped glyph equivalence, cached/streamed operation ordering, oversized-cache fallback, accelerated repeat, and timer wraparound.

The rebuilt TI Connect CE bundle validates against its exact original inputs and independently round-trips through tivars. The physical-calculator update replaces only the archived CENOTES program. Before/after directory listings confirm all other variables and apps are unchanged.


## Physical LCD tearing follow-up

The CE panel scans in column order. Double-buffering and waiting alone do not
remove the diagonal artifact produced by row-major panel input. The viewer now
uses CEdev's LCDDRVCE column-major configuration and writes all drawing primitives
in that layout. The default LCD address order and ranges are restored on exit.
The swap completes before the old front buffer is touched.

CEmu's fast framebuffer preview ignores the panel's SPI address settings.
Verification therefore enables accurate LCD panel emulation. All 160 screenshots
match the previous renderer pixel-for-pixel, including graphs, clipped text,
direction reversals, and horizontal pans. The 33 automated tests pass, including
ASan/UBSan checks of column-major rectangles, scrolling copies, and clipped lines.
The library menu, note display, and return to arTIfiCE were visually checked.

Column-major profiling measured 109397, 108284, 125782, and 109398 ticks per 100
frames for AP CSA, Codebook, Field Notes, and Physics respectively. These timings
include synchronized swaps and remain substantially faster than the original
renderer. Physical LCD tearing still needs confirmation on the calculator.

The standalone bundle now includes LCDDRVCE v0 from CE Libraries v15.0.


## Monochrome and native math follow-up

All twelve palette entries are neutral shades, with true black and white.
Light shades set the PL111 palette's extra green bit; using the GraphX RGB
macro alone gives bright grays a subtle magenta tint. Accurate-panel CEmu
screenshots confirm equal red, green and blue values for every drawn pixel.
Syntax tokens keep distinct gray values, and keywords use bold weight.

New equations are 1-bit masks rendered by Mathtext at their final pixel size,
with antialiasing disabled and no resampling. Fractions, radicals, scripts,
sums and integrals retain the Computer Modern layout. The viewer already
supports the 1-bit record type; legacy 2-bit notes remain supported unchanged.
Existing equations need their note AppVars reconverted for the new masks.

Horizontal panning now uses 4-pixel initial steps, accelerating to 6 and 10
pixels on a hold, matching vertical scrolling instead of doubling the step.
It retains the synchronized column-major backbuffer rendering path.

Graph conversion and line-rendering algorithms are unchanged.

Validation passed all 37 automated tests and 160 accurate-panel CEmu frame
comparisons against an identical full-redraw reference. A launch sanity check
confirmed these were note screens rather than matching OS screens. Every pixel
in the 160 note screenshots has equal red, green and blue channels. Native-size
visual review covered code, inline fractions, roots, the quadratic formula, sums
and integrals.

Vertical-scroll profiling measured 109273, 108306, 122505 and 109398 ticks per
100 frames (AP CSA, Codebook, Field Notes and Physics). This is 33.35, 33.05,
37.39 and 33.39 milliseconds per frame, including synchronized swaps.
