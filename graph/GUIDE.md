GRAPH and SOLVE for TI-84 Plus CE

Two independent archived CEdev programs. Run prgmGRAPH for functions or prgmSOLVE for equations. Both share a bounded expression compiler, but neither needs the other program installed.

GRAPH draws three functions in blue, orange, and teal, with a compact swatch legend. Expressions compile once to float bytecode. Panning reuses sampled columns, projected pixels, and the previous frame. Double buffering uses synchronized swaps and the CE panel's column-major layout.

In graph view, arrows pan with hold acceleration. Plus and minus zoom around the center, or the traced point while tracing. TRACE toggles tracing, left and right move along the curve, up and down change functions, and ENTER opens zeros, y intercept, intersections, and local extrema. Y= edits functions. An empty function disables that slot. WINDOW sets bounds. MODE or ZOOM opens standard window, fit, box zoom, table, analysis, functions, help, and labels. CLEAR leaves tracing first, then exits.

STAT toggles the floating legend. Tick numbers stay in fixed gutters on all four edges, even with the origin off-screen. Tick labels are compact and skip collisions; trace and window screens provide more precise values.

Axis names and pinned notes are optional and initially blank. MODE, then the last item, opens their controls. Names have twelve characters; four notes can each have twenty characters and explicit world coordinates. Add defaults to the traced point or view center. Edit a note to reposition it, or save blank text to remove it. Labels and other settings last for the current session only.

SOLVE accepts equations with an equals sign, searches a chosen interval, supports solving for a variable with other given values, and solves two or three simultaneous linear equations. Degree-one through degree-three polynomial equations use analytic roots; MATH shows coefficient-based quadratic or cubic forms. UP and DOWN scroll longer root lists. General expressions use numerical bracketing and Newton refinement.

The numerical search is not a proof that every root was found. It uses 512 intervals, may miss tightly spaced roots, and reports at most twenty-four roots. Narrow the interval to investigate. Arithmetic is single-precision float, displays use six significant digits, and closed forms contain rounded float coefficients rather than arbitrary-precision symbolic algebra. Extrema are numerical estimates. Functions use radians. GRAPH's independent variable is x; renaming an axis does not change expression syntax.

**Equation editor.** The app uses a custom, bounded 2D MathPrint-style editor. It accepts native TI tokens, uses OS math menus and safe OS font calls, but does not enter or hand off to the OS MathPrint editor; no TI ROM code or native OS font bitmaps are bundled. X,T inserts Cartesian X regardless of OS graph mode, 2nd MATH then 1 inserts equals, and ALPHA keys insert variables. Press ALPHA, then Y=, and choose item 1 for a fraction. The / key wraps the previous operand into a fraction, ^ inserts a power, and 2nd + x² inserts a square-root template. Arrows move through the 2D structure. Editing starts in overwrite mode; 2nd + DEL toggles insert mode. DEL follows TI-style leaf and template deletion. CLEAR clears the current leaf first, then the whole expression. A right parenthesis exits a square-root or power when no parenthesis is open. ENTER validates and saves; 2nd + MODE cancels without changes.

The structured editor is limited to 96 nodes, depth 6, and at most four nested fractions. Input is limited to 120 token bytes and 120 expanded parser characters. Only the supported tokens and commands below are accepted; arbitrary OS evaluation is not used. See [GUIDE.md](GUIDE.md) for the editor workflow and validation notes.

GRAPH imports OS Y1, Y2, and Y3 on launch, replacing the old session-only demo functions. Saving an edit writes only its corresponding OS Y= equation, and the title explicitly says so. Those three nonempty supported equations are enabled in GRAPH independently of the OS selection flags. Y4 through Y0 and unrelated variables are untouched. Unsupported or overlong OS equations are skipped without changing them; editing a skipped slot starts blank. SOLVE does not write OS equation variables. GRAPH parameters other than X use zero, as before; SOLVE provides its own given-values screen.

