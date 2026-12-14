# SOLVE

A standalone equation solver for the TI-84 Plus CE. Solve for a variable with given values, find real roots in an interval, or solve two- and three-variable linear systems. Degree-one through degree-three polynomials also have analytic root support.

![SOLVE running in CEmu](screenshots/solve.png)
![Quadratic formula view](screenshots/quadratic.png)
![Linear system](screenshots/system.png)
![Native TI token input](screenshots/native-solve.png)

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
| DEL | Delete the token under the cursor |
| CLEAR | Clear the editor or return from a result |
| 2nd MODE | Cancel editing without saving |

Input uses native TI key-to-token conversion and OS menus in a bounded Classic editor. It is not the full MathPrint editor. SOLVE does not write OS Y= equations.

Functions use radians. Numerical search samples 512 intervals, may miss closely spaced roots, and returns at most 24 roots. Narrow the interval when investigating. Arithmetic uses single-precision floats with six significant display digits. Formula displays are not arbitrary-precision symbolic algebra.

## Shared source

The makefile delegates to [graph/](../graph/), then copies the result to `solve/bin/SOLVE.8xp`. Both independent calculator programs share one expression engine, avoiding duplicate source.

See the [full guide](../graph/GUIDE.md) for supported expressions and the [test commands](../graph/README.md#source-and-tests) for host and native checks.

Original code is [MIT licensed](../LICENSE). Font and runtime [notices](../THIRD_PARTY.md) are preserved.
