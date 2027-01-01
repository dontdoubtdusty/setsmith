# File map
<!-- file-map.js ran 2027-01-01T13:47:01Z -->

The places where Setsmith differs from upstream. Use `git diff upstream/master..main --stat` for the full list.

## Tools (fork only)

| File | Purpose |
|---|---|
| `tools/check.ps1` | Build, render test, settings test and GUI smoke test |
| `tools/settings-test.ps1` | Tests that the settings file stays whole when several Setsmiths close at once, and that command-line runs leave it alone (about 20 s, part of `check.ps1`); ends in `SETTINGS OK` |
| `tools/make-slim-data.ps1` | Copies M15, planeswalker, token and blend packages into `build/data` |
| `tools/make-station-assets.ps1` | Draws the station badge and band PNGs into `templates/setsmith-station.mse-include` |
| `tools/make-m15-hd.ps1` | Builds the 744 x 1039 M15 frames, crowns, P/T boxes and blend masks from the pack's layer kit (run by `make-slim-data.ps1`) |
| `tools/slim-test.mse-set`, `slim-test.reference.txt` | Seven test cards and their render hashes |
| `tools/frames-test.mse-set`, `frames-test.reference.txt` | Saga, DFC, adventure, borderless and etched foil test cards and their render hashes |
| `Board.bat`, `claude/board.md` | Task board, one Markdown file (format `../claude/kit/board/README.md`); the bat opens it. |
| `tools/make-icon.ps1`, `tools/icon-pixels.txt` | Writes the app and set file icons and the logo (`resource/about.png`) from pixel art kept as text (one letter per pixel) |
| `tools/uvs-test.mse-set`, `uvs-test.reference.txt` | UniVersus test cards (generated art) and their render hashes |
| `tools/make-uvs-assets.ps1` | Draws the UVS frame PNGs except the stat digits (boxes, shields, labels, icons, Character theme panels) into `templates/` |
| `tools/extract-uvs-symbols.ps1` | Cuts the 13 resource symbols (circle + attuned) from the How to Play PDF into `sym-*.png` |
| `tools/install-uvs-fonts.ps1` | Installs `templates/fonts` for the current Windows user (no admin) |
| `tools/uvs-study/make_digits.py` | Builds `num-d/c/rim-*.png` from the official FT01 digits (run from the repo root; needs `study/`) |
| `tools/uvs-study/` | UVS study scripts (MSYS2 Python + Pillow/numpy, run from the repo root): card text scrape, per-set median frames, official badge cuts, statistics. Output goes to git-ignored `study/`; findings in `claude/uvs-study.md` |
| `claude/uvs-research.md` | UVS rules engine, gameplay, publisher design thinking, current state of the game (2026-12), and notes for a future UVS client of our own |
| `cards/` | Cards made in cloud sessions (sets and PNGs, public) |
| `tools/linux/` | Card making on Linux for cloud sessions: `README.md` (saving the setup), `setup.sh` (packages, build, pinned M15 pack, template data, in `/opt/setsmith`), `card.sh` (runs `card.ps1`), `adapt.py` (Linux edits to copies of the PowerShell tools), `rgba.py` (PNG fix), `compat.cmake` (Windows type names) |
| `tools/card.ps1`, `.claude/skills/card/SKILL.md` | `/card` skill: adds or replaces one card in `Documents\Setsmith Cards\Claude Magic/UVS.mse-set` and renders only its PNG (uses `setsmith.com --export-images --zoom --card N`) |
| `.claude/skills/card/reference/magic.md`, `uvs.md` | One guide per game for `/card`: fields, balance numbers, wording, templates. Our own wording only, no card data |
| `tools/card-check.ps1` | Warnings about stats, missing fields and old wording, printed by `card.ps1` before it draws. Never blocks |
| `tools/card-find.ps1` | Finds real cards like a planned one. Reads `study/`, so it works on this PC only |
| `tools/card-test.ps1` | Tests the three scripts above on throwaway sets (under a minute); ends in `CARD TOOLS OK` |

## UniVersus template (fork only, spec: `claude/uvs-template.md`)

| File | Purpose |
|---|---|
| `templates/uvs.mse-game/` | Card and set fields, rules-text filters (labels, `{C}`, reminder text) |
| `templates/uvs-2026-common.mse-include/` | Shared layout (`card-style`), scripts, generated PNGs |
| `templates/uvs-2026.mse-style/`, `uvs-2026-exact.mse-style/`, `uvs-2026-mpc.mse-style/` | Bleed (819 x 1114), exact (744 x 1039) and MPC (822 x 1122) stylesheets; headers only (size, `bleed_x`, `bleed_y`) |
| `templates/uvs-symbols.mse-symbol-font/` | Inline label boxes and the commit icon |
| `templates/setsmith-station.mse-include/` | Station rows for Magic frames: card fields (`game_fields`), layout scripts (`script`), field layout, bands and badges (`card_fields`), generated PNGs |
| `templates/fonts/` | Figtree and Barlow (OFL) |

## Engine additions for UVS

