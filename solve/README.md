# SOLVE

A standalone equation solver for the TI-84 Plus CE. Solve for a variable with given values, find real roots in an interval, or solve two- and three-variable linear systems. Degree-one through degree-three polynomials also have analytic root support.

![SOLVE running in CEmu](screenshots/solve.png)
![Quadratic formula view](screenshots/quadratic.png)
![Linear system](screenshots/system.png)
![MathPrint-style fraction editor](screenshots/mathprint-fraction.png)
![MathPrint-style exponent editor](screenshots/mathprint-exponent.png)
![MathPrint-style square-root editor](screenshots/mathprint-radical.png)

These are CEmu captures, not photographs of the calculator.

## Build and install

Install CEdev v15.0 and put its `bin` directory on your PATH. From this folder, run

```sh
make
```

Send `bin/SOLVE.8xp` using TI Connect CE's Calculator Explorer. Choose Archive, then open PRGM and run `SOLVE`. The build already marks the program archived.

If needed, also transfer the shared-library `.8xv` files in [graph/assets/clibs/](../graph/assets/clibs/). You do not need GRAPH installed.

## Controls

Enter an equation such as `x^2+3x=7`, select the target variable, and enter the search interval or other known values. The solver also offers linear systems and polynomial coefficient forms.

| Key | Action |
| --- | --- |
| ENTER | Confirm input or open the selected item |
| 2nd MATH, then 1 | Insert an equals sign |
| X,T | Insert x |
| ALPHA + letter | Insert a variable |
| MATH | Native math menu while editing, polynomial form in results |
| Up / down | Navigate or scroll root lists |
| DEL | Delete the current leaf or template using TI-style behavior |
| CLEAR | Clear the current leaf, then the whole expression, or return from a result |
| 2nd MODE | Cancel editing without saving |

SOLVE uses the custom, bounded 2D MathPrint-style editor. It accepts native TI tokens, uses OS math menus and safe OS font calls, but does not enter or hand off to the OS MathPrint editor; no TI ROM code or native OS font bitmaps are bundled. Press ALPHA, then Y=, and choose item 1 for a fraction. The / key wraps the previous operand into a fraction, ^ inserts a power, and 2nd + x² inserts a square-root template. Arrow keys navigate the 2D structure. Editing starts in overwrite mode; 2nd + DEL toggles insert mode. DEL follows TI-style leaf and template deletion. CLEAR clears the current leaf first, then the full expression. A right parenthesis exits a square-root or power when no parenthesis is open. ENTER validates and saves; 2nd + MODE cancels. See the [GRAPH guide](../graph/GUIDE.md) for the full key reference and limits. SOLVE does not write OS Y= equations.

Functions use radians. Numerical search samples 512 intervals, may miss closely spaced roots, and returns at most 24 roots. Narrow the interval when investigating. Arithmetic uses single-precision floats with six significant display digits. Formula displays are not arbitrary-precision symbolic algebra.

## Shared source

The makefile delegates to [graph/](../graph/), then copies the result to `solve/bin/SOLVE.8xp`. Both independent calculator programs share one expression engine, avoiding duplicate source.

See the [full guide](../graph/GUIDE.md) for supported expressions, [editor-polish-qa.md](../graph/docs/editor-polish-qa.md) for the MathPrint editor redraw and input polish QA (canonical `cegraph` commit `c079414`), and the [test commands](../graph/README.md#source-and-tests) for host and native checks.

Original code is [MIT licensed](../LICENSE). Font and runtime [notices](../THIRD_PARTY.md) are preserved.
