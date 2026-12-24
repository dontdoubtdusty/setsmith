# Magic: fields, balance and wording

Contents: Fields, Default power, Creature budget, Spell prices, Color pie, Rarity, Cards that went wrong, Wording, Templates.
Numbers are counts of real cards from 2018 to 2026. They show what gets printed, not what wins.

## Fields (game `magic`, default frame M15)

| Field | Values and notes |
|---|---|
| `name` | |
| `casting cost` | Mana letters: `2UR`, `X1G`, `WUBRG`. Hybrid `W/U`, Phyrexian `H/R`, colorless `C`. |
| `super type` | `Legendary Creature`, `Instant`, `Artifact`, `Basic Land`, ... |
| `sub type` | `Human Wizard`, `Equipment`, ... (empty for none) |
| `rarity` | `common`, `uncommon`, `rare`, `mythic rare` |
| `rule text` | Plain text. Mana and tap symbols are plain letters, never braces: `T: Add B or R.`, `2R: This gets +1/+0.` Keywords and the card's own name are plain words. |
| `flavor text` | Wrap in `<i-flavor>...</i-flavor>`. |
| `power`, `toughness` | Creatures only. |
| `illustrator` | Artist credit when the user gives one. |
| `stylesheet` | Only for other frames, see below. |
| `alias` | The real (Oracle) name of a reskinned card, printed small under the title on every frame. Only when the user reskins a real card or asks for it. |
| `station 1 threshold`, `station 1 text` | Station cards (Spacecraft): the first threshold row, e.g. `6+` and `Flying`. Put only the `Station (...)` line in `rule text`, never the threshold rows themselves (Oracle text writes them as `6+`, a bar, then the abilities). A second row uses `station 2 threshold` and `station 2 text`. Works on plain M15 and gold (M15 Altered) cards. |

Frames (set with a `stylesheet:` line; leave it out for plain M15):

| Frame | `stylesheet` | Notes |
|---|---|---|
| Planeswalker | `m15-mainframe-planeswalker` | See below. |
| Token | `m15-mainframe-tokens` | See below. |
| Saga | `m15-saga` | `super type: Enchantment`, `sub type: Saga`. Chapters go in `level 1 text`, `level 2 text`, `level 3 text` (one to four of them); the boxes, the numerals and "Sacrifice after" in the reminder text follow the number of chapters by themselves. Chapters that share a box: write each text once and add `has styling: true`, `styling data:`, `	chapter textboxes: two` (the number of boxes) and `	snap chapter to box: 1,1,2,` (the box of chapter I, II, III). No `rule text`. Art is a tall column on the right. |
| Double-faced (transform, modal) | `m15-mainframe-dfc` | Front uses the normal fields. Back face: `name 2`, `casting cost 2` (modal backs only), `super type 2`, `sub type 2`, `rule text 2`, `flavor text 2`, `power 2`, `toughness 2`. A back with no cost needs its color twice: `indicator 2: green` (the dot) and `card color 2: green` (the frame). Renders both faces side by side in one 3008 px wide PNG. Back art: `-Art2`. |
| Adventure | `m15-adventure` | Main card uses the normal fields. The adventure (left page): `name 2`, `casting cost 2`, `super type 2: Sorcery` or `Instant`, `sub type 2: Adventure`, `rule text 2`. |
| Borderless art | `m15-altered` | Add these lines exactly (the inner line has two tabs in the file, so one tab in the card file): `has styling: true`, then `styling data:`, then `	frames: borderless art`. The art fills the whole card behind the frame. This pack has no true extended-art frame (art widened sideways, black border kept); say so if asked for extended art and offer borderless. |
| Etched foil | `m15-showcase-etched-foil` | Commander-style showcase frame, normal fields. |

Colors: `white`, `blue`, `black`, `red`, `green` (also for `indicator` / `card color` on the front).

