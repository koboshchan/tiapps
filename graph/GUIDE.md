GRAPH and SOLVE for TI-84 Plus CE

Two independent archived CEdev programs. Run prgmGRAPH for functions or prgmSOLVE for equations. Both share a bounded expression compiler, but neither needs the other program installed.

GRAPH draws three functions in blue, orange, and teal, with a compact swatch legend. Expressions compile once to float bytecode. Panning reuses sampled columns, projected pixels, and the previous frame. Double buffering uses synchronized swaps and the CE panel's column-major layout.

In graph view, arrows pan with hold acceleration. Plus and minus zoom around the center, or the traced point while tracing. TRACE toggles tracing, left and right move along the curve, up and down change functions, and ENTER opens zeros, y intercept, intersections, and local extrema. Y= edits functions. An empty function disables that slot. WINDOW sets bounds. MODE or ZOOM opens standard window, fit, box zoom, table, analysis, functions, help, and labels. CLEAR leaves tracing first, then exits.

STAT toggles the floating legend. Tick numbers stay in fixed gutters on all four edges, even with the origin off-screen. Tick labels are compact and skip collisions; trace and window screens provide more precise values.

Axis names and pinned notes are optional and initially blank. MODE, then the last item, opens their controls. Names have twelve characters; four notes can each have twenty characters and explicit world coordinates. Add defaults to the traced point or view center. Edit a note to reposition it, or save blank text to remove it. Labels and other settings last for the current session only.

SOLVE accepts equations with an equals sign, searches a chosen interval, supports solving for a variable with other given values, and solves two or three simultaneous linear equations. Degree-one through degree-three polynomial equations use analytic roots; MATH shows coefficient-based quadratic or cubic forms. UP and DOWN scroll longer root lists. General expressions use numerical bracketing and Newton refinement.

The numerical search is not a proof that every root was found. It uses 512 intervals, may miss tightly spaced roots, and reports at most twenty-four roots. Narrow the interval to investigate. Arithmetic is single-precision float, displays use six significant digits, and closed forms contain rounded float coefficients rather than arbitrary-precision symbolic algebra. Extrema are numerical estimates. Functions use radians. GRAPH's independent variable is x; renaming an axis does not change expression syntax.

Input supports +, -, *, /, ^, parentheses, implicit multiplication, sin, cos, tan, sqrt, ln, log, abs, exp, pi, and e. X,T inserts x. STO inserts equals. MATH opens symbols. ALPHA plus a letter key inserts a variable; e is Euler's constant. DEL erases, CLEAR empties the editor, MODE cancels, and ENTER saves. In text-label editors, COMMA inserts a space.

Build with CEdev on PATH using make for GRAPH and make APP=SOLVE for SOLVE. The outputs are bin/GRAPH.8xp and bin/SOLVE.8xp. The makefile marks both archived. Install only these two programs if GRAPHX, KEYPADC, LCDDRVCE, FILEIOC, and LibLoad are already available. Bundled library files are under assets/clibs, with their upstream licensing notices. Cozette font attribution is in assets/Cozette-LICENSE.

Host checks compile tests/test_core.c with src/expr.c, src/solve.c, and src/format.c, linking libm. tests/stress.c exercises malformed inputs, known linear systems, cubic fixtures, and formatting; run both with address and undefined-behavior sanitizers.

tools/native_test.py runs the same core fixtures on eZ80 in CEmu. tools/benchmark.py compares cached versus full projected frames, then measures cached horizontal and vertical panning against complete resampling and redraw. tools/qa.py, tools/advanced_qa.py, and tools/labels_qa.py exercise keypad flows and save screenshots. Python requires Pillow. Set CEMU_HEADLESS and CEMU_STATE to a private headless CEmu executable and calculator state compatible with the launch harness. No ROM or private state is included.

The initial native suite passes 105 checks. Host stress checks cover 100000 malformed expressions, 2000 linear systems, thirteen cubic fixtures, and 5000 float formats. Eight cached/full projection comparisons are pixel-identical. Benchmark figures are emulator measurements, not a comparison against TI's built-in grapher or a guarantee of physical calculator frame rate.

Imported from the completed GRAPH/SOLVE source snapshot `27e7295a816b9b307aa8c8fc355bd38dbc06f6df`. The import changes documentation, packaging notices, and adds the SOLVE build wrapper; calculator source is unchanged.