Supported math includes +, -, *, /, ^, parentheses, implicit multiplication, sin, cos, tan, their inverses, sqrt, cbrt, ln, log, abs, exp, pi, Euler's constant, and scientific notation. Native ALPHA E is a variable, distinct from Euler's constant. Unknown OS commands, lists, assignments, and unsupported tokens are rejected rather than evaluated by the OS. Functions use radians, even if the OS status bar shows another angle mode. Literal axis-name and note editors retain their compact custom keyboard; COMMA inserts a space there.

Build with CEdev on PATH using make for GRAPH and make APP=SOLVE for SOLVE. The outputs are bin/GRAPH.8xp and bin/SOLVE.8xp. The makefile marks both archived. Install only these two programs if GRAPHX, KEYPADC, LCDDRVCE, FILEIOC, and LibLoad are already available. Bundled library files are under assets/clibs, with their upstream licensing notices. Cozette font attribution is in assets/Cozette-LICENSE.

Host checks compile tests/test_core.c with src/expr.c, src/solve.c, and src/format.c, linking libm. tests/stress.c exercises malformed inputs, known linear systems, cubic fixtures, and formatting; run both with address and undefined-behavior sanitizers.

tools/native_test.py runs the same core fixtures on eZ80 in CEmu. tools/benchmark.py compares cached versus full projected frames, then measures cached horizontal and vertical panning against complete resampling and redraw. tools/qa.py, tools/advanced_qa.py, and tools/labels_qa.py exercise keypad flows and save screenshots. Python requires Pillow. Set CEMU_HEADLESS and CEMU_STATE to a private headless CEmu executable and calculator state compatible with the launch harness. No ROM or private state is included.

The initial native suite passes 105 checks. Host stress checks cover 100000 malformed expressions, 2000 linear systems, thirteen cubic fixtures, and 5000 float formats. Eight cached/full projection comparisons are pixel-identical. Benchmark figures are emulator measurements, not a comparison against TI's built-in grapher or a guarantee of physical calculator frame rate.

Token-codec checks compile tests/test_tokens.c with src/tokens.c and src/expr.c. The host suite includes 100000 malformed-token cases; native eZ80 runs 59 deterministic token checks alongside the 105 core checks. tools/native_input_qa.py covers actual OS menu selection, equals, inverse trig, token deletion, cancellation, equation persistence, and solver regressions. The linker reserves the native text/menu shadow buffers instead of placing app BSS in them.

MathPrint-model checks compile with:

```sh
cc tests/test_mp.c src/mp.c src/tokens.c src/expr.c -lm -o /tmp/test_mp
/tmp/test_mp
```

The recorded model run covered 924,266 AddressSanitizer and UndefinedBehaviorSanitizer checks. An independent 12,000-case grammar and semantic round-trip suite also passed. Eight CEmu expression fixtures matched the native editor on noncursor pixels after alignment; cursor-blink reference pixels were excluded, so this is not a general pixel-perfect guarantee. The deepest legal tested expression fit within the 187-pixel viewport, so vertical scrolling was not exercised by that comparison.


CEmu typing checks retained all 30 digits at about five keys per second and 10 digits at six keys per second. Faster input can lose keystrokes during redraw; physical-calculator typing speed has not been verified.

Editor redraw and input polish (canonical `cegraph` commit `c079414`) is documented in [docs/editor-polish-qa.md](docs/editor-polish-qa.md). It stages monochrome ink in RAM to write only changed LCD pixels, adds a transient GetCSC hook for idle cursor blink (restoring any inactive hook pointer and leaving active hooks untouched), and adds host incremental renderer checks in `tests/test_mprender.c` (5,276 comparisons) and fixed-origin CEmu comparison tooling in `tools/check_editor_pixels.py` (zero raw and zero noncursor differences across all eight fixtures; no ROM or native screenshots are included).
