# tiapps

Small apps for the TI-84 Plus CE.

| App | What it does | Status |
| --- | --- | --- |
| [CE Notes](cenotes/) | Read Markdown notes, code, equations, tables, and plots offline. | Available, build from source |
| [Graph](graph/) | Interactive function plotting and tracing. | Available, build from source |
| [Solve](solve/) | Equation solving with the same expression engine. | Available, build from source |

Each app folder documents its build, controls, screenshots, and TI Connect CE transfer steps. GRAPH and SOLVE share source in `graph/`, but run independently on the calculator.

![CE Notes running in CEmu](cenotes/screenshots/release/01-library.png)

![GRAPH running in CEmu](graph/docs/screenshots/graph.png)
![SOLVE running in CEmu](solve/screenshots/solve.png)

## License

Original project code is [MIT licensed](LICENSE), copyright 2026 Lucas Zhang. Third-party fonts, runtime libraries, and other dependencies retain their own [licenses and notices](THIRD_PARTY.md). An MIT license here does not relicense those components.
