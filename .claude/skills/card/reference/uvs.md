# UniVersus: fields, balance and wording

Contents: Fields, What each type looks like, Attacks, Foundations, Characters, Other types, Keywords, Symbols, Cards that went wrong, Wording, Templates.
Numbers are counts of about 1,020 cards with the current frame. They show what gets printed, not what wins. More detail: `claude/uvs-study.md`.

## Fields (game `uvs`, frame 2026, exact size 744 x 1039)

| Field | Values and notes |
|---|---|
| `card type` | `attack`, `foundation`, `action`, `asset`, `backup`, `character` |
| `name` | |
| `keywords` | Keyword abilities, comma separated: `Stun: 1, Breaker: 2`, `Unique`, `Ally` |
| `traits` | Comma separated: `Weapon, Armor`, `Slam` |
| `rule text` | Labels `ENHANCE`, `RESPONSE`, `FORM`, `BLITZ` in capitals become label boxes. `{C}` is the commit icon. `{fire}` etc. are inline resource symbols. A paragraph that starts with `(` is reminder text. Shape: `LABEL [Limit] Cost: Effect.`, see Wording. |
| `difficulty`, `check` | Numbers. Every type except character. |
| `block`, `block zone` | Block modifier and `high` / `mid` / `low`. Every type except character. |
| `speed`, `damage`, `attack zone` | Attacks only; zone `high` / `mid` / `low`. |
| `stamina` | Backups only. |
| `hand size`, `health` | Characters only (characters have no difficulty, check or block). |
| `symbol 1` ... `symbol 6` | Resources: `air`, `all`, `chaos`, `death`, `earth`, `evil`, `fire`, `good`, `infinity`, `life`, `order`, `void`, `water`; add ` attuned` for the attuned version (`fire attuned`). Most cards have 1 to 3. |
| `rarity` | `C`, `UC`, `R`, `UR`, `SR`, `T`, `CH` (characters; `CH-C`, `CH-R`) |
| `face` | `B side` for the transformed face of a double-sided card. Make the front and the B side as two cards (two runs). |
| `credit` | Artist credit, e.g. `Illustration by Jane Doe`. |

## What each type looks like

Every card is also fuel: it gets flipped to pay for others, so a good check is part of a card's price.

| Type | Difficulty | Check | Block | Labels that work | Usual costs |
|---|---|---|---|---|---|
| Attack | 4 or 5 (3 and 6 less often) | 3 | +1 or +2 | BLITZ, RESPONSE | free (77%) |
| Foundation | 1 or 2 (3 for more) | 5 | +2 or +3 | ENHANCE, RESPONSE, FORM | Flip, then `{C}` |
| Character | none | none | none | ENHANCE, RESPONSE, FORM | free (62%), then `{C}` |
| Action | 0 to 5 | 5, sometimes 4 | any | ENHANCE, RESPONSE, FORM (at least one) | free, Remove |
| Asset | 1 to 5 | 5 | any | ENHANCE, RESPONSE, FORM | `{C}` |
| Backup | 1 to 5, stamina 3 to 6 | 5 | often +0 mid | ENHANCE, RESPONSE, FORM | free, `{C}` |

A **lower** block number is better for its owner. When an ability works: BLITZ on this attack only, ENHANCE during any attack, RESPONSE after a trigger, FORM on your turn between attacks.

Dead cards to avoid: BLITZ on anything but an attack; a bare `Flip:`, `Sacrifice:` or `Remove:` on a character; `[Tenacious]` with a commit cost; Flash with BLITZ, EX, Powerful or Stun; an action with no label; "This attack gets" in a FORM.

## Attacks

`speed + damage = 2 x difficulty, -2 for Throw, -1 per point of Stun, -1 for Echo, -1 for Tension`

Four in five real attacks sit on this line or 1 under. +1 needs a reason, +2 is a warning. It fits difficulty 3 to 6; at 7 or more compare by hand (sums of 12 to 16). Damage is usually 0 to 2 above speed. Speed above 4 is worth more than it looks: each point costs the blocker one more foundation.

