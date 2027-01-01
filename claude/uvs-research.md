# UniVersus research: rules, gameplay, design (2026-12-18)

A lighter research pass that builds on `uvs-study.md` (2026-11-12) instead of repeating it. That file already covers the card layout, the basic turn, keywords and the balance numbers from 3,816 cards. This one adds what is current, how the rules engine works under the hood, how the game plays, the publisher's design thinking, and notes for a UniVersus client of our own someday.

Sources: the local Rules Reference v1.2.12 (`study/docs/rr.txt`), web searches on 2026-12-18. The uvsgames.com site refuses automated page reads, so the design-blog and ban-list points below come from search summaries, not full articles. Treat them as leads to read yourself, not quotes. Since November 2026 the game belongs to Boss Stage, and the official pages are on bossstage.com, which can be read automatically: rules at `https://bossstage.com/play/rules`, formats and bans at `https://bossstage.com/play/formats-and-ban-lists`.

## 1. Where the game stands (December 2026)

- **Rules:** our local Rules Reference is **v1.2.12**, newer than the v1.2.9 (2026-01-30) the web index shows. Its latest changes: Arena, Arena Deck, Heat Token, In Play, Level Up, Seal. v1.2.9 added Attached Cards, Power Tokens, Gauge, Multiple, Reversal. Check `https://bossstage.com/play/rules` for anything after 1.2.12 before relying on edge cases.
- **Formats:** Standard (rotating), **Retro** (every card ever printed), and **Hero Too**. In January 2026 UVS said it would bring Retro closer to Standard and manage its ban list actively.
- **Ban and errata updates in 2026:** 2026-02-03 (two Standard changes), legality errata 2026-03-13, and 2026-08-04 (Gravity-Beam Volley banned in Hero Too and Retro; Battra Arrives banned in Standard; the searches said from 2026-08-10, a date not found in an official source). The dates in this line so far come from search summaries of 2026-12-18. **Read on the official pages 2027-01-01:** Battra Arrives (GDZ01-159, a Godzilla foundation that cancels a rival foundation's ability and seals it) is "Banned in Standard, Hero Too", and the legality PDF ("Updated: August 14, 2026") lists it under "UniVersus Standard" too. From 2026-10-12: Violent Past and Genkai's Guidance banned in Standard and Hero Too, Channel Chaos in Hero Too and Retro. The November 3 notice changed nothing. Current lists: `https://bossstage.com/play/formats-and-ban-lists`; the PDF (`https://bossstage.com/downloads/organized-play-legality-and-errata.pdf`) is older and lacks the October bans.
- **Tournament rules:** v2.6 (September 2025). Organized play needs a UniVersus Games Network (UGN) account.
- **Publisher:** UVS Games is moving the game to **Boss Stage**, and the core team stays on it. The 2027 roadmap (announced 2026-07-29): Warhammer 40,000 (booster set and 2-player starter), Persona 5 Royal, JoJo's Bizarre Adventure (Challenger Series: Golden Wind, Stone Ocean), Critical Role Bells Hells, Invincible (now a full booster set), Hellboy.
- **Digital play:** I found **no official online client and no known fan simulator**. Official play happens in stores, and the online community is on Discord and Facebook. That leaves a real gap (see section 5).

## 2. The rules engine under the hood

`uvs-study.md` section 4 covers what a player needs. This section covers what a program enforcing the rules would need, from the Rules Reference.

**Zones.** Deck, hand, card pool (cards being played this turn), stage (built cards, ready or committed), discard pile, momentum, removed from game, plus the **transit zone**: an abstract zone that holds a card while it moves, so triggers like "after this leaves" have somewhere to look. Since v1.2.12 there is also a **shared arena deck** (both players' arenas go to one face-down pile). Each zone and card is public, private or unknown, and a card in transit is public if it was public where it came from or will be where it goes.

**Turn:** Start Phase (Ready, Review = discard 1, Draw up to hand size), Combat Phase, End Phase (build foundations, assets and backups into the stage, attacks that dealt damage may go to momentum, clear the card pool). Phases and steps cannot end while an effect is running or a response window is open.

**Priority and response windows.** This is the hardest part of UVS to automate:
- Either player can open a **response window after any game event**. The active player gets priority first, players alternate playing a response or passing, and the window closes when both pass in a row.
- Each response ability can be played once per window. One event can meet several triggers.
- Windows can interrupt effects, steps or other windows. The interrupted thing pauses until the window closes. So windows nest like a stack.
- The Enhance Step works the same way: blitzes first, then alternating Enhances, ending when both pass in a row. Passing once does not stop you playing later.

**The attack stack.** A shared list (not a zone) of attacks played but not yet resolved. Whenever a form could be played, the most recently added pending attack starts its attack sequence. An attack that leaves the card pool or turns over drops off the stack.

**Effects come in four classes and three states:**

| Class | What it is |
|---|---|
| Direct | The effect of a played ability |
| Fired | Triggered by a game event like a response, but not optional |
| Modifier | Changes a card's current state (a number or property) |
| Rule | Adds a rule to the game while active |

| State | Ends when |
|---|---|
| Static | The card it is on stops being live |
| Detached | It finishes, reaches its stated end point, or the turn ends |
| Assigned | The card it is tied to changes zones |

**Current state, not layers.** UVS does not keep a list of modifiers and recalculate (the way Magic layers do). Each modifier is applied once and "used up": a 3/4 attack that gets +1 speed, +2 damage, -3 speed is simply a 1/6 attack. "Set speed to 4" then makes it 4/6, full stop. This is much simpler to program. Modifiers apply as soon as a card is live, before any fired effects or responses. When both players' modifiers apply at once, the active player's go first. Speed, damage and zone changes on an attack wait until it has been played successfully.

**Pause conditions** are checked like state-based actions, in this order: a player at 0 health loses, then a player with an empty deck cycles (and loses if they cannot). Events that happen during a pause wait, then happen together.

**Newer set mechanics** each need their own code: Arenas (a condition triggers the effect, then the card goes where it says), Skill Trees and Level Up (a character unlocks abilities that last the game and come back after a Seal), Seal ("no abilities until end of turn" as a rule effect), Heat and Power tokens, Attached cards, and the Roman Cancel token from Tension (Guilty Gear) with four color abilities, one of each per turn.

## 3. How it plays

My reading of the rules and the card numbers, not an official source:

- **Every card is two cards.** A card is something you play and also a check you might flip. Attacks are the cards you want to play, but they check only 3. Foundations check 5 and are cheap. So deck building trades power in hand against reliability on checks. That is the game's core tension.
- **Turns are push-your-luck.** You keep playing cards while difficulty climbs (progressive difficulty). A failed check ends your turn and throws the card away. Deciding when to stop, and how many foundations to commit to rescue a check, is most of the skill.
- **Foundations are mana, tricks and defense at once.** They pay for checks by committing, fire small Enhance or Response effects, and give block modifiers. Committing one to pass a check costs you that trick for the turn.
- **The deck is a clock.** Every check mills a card, and cycling removes 10 more. Long games punish greed.
- **Blocking is a guessing game about zones.** Mid blocks cover everything partly, and high or low blocks cover their own zone fully. Speed raises the block's difficulty, so fast attacks force failed blocks rather than just more damage.
- **Momentum is earned by landing hits** and spent on EX and Powerful, so aggressive decks snowball.

## 4. How UVS designs cards (publisher design blog, from search summaries)

- **Verbs, not nouns.** Most UVS cards are things you do (attacks, foundations, actions), with few permanents (characters, assets). That is unusual for a card game, and the Backup type was added to bring in some characters on the board.
- **Learning curve is the known weak spot.** New players said again and again the game was very hard to learn. The team is wary of simplifying so far that long-time fans leave, and wants to keep "the soul of UniVersus".
- **Tools to lower mental load:** evergreen keywords with reminder text, and many **French vanillas** (cards with only keywords and no unique text), which make the game easier to learn. They treat **mastery** as what turns one-time players into long-time players.
- Other articles worth reading by hand: "Designing UniVersus: How We Think About Set Size", "State of Design 2025", "A Guide to Formats", "Design and Development", "The Demo Experience".
- Our own balance rules from real cards are in `uvs-study.md` section 5 (check value fixed by type, speed + damage about 1.8 per difficulty point, the cost of each keyword, hand size against health).

**What this means for custom cards:** keep most commons French vanilla or one-ability, use evergreen keywords before inventing new ones, and save unique mechanics for characters and rares. That fits the publisher's own direction and keeps custom sets learnable.

## 5. Someday: our own UniVersus client

Noted 2026-12-18 as a future plan, not current work. There is no official online UVS client and I found no fan simulator, so the gap is real.

Suggested order, each step usable on its own:
1. **Table, no rules.** Two players, zones, drag cards, flip, commit, life counters, a log. This is how players play online now in many card games, and it needs no card scripting. It could reuse the `custom-uvs` card data and frame (TypeScript, already a web app).
2. **The turn, enforced.** Phases, checks with progressive difficulty and committing, the attack sequence, block zones and damage, momentum, cycling, win and loss. Card text is still applied by hand.
3. **Scripted cards.** Keywords first (about 20, and they cover many French vanilla cards), then individual card text. This is the bulk of the work: more than 3,800 cards and set mechanics that keep coming.

Hard parts to plan for:
- **Response windows after every game event** will drown players in pass prompts unless the client auto-passes when no response can legally be played, and offers a "hold priority" option, as Magic Arena does.
- **Hidden information** (hand, deck, face-down cards) needs a server that deals the cards in online play, or cheating is trivial.
- **Licensing: decided 2026-12-18.** The client is private, between friends ("It's private between friends, no worries"), so official card text and art are fine to use. Keep it unpublished: no public hosting, no public repo with card data or art.

## 6. Not checked

- The full current ban lists, and whether there is a Rules Reference newer than 1.2.12.
- The design blog articles themselves (only search summaries).
- Whether a fan simulator exists on the official Discord (Claude cannot open Discord).
