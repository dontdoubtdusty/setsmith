---
name: card
description: Make a Magic or UniVersus (UVS) card with Setsmith from an idea or full card text, render it to PNG and add it to a running set. Use when the user types /card or asks to make, design, redo or tweak a Magic/MTG or UniVersus/UVS card.
argument-hint: "[magic|uvs] <idea or card text> [art: <image path>]"
---

# /card: make a card with Setsmith

The user's request: $ARGUMENTS

## 1. Read the request

- **Game.** `magic`/`mtg` or `uvs`/`universus` in the request decides it. Without one, infer it from the content (mana costs, creature types, power/toughness mean Magic; difficulty, check, block, speed, damage, foundations, attacks mean UVS). Ask only if it is truly unclear.
- **Then read the guide for that game, and only that one:** [reference/magic.md](reference/magic.md) or [reference/uvs.md](reference/uvs.md). It has the fields, the balance numbers and the current wording. Older real cards, and your own memory of them, use outdated wording.
- **Art.** If the request names an image file (`art: <path>` or just a path), pass it as `-Art` (a second image for a double-faced card's back goes in `-Art2`). Otherwise there is no art: the art box stays empty, and the user adds art later in Setsmith.
- **Alt arts.** Several versions of one card (same name, different art) each get `-Variant N` (1, 2, 3, ...): the run replaces the Nth card with that name or adds it, and the PNG is `<name> (N).png`. A redo of one alt art reuses its number.
- **Redo or tweak.** "make it cost 3", "redo" or "change the name" means the last card made in this conversation. Change what was asked, skip section 2 and write the whole card again. The script replaces a card with the same name and keeps its art, cutout and artist credit; new art drops the old cutout. If the name changes, the old card stays in the set and the new one has no art, so mention it.
- **Not supported yet:** UVS Token and Arena frames; Magic classes, battles, split, flip and leveler cards, true extended art, and any Magic frame not in the guide's frames table. Say so instead of faking it.

## 2. Design it

Fields the user spells out are used exactly as written, wording included. If the whole card is given, skip to section 3 and only report what the checker says. Don't ask about details you can decide.

1. **Brief.** One line: what the card is for, who it is, how strong and which rarity.
2. **Three ideas.** One line each, with really different mechanics, not three sizes of one. Pick the one that says the theme in its rules text with the fewest words. Show only the finished card, unless the user asked for options.
3. **Similar real cards.** Search by effect, type and cost, with two or three phrases of the planned text (`;` between them):
   ```
   powershell -NoProfile -ExecutionPolicy Bypass -File tools\card-find.ps1 -Game magic -Type creature -Cost 2 -Text "flying; enters, scry"
   ```
   Use the closest ones for the cost, the size and the wording, and to avoid making a real card again. `-Name "<name>"` tells whether a name is taken. Without card data (cloud sessions) it says so: go on with the guide. Never copy real card text into a committed file.
4. **Write it** with the guide's numbers and templates. Clean rules text, and a short flavor text for Magic when there is room.
5. **Critique, once, as someone who wants to break it.** Does each ability help the others? Which line would you cut? Go through the guide's "Cards that went wrong". Is it dull, or a worse copy of a card from step 3? Fix what you find, once. Don't loop.

## 3. Write the card file

Write a UTF-8 text file into the scratchpad directory (one file per card, e.g. `card-ember-scout.txt`). Format: one `key: value` per line, no `card:` line, no indent. A value with several lines goes on the following lines, each indented with exactly one tab:

```
name: Ember Scout
rule text:
	Haste
	When this creature enters, draw a card.
```

Leave out fields that don't apply. Never write an `image:` line; the script handles art.

## 4. Render

Run in PowerShell from the Setsmith repo root:

```
powershell -NoProfile -ExecutionPolicy Bypass -File tools\card.ps1 -Game <magic|uvs> -CardFile "<card file>" [-Art "<image path>"] [-Art2 "<back face image>"]
```

It adds the card to `<Documents>\Setsmith Cards\Claude Magic.mse-set` or `Claude UVS.mse-set` (made on first use, with the previous copy kept as `.bak`; `-Set` picks another set), and saves the PNG in the folder of the same name next to it. It prints:

- `check:` lines from the checker (`tools\card-check.ps1`, which also runs on its own). They are warnings: fix a slip, keep what the user asked for, and keep an odd number when the card has a good reason for it.
- `png:` and `set:` lines.
- `setsmith printed:` messages when a field value is probably wrong: fix the card file and run again.

If `build\setsmith.com` is missing or too old, run `tools\check.ps1` first.

**On Linux (a cloud session):** run `git pull` and `tools/linux/setup.sh` at the start (about 2 minutes, or seconds when the environment has it saved; `tools/linux/README.md`), then `tools/linux/card.sh` with the same options. The user's own sets are on their PC, so cards go into `cards/Cloud Magic.mse-set` or `cards/Cloud UVS.mse-set` unless `-Set` is given, with the PNGs in the folder of the same name. When the user is happy with a card, commit that set and PNG by name and push, so the PC gets them with a pull (owner, 2026-12-22). This repo is public: if art looks private (a photo of a person, for example), ask before pushing. Also show the user the PNG. A new set has no set symbol (it shows a placeholder box) until one is added to the set.

## 5. Check the image, then report

Read the PNG and look at it before answering. Fix and render again if text overflows or is cut off, the text shrank too much to read (shorten the rules text), a symbol shows up as plain letters, or a stat is missing. Don't show the user a broken card.

Then give the user, briefly:
- the card as text (name, cost or stats, type line, rules text), in a few lines;
- the PNG path and the set path as full paths;
- the choices made for them (stats, name, power level), so they can ask for a change, and any `check:` line left standing with the reason.

If the user has the set open in Setsmith, tell them to reopen it to see the new card, and that saving from Setsmith while it's open with the old contents would drop cards added here.
