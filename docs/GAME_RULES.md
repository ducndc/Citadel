# Citadels — Revised Edition: Game Rules Reference

This document is the authoritative rules reference for the digital implementation. It is
derived from the official 2016 Z-Man Games "Revised/Deluxe Edition" rulebook (Bruno
Faidutti), cross-checked against the publisher's print-and-play demo rulebook (which
includes scanned card faces) and independent fan compendia. It supersedes the
secondary blog article originally supplied as a reference — that article only describes
the base 8-character/14-district subset and does not cover the full Revised Edition
roster.

All text below is an original paraphrase of game mechanics (facts and numbers, which
are not copyrightable expression), not a verbatim reproduction of card text or rulebook
prose. No card artwork is reproduced anywhere in this project.

Numeric values that could not be independently confirmed from an official card scan
are marked **[assumed]** and are listed with their confidence level in
`docs/RULE_COVERAGE.md`. All such values are data-driven (via `config/*.json`) so they
can be corrected without touching engine code.

## 1. Components

- 27 character cards, across 9 ranks, 3 interchangeable characters per rank (ranks 1–9).
  Only one character per rank is used in any given game — see §3.
- 84 district cards: 54 "basic" (Noble, Religious, Trade, Military) + 30 "unique" (purple).
- 1 crown token/marker.
- An unlimited supply of gold (the physical game uses ~22 coins but gold is infinite;
  substitute tokens if ever exhausted — the digital implementation has no such limit).

## 2. Setup

1. Decide which 8 (or 9, see §3.3) characters will be used this game — one per rank.
   The default "first game" cast is Assassin / Thief / Magician / King / Bishop /
   Merchant / Architect / Warlord (rank 9 omitted).
2. Decide which 14 unique districts will be used this game (customizable) and shuffle
   them into the 54 basic districts to form the district deck.
3. Shuffle the district deck. Deal each player a starting hand of **4 district cards**,
   face-down/private.
4. Each player takes **2 gold** from the bank.
5. The oldest player takes the crown and becomes the **crowned player** for round 1.

Player counts: **2–8**, each with rule variants described in §3 and §8.

## 3. Character Selection (Draft) Phase

Happens at the start of every round.

### 3.1 Base procedure (4–8 players, 8-character cast)

1. The crowned player shuffles the character deck.
2. A number of cards are randomly discarded **face-up** in the center of the table,
   then exactly **1** more is discarded **face-down**. Discarded cards play no part
   this round. Face-up count depends on player count:

   | Players | Face-up discards | Face-down discards |
   |---|---|---|
   | 4 | 2 | 1 |
   | 5 | 1 | 1 |
   | 6 | 0 | 1 |
   | 7 | 0 | 1 (+ special rule, see below) |

   **Rank-4 exception:** the rank-4 character (King/Emperor/Patrician) may never be
   among the face-up discards. If randomly selected for face-up discard, discard a
   different character face-up instead and shuffle the rank-4 card back into the deck.

3. The crowned player privately looks at the remaining cards, secretly picks one to
   keep, and passes the rest to the player on their left.
4. Each subsequent player does the same (pick one, pass the rest left) until the last
   player picks from the final 2 cards and discards the other face-down.
5. **7-player special rule:** after the 6th player passes the last card to the 7th
   player, the 7th player also takes back the card that was discarded face-down at the
   start of selection. They choose one of their two cards and discard the other
   face-down.
6. Selections are secret until that character's rank is called during the turn phase
   (see §5). A player's own selected character is of course known to them.

### 3.2 2-player variant

- Character pool is ranks 1–8 only (**no Emperor** in 2-player games — if the custom
  cast includes rank 9 the Artist/Tax Collector/Queen take its place per §3.3, but the
  base 8-character game simply excludes rank 9).
- Each player plays **two characters** per round (see §8.1), has one gold stash and one
  city; each character's ability applies only on that character's own turn.
- Selection: shuffle, discard 1 face-down. Crowned player picks 1 of 7, passes 6 to
  opponent. Opponent picks 1 of 2 remaining character cards and discards the other
  face-down, repeating this "pick 1 of 2, discard 1" pattern back and forth until the
  deck of characters is exhausted (each player ends with 2 characters).

### 3.3 3-player variant

