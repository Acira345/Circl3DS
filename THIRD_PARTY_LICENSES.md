# Third-Party Licenses and Asset Scope

The **Circl3DS** source code is licensed under the **[MIT License](LICENSE)**.
That license applies strictly to the original Circl3DS source code and does **not** override the licenses of vendored third-party libraries or grant rights over third-party copyrighted media assets bundled in `romfs/`.

All vendored and linked code dependencies used by Circl3DS are permissively licensed (`MIT`, `MIT OR Unlicense`, `CC0-1.0`, `zlib`, `BSD-3-Clause`).

---

## 1. Vendored Third-Party Libraries (`third_party/`)

| File(s) | Component | Version | License | Notes |
| --- | --- | --- | --- | --- |
| `third_party/qrcodegen.h`, `third_party/qrcodegen.c` | QR Code generator library (C) | Upstream (unversioned) | MIT License | Mandatory copyright & permission notice retained verbatim below |
| `third_party/stb_image.h` | `stb_image` | v2.30 (2024-05-31) | Dual: MIT OR Unlicense | Public domain / MIT choice |
| `third_party/stb_vorbis.h` | `stb_vorbis` | v1.22 (2021-07-11) | Dual: MIT OR Unlicense | Public domain / MIT choice |
| `third_party/vorbis_impl.c` | Circl3DS C shim for `stb_vorbis.h` | Project file | MIT License | 3-line wrapper authored in Circl3DS |
| `third_party/minimp3.h` | `minimp3` | Upstream (unversioned) | CC0 1.0 Universal | Public domain dedication |
| `third_party/minimp3_ex.h` | `minimp3_ex` | Upstream (unversioned) | CC0 1.0 Universal | Includes local streaming resilience patches (commit `a59dae4`) |

### QR Code generator library (C) — `third_party/qrcodegen.{h,c}`

Upstream: https://www.nayuki.io/page/qr-code-generator-library

```text
QR Code generator library (C)

Copyright (c) Project Nayuki. (MIT License)
https://www.nayuki.io/page/qr-code-generator-library

Permission is hereby granted, free of charge, to any person obtaining a copy of
this software and associated documentation files (the "Software"), to deal in
the Software without restriction, including without limitation the rights to
use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of
the Software, and to permit persons to whom the Software is furnished to do so,
subject to the following conditions:
- The above copyright notice and this permission notice shall be included in
  all copies or substantial portions of the Software.
- The Software is provided "as is", without warranty of any kind, express or
  implied, including but not limited to the warranties of merchantability,
  fitness for a particular purpose and noninfringement. In no event shall the
  authors or copyright holders be liable for any claim, damages or other
  liability, whether in an action of contract, tort or otherwise, arising from,
  out of or in connection with the Software or the use or other dealings in the
  Software.
```

### `stb_image` v2.30 (`third_party/stb_image.h`) & `stb_vorbis` v1.22 (`third_party/stb_vorbis.h`)

Upstream: http://nothings.org/stb and http://nothings.org/stb_vorbis/

```text
------------------------------------------------------------------------------
This software is available under 2 licenses -- choose whichever you prefer.
------------------------------------------------------------------------------
ALTERNATIVE A - MIT License
Copyright (c) 2017 Sean Barrett
Permission is hereby granted, free of charge, to any person obtaining a copy of
this software and associated documentation files (the "Software"), to deal in
the Software without restriction, including without limitation the rights to
use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies
of the Software, and to permit persons to whom the Software is furnished to do
so, subject to the following conditions:
The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.
THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
------------------------------------------------------------------------------
ALTERNATIVE B - Public Domain (www.unlicense.org)
This is free and unencumbered software released into the public domain.
Anyone is free to copy, modify, publish, use, compile, sell, or distribute this
software, either in source code form or as a compiled binary, for any purpose,
commercial or non-commercial, and by any means.
In jurisdictions that recognize copyright laws, the author or authors of this
software dedicate any and all copyright interest in the software to the public
domain. We make this dedication for the benefit of the public at large and to
the detriment of our heirs and successors. We intend this dedication to be an
overt act of relinquishment in perpetuity of all present and future rights to
this software under copyright law.
THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
------------------------------------------------------------------------------
```

### `minimp3` & `minimp3_ex` — `third_party/minimp3{,_ex}.h`

Upstream: https://github.com/lieff/minimp3

