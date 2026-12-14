# CEdev source

`cedev-v15.0-source.tar.gz` is the unmodified upstream source archive for [CE-Programming/toolchain v15.0](https://github.com/CE-Programming/toolchain/tree/v15.0), commit `07fe80429f549a826b08f60587f31f50094b6063`.

Download URL is https://codeload.github.com/CE-Programming/toolchain/tar.gz/refs/tags/v15.0.

SHA-256 is `c97a4d7dd1b6aac83e973b7b65566061a805749b06edb56f8e2fcedd4be9af7b`.

It includes source for LibLoad, GRAPHX, FILEIOC, KEYPADC, and LCDDRVCE, along with their headers, build files, and runtime support. Those sources retain the upstream licenses and notices, not this repository's MIT license. See [LGPL-3.0](../licenses/LGPL-3.0.txt) and [GPL-3.0](../licenses/GPL-3.0.txt).

To rebuild or change a library, extract the archive and follow its build instructions with CEdev's build dependencies. Git submodules for development tools are not included in GitHub's source archives; the upstream `.gitmodules` records their repositories. The calculator libraries themselves are included.

Apps link the shared libraries dynamically. Interface-compatible replacement AppVars can be installed on the calculator without changing the app. All original application sources and build instructions are available in their app folders for rebuilding or relinking.