- Character pool **must** include rank 9 (9-character cast is mandatory for 3 players).
- Each player plays **two characters** per round (§8.1).
- Selection: shuffle, discard 1 face-down. Crowned player picks 1 of 8, passes 7 to the
  left. Next player picks 1 of 7, passes 6 to the left. Next (3rd) player randomly
  discards 1 of the remaining 5 face-down, then passes the remaining 4 to the crowned
  player. Each player in turn picks a second character; the final unchosen card is
  discarded face-down.

### 3.4 Using a 9-character cast (4–8 players)

Using the rank-9 character is **mandatory with 3 or 8 players**, **optional with 4–7
players**. The Queen specifically **cannot be used with fewer than 5 players** (if the
cast calls for rank 9 with <5 players, substitute Artist or Tax Collector for Queen).
The Emperor **cannot be used in 2-player games** (substitute King or Patrician).

| Players | Face-up discards | Face-down discards |
|---|---|---|
| 4 | 3 | 1 |
| 5 | 2 | 1 |
| 6 | 1 | 1 |
| 7 | 0 | 1 |
| 8 | 0 | 1 (+ 7-player special rule applies to the 8th player) |

## 4. Resource / Turn Phase

Turns are **not** taken in seating order — they proceed in **ascending rank order**
(1→9) of each player's secretly-chosen character. The crowned player calls each rank in
turn; whoever holds that character reveals it face-up and takes their turn. If nobody
chose that rank, or the character was assassinated, play moves straight to the next
rank.

Each turn, the active player:

1. **Must** perform exactly one primary resource action:
   - **A — Collect Gold:** take 2 gold from the bank, or
   - **B — Draw Cards:** draw 2 district cards from the top of the deck, keep 1, return
     the other face-down to the bottom of the deck.
2. **May** build **1 district** from hand into their city, paying its cost in gold to
   the bank. Cannot build a district whose name duplicates one already in their city
   (unless a card effect explicitly overrides this, e.g. Quarry).
3. **May** use their character's special ability, at the timing specified by that
   character (some must resolve before gathering resources, some after, some are
   passive/anytime). Abilities are optional unless worded with "must"/"cannot". Each
   ability may be used at most once per turn unless its text says otherwise.

Certain characters change these numbers (e.g., Architect raises the build limit to 3;
Navigator forbids building entirely that turn; Observatory offers 3 cards instead of 2
when drawing, etc.) — see `config/characters.json` / `config/districts.json`.

### 4.1 2–3 player turn order

Each player takes one turn per character they hold, in ascending rank order mixed with
all other players' characters league-wide — i.e., rank order is global across all
players' two characters each, not grouped by player.

## 5. District Types

| Type | Color | Basic card count | Notes |
|---|---|---|---|
| Noble | Yellow | 12 | Manor(×5,3g) / Castle(×4,4g) / Palace(×3,5g) |
| Religious | Blue | 11 | Temple(×3,1g) / Church(×3,2g) / Monastery(×3,3g) / Cathedral(×2,5g) |
| Trade | Green | 20 | Tavern(×5,1g) / Market(×4,2g) / Trading Post(×3,2g) / Docks(×3,3g) / Harbor(×3,4g) / Town Hall(×2,5g) |
| Military | Red | 11 | Watchtower(×3,1g) / Prison(×3,2g) / Barracks(×3,3g) / Fortress(×2,5g) |
| Unique | Purple | 30 | One of each; individual cost/effect, see `config/districts.json` |

54 basic + 30 unique = 84 total district cards (matches the physical component count).

## 6. Character Roster (all 27, 9 ranks × 3 variants)

Only one character per rank is active in a given game's "cast". The full roster — used
so new scenarios/casts can be configured without engine changes:

| Rank | Variant A | Variant B | Variant C |
|---|---|---|---|
| 1 | Assassin | Witch | Magistrate |
| 2 | Thief | Spy | Blackmailer |
| 3 | Magician | Wizard | Seer |
| 4 | King | Emperor | Patrician |
| 5 | Bishop | Abbot | Cardinal |
| 6 | Merchant | Alchemist | Trader |
| 7 | Architect | Navigator | Scholar |
| 8 | Warlord | Diplomat | Marshal |
| 9 | Queen | Artist | Tax Collector |