```text
    https://github.com/lieff/minimp3
    To the extent possible under law, the author(s) have dedicated all copyright and related and neighboring rights to this software to the public domain worldwide.
    This software is distributed without any warranty.
    See <http://creativecommons.org/publicdomain/zero/1.0/>.
```

---

## 2. External Linked, Runtime & Build/Tooling Dependencies (Not Vendored)

- **Statically linked Nintendo 3DS libraries (`Makefile`)**:
  - **`libctru`** (devkitPro — https://github.com/devkitPro/libctru) — **zlib License**
  - **`citro3d`** (devkitPro — https://github.com/devkitPro/citro3d) — **zlib License**
  - **`citro2d`** (devkitPro — https://github.com/devkitPro/citro2d) — **zlib License**
  - **`devkitARM` / `newlib` / GCC runtime (`-lm`)** (https://devkitpro.org/)
- **Build & packaging tools**:
  - **`bannertool`** (Steveice10 — https://github.com/Steveice10/bannertool) — **MIT License**
  - **`makerom`** (3DSGuy / Project_CTR — https://github.com/3DSGuy/Project_CTR) — **MIT License**
  - **`3dsxtool`, `picasso`, `tex3ds`** (devkitPro `3ds-dev`)
- **Runtime browser CDN dependency (`source/backend/net/WifiServer.hpp`)**:
  - **`mp4box.js` v0.5.2** (GPAC — https://github.com/gpac/mp4box.js) — **BSD-3-Clause License**. Loaded dynamically from `https://cdn.jsdelivr.net/npm/mp4box@0.5.2/dist/mp4box.all.min.js` inside the user's web browser for video transcoding; not vendored or embedded in 3DS binaries.
- **Online relay server (`server/server.py`)**:
  - Uses the **Python 3 standard library** exclusively (no third-party packages).
- **Optional maintainer / PC helper scripts (`tools/`, `convert_videos_3ds.ps1`)**:
  - **`Pillow`** (`tools/generate_banner.py`) — MIT-CMU / HPND License
  - **`python-qrcode`** (`tools/serve_qr.py`) — BSD-3-Clause License
  - **`FFmpeg`** (user-installed CLI invoked by video helper scripts; not bundled)

---

## 3. Media Assets Scope (`romfs/` and `assets/`)

The MIT License in `LICENSE` covers the **Circl3DS source code** and does **not** claim ownership or grant open-source rights over third-party media bundled in `romfs/` (which is packed into `circl3ds.3dsx` and `circl3ds.cia` during builds):

- **`romfs/audio.mp3`** (5,278,370 B): Commercial recording *"Heroine Ikusei Keikaku"* by **HoneyWorks** (2020, *Sukisugiteyabai - Kokuhakujikkouiinkai Character Song Shu*). Remains property of its copyright holders.
- **4× `romfs/HoneyWorks - Heroine Ikusei Keikaku ... (sanairrt) [...].osu`** (`BeatmapSetID:1441554`): Community beatmaps authored by `sanairrt`, `Oriental`, and `arronchu1207`/`Chu`. Not covered by the MIT code license.
- **3× `romfs/drum-hit{normal,clap,whistle}2.wav`**: Default drum hitsound samples (unverified third-party provenance; `drum-hitclap2.wav` carries Adobe Audition 2016 XMP metadata). Not covered by the MIT code license.
- **12× `romfs/gfx/taiko/*.png`**: Taiko drum and mascot sprites cropped from an external sprite sheet (7 loaded at runtime, 5 unused in source but still packaged in RomFS). Not covered by the MIT code license.
- **`romfs/gfx/test.osu`**: Minimal 11-object synthetic test chart (references `audio.mp3`).
- **`assets/`**:
  - `assets/banner.png`, `assets/icon.png`, `assets/circl_medallion_3d.{obj,mtl}`: Generated by `tools/generate_banner.py`.
  - `assets/cia.rsf`: Project `makerom` build specification.
  - `assets/banner.wav`: 1.5 s mono PCM banner audio (no embedded license metadata; verify provenance if redistributing independently).

*Note: Replacing the third-party sample media in `romfs/` with CC0/original assets is recommended before distributing fully open-licensed binary releases.*

*Note on contributor history: Contributions from `DerMueller` (PR #2, commit `2026e00`, German localization/READMEs and `convert_videos_3ds.ps1`) predate the addition of the root `LICENSE` (GitHub Issue #9: https://github.com/Acira345/Circl3DS/issues/9).*
