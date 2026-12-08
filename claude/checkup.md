# Checkup results

Procedure: root `claude/checkup.md`. Numbers measured on the owner's PC.

## Baseline (2026-12-07, version 0.1.1)

| Number | Value | How measured |
|---|---|---|
| Source code | 53,676 lines in 292 files (`src/`, .cpp/.hpp/.h) | `git ls-files src` + `wc -l` |
| Biggest file | `src/gui/value/text.cpp`, 1,533 lines | same |
| Next biggest | `render/text/viewer.cpp` 912, `script/parser.cpp` 902, `gui/set/window.cpp` 858 | same |
| PowerShell tools | 2,201 lines | `git ls-files *.ps1` |
| Installed copy (`Setsmith App`) | 269 MB: templates 227 MB, exe 7.3 MB, 35 DLLs | `du` after `Build Setsmith.bat` |
| DLLs the program loads | 18 of the 35 copied (the other 17 are 15 MB) | `objdump -p` import walk from both exes |
| Build type | Release | `CMakeCache.txt` |
| Compiler warnings | 58 on a full clean build (all in upstream code) | clean build in a scratch folder, 165 s on 6 cores |
| Render tests | all same (slim, frames, uvs) | `tools\check.ps1` |
| GUI start-up errors | none | `tools\check.ps1` |
| Start-up (`--version`) | avg 0.14 s, p90 0.15, worst 0.15, 13 MB | `tools\bench.ps1`, 5 runs |
| Export slim-test (7 Magic cards) | avg 2.10 s, p90 2.17, worst 2.17, 59 MB | same |
| Export frames-test | avg 3.62 s, p90 4.24, worst 4.24, 97 MB | same |
| Export uvs-test (6 cards) | avg 3.15 s, p90 3.17, worst 3.17, 40 MB | same |

Not measured: GUI frame times while editing (the bench is CLI only), set open time in the GUI.

## Open list (ranked)

1. **17 unused DLLs ship in the installed copy (15 MB):** curl, OpenSSL, nghttp, ssh2, idn, brotli, iconv, intl, unistring, wx net and wx html. They are left over in `build/` from before the network code was removed, and `tools/build-app.ps1` copies every DLL there. Proposal: copy only the DLLs the exes import (or a fixed list), then test the installed copy on a clean PATH. This is a build setting, so it was not changed in the checkup.
2. **Upstream leftovers nothing uses:** `tools/linux-installer`, `tools/msw-installer` (MSE's Inno Setup scripts), `tools/website` (MSE's Drupal modules) and `tools/gen.pl`. Proposal: delete them. Kept for now because upstream merges touch these paths.
3. **Warnings worth a look (upstream code):** 2 maybe-uninitialized (`script/parser.cpp`, boost tribool), 3 narrowing into a 26-bit field (`script/script.cpp`; a script with over 67 million constants would wrap), 1 memset on a non-trivial type (`gfx/color.cpp`). Low real risk.
4. **Deprecated calls (14):** `wxFileName::Normalize()` without flags, old Hunspell `spell`/`suggest`, old `tr()` overloads, `SetClippingRegion(wxRegion)`. They still build with wxWidgets 3.2; they break on the next major update.
5. **Speed:** exporting about 0.5 s a card in the CLI, most of it loading templates (see the 2026-11-22 speed pass). No new waste found; the next gain would be the card render itself (0.3 to 0.7 s at zoom 2), not measured in detail yet.
6. **90 TODO/FIXME notes**, all inherited from upstream; none added by Setsmith.

## Log

| Date | Version | Parts | Fixed | Worst finding |
|---|---|---|---|---|
| 2026-12-07 | 0.1.1 | bloat, health, speed (first run; added `tools\bench.ps1`) | 4 unused variables removed (`spec_sort.cpp` x2, `keyword.cpp`, `win32_cli_wrapper.cpp`): 58 warnings to 54 | 17 unused DLLs (15 MB) in the installed copy |
