# Checkup results

Procedure: root `claude/checkup.md`. Numbers measured on the owner's PC.

## Baseline (2026-12-24, version 0.3.3; last run 2026-12-07, 0.1.1)

| Number | Value | Last run | How measured |
|---|---|---|---|
| Source code | 53,864 lines in 294 files | 53,676 in 292 | `git ls-files src` + `wc -l` |
| Biggest files | `gui/value/text.cpp` 1,533, `render/text/viewer.cpp` 942, `script/parser.cpp` 902, `gui/set/window.cpp` 872 | 1,533 / 912 / 902 / 858 | same |
| PowerShell tools | 2,959 lines | 2,201 | `git ls-files *.ps1` |
| Installed copy (`Setsmith App`) | 269 MB, exe 7.3 MB, 35 DLLs | same | `du` |
| Build type | Release | Release | |
| Compiler warnings | 54 on a full clean build | 54 after fixes | clean build in a scratch folder, 136 s on 6 cores |
| check.ps1 | ALL CHECKS PASSED (renders, settings 10 tests, GUI start) | passed | |
| card-test.ps1 | OK, 29 tests | not there yet | |
| Start-up (`--version`) | avg 0.06 s, worst 0.07, 13 MB | 0.14 / 0.15 | `tools\bench.ps1`, 5 runs |
| Export slim-test (7 Magic cards) | avg 1.95 s, worst 1.97, 59 MB | 2.10 / 2.17 | same |
| Export frames-test | avg 3.32 s, worst 3.36, 97 MB | 3.62 / 4.24 | same |
| Export uvs-test (6 cards) | avg 3.08 s, worst 3.09, 40 MB | 3.15 / 3.17 | same |

Not measured: GUI frame times while editing, set open time in the GUI.
Run card-test.ps1 on its own: beside check.ps1 and another build, one Saga test failed; alone it passes.

## Open list (ranked)

1. **17 unused DLLs ship in the installed copy (15 MB):** curl, OpenSSL, nghttp, ssh2, idn, brotli, iconv, intl, unistring, wx net and wx html. They are left over in `build/` from before the network code was removed, and `tools/build-app.ps1` copies every DLL there. Proposal: copy only the DLLs the exes import (or a fixed list), then test the installed copy on a clean PATH. This is a build setting, so it was not changed in the checkup.
2. **Upstream leftovers nothing uses:** `tools/linux-installer`, `tools/msw-installer` (MSE's Inno Setup scripts), `tools/website` (MSE's Drupal modules) and `tools/gen.pl`. Proposal: delete them. Kept for now because upstream merges touch these paths.
3. **Warnings worth a look (upstream code):** 2 maybe-uninitialized (`script/parser.cpp`, boost tribool), 3 narrowing into a 26-bit field (`script/script.cpp`; a script with over 67 million constants would wrap), 1 memset on a non-trivial type (`gfx/color.cpp`). Low real risk.
4. **Deprecated calls (14):** `wxFileName::Normalize()` without flags, old Hunspell `spell`/`suggest`, old `tr()` overloads, `SetClippingRegion(wxRegion)`. They still build with wxWidgets 3.2; they break on the next major update.
5. **Speed:** exporting about 0.5 s a card in the CLI, most of it loading templates (see the 2026-11-22 speed pass). No new waste found; the next gain would be the card render itself (0.3 to 0.7 s at zoom 2), not measured in detail yet.
6. **79 TODO/FIXME lines in `src/`** (90 at the last run).

## Log

| Date | Version | Parts | Fixed | Worst finding |
|---|---|---|---|---|
| 2026-12-07 | 0.1.1 | bloat, health, speed (first run; added `tools\bench.ps1`) | 4 unused variables removed (`spec_sort.cpp` x2, `keyword.cpp`, `win32_cli_wrapper.cpp`): 58 warnings to 54 | 17 unused DLLs (15 MB) in the installed copy |
| 2026-12-24 | 0.3.3 | bloat, health, speed | nothing zero-risk found | still the 17 unused DLLs; no new finding, nothing slower |