| File | Purpose |
|---|---|
| `src/data/font.*`, `src/util/rotation.cpp`, `src/gfx/resample_text.cpp` | Text outlines: `stroke color/width`, `stroke2 color/width` (alpha dilation) |
| `src/render/text/viewer.*` | Masked text that is centered or bottom aligned is fitted against the right mask rows; the mask is checked over each line's full height |
| `src/data/field.cpp` | `Style::update` runs the mask script last, so it can read the field's final position and size (`card_style.<field>.left/top/width/height`) |
| `src/gfx/mask_image.cpp` | A mask row's right edge is one past its last white pixel (upstream lost 1 px on every masked box) |

## Branding (Setsmith)

| File | Purpose |
|---|---|
| `resource/about.png`, `resource/icon/app.ico` | Logo (Welcome and About windows) and app icon |
| `data/en.mse-locale/locale` | Titles and menu text |
| `src/main.cpp` | App name: settings folder and CLI banner |
| `src/config.hpp.in` | Version from `PROJECT_VERSION_*` |

## Set symbol upload (replaces the symbol editor)

| File | Purpose |
|---|---|
| `src/gui/symbol_upload_window.*` | Upload dialog: rarity preview, best practices, warnings |
| `src/gui/value/symbol.*` | Set symbol field: Upload button and double click |
| `src/render/symbol/filter.*` | `render_image_symbol`: shape mask, distance border, rarity filter |
| `src/gfx/generated_image.cpp` | `SymbolToImage` renders `.png` symbols for templates |
| `src/render/value/symbol.cpp` | Set Info preview of image symbols |

## Messages (replaces the Console panel)

| File | Purpose |
|---|---|
| `src/gui/util.*` | `show_queued_messages(parent)`: deduplicated popup |
| `src/gui/set/window.cpp`, `src/gui/welcome_window.cpp` | Call it on idle |

## Removed

| Removed | Notes |
|---|---|
| Tabs | Keywords, Statistics, Random Pack, Console |
| Package manager and update checker | Also the networking code |
| HTML export | `export_set()` moved to `src/data/export_template.cpp` |
| Profiler | |
| Symbol editor | `src/gui/symbol/` |

## New look (Phase 4, fork only)

| File | Purpose |
|---|---|
| `src/gui/theme.*` | The old PC look: palette, bevels, windows, tabs and status bars drawn with plain `wxDC`, grey menu bar (UAH messages), `theme::colour` (replaces `wxSystemSettings::GetColour` everywhere), Tahoma, `show_fullscreen`, `apply()` that colors a window tree and gives its controls the classic look. `main.cpp` calls `theme::init()` at start (only registers Figtree) and `apply()` when a top level window is shown |
| `src/gui/welcome_window.*` | The home screen: a window of sets with game tabs, the Last opened window, the taskbar, Folders menu and picture picker, all drawn by the window itself |
| `src/gui/set_library.*` | Finds sets (watched folders + recent) and reads a tile's data from a set without loading the game |
| `src/gui/set/header_bar.*` | The top of the editor: title bar and menu row (full screen only), toolbar, tabs; and the status bar |
| `src/gui/control/themed_toolbar.*` | The header's toolbar: native toolbar with beveled hover and checked states (Windows custom draw) |
| `src/gui/icons.*` | 16 x 16 pixel icons drawn in code for toolbars, buttons and menus (`draw_icon`); `load_resource_tool_image` and `add_tool` use them first |
| `src/gui/control/window_box.*` | A small window inside the editor (title bar, frame, shadow) around one control: the card, the list, the notes |
| `src/gui/control/item_list.*` | Draws list rows and headers: stripes, color block, picture, mana symbols |
| `resource/setsmith.manifest` | Common Controls 6 and Windows 10 compatibility; without it there are no visual styles and the dark themes do nothing |

| `resource/fonts/` | Figtree (OFL), loaded at start because UniVersus cards use it |
| `tools/make-icon.ps1` | Writes `resource/icon/app.ico` (exe and window) and `set.ico` (set files) from `tools/icon-pixels.txt` |

## Removed on 2026-11-09 (git history has them)

Update checker and installer (`data/installer.*`, the installed-package database in `util/io/package_manager.*`), `gui/control/graph.*`, `util/vcs*`, export and import formats other than `.mse-set` and images (`data/format/mse1`, `mtg_editor`, `apprentice`, `mws`, `html`), the Directories preferences page, 12 non-English locales, `package.ps1`, `test/`, `CMakeSettings.json`, the macOS bundle files, and the symbol and installer file icons. `CHANGES.md` is now `UPSTREAM-CHANGES.md`.

## Magic data patches

`tools/make-slim-data.ps1` patches the copied M15 pack after copying (no Masterpiece rarity, set code, set symbol or style option) and adds a P/T corner mask to the text boxes of M15, etched foil, borderless (altered), adventure and DFC (both faces). Each box crops its piece of a card-sized mask, `tools/patches/pt-mask.png` (`pt-mask-hover.png` also blocks the DFC front's hovering back-face P/T). Each patch must match an exact number of times, or the script stops.
