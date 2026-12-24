# Setsmith board

## Doing

## Needs testing
- **Set symbol upload** [High, UI, Symbols]: Upload dialog with a rarity preview and best practices. Built and committed (0d366599). Still to check by hand: Use this symbol, undo, save/reopen, the notes for JPG and small images. See claude/qa-plan.md step 3.
- **Test: load art on a full-art UVS Character** [High, UVS]: Character shading moved to a non-editable field so the art box is clickable; card type is now the footer type text on every card (0.1.1; clicking it was checked in the GUI on 2026-12-07). Left: make a new card a Character from the footer and load art.

## Up next
- **Better /card** [High, Feature]: Open up in a new session after the "UVS and MTG card balance" session wraps up (owner, 2026-12-23; all eight approved). Plan: `study/card-skill/plan.md` (on the PC only).
  - [ ] Speed: draw only the new card, not the whole set (first)
  - [ ] Balance rules for UVS and Magic
  - [ ] Current wording templates
  - [ ] Card checker that only warns
  - [ ] Three ideas and a critique before drawing
  - [ ] Look up similar real cards
  - [ ] Keep art settings on a redo
  - [ ] Split the skill into a guide per game
- **Phase 3: portable package** [Packaging]: Done on this PC (2026-12-07): Build Setsmith.bat makes the Setsmith App folder next to the repo, with Desktop and Start menu shortcuts. Left: a zip for other PCs, with a note on the required card fonts (Beleren, MPlantin, Relay, UVS fonts). Test on a clean PATH.
- **Playtest with the crew** [Playtest]: Not playtested by the personas yet (2026-12-09). It's an editor, so the ones that fit: Lost Larry, Chaos Chick, Contrast Connie, Jimmy Reddit (`claude/kit/playtest/` at the root, "playtest as <persona>"); reports to `claude/playtests/`.

## Ideas
- **Remove the leftover symbol editor data** [Cleanup]: src/data/action/symbol*.cpp and part of the Symbol data model were only used by the editor. Keep what renders old .mse-symbol files.
- **Trim magic-modules** [Data]: Optional: drop the frame modules M15 never uses, to shrink the data further. Must keep the render test identical.
- **Merge upstream fixes** [Maintenance]: Occasionally merge haganbmj's master into slim. The Setsmith: comment markers help resolve conflicts.
- **/card away from the PC (cloud sessions)** [Feature]: Working since 2026-12-22: `tools/linux/setup.sh` and `card.sh` make Magic and UVS cards in a cloud session. Faster setup, storage in `cards/`, 1500 px and hyphens done 2026-12-22 (0.1.2). To test: the new setup in a real cloud session. Not picked yet: default set symbol, Linux render test, a `-Cutout` option for card.ps1 (today the line is added by hand and a redo drops it).
