# CE Notes

An offline, read-only notes viewer for the TI-84 Plus CE. Write Markdown on a computer, convert it to AppVars, then read it on the calculator.

Cozette is embedded at its native 6 x 13 pixel size for all prose, menus, tables, and code. Equations are native-resolution 1-bit math masks, with no antialiasing or scaling. The interface and syntax highlighting use only black, white and neutral grays; keywords also use bold weight.

## Quick start

Install Python 3.10 or newer, then create a virtual environment.

~~~sh
python -m venv .venv
source .venv/bin/activate
pip install -r requirements.txt
python tools/convert.py samples/*.md -o dist/notes
~~~

Windows activation is ".venv\Scripts\activate". To convert a single note with a custom menu title, use the following.

~~~sh
python tools/convert.py "My Physics Notes.md" --title "Physics" -o dist/physics
~~~

The first Markdown heading becomes the menu title. Without a heading, the filename is used. The converter writes one metadata AppVar and one or more content AppVars per note. The JSON manifest lists the files belonging to each note.

Transfer CENOTES.8xp and **every .8xv file** for the notes you want to read. The ready-to-transfer dist/CE-Notes.b84 includes the program, both sample notes, and all five required runtime AppVars (LibLoad, GRAPHX, FILEIOC, KEYPADC, LCDDRVCE) from CE Libraries v15.0. Open the .b84 in TI Connect CE and transfer it. Alternatively, install those libraries separately and transfer the loose program and note files. On newer calculator OS versions, use your existing native-program launcher, such as arTIfiCE or a compatible shell.

Nothing in this project automatically transfers to, launches on, or flashes a physical calculator. The screenshot script operates only on an emulated state. No ROM or calculator state is distributed.

## Controls

| Screen | Key | Action |
| --- | --- | --- |
| Library | Up / Down | Select a note |
| Library | Enter | Open selected note |
| Library | Clear | Exit |
| Viewer | Up / Down | Scroll 4 pixels, accelerating to 6 and then 10 while held |
| Viewer | Left / Right | Pan 4 pixels, accelerating to 6 and then 10 while held |
| Viewer | + / - | Page down / up with overlap |
| Viewer | 2nd | Jump to top |
| Viewer | Mode | Jump to bottom |
| Viewer | Clear | Return to library |

Arrow keys repeat without a blocking delay. Scrolling reuses the visible framebuffer and redraws only newly exposed rows; horizontal pans, large jumps, and new notes trigger a full redraw. Both paths use double buffering. Validated display operations are cached with a bounded streaming fallback for large notes.

Horizontal panning uses the same 4, 6 and 10 pixel accelerated steps as vertical scrolling. It moves the whole document, including wide tables, long code lines, and wide equations. Return left to read normal paragraphs. The right-side scrollbar shows vertical position; the footer reports pixel offset and document height.

## Supported Markdown

CommonMark parsing with GFM pipe tables and dollar-delimited LaTeX math.

- Headings, word-wrapped paragraphs, bold text, nested lists, ordered lists, and horizontal rules.
- Fenced code blocks and indented code, with original spacing and tab expansion.
- Pygments highlighting for Python, Java, C, C++, and JavaScript, plus other installed Pygments lexers. Unknown language names fall back to plain text.
- GFM tables with grid lines, wrapped cells, bold headers, inline math, and horizontal panning.
- Inline math delimited by single dollars, and display math delimited by double dollars.
- Links render their label. Images render alt text, not the image. HTML is not interpreted. Blockquotes keep their text without decorative quote borders.
- Non-ASCII prose is transliterated where practical, otherwise replaced by a question mark. Use LaTeX inside math for Greek letters and mathematical symbols.

This is not a full Obsidian vault renderer. Wikilinks, embeds, plugins, Mermaid, arbitrary images, and full TeX documents are not implemented.

## Equations

~~~markdown
Velocity is $v = \frac{\Delta x}{\Delta t}$.

$$
x = \frac{-b \pm \sqrt{b^2 - 4ac}}{2a}
$$
~~~

Math is rendered on the computer with Matplotlib Mathtext and its bundled Computer Modern math fonts, not a system TeX engine. The font is fixed at 10 points before rasterization so radicals keep proper proportions and clearance, independent of local Matplotlib font preferences. Fractions, roots, Greek, superscripts/subscripts, sums, integrals, and common symbols work. Custom macros, packages, and environments such as align are not supported. Unsupported expressions fail with an explicit conversion error instead of silently dropping math.

Inline bitmaps share a baseline with the surrounding Cozette text. Display equations are centered when they fit; wider equations can be panned. New bitmap rows pack eight pixels per byte as black ink or transparent paper. Mathtext rasterizes directly at the target size with antialiasing disabled; the viewer copies pixels at integer positions without resizing. Legacy 2-bit note bitmaps remain readable, so existing notes are backward-compatible. Reconvert a note to get the new crisp equations.

## Graphs

Graphs use an ordinary fenced block with the language name graph. The contents use LaTeX-style function expressions, optionally followed by window settings. Points use standard coordinate-pair notation.

~~~graph
y = x^2
y = \sin(x)
xmin: -3
xmax: 3
ymin: -2
ymax: 9
axes: true
xlabel: x
ylabel: y
(-2, 4)
(0, 0)
(2, 4)
~~~

The converter supports arithmetic, powers, parentheses, pi/e, sin/cos/tan, sqrt, exp, log/ln, abs, simple LaTeX fractions and roots. Multiplication must be explicit, such as 2*x rather than 2x. Sample expressions must begin with y =. Functions are sampled on the computer and become compact line segments, so the calculator does not parse or evaluate them.

A bounded AST interpreter is used, never Python eval or exec. Attributes, imports, subscripting, unknown names, and arbitrary calls are rejected. Curves are not connected across out-of-window samples or large jumps. Very sharp/asymptotic features can require adjusting the graph window; this is a sampled plot, not a computer algebra system.

## Build

Install CEdev and put its bin directory on PATH.

~~~sh
make
~~~

The executable is bin/CENOTES.8xp. It uses graphx, fileioc, keypadc, and lcddrvce. Cozette glyph rows are checked in; regenerating them is optional.

~~~sh
python tools/font.py
~~~

The source font is Cozette v1.30.0 from the-moonwitch/Cozette (formerly slavfox/Cozette), MIT licensed. Its original license is included in assets/Cozette-LICENSE. Only ASCII glyphs are embedded in the viewer.

## Storage format

All multibyte fields are unsigned little-endian. Documents are pre-laid-out, so there is no on-calculator Markdown parser, font rasterizer, code highlighter, or expression evaluator.

The library scans AppVars whose payload begins with KNOTE1. There is no separate global catalog to become stale. Notes are sorted by title. Up to 64 metadata records are listed.

Metadata is 76 bytes followed by a 14-byte entry per chunk.

| Field | Bytes |
| --- | --- |
| Magic KNOTE1 | 6 |
| Version, currently 1 | 1 |
| Chunk count | 1 |
| Document height, width | 2 + 2 |
| NUL-terminated ASCII title, padded | 64 |
| Each chunk name, exact length, CRC32 | 8 + 2 + 4 |

Content chunks begin with KNC1. Each subsequent record contains a 1-byte type, 2-byte payload length, and a bounded payload.

| Type | Payload |
| --- | --- |
| 1, text run | x/y uint16, bold flag byte, palette-index byte, up to 120 ASCII characters |
| 2, line | x1/y1/x2/y2 uint16, palette-index byte |
| 3, filled rectangle | x/y/width/height uint16, palette-index byte |
| 4, 1-bit bitmap | x/y/width/height uint16, row-padded MSB-first bits |
| 5, 2-bit bitmap | x/y/width/height uint16, row-padded MSB-first pixel pairs |

The compiler currently emits type 4 bitmaps. The reader also accepts legacy type 5. Text operations with identical adjacent styles are combined into compact runs.

Default content chunks are at most 60,000 bytes, including their header. Records never span chunks. The --chunk-size option accepts 512 through 60,000. Each note supports at most 32 chunks and a 65,000-pixel layout. Inputs are limited to 2 MB, code lines to 500 columns, equations to 2,048 by 180 pixels, and graphs to eight functions plus 512 points.

AppVar names derive from a 24-bit hash of the filename stem, so renaming a file creates a new note identity. Converting the same stem updates its existing names. Duplicate stems or hash collisions within one command are rejected. Keep a stable, uniquely named source file for each note, and transfer complete note sets. Rare collisions between independently converted files are still possible, so compile your whole collection together.

The viewer checks chunk sizes, magic, CRC32, record lengths, palette indices, bitmap dimensions, and record types before drawing. Chunks remain in archive and are read directly; note data is never modified. CRC32 detects accidental corruption, not malicious tampering or authenticity.

## Tests and screenshots

~~~sh
python -m unittest discover -s tests -v
~~~

Tests cover TI container checksums, metadata, cross-chunk layouts, Markdown tables, math packing, language highlighting, safe graph parsing, rejection paths, and an ASan/UBSan harness for the actual native record validator. Native sanitizer tests also check glyph pixel equivalence under clipping, cached/streamed operation ordering, cache overflow fallback, accelerated key repeat, and timer wraparound. Sanitizer tests need a host C compiler and skip if one is unavailable.

screenshots/ contains real 320 x 240 captures from the native program in headless CEmu. The local QA script accepts an existing private home-screen emulator state with a prgmA arTIfiCE shell launcher.

~~~sh
python tools/emulator_capture.py \
  --emulator /path/to/cemu-headless \
  --state /private/home-screen.ce \
  --notes dist/notes \
  --program bin/CENOTES.8xp \
  --output screenshots/capture
~~~

This command transfers files only into CEmu. It never attaches a physical USB device. The state and ROM are deliberately excluded from Git and release archives.

## TI Connect CE bundle

Install requirements-dev.txt, build the executable, and convert the samples before packaging.

~~~sh
pip install -r requirements-dev.txt
make
python tools/convert.py samples/*.md -o dist/delivery
python tools/package.py
~~~

The packager uses CEdev convbin's b84 writer, not a renamed ZIP. It generates dist/CE-Notes.b84 and dist/CE-Notes.validation.json. The bundle contains ten TI variable files plus METADATA and _CHECKSUM. It is a CUSTOM bundle for 84CE, version 1. It contains no OS, ROM, emulator state, or launcher.

Validation checks ZIP CRCs, exact original file bytes, metadata, and the unsigned 32-bit sum of member CRC32 values (including METADATA, excluding _CHECKSUM). The latter is stored as ASCII hexadecimal followed by CRLF, matching tivars_lib_py TIBundle.bundle. tivars 1.1.1 independently parses and round-trips every TI variable and the bundle target/version. The tests also accept a bundle generated by that reference and reject altered checksums and payload lists.

References: https://github.com/TI-Toolkit/tivars_lib_py/blob/7bb3ec26a74b3d13ab3a8f793e76b79fb9f1b440/tivars/bundle.py and https://github.com/mateoconlechuga/convbin

The runtime library release and file hashes are recorded in assets/clibs/README.md. The five files are unmodified. The program import table requests FILEIOC v8, GRAPHX v14, KEYPADC v2, and LCDDRVCE v0, matching the bundled exports. LibLoad is the loader. None of these four libraries imports another shared library.