Full ability summaries (paraphrased), target/usage restrictions, and timing are in
`config/characters.json`. Highlights that affect engine design:

- **Assassin/Witch/Magistrate (rank 1):** cannot themselves be robbed/targeted by the
  Thief/Spy/Blackmailer equivalents; each has a distinct "disable another player's
  turn" mechanic (kill / bewitch-and-inherit-turn / confiscate-via-warrant).
- **Thief/Spy/Blackmailer (rank 2):** cannot target rank-1, the killed character, or
  the bewitched character.
- **King/Emperor/Patrician (rank 4):** crown transfer is **mandatory**; triggers even
  if the character is killed (crown passes at reveal-at-end-of-round) — never if
  bewitched by the Witch (the Witch still takes the crown herself, per card text).
- **Warlord/Diplomat/Marshal (rank 8):** district-destruction/exchange/seizure effects
  cannot target a **completed** city (≥ city-completion-size districts), with card-
  specific exceptions documented per unique district (Armory, Great Wall, Keep, etc.)
- **Tax Collector (rank 9):** passive effect triggers on **every** district built in
  the game this round regardless of whether Tax Collector itself was chosen that round,
  and the pooled gold persists across rounds.

## 7. Unique District Effects

All 30 unique districts, their build cost, and a paraphrased effect description are in
`config/districts.json`, each tagged with an `effectKey` used by the ability/effect
system (see architecture docs). Several have official rulebook clarifications for edge
cases (e.g., Armory cannot be destroyed in a completed city; Capitol's bonus applies
only once; Haunted Quarter's chosen type must not be re-counted as Unique) — these are
captured as structured clarification notes alongside the base effect.

## 8. Game End & Scoring

### 8.1 End trigger

The game ends as soon as any player's city reaches:
- **7 districts** (4–8 player games), or
- **8 districts** (2–3 player games, since each player has one city despite playing
  two characters).

Play finishes the **current round** (all remaining ranks are still called) before
scoring.

### 8.2 Scoring

For each player:

1. **Base score** = sum of the build cost of every district in their city.
2. **Diversity bonus**: **+3** if the city contains at least one district of each of
   the four basic types (Noble, Religious, Trade, Military). Unique districts do not
   count toward this unless a card effect explicitly lets them (e.g., School of Magic,
   Haunted Quarter).
3. **Completion bonus**: **+4** to the first player whose city reached the completion
   size; **+2** to every other player who also reached it (whether before or after the
   trigger, as long as their final city meets the threshold).
4. **Unique district bonuses**: resolved per-card (Dragon Gate +2, Ivory Tower +5 if
   it's the only unique district owned, Wishing Well +1 per unique district owned
   including itself, etc. — see `config/districts.json`).

### 8.3 Winner & tie-break

Highest total score wins. Ties are broken in favor of whoever revealed the
**highest-ranked character** in the final round (i.e., rank 9 beats rank 8, etc.,
regardless of which variant of that rank).

## 9. Timing & Ability Resolution Notes (engine-relevant)

- Abilities with no explicit timing may be used **any time during the player's own
  turn** (before/after gathering resources, before/after building).
- Abilities explicitly timed "before gathering resources" (Witch, Blackmailer-targeted
  resolution) or "at the end of your turn" (Alchemist, Poor House) must be enforced by
  the turn state machine, not left to player choice.
- A bewitched/killed/confiscated-from player's resumed or skipped turn interacts with
  district effects that trigger "when gathering resources" (Gold Mine, Library,
  Observatory) even while otherwise unable to act — these are the sole exception
  carved out by the rulebook for a disabled turn.
- Build-limit modifications (Architect: 3, Navigator: 0, Scholar: 2, Seer: 2, Trader:
  unlimited Trade districts additionally) must be tracked per-turn, not globally.

## 10. Deliberate Scope Notes

- This document (and the JSON configs it backs) defines the full 27-character /
  84-district Revised Edition data set so any subset/scenario can be assembled without
  code changes — not just the basic 8/14 "first game" set.
- Preset scenario casts ("Devious Dignitaries", "Illustrious Emissaries", "Vicious
  Nobles") from the official rulebook are recorded in `config/game_rules.json` as
  example configurations, not hard-coded game modes.
