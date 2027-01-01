# Session log

Newest first. Keep each entry short: what changed, what was verified, what's next.

## 2027-01-01 (Battra Arrives, and the last dead UniVersus links)

- **Answered:** Battra Arrives (GDZ01-159) is a rare foundation from the Godzilla set: after a rival plays an ability on a foundation, it cancels that ability and seals the foundation. It is banned in Standard and Hero Too (Boss Stage's ban list, and the legality PDF updated August 14, 2026).
- **Changed:** `claude/uvs-research.md` has the official ban facts and points to bossstage.com. `tools/extract-uvs-symbols.ps1` downloads How to Play from Boss Stage (owner said yes). No version bump: notes and a private tool, nothing in the app.
- **Verified:** the 26 symbols cut from the new guide look the same as those from our copy; the largest color difference is 2 steps out of 255. The script's own download was run into a scratch folder and gave the same 26. The symbols in use were not touched (they match our copy of the guide).
- **Not found:** an official source for the ban's start date (2026-08-10 comes from search summaries).

## 2027-01-01 (official rules links moved)

- **Changed:** the Rules Reference and How to Play links in `claude/uvs-template.md` now point to bossstage.com. UVS Games handed UniVersus to Boss Stage, Inc. in November 2026, and the old links give a 404. Newer versions appear at `https://bossstage.com/play/rules`. Docs only, no version bump.
- **Verified:** both new links download. The Rules Reference (v1.2.12) is the same file, byte for byte, as `study/docs/RulesRef.pdf`, so no second copy was saved.
- **Found, not changed:** `tools/extract-uvs-symbols.ps1` (line 21) still downloads How to Play from the dead address, and `claude/uvs-research.md` still sends you to uvsgames.com for rules and ban lists (now `https://bossstage.com/play/formats-and-ban-lists`). The new How to Play file differs in size from our copy, so test the symbol cutting before swapping that link.

## 2026-12-30 (Birb Cube cards from the cloud, reviewed on the PC)

- **Cards:** seven Magic and one UVS in `cards/`. Changed: Verdewing 2G to 1GU (a growing flyer is not green), Magic Birb Cube's ability 3 to 4 mana, UVS Birb Cube also draws a card with an Ally in the card pool, Chaos instead of Life, trait Habitat (made up).
- **Verified:** all eight redrawn on the PC and looked at one by one; the checker had no warnings. Not playtested. No code changed, so no version bump.
- **Found:** Magic cards drawn on Linux have cramped, oversized rules text; the PC draws the same set cleanly. Cause not looked for (board, "/card away from the PC").
- **Next:** playtest; sharper bird art and a set symbol before printing.

## 2026-12-24 (0.3.3: Sagas with the right chapters)

- **Fixed:** `/card` Sagas with one, two or four chapters get the right boxes, numerals and "Sacrifice after" numeral by themselves (`Add-SagaStyling` in `tools/card.ps1`; why there: `ROADMAP.md`, decisions). With `snap chapter to box` in the card file, the numeral also counts chapters that share a box. The guide's Saga row says so.
- **Two chapters:** the same cause gave an empty box III and "after III". They do need `snap chapter to box: 1,2,0,`: the 0 hides the III, which the template otherwise draws in the second box.
- **Verified:** `card-test.ps1` OK (29 tests, 7 new). Run on the old `card.ps1`, the two-chapter, four-chapter and kept-styling checks fail (the shared-box check was added later and only run on the new code). `check.ps1` passed with all 21 renders identical. PNGs of one, two, three, four and shared chapters read line by line; three chapters is byte for byte the same as before.
- **Watch out:** do not run `card-test.ps1` while `check.ps1` builds: they share `build/`, and one test group failed that way (passed alone).
- **Not checked:** Linux. `card.sh` runs a copy of the same `card.ps1` and both `adapt.py` edits still fit, but it was not run; an existing cloud copy needs `setup.sh` again.
- **Left as is:** a card file with five or more chapter texts still loses the extra ones without a warning (the frame has four boxes). Sagas typed in the editor still need the Style tab.

## 2026-12-24 (Dotburg mini set: a test of /card)

- **Made:** nine Magic cards and a Citizen token about the town of Dotburg, in their own set (`<Documents>\Setsmith Cards\Dotburg\Dotburg test.mse-set`, PNGs and `Contact sheet.png` next to it). No art, placeholder set symbol. No code changed, so no version bump.
- **Verified:** every PNG and the contact sheet looked at; the checker had no warnings. Not playtested.
- **Found:** four-chapter Sagas lose chapter IV without a warning, a new `-Set` file is titled "Claude Magic", and collector numbers go stale as cards are added. About 4 seconds a card. All on the board under Ideas ("/card on a whole set").
- **Next:** the owner judges the cards and decides whether the `/card` ideas get built.

## 2026-12-23 (0.3.2: command-line runs do not save settings)

- **Change:** the owner decided command-line runs save no settings (`MSE::OnExit` in `src/main.cpp`). `SETSMITH_TEST_SAVE` turns saving on for `settings-test.ps1` only.
- **Verified:** two new checks in `settings-test.ps1` fail on 0.3.1 and pass now (10 of 10); `check.ps1` passed with all 21 renders identical; `card-test.ps1` 22 of 22; closing the home screen and the editor still saves (tried by script).
- **Next:** a new session drafts a mini set of Dotburg cards as a test of `/card` (`study/dotburg-set/brief.md`). Rerun `tools/linux/setup.sh` in the cloud once; neither settings fix was tried on Linux.

## 2026-12-23 (0.3.1: settings file fix)

- **Cause:** `Settings::write()` emptied `setsmith.config` and then wrote it line by line, at every exit. Another Setsmith could read the half-written file and save the short version. Reproduced with overlapping runs: 74,065 characters became 413 for good. That this is what hit the owner's file fits, but is not proven.
- **Fix:** write to `setsmith.config.<process id>.tmp`, then swap it in one step, waiting up to 2 seconds if another program holds the file; on failure the old file stays. A file that cannot be read at start is never overwritten with defaults.
- **Tests:** new `tools/settings-test.ps1`, part of `check.ps1`. `SETSMITH_USER_DIR` points Setsmith at another settings folder; `check.ps1` and `card-test.ps1` use it.
- **Verified:** the settings test fails on the old code and passes on the new (8 of 8, several runs); `check.ps1` passed with all 21 renders identical; `card-test.ps1` 22 of 22; the real settings file did not change. The Linux branch of the swap was not compiled or run.
- **For the owner:** with two Setsmiths open, the last one to close still wins, so the other's settings changes are lost.

## 2026-12-23 (0.3.0: Old PC look)

- **New look:** the owner picked "Old PC" from four mockups (`study/ui-redesign/mockups/`). Home screen, editor, list, icons, About and dialogs redone; new `window_box.*`.
- **Speed, old against new build, taking turns:** home 0.22 to 0.15 s (worst 0.29 to 0.23), editor 2.21 to 1.85 s (worst 2.66 to 2.33), one typed letter 66 to 67 ms (worst 71 and 71). A bigger card was tried and dropped because typing took 140 ms.
- **Fixed:** the app goes full screen before its window is first shown, so wx restored it as hidden on leaving, and Windows stopped painting it. `theme::show_fullscreen` shows it again. The old build had this too.
- **Verified:** `check.ps1` passed with every render identical; `card-test.ps1` 22 of 22; clicks on tabs, menus, rows and notes, windowed and small sizes, by script with screenshots. Not checked: high-DPI screens, and drag and drop.
- **Next:** the owner tries it.

## 2026-12-23 (0.2.0: better /card)

- **Speed:** `--export-images` takes `--card N`; `card.ps1` draws only the new card. A redo in a 16-card set went from 40 to 47 s to about 5 s (three runs each), and the PNG is byte-identical.
- **Skill:** short `SKILL.md`, one guide per game in `reference/`, design steps, `card-check.ps1` (warnings only), `card-find.ps1` (similar real cards, PC only). A redo keeps back art, cutout and artist credit; `/card` runs wait for each other.
- **Corrected:** `uvs-study.md` section 5 and `uvs-research.md` (Battra Arrives: the owner still has to check the official list).
- **Verified:** `card-test.ps1` 22 of 22 (the old script fails on back art, artist, apostrophes and cutout); `check.ps1` passed with all 21 renders identical, in a separate copy without the UI redesign's changes. Six practice cards remade in `Setsmith Cards\Practice` (round 2); side by side in `study/card-skill/rounds-1-and-2-*.png`. Not run on Linux: only `adapt.py` was tried.
- **Finding:** Setsmith adds most Magic reminder texts itself, but not for scry, menace and prowess; typing the others prints them twice. The checker warns.
- **Next:** the owner judges round 2. The settings file bug is approved and being fixed in its own session (`study/settings-file/brief.md`). The UI redesign session does the shared build and takes 0.3.0.

## 2026-12-23 (0.1.3 and 0.1.4: new icon and logo)

- **Icon:** three fanned cards (teal, coral, white with a gold diamond) as Windows 95-style pixel art; set files get a page with a folded corner and the same cards. The pixels are text in `tools/icon-pixels.txt`, turned into `.ico` files by `tools/make-icon.ps1`. The owner turned down four Gemini pictures as "too AI". The logo (`resource/about.png`, home screen and About) is the icon plus the name in unsmoothed Tahoma Bold, written by the same script (0.1.4). The editor's header band still draws the old gold diamond in code (`header_bar.cpp`).
- **Verified:** `check.ps1` passed for both versions, all renders identical; the home screen and About window were photographed; installed with `build-app.ps1`.
- **Card design research:** rules, wording and balance of UVS and Magic cards, for a better `/card`. The report and notes are on the PC, outside the repo. Six round 1 practice cards were made in `Setsmith Cards\Practice`. Known mistakes in `uvs-study.md` section 5 and `uvs-research.md` (Battra Arrives) are not corrected yet; they are part of the plan below.
- **Next:** two separate sessions. The UI redesign (`study/ui-redesign/brief.md`, already open, includes the header diamond), and the eight approved `/card` improvements, speed fix first (`study/card-skill/plan.md`, board card "Better /card").

## 2026-12-22 (0.1.2: cloud card setup, 1500 px, hyphens; on the PC)

- **Cloud setup:** `tools/linux/setup.sh` now prepares `/opt/setsmith` (copy of the repo by content, so only changed files recompile) and prints seconds per step; `card.sh` runs it if needed and saves to `cards/`, to be committed. How to save the setup in the environment: `tools/linux/README.md`.
- **0.1.2:** `hyphenate` text setting, used by the UVS name; Magic cards at 1500 px.
- **Verified on Windows:** `check.ps1`, all 20 older renders identical, new `hyphen-test`. The Linux scripts had only a syntax check and a run of `adapt.py`: not yet run on Linux.
- **Next:** first cloud session: run setup twice and note the times, make one card and push it. Not done, owner left them out for now: a `-Cutout` option, a Linux render test. Still open: default set symbol.

## 2026-12-22 (UVS Bonzu cards, second cloud session)

- **Cards:** Bonzu Pippinpaddleopsicopolis III as a UVS Character, three arts in one set (portrait; pointing, raw; pointing, 3D breakout with a `cutout` layer). The set and PNGs were sent to the owner in chat, not committed. No code changed. Not a conversion: the Magic card's rules text was not saved anywhere this session could read.
- **Verified:** `tools/linux/setup.sh` and `card.sh` worked from a fresh clone (1 min 54 s, then about 2 s a card); all three renders looked at.
- **Findings:** names wrap only at spaces, so a word past about 15 letters splits anywhere (worked around with "Pippinpaddle- opsicopolis"). `card.ps1` has no option for `cutout`; it was added to the set file by hand and rendered with `--export-images`. A redo with `card.ps1` drops the `cutout` line. The study scans are not in the repo, so a cloud session cannot compare with real cards.
- **Next:** owner adds the cards to the PC's `Claude UVS` set; the ideas are on the board card "/card away from the PC".

## 2026-12-22 (cards on Linux, from a cloud session)

- **`tools/linux/`**: `setup.sh` builds Setsmith and the template data on Linux from a fresh clone in about 2 minutes; `card.sh` runs `card.ps1`. Nothing in `src/` or the Windows scripts changed. The pack is pinned to its June 2025 commit: the July 2026 and later versions no longer match the patches in `make-slim-data.ps1`.
- **Verified:** fresh clone to finished Magic card (Bonzu Pippinpaddleopsicopolis III) and UVS card. Not run: `check.ps1` (Windows only), so the Linux renders are not compared with the reference hashes.
- **Finding:** `card.ps1` exports Magic cards at zoom 2 (750 px), which breaks up thin ink lines in detailed art. Zoom 4 (1500 px) keeps them. The art inside the set is not affected.
- **Open, owner decides:** export Magic cards at zoom 4 by default (PNGs about three times bigger). Not changed yet.
- **Next:** settle the web-only (library) version with the owner on the PC (board card "/card away from the PC"); a Linux render test.

## 2026-12-07 to 08 (0.1.1, Build bat, first checkup)

- **0.1.1 (5cf82856):** on UVS non-Characters the card type was the text box, under the name and rules text, so a new card's type could not be changed. The type is now the printed footer type on every card; the box is the non-editable `type box` field. Renders byte-identical; GUI click opens the type menu.
- **CHANGELOG.md** back-filled from this log (0.1.0, Earlier versions).
- **`Build Setsmith.bat`** (`tools/build-app.ps1`): template data, Release build, copy to `..\Setsmith App`, Desktop and Start menu shortcuts. Ran it; the shortcut starts 0.1.1. Dusty's Imaginarium cannot read a C++ build from the bat, so its overrides got `"exe": "Setsmith App/setsmith.exe"`; its scan now plays the installed copy.
- **First checkup** (`claude/checkup.md`, new `tools/bench.ps1`): 58 warnings to 54 (four unused variables), check.ps1 ALL CHECKS PASSED. Top finding: 17 of the 35 DLLs copied are unused (15 MB).
- **Gotcha:** `sed -i` rewrote CRLF line endings of whole files; use Edit for source.
- **Next:** owner picks from the checkup list; hand-test loading art on a full-art Character; Phase 3 zip for other PCs.

## 2026-12-05 (own version)

- Setsmith has its own version, 0.1.0 (`SETSMITH_VERSION` in `CMakeLists.txt`, `setsmith_version` in `util/version.*`), shown in the About box ("Version 0.1.0") and by `--version` ("Setsmith 0.1.0", then "Based on Magic Set Editor 2.5.6"). MSE's 2.5.6 stays the `project()` version because set files carry it. Asked for from Dusty's Imaginarium, whose scan now reads it.
- Verified: `tools\check.ps1` ALL CHECKS PASSED twice (no render changes); `setsmith.com --version` prints the two lines. The About box itself was not looked at.

## 2026-11-29 (task board)

- Jello board (a .NET server) replaced by the read-only board page from the shared kit `../claude/kit/board/`: `Board.bat` rebuilds `claude/board.html` (git-ignored) and opens it. `tools/JelloBoard` and `Jello Board.bat` deleted. Cards unchanged.
- Verified: the page builds (11 cards). Not committed.

## 2026-11-22 (editor restyle, speed and dead-code pass)

- **Editor restyle (f1039e15):** editor and dashboard open full screen by default (F11, header buttons or double-clicking the header for a window; `set_window_fullscreen`). Header band (`gui/set/header_bar.*`) replaces the native toolbar, tab bar and status bar; menu button in full screen. Line icons drawn in code (`gui/icons.*`), blue-black palette, gold list selection. Added `resource/setsmith.manifest`: without it there were no visual styles, so the dark themes never applied.
- **Speed (d168a837):** directory-package files were read one byte per system call (unbuffered `wxFileInputStream` in `Package::openIn`). Now buffered, and whole-file script includes read in 64 KB blocks: set open and CLI export about 1.3 s faster. Not changed: PNG level 3 (14% faster save, 6% bigger files).
- **Dead code (d168a837):** keyword list, tree list, symbol editor actions, image-to-symbol import, 73 images, 95 window ids removed; undo/redo tooltips set only on change.
- **White flash (c956f6fc):** windows are themed and full screen before the first show; editor frame erases dark; editor opens on the dashboard's monitor. Owner to confirm.
- Verified: check.ps1 passes after each step, renders byte-identical.
- Next: editor polish (search-box border, column header text, list and notes borders, notes panel), then the MTGA collection-style card grid.

## 2026-11-22 (MTGA-style dashboard)

- **Dashboard:** the welcome window is rebuilt as an MTGA-style home screen (set tiles with art, New set tile, game filters, Folders and Open buttons, gold Continue button, hover lift and glow, picture fade-in, smooth scroll). New `src/gui/set_library.*` reads sets cheaply. New settings key `watched_folder`, new set key `tile card` (written only when picked).
- **Dark title bars** for every window (DWM attribute 20, falling back to 19).
- **CLI no longer touches recent sets** (`settings.remember_recent_sets`); the two mtg-reskin work folders were removed from the owner's recent list, and `mtg-reskin\build` was added as a watched folder.
- Verified: check.ps1 passes (no render changes), dashboard screenshotted with hover on a tile and on Continue.
- Next: Stage 5, the editor restyle to match.

## 2026-11-22 (printed text size, margins and P/T shape, for mtg-reskin)

- **Text:** M15 and M15 Altered rules text largest size 15.45 (was 14), measured line heights, padding left 4, holo-stamp margin 2 (was 12). Name and type fonts `scale down to: 6`. Picard renders within 1 px of the scan.
- **Station:** badge and row sizes re-measured; station cards drop the P/T text mask; P/T box redrawn (straight edges, curved rounded ends), numerals centred.
- **Verified:** `check.ps1` passes; slim-test and frames-test hashes regenerated on purpose (8 cards). Committed e7dad5e2, pushed.
- **Next:** a full-width last flavor line can touch the holo-stamp arch; the mask only trims line ends.

## 2026-11-21 (alias line, station rows, for mtg-reskin)

- **Alias line:** a filled-in `alias` prints the real Oracle name small under the title, on every Magic frame (patch in `make-slim-data.ps1`). Frames with their own alias box (Altered, adventure, DFC, planeswalker, tokens) have it replaced: the engine keeps the first box with a name.
- **Station rows:** new `templates/setsmith-station.mse-include` (fields, layout script, bands, badges; PNGs from `tools/make-station-assets.ps1`), hooked into M15 and M15 Altered. Up to two rows; the text box shortens to fit; row font follows the card's total text. `/card` skill documents `alias` and the station fields.
- **Render test:** `frames-test.mse-set` gained Rustbucket Skiff (two rows, alias) and Gilded Orrery (gold, one row, no P/T). Ashwood Pilgrim's hash regenerated on purpose: only its collector line changed (the set has two more cards).
- **Verified:** `check.ps1` passes; every existing render unchanged before the new cards were added. Real Star Trek cards rendered and looked at: Oberth-Class Starship, D-7 Battle Cruiser (two rows), Borg Cube (gold), Deep Space 9 (no P/T), a saga and a token with aliases. One render takes about 2.7 s through the CLI, mostly startup.
- **Next:** the mtg-reskin viewer renders through `card.ps1` or the CLI. Very wordy station cards squeeze the main text; tune `station_size` if real cards look off.

## 2026-11-12 (/card skill, more Magic frames, Character art fix)

- **/card skill:** `.claude/skills/card/SKILL.md` + `tools/card.ps1`. Claude designs a Magic or UVS card from an idea (fields the user gives are kept), adds or replaces it by name in `Documents\Setsmith Cards\Claude Magic.mse-set` / `Claude UVS.mse-set` (with `.bak`), and renders a PNG next to it. Optional art is center-cropped to the art box; `-Art2` for a DFC back.
- **Engine:** `--export-images ... --zoom N` (Magic exports at 750 px); saved settings untouched.
- **UVS:** empty art exports as a dark backdrop (`art-blank.png`), not the checkerboard. Character art could not be loaded: the card type field covered the whole card above the art. Shading is now the non-editable `character shade` field; on Characters the card type is clicked in the footer.
- **Magic frames added:** saga, DFC, adventure, borderless art (`m15-altered` frame option; the pack has no true extended art), etched foil. New render test `tools/frames-test.mse-set`. `make-slim-data.ps1` now reads dependencies from the right descriptor file.
- **Verified:** `check.ps1` passes (slim-test and uvs-test unchanged); each new frame looked at with art.
- **Next:** click-test loading art on a UVS Character in the GUI. Cloud `/card` was discussed and put on hold (board idea).

## 2026-11-08 (UniVersus: all main types, Bonus Stage set)

- **Types:** Action, Asset, Backup (stamina heart), Attack (speed circle + damage burst), Character (art to the footer, shaded; name/traits/text anchored above the footer using a length estimate; hand size + health). One shared layout; positions are per-type scripts.
- **Also:** watermark option, inline resource symbols (`{good}`), symbol slots 5-6, numbers typed with their own total, reminder text only at a paragraph start, keyword line in caps.
- **Gotchas:** `set_alpha` takes `input`, not `image` (a named `image:` is ignored and the field value is loaded as a file). GDI+ gradient fills draw a 1 px line at the brush's start point.
- **Bonus Stage:** 34 cards rebuilt from the user's fan sheet (`bonusstageuvs.png`), art cropped from it; set and 34 print PNGs (819 x 1114) in `D:\My Documents\rpret\GitHub\bonus-stage\`. Old baked-in names still show slightly at the left of some non-character names; clean art would fix it.
- **Verified:** `check.ps1` passes; UVS test set now has a Character, Backup and Attack (hashes regenerated; the old Plain and Bleed cards are unchanged).
- **Full-art Characters:** art to the card edge and bleed; Set info `character theme` (standard fade, or Bonus Stage: salmon name slab + angular ink panel). Bonus Stage set rebuilt with it: Rya and Julie from the user's clean art, the others zoomed from the clean top of the sheet (zoom picked per card so the art reaches the panel). Prints re-exported. Test Character hash updated on purpose; `check.ps1` passes.
- **Characters, second pass (after the user's official refs):** dropped the black ink panel. The text now has an outline and a drop shadow on the art (a light scrim), with a torn salmon brush behind Bonus Stage names, and no watermark on Characters. For Bonus Stage, the sheet art fades into a salmon halftone background, baked in by the set builder. The builder also paints out the sheet's baked-in difficulty numbers, shields and names, which had shown doubled under the new ones. The B logo's ragged edge was smoothed. `check.ps1` passes (only the test Character changed).
- **Cutouts (third pass):** new optional, non-editable `cutout` image field on cards, drawn above the Character shading so the body stays bright. **Engine:** non-editable image fields no longer draw the checkerboard placeholder when empty (`src/render/value/image.cpp`); Magic renders unchanged. Bonus Stage (outside the repo):
  - Cutouts of the user's HD stills (`bonus-stage\refs`) in `bonus-stage\cutouts`, made with BiRefNet plus an outline-based flood fill. The ML mask alone loses white shirts on white walls.
  - LaMa inpainting replaces the smooth fill for the old numbers and names.
  - Alternate old-style Craig, a "SO?!" Foundation, and a FCC-notice joke card (`print\000 FCC NOTICE.png`).
- **Gotcha:** `check.ps1` does not refresh `build\data`. Run `make-slim-data.ps1` after template changes, or the checks test stale templates.
- **Next:** Token, Arena, holo masks, clean art from the user.

## 2026-11-08 (UniVersus footer symbols)

- **Symbols:** the 13 official resource symbols, cut from the How to Play guide's vector page at 1200 dpi (`tools/extract-uvs-symbols.ps1`). Air and Water attuned come from the guide; the other 11 attuned are built from the circle art.
- **Footer:** ring, divider bar and symbol positions re-measured on FT01 2x scans.
- **Fix:** choosing a symbol no longer shows "File not found: sym-*.png".
- **Verified:** `check.ps1` passes. The UVS test set now has symbols, and its reference hashes were regenerated on purpose. Footer checked side by side with FT01-032.
- **IP logo:** the Set info logo is drawn in the footer ring (`set_mask` with a ring-shaped mask; no engine change). The test set has a neutral diamond logo; an empty logo renders black with no errors. Made a Bonus Stage logo (the "B" from its wordmark, white) outside the repo.
- **Crash fix:** loading an image into the Set info ip logo crashed (the field had no size, and the crop dialog divides by it). The UVS style now gives it a 256 x 256 `set info style`, and `src/gui/value/image.cpp` falls back to the image's own size for any sizeless image field. Not yet clicked through in the GUI.
- **Next:** Action / Asset / Backup.

## 2026-11-08 (UniVersus template, Foundation)

- **Spec:** `claude/uvs-template.md`, from the uvsrefs.txt cards, official PNGs and the How to Play PDF.
- **Engine:**
  - Text outlines (`stroke`/`stroke2` font options).
  - Masked + centered text now wraps around the mask correctly.
  - M15 renders are byte-identical.
- **Template:** a UVS game package, a shared 2026 layout, bleed and exact stylesheets, a label symbol font, and generated frame art. The Foundation frame is done.
- **Fonts:** the How to Play PDF only contains its layout fonts. Using closest free matches: Barlow Condensed (rules), Figtree (name, numbers, footer).
- **Verified:**
  - `check.ps1` passes, now including `uvs-test` (3 cards).
  - The GUI opens the UVS set with no errors.
  - Side-by-side checks against TK802-140 and FT01-032.
- **Next:**
  - Footer resource symbols at print resolution: harvest from 2x scans, or trace.
  - IP logo from the set field.
  - Then Action / Asset / Backup.

## 2026-11-08

- **Phase 2 removals:** removed the Keywords, Statistics and Random Pack tabs, the package manager, the update checker, HTML export, the profiler and the symbol editor. Replaced the Console with popups.
- **Set symbol upload (`0d366599`):**
  - Added an upload dialog with a four-rarity preview and best-practice tips.
  - PNG symbols render on cards through the normal rarity filters.
- **Verified:**
  - `check.ps1` passes.
  - Rendered cards show the image symbol in all rarities.
  - The dialog preview works.
- **Not yet verified:** the final "Use this symbol" click, because the desktop was locked.
- **Framework:** copied from birb-box: CLAUDE.md, `claude/` docs and the Jello Board.
- **Rename to Setsmith:**
  - Exe, titles, About box, logo and settings folder are renamed. `check.ps1` passes.
  - Rendering is unchanged and the version still reports 2.5.6.
  - New gold diamond app icon. Verified in the title bar and in Explorer's exe icon.
- **Next:**
  - Hand-check the upload.
  - Phase 3: packaging.

## 2026-11-09

- **UVS print sizes:** new `2026 (MPC)` stylesheet, 822 x 1122 px at 300 dpi (MakePlayingCards poker template), next to `2026 (bleed)` and `2026 (exact)`. `bleed` is split into `bleed_x` and `bleed_y` in the shared layout. The bonus-stage cards also render correctly with it.
- **New look, stage 1 (dark theme):** `src/gui/theme.*` holds the palette (charcoal, logo gold) and `apply()`; every `wxSystemSettings::GetColour` call goes through `theme::colour`. Figtree (from `resource/fonts`) is the UI font. Windows dark scrollbars and list headers are asked for with `SetWindowTheme`. Title bar and menu bar stay native.
- **Divorced from MSE2 (credit kept):** README, bundled README, About window, locale and CLI strings now say Setsmith and credit Magic Set Editor 2 and its authors. The inherited changelog is `UPSTREAM-CHANGES.md`. Kept on purpose, because templates and old sets use them: `.mse-*` extensions, package names, the `magicseteditor.exe` dependency name, `installer group` and `apprentice_code` keys. The settings file is now `setsmith.config`, so settings reset once.
- **New icons:** `tools/make-icon.ps1` now draws `app.ico` (card with a gold diamond) and `set.ico` (stacked cards). Exe icon verified after touching `win32_res.rc`.
- **Features stripped (approved audit):** update checker and installer (with the installed-package database in `package_manager.*`), statistics graph control, version control support (old sets' `version_control` key is read and ignored), Magic Workstation / Apprentice / MTG Editor / MSE1 / HTML formats, the Directories preferences page, the Help menu's Index and Website items, 12 non-English locales and the language picker, macOS and Visual Studio files, `package.ps1`, `test/`, and the symbol and installer file icons. Printing and the spell checker stay.
- **Masterpiece removed from the Magic data:** no rarity choice, set code, set symbol or style option. Done as patches in `tools/make-slim-data.ps1` because the pack is not in this repo (each patch must match exactly, or the script stops).
- **Verified:** `check.ps1` passes after each stage, Magic and UVS renders are byte-identical, the real bonus-stage set (with old keys) loads with zero messages, About window and main window checked in screenshots.
- **Next:** stage 2 of the new look (Cards tab layout, row color stripes, backdrop), then icons for the toolbar, then the Welcome window.

## 2026-11-12

- **Text clear of the P/T box (permanent fix):** the text engine checks the mask over each line's full height, and M15 and etched foil get a P/T corner mask when the card has a P/T. Planeswalker and UVS wrapping improved too (two reference hashes regenerated). Verified with check.ps1 and a long-flavor Jensen render.
- **P/T fix on every frame:** borderless, adventure and DFC (both faces, plus the hovering back-face P/T) now use one card-sized mask cropped per text box. Engine: mask scripts run after the box size is final, and masks no longer lose 1 px on the right. All checks pass with no reference changes.
- **UVS Jensen card:** made as a Character in Claude UVS.mse-set.
