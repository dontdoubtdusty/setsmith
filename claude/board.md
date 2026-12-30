# Setsmith board

## Doing

## Needs testing
- **Birb Cube cards** [Playtest]: Eight cards in `cards/` (seven Magic, one UVS), not playtested. Watch the UVS Birb Cube: a card every turn may be too much in a deck full of Allies (then make it cost 2 momentum). Before printing: sharper bird art and a real set symbol.
- **Set symbol upload** [High, UI, Symbols]: Upload dialog with a rarity preview and best practices. Built and committed (0d366599). Still to check by hand: Use this symbol, undo, save/reopen, the notes for JPG and small images. See claude/qa-plan.md step 3.
- **Test: load art on a full-art UVS Character** [High, UVS]: Character shading moved to a non-editable field so the art box is clickable; card type is now the footer type text on every card (0.1.1; clicking it was checked in the GUI on 2026-12-07). Left: make a new card a Character from the footer and load art.

## Up next
- **Phase 3: portable package** [Packaging]: Done on this PC (2026-12-07): Build Setsmith.bat makes the Setsmith App folder next to the repo, with Desktop and Start menu shortcuts. Left: a zip for other PCs, with a note on the required card fonts (Beleren, MPlantin, Relay, UVS fonts). Test on a clean PATH.
- **Playtest with the crew** [Playtest]: Not playtested by the personas yet (2026-12-09). It's an editor, so the ones that fit: Lost Larry, Chaos Chick, Contrast Connie, Jimmy Reddit (`claude/kit/playtest/` at the root, "playtest as <persona>"); reports to `claude/playtests/`.

## Ideas
- **/card on a whole set** [Feature]: From the Dotburg test (2026-12-23), not approved yet. (1) A new `-Set` file is always titled "Claude Magic" with code CLD: take the title from the file name. (2) Collector numbers go stale as cards are added: a way to draw the whole set again at the end. (3) A contact sheet and several card files in one run.
- **Remove the leftover symbol editor data** [Cleanup]: src/data/action/symbol*.cpp and part of the Symbol data model were only used by the editor. Keep what renders old .mse-symbol files.
- **Trim magic-modules** [Data]: Optional: drop the frame modules M15 never uses, to shrink the data further. Must keep the render test identical.
- **Merge upstream fixes** [Maintenance]: Occasionally merge haganbmj's master into slim. The Setsmith: comment markers help resolve conflicts.
- **/card away from the PC (cloud sessions)** [Feature]: Working since 2026-12-22: `tools/linux/setup.sh` and `card.sh` make Magic and UVS cards in a cloud session. Faster setup, storage in `cards/`, 1500 px and hyphens done 2026-12-22 (0.1.2). Used in a real cloud session 2026-12-30 (eight Birb Cube cards). **Bug:** Magic cards drawn on Linux have oversized rules text with lines so tight that letters touch, and another placeholder set symbol; the same set drawn on the PC is clean, so redraw cloud cards on the PC until it is fixed. Possibly tied to the kerning change in `setup.sh` (7de00673), not checked. Not picked yet: default set symbol, Linux render test, a `-Cutout` option for card.ps1 (today the line is added by hand; a redo keeps it since 0.2.0). Rerun `setup.sh` once so the cloud copy gets 0.2.0 and the Saga fix (0.3.3).