EX, Powerful, Breaker and ordinary effects cost nothing in stats, so an attack on the line can still carry too much text. One ability is normal (two at Rare and above). Usual sizes: draw 1, +2 damage or +1/+1, commit or seal 1, ready 1, gain 2 health, rival loses 1 health. Four in ten have a condition, most often "after this attack deals damage".

An ability paid with foundations should give a little more than a free one, but not a second bonus on top.

## Foundations

| Difficulty | For |
|---|---|
| 0 | No text, only a +3 block |
| 1 | One Flip ability: draw 1, +1 or +2 speed or damage, -2 speed, ready 1 foundation |
| 2 | A second ability, a repeatable `{C}` ability, or a cancel |
| 3 | An effect that grows, or one in two parts |

Flip is a one-time payment, because the face-down card loses its text. `{C}` can be paid every turn, so its effect is a little smaller or the card costs a little more. +3 or more at difficulty 1 needs a condition or a sacrifice. Making the rival discard is a premium effect.

## Characters

Hand size sets health: **7 cards about 22 (20 to 23), 6 cards about 31 (30 to 33), 5 cards about 34 to 36**. Two or three symbols, two abilities. Do not pay for a strong ability with health; add a limit instead.

Current characters are named "Name, Title". They have their own traits, which other cards cannot have: Brawler, Champion, Hunter, Inventor, Mage, Monster, Pirate, Samurai, Student, Teacher, Thief, Villain, Warrior and the like (Ally is not one of them).

Recipe: put the character in one verb (copies, endures, reloads, provokes). Pick the resource that verb uses: momentum, foundations, discard pile, hand, counters. One ability earns it, one spends it, and one of them has a limit. Usual sizes: +1 or +2 speed or damage, draw 1, commit or seal 1. Name moves as attacks and story moments as foundations.

Tests: does it make you play different cards? Does the rival have a choice to make? Is there a turn when it is weak?

## Other types

- **Action:** 0 to 1 a small effect, often with `Remove:`; 2 to 3 a strong reaction or a cancel; 5 or more a very large effect.
- **Asset:** cannot be committed to pay for checks, so it does more: `{C}` for +2 at difficulty 1 to 2, +3/+3 at 5. Half are Unique.
- **Backup:** 1 to 2 with stamina 3 to 4 and one ability; 3 to 5 with stamina 3 to 6, usually Ally and Unique.

## Keywords

Safe for any set: Breaker 1 to 2, Deflect 2, Echo, EX 2 to 3, Frenzy, Powerful 2 to 3, Stun 1 to 2, Throw, Unique. Elusive only on backups. Quest, Tension, Heat and Power tokens belong to one set each: use them only when the set supports them. EX, Powerful, Stun, Throw, Echo and Frenzy only work on attacks.

Traits have no rules: Ally, Armor, Charge, Fury, Kick, Punch, Ranged, Slam, Spell, Taunt, Tech, Weapon. Attacks usually have one or two. Characters have their own list, see Characters.

Verbs: **seal** (loses its abilities this turn), **freeze** (does not ready next turn), **commit** / **ready**, **flip**, **build** (add to the stage), **clear** (card pool to discard pile), **mill N**, **spend** momentum, **sacrifice** (your own) against **destroy** (any).

## Symbols

Symbols lean toward effects, not toward better numbers. Most cards are not on theme, so this is a guide, not a wall.

| Symbol | Leans toward | Symbol | Leans toward |
|---|---|---|---|
| Air | speed, Charge, Kick | Fire | milling, speed and damage |
| All | drawing cards | Good | reusing the discard pile, Ally |
| Chaos | adding momentum | Life | gaining health |
| Death | destroying or sacrificing foundations | Order | making the rival commit |
| Earth | hitting foundations, less damage, Throw | Void | canceling, making the rival discard |
| Evil | no strong lean, some Ally | Water | readying cards |

A card in a deck needs the deck's symbol, so a set's cards share symbols with its character. Two patterns are normal: one attuned symbol, or three plain ones. Infinity fits every deck: charge extra for it.

## Cards that went wrong

