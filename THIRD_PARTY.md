# Third-party notices

The root MIT license covers original tiapps code, not third-party components.

## Cozette

Cozette v1.30.0 is MIT licensed, copyright 2020 Samhain and contributors. Its notice is preserved next to the font in each app that embeds it, including generated ASCII glyph tables.

Upstream is https://github.com/the-moonwitch/Cozette.

## CEdev and calculator runtime libraries

CEdev v15.0 supplies runtime support and the LibLoad, GRAPHX, FILEIOC, KEYPADC, and LCDDRVCE shared libraries. The toolchain and library sources are covered by GNU LGPL v3, with individual source notices retained. LibLoad explicitly permits LGPL v3 or later.

The separately distributed CE Libraries collection has its own BSD-2-Clause notice, preserved as `assets/clibs/LICENSE` in apps that bundle the runtime AppVars. That collection-level notice does not replace the individual libraries' LGPL terms.

Copies of the [LGPL v3](licenses/LGPL-3.0.txt), [GPL v3](licenses/GPL-3.0.txt), and the [upstream library source archive](third_party/) accompany this repository. Source is also available at https://github.com/CE-Programming/toolchain/tree/v15.0. Original author notices inside the source archive remain intact.

Unmodified runtime AppVars are from https://github.com/CE-Programming/libraries/releases/tag/v15.0. Per-file hashes and provenance are recorded alongside them. Compatible shared-library replacements are supported; rebuilding and relinking with modified runtime support is permitted.

## Development dependencies

Python packages and build tools are installed separately, not vendored. They retain their own licenses. Matplotlib renders the Computer Modern math glyphs used in converted notes; its font notices remain in the Matplotlib distribution. No calculator ROM, OS, emulator state, or launcher is included.
