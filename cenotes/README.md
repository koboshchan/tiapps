# CE Notes

An offline notes reader for the TI-84 Plus CE. Write Markdown on a computer, convert it to AppVars, and read it on the calculator. Code highlighting, tables, equations, and static plots are supported.

![Notes library in CEmu](screenshots/release/01-library.png)
![Code highlighting in CEmu](screenshots/release/02-code.png)

These are native 320 x 240 CEmu captures. No ROM or emulator state is included.

## Build and convert

Install the [CE C/C++ toolchain](https://ce-programming.github.io/toolchain/static/getting-started.html) and put its `bin` directory on your PATH. Install Python 3.10 or newer and a host C compiler for the sanitizer tests.

```sh
cd cenotes
python -m venv .venv
source .venv/bin/activate
pip install -r requirements-dev.txt
make
python tools/convert.py samples/*.md -o dist/delivery
python tools/package.py
python -m unittest discover -s tests -v
```

On Windows, activate the environment with `.venv\Scripts\activate` instead. The program is `bin/CENOTES.8xp`; the transfer bundle is `dist/CE-Notes.b84`.

To convert your own notes, replace `samples/*.md` with your Markdown filenames. Convert your collection together, keep filenames stable, and transfer every AppVar belonging to each note.

## Send with TI Connect CE

Connect the calculator by USB and open TI Connect CE's Calculator Explorer. Open or drag in `dist/CE-Notes.b84`, choose your calculator, select Archive for the transferred items, and send.

Alternatively, send `bin/CENOTES.8xp`, every `.8xv` in your converted note folder, and the five runtime AppVars in `assets/clibs/`. Do not replace unrelated calculator variables. Launch `CENOTES` using a compatible native-program launcher, such as an existing arTIfiCE setup, if your OS requires one.

## Controls

| Screen | Key | Action |
| --- | --- | --- |
| Library | Up / Down | Select a note |
| Library | Enter | Open the note |
| Library | Clear | Exit |
| Note | Up / Down | Scroll, hold to accelerate |
| Note | Left / Right | Pan, hold to accelerate |
| Note | + / - | Page down / up |
| Note | 2nd | Jump to the top |
| Note | Mode | Jump to the bottom |
| Note | Clear | Return to the library |

## More

[The guide](GUIDE.md) covers Markdown, math, plot syntax, storage limits, and emulator capture. [Scrolling verification](SCROLLING.md) records the renderer tests and timings. Note data stays in archive and is read-only.

## License

Original code is [MIT licensed](../LICENSE), copyright 2026 Lucas Zhang. Cozette and the CEdev libraries retain their own licenses. Keep [the font notice](assets/Cozette-LICENSE), [the library collection notice](assets/clibs/LICENSE), and [the individual runtime notices and source](../THIRD_PARTY.md) when redistributing.