- **Avoids progressive difficulty** (each card played makes the next one harder). It is the main brake on long turns, so the rest of such a card must be modest.
- **Comes back or replays itself.** Once per game, or remove it after use.
- **Difficulty 0 or 1 with a difficulty 3 effect.**
- **Good in every deck**, above all on Infinity.
- **Cannot be blocked or answered.** Blocking is how the players interact.
- **Grows without a limit, or once per copy.** Add "(max. +N)", `[Once per turn]` or Unique.
- **An attack that also has two always-good effects.** Tie the bonus to a hit, a trait or a condition.

Cheapest fixes, in the order the real game uses them: Unique, `[Once per turn]`, a trait requirement, enters committed, a small cost. A healthy game is won around turn 4 or 5: could this card end one on turn 2?

## Wording

`LABEL [Limit] Cost: Effect.` Without a cost the colon follows the label or the bracket. In a RESPONSE the trigger comes after the colon and starts with "After".

| Do not write | Write |
|---|---|
| ENHANCE on an attack | BLITZ |
| your opponent; staging area; vitality | your rival; stage; health |
| Your next attack this turn gets | Your next attack gets (but "Your attacks get +1 damage this turn.") |
| Discard 1 momentum | Spend 1 momentum |
| Playable while committed. | `[Tenacious]` |
| Draw a card | Draw 1 card |
| When, whenever (in a RESPONSE) | After |
| can't, doesn't | cannot, does not |
| (maximum 5) | (max. +5) |
| Destroy 1 foundation (your own, as a cost) | Sacrifice 1 foundation |
| Commit: | `{C}:` (the icon); "Commit 1 foundation:" stays in words |
| If this attack deals damage, | RESPONSE: After this attack deals damage, |

- `Flip:` alone flips this card, the usual foundation cost. "Flip 1 foundation:" is legal but rare.
- Who chooses: "Your rival commits 1 foundation" lets the rival pick; "Commit 1 rival foundation" lets you pick, so it is stronger.
- "This attack" is the attack in progress, anyone's: use it to reduce. A character's boost says "Your attack".
- Speed before damage: "+1 speed and +1 damage". No "until end of turn": effects end with the turn.
- An "If" covers only its own sentence.
- Order inside one attack: BLITZ first, then Stun, EX, Powerful and ENHANCE, then the block, then damage. So Stun can switch on a condition that a RESPONSE reads, but not one that this card's BLITZ reads.
- Text length, usual and most: attack 113 and 212 characters, foundation 97 and 181, character 230 and 319.

## Templates

| Use | Template |
|---|---|
| Foundation, boost | ENHANCE Flip: This attack gets +N speed. |
| Foundation, defense | ENHANCE {C}: This attack gets -N speed. |
| Foundation, draw | ENHANCE Flip: Draw 1 card. |
| Foundation, cancel | RESPONSE Flip: After your rival plays a Blitz ability, cancel it. |
| Foundation, follow-up | RESPONSE Flip: After your attack is blocked, your next attack gets +N speed. |
| Attack, chain | BLITZ: Your next [trait] attack gets +N damage. |
| Attack, on a hit | RESPONSE: After this attack deals damage, [effect]. |
| Attack, blocked | RESPONSE: After this attack is blocked, [effect]. |
| Attack, growing | BLITZ: This attack gets +1 damage for each [thing] (max. +N). |
| Attack, paid | BLITZ Commit 1 foundation: This attack gets +N damage. |
| Attack, cheaper | This attack gets -1 difficulty for each [thing] (max. -N). |
| Character, boost | ENHANCE [Once per turn]: Your [trait] attack gets +N damage. |
| Character, setup | FORM {C}: [effect]. Your next attack gets +N speed. |
| Give a keyword | Your next [trait] attack gains Stun: 1. |
| Rival's stage | Commit 1 rival foundation. / Seal 1 card in your rival's stage. / Freeze 1 rival foundation. |
| Momentum | Add the top card of your deck to your momentum. |
| Discard pile | Add 1 [type] from your discard pile to your hand. |
| Build | Build 1 foundation with difficulty N or less from your discard pile committed. |
| Checks | Your next check gets +N. / Your rival's next check gets -N. |
| Health | Gain N health. / Your rival loses N health. |
| Bigger | If [condition], it gets +N damage instead. |
| Way out | Your rival may [cost] to cancel this ability. |