Legend crown: a legendary card on M15 Altered, Adventure or DFC can take the smooth borderless crown (the look of the Spock card the user matches) with `has styling: true`, `styling data:`, then `	legend crown: borderless`. Plain M15 has no crown option. Use it when the user asks for "the Spock frame" or the borderless crown. Every gold (multicolored) card uses this look: `card.ps1` adds it on its own when the card has no `stylesheet:` line and two or more colors in its cost (hybrid pairs don't count), so don't write those lines for gold cards.

Planeswalkers: `stylesheet: m15-mainframe-planeswalker`, `loyalty: 4`, then each ability as `loyalty cost 1: +1` with `level 1 text: ...`, `loyalty cost 2: -2` with `level 2 text: ...`, and so on (up to 4 abilities). A static ability goes in a `level N text` with no `loyalty cost N`.

Tokens: `stylesheet: m15-mainframe-tokens`, `super type: Token Creature` (or `Token Artifact`), `sub type`, `power`, `toughness`, `rule text` if it has abilities, with reminder text for keywords like Equip (real tokens print it). No casting cost or rarity. Use the modern frame that current sets print (art behind the whole card, grey bars, centered white name) by adding `has styling: true`, `styling data:`, then `	frames: M20`; the art is cropped to the whole card, so a wide image loses its sides.

## Default power

No format named: an uncommon or rare at normal Standard rates, and say so in the report. Common: on budget or up to 1 point under, one small idea. Rare: on budget or +1, one strong ability that can be answered. Commander: body slightly under budget, effects that grow with the number of opponents, no fast mana or free spells.

A few extra points of stats hardly change how often a creature wins. A small bonus on arrival (a card, a token) does. So when a card feels weak, add a small effect or cut the cost, not +1/+1; and charge a real price for "a body plus a card".

## Creature budget

`power + toughness = 1.75 + 1.45 x mana value + 0.6 per colored symbol after the first - keywords - text`

Add about 0.3 at uncommon, 1 at rare, 1.5 at mythic. Usual common sizes: 1 mana 1/1, 2 mana 2/2 or 2/1, 3 mana 3/2 or 2/3, 4 mana 3/3 or 3/4, 5 mana 4/4 or 4/5, 6 mana 6/5 or 4/4.

| Costs | Points |
|---|---|
| Double strike 2.7, flying 1.5, hexproof 1.5, deathtouch 1, prowess 0.9, haste 0.8, lifelink 0.8, menace 0.8, first strike 0.75, flash 0.5 | as listed |
| Vigilance, reach, trample | about 0 |
| When it enters: draw a card 1.4 (charge 2), search or return a card 1.5, opponent discards 1.5, +1/+1 counter 1.3, limited removal 1.2, a 1/1 token 1.1, small damage 0.7, scry or surveil 0.5, gain a little life 0 | as listed |
| Dies trigger 0.7, other repeating trigger 0.4 | as listed |
| Defender | gives 1.2 back |
| Real drawback | gives only 0.7 back, so it never excuses a strong card |

The budget misses by about 1 point, so treat it as a warning light. A small activated ability is nearly free on the card: price the activation. Going rates: +1/+0 or +1/+1 until end of turn 2 mana, a permanent +1/+1 counter 3, draw a card 4, a 1/1 token 5, team +1/+1 5.

Other permanents: planeswalker loyalty = mana value (at most +1), shape +1 / -2 or -3 / ultimate at -6 or more. Vehicles about 2 points over a creature, crew 1 to 3. Saga: three chapters worth about one mana more than their cost if they came at once. Backs of double-faced creatures are about 1.3 bigger in each stat. Gold cards get one small extra rider, not more stats; hybrid gets nothing extra.

## Spell prices

| Effect | Usual cost |
|---|---|
| 2 / 3 damage to any target | 1 / 2 |
| 4 damage to a creature; 5 to 6 | 3 (common), 2 (uncommon); 4 to 5 |
| Destroy any creature (black) | 3 to 4 (common), 2 to 3 (uncommon) |
| Removal limited by size or mana value | 2 |
| White "exile until this leaves" | 3 |
| -2/-2, -3/-3, -5/-5 | 1, 2, 3 |
| Creature deals damage equal to its power (green) | 2 (common), 1 (uncommon) |
| Lockdown Aura | 2 white, 3 blue |
| Counter any spell; one kind, or "unless they pay 2" | 3; 2 |
| Return a creature / nonland permanent to hand | 1 / 2 |
| Discard one chosen card / two cards | 2 / 3 |
| Draw two / three, discard one | 3 / 4 |
| Fetch one basic land / two, tapped | 2 to 3 / 4 |
| Trick +3/+3 or +2/+2 and a keyword / +4/+4 | 1 / 2 |
| Two 1/1 tokens / three / four | 2 / 3 / 4 |
| Destroy all creatures | 4 plain, 5 with an extra |
| Equipment +1/+1 / +2/+2 | cost 1 to 2, equip 1 to 2 / cost 1, equip 3 |

Life gain is a small rider, not a card. One extra mode is free at common when each mode is a little narrow.

## Color pie

Never give a color an answer to its own core weakness.

| Color | Does best | Must not |
|---|---|---|
| White | Exile and board wipes, small tokens, life, taxes, removal of attackers | Draw in bursts (one card a turn at most) |
| Blue | Draw, counter, return to hand, flying, copying, can't be blocked, looting | Destroy creatures |
| Black | Destroy creatures, discard, any-card search, drain, creature cards back from the graveyard | Draw for free: it pays life or a sacrifice |
| Red | Damage, haste, exile a card and play it soon, discard then draw, artifact destruction | Destroy enchantments; plain card draw |
| Green | Big creatures, mana, fighting, artifact and enchantment destruction, trample, reach | Kill creatures without using its own (fliers excepted); draw without creatures |

Keywords: flying W U (B R rarely), first strike W R, double strike W R, deathtouch B G, haste R (B G), hexproof U G, lifelink W B, menace B R, reach G (R), trample G R, vigilance W U G, ward W U G (paid in life: B R), flash U (W B G), prowess U R. A gold card's effect must fit at least one of its colors. A colorless card pays about one mana extra.

## Rarity

Rarity is about complexity, not power. Common: one idea. Uncommon: one idea with a twist, or a reason to build around it. Rare: changes how a deck works. Mythic: memorable, and dangerous in a draft.

Words of rules text, without reminder text: common 17 (at most 29), uncommon 24 (40), rare 31 (51), mythic 33 (55). At common avoid: more than three lines, killing more than one creature, repeatable effects, two cards for one, and anything that must be read twice.

Too much text is the most common beginner mistake. Pick one idea, make every line serve it, and cut the rest. A legend needs one repeating trigger, one reason to build around it, and a natural cap.

## Cards that went wrong

Most banned cards had normal stats. Check the text against each line:

- **Skips its cost.** Never castable for no mana. Free casting needs a mana value limit.
- **Replaces itself.** A cheap engine must not also draw a card when it arrives.
- **Too good early and late.** A 1 or 2 mana card is one or the other.
- **Fits every deck.** Strong colorless cards cost extra.
- **No answer.** Leave at least two ordinary answers.
- **No cap.** Triggers on targeting, untapping, counters or casting get "This ability triggers only once each turn."
- **Loops.** Can the output pay for its own input? Watch untap plus mana, sacrifice plus token, blink plus enters.

## Wording

| Do not write | Write |
|---|---|
| enters the battlefield | enters ("leaves the battlefield" stays) |
| When Ember Scout enters | When this creature enters (this artifact, this enchantment, this land, this Equipment, this Aura, this token) |
| a legend's full name in its text | its short name, even the first time: "Whenever Odessa attacks" |
| This spell deals 3 damage | the spell's name: "Ember Volley deals 3 damage to any target." |
| target creature or player | any target |
| sacrifices a creature | sacrifices a creature of their choice |
| converted mana cost; highest | mana value; greatest |
| Activate this ability only any time you could cast a sorcery | Activate only as a sorcery. |
| Activate this ability only once each turn | Activate only once each turn. (a trigger: "This ability triggers only once each turn.") |
| Until end of turn, you may play that card | You may play that card this turn. (longer: "Until the end of your next turn, you may play that card.") |
| can't be blocked until end of turn | can't be blocked this turn |
| he or she | they, their |
| Flying, trample, reach | Flying, reach, trample: reach early, ward last |
| This spell costs less for each creature you control | Affinity for creatures |

- "When" is for one-time events (enters, dies), "whenever" for repeating ones, "at" for steps.
- Order: keyword line, then static and triggered abilities, then activated abilities. On spells: extra costs first, flashback last.
- Costs: mana, tap, then the rest: `2, T, Sacrifice this artifact: Draw a card.`
- Cards are counted in words, damage and life in digits: "Draw two cards. You gain 2 life."
- Every boost on a spell or trigger has an end: "until end of turn".
- "Up to one target" when the target may be missing or forced onto your own card. "You may" only for a real choice.
- Sacrifice first, then pick a target: "You may sacrifice another creature. When you do, ..."
- Tokens: number, tapped, size, color, type, then "with": "Create a tapped 2/1 black Rat creature token with menace."
- Reminder text: Setsmith adds it by itself for ward, surveil, flashback, kicker, crew, convoke, cycling and most other keywords. Typing it too prints it twice. It adds none for scry, menace and prowess, so at common and uncommon type it:
  - `scry 1. (Look at the top card of your library. You may put that card on the bottom.)`
  - `scry 2. (Look at the top two cards of your library, then put any number of them on the bottom and the rest on top in any order.)`
  - `Menace (This creature can't be blocked except by two or more creatures.)`
  - None for flying, haste, trample and other old keywords. A mechanic you invent always gets one.
- Ability words take a spaced dash (`Landfall — Whenever ...`); keywords with a cost that is not mana take an unspaced one (`Ward—Pay 2 life.`).

## Templates

Fill in the brackets. In a card file mana is plain letters, so `1R:`, not braces.

| Effect | Template |
|---|---|
| Removal | Destroy target creature [with mana value N or less]. / Exile target creature or planeswalker. |
| Exile until | When this enchantment enters, exile target nonland permanent an opponent controls until this enchantment leaves the battlefield. |
| Damage | [Name] deals N damage to any target. / T: This creature deals 1 damage to each opponent. |
| Bite, fight | Target creature you control deals damage equal to its power to target creature an opponent controls. / ... fights target creature an opponent controls. |
| Draw | Draw two cards. / You draw a card and lose 1 life. / Draw a card, then discard a card. |
| Red draw | Exile the top card of your library. Until the end of your next turn, you may play that card. |
| Chosen discard | Target opponent reveals their hand. You choose a nonland card from it. That player discards that card. |
| Counter | Counter target spell. / Counter target noncreature spell unless its controller pays 3. |
| Return | Return target creature to its owner's hand. |
| Counters | Put a +1/+1 counter on target creature you control. |
| Boost | Target creature gets +2/+2 and gains flying until end of turn. / Creatures you control get +2/+0 until end of turn. |
| Drain | Each opponent loses 2 life and you gain 2 life. |
| Land | Search your library for a basic land card, put it onto the battlefield tapped, then shuffle. |
| Graveyard | Return target creature card from your graveyard to your hand. / 4G: Return this card from your graveyard to your hand. |
| Copy | Create a token that's a copy of target creature you control. |
| Edict | Each opponent sacrifices a creature of their choice. |
| Steal | Gain control of target creature until end of turn. Untap that creature. It gains haste until end of turn. |
| Triggers | Whenever this creature attacks, ... / Whenever this creature deals combat damage to a player, ... / When this creature dies, it deals 1 damage to any target. |
| Lord, Equipment | Other Birds you control get +1/+1. / Equipped creature gets +1/+1 and has flying. |
| Cheaper, extra cost | This spell costs 2 less to cast if [condition]. / As an additional cost to cast this spell, sacrifice a creature. |
| Modes | Choose one — then one line per mode, each starting with a bullet. |
