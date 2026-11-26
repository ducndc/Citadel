# Rule Coverage Matrix

Tracks which rules are implemented/verified, their source, and confidence level. Use
this to know what's safe to trust blindly vs. what a human rules-check should confirm
against a physical copy before tournament-grade play.

Sources referenced below:
- **[RULEBOOK]** — Official Z-Man Games 2016 Revised/Deluxe Edition rulebook (16-page
  PDF, hosted by Hans im Glück), read directly, page images inspected.
- **[DEMO]** — Official Z-Man Games print-and-play demo rulebook (23-page PDF),
  includes scanned card faces for the starter cast + starter 14 unique districts.
- **[EOG]** — Esoteric Order of Gamers fan-made rules summary (Peter "Universal Head"
  Gifford), cross-checked against [RULEBOOK] and found to match almost verbatim for
  every character ability — used as corroboration, not as a sole source.
- **[PCO]** — play-citadels.online, an independent fan digital implementation, queried
  per-card. Used only for data not recoverable from [RULEBOOK]/[DEMO]/[EOG].
- **[BLOG]** — the originally-supplied secondary reference (Vietnamese blog). Covers
  only the base 8-character/14-district subset; used for nothing that conflicts with
  the sources above.

## Core Flow

| Rule | Status | Source | Confidence |
|---|---|---|---|
| Setup (gold, hand size, crown) | Covered | RULEBOOK, DEMO | High |
| Character selection tables (8-char, all player counts) | Covered | RULEBOOK, DEMO | High |
| Character selection tables (9-char, all player counts) | Covered | RULEBOOK | High |
| Rank-4 "never face-up discarded" exception | Covered | RULEBOOK, DEMO | High |
| 7-player / 8-player (9-char) special rule | Covered | RULEBOOK, DEMO | High |
| 2-player full variant (setup/selection/end) | Covered | RULEBOOK, DEMO | High |
| 3-player full variant (setup/selection/end) | Covered | RULEBOOK, DEMO | High |
| Turn order = ascending character rank | Covered | RULEBOOK, DEMO | High |
| Resource action (gold vs. draw-2-keep-1) | Covered | RULEBOOK, DEMO | High |
| Build limit = 1/turn, no duplicate names | Covered | RULEBOOK, DEMO | High |
| End trigger: 7 districts (4-8p) / 8 (2-3p) | Covered | RULEBOOK, DEMO | High |
| Scoring: base + diversity(+3) + completion(+4/+2) | Covered | RULEBOOK, DEMO | High |
| Tie-break: highest rank revealed in final round | Covered | RULEBOOK, DEMO | High |

## Characters (27 of 27)

All 27 character abilities, their target restrictions, and usage restrictions were read
directly from **[RULEBOOK]** page images ("Character Abilities in Detail" and the demo
rulebook's matching section) and cross-checked word-for-word against **[EOG]**. No
discrepancies were found between the two sources for any of the 27 characters.
Confidence: **High** for all 27.

Noted official clarifications captured verbatim-in-spirit (not literal card text):
- Bishop/Abbot/Cardinal protection from rank-8 abilities lapses if the rank-5 character
  is killed, but persists (for the Bishop specifically) if bewitched.
- King/Patrician crown-taking still occurs even if bewitched; Emperor's crown-give
  still occurs even if bewitched (controlled by the Witch's player).
- Tax Collector taxes every district build in the round regardless of whether Tax
  Collector was actually chosen that round, and unclaimed gold carries over between
  rounds.
- Queen requires ≥5 players; Emperor is unusable in 2-player games.

## Districts — Basic (54 of 54)

All names, costs, and per-cost copy counts were confirmed against **actual card-face
scans** in **[DEMO]** (Temple/Church/Monastery/Cathedral/Watchtower/Prison/Barracks/
Fortress/Manor/Castle/Palace/Tavern/Market/Trading Post/Docks/Harbor/Town Hall).
Type totals (11 Religious / 11 Military / 12 Noble / 20 Trade = 54) match the explicit
count stated in **[RULEBOOK]**'s "District Clarifications" page. Confidence: **High**.

## Districts — Unique (30 of 30)

Effect text for all 30 was recovered (paraphrased) from **[RULEBOOK]**'s "District
Clarifications" section (15 of 30 have official clarification notes there) plus
**[EOG]**/**[PCO]** for base effect descriptions. **Costs required manual
reconciliation** because secondary sources disagreed with each other in several cases,
and in two cases both disagreed with the actual card scan:

| District | Used cost | Confidence | Note |
|---|---|---|---|
| Armory | 3 | High | Scan-adjacent, all sources agree |
| Basilica | 4 | High | EOG+PCO agree; one outlier source said 6 (rejected) |
| Capitol | 5 | High | All sources agree |
| Dragon Gate | 6 | **Verified from card scan** | — |
| Factory | 5 | Medium | EOG agrees; PCO said 6 (rejected, minority) |
| Framework | 3 | High | EOG+PCO agree |
| Gold Mine | 6 | High | All sources agree |
| Great Wall | 6 | High | All sources agree |
| Haunted Quarter | 2 | **Verified from card scan** | Two independent secondary sources both wrongly said 5 — scan is authoritative |
| Imperial Treasury | 5 | **Verified from card scan** | — |
| Ivory Tower | 5 | High | All sources agree |
| Keep | 3 | **Verified from card scan** | — |
| Laboratory | 6 | Medium | **Scan reading = 6**; two secondary sources said 5. Scan preferred per methodology below, but flag for a human re-check. |
| Library | 6 | **Verified from card scan** | — |
| Map Room | 3 | **Verified from card scan** | Two independent secondary sources both wrongly said 5 — scan is authoritative |
| Monument | 4 | High | All sources agree |
| Museum | 4 | High | All sources agree |
| Necropolis | 5 | High | All sources agree |
| Observatory | 5 | Medium | EOG+PCO agree; one outlier source said 4 (rejected, minority) |
| Park | 6 | High | All sources agree |
| Poor House | 4 | Medium | EOG agrees; PCO said 5 (rejected, minority) — **recommend human re-check** |
| Quarry | 5 | Medium | EOG+PCO agree; one outlier source said 4 (rejected, minority) |
| School of Magic | 6 | **Verified from card scan**, PCO agrees | — |
| Secret Vault | 0 (cannot be built; scored from hand) | High | All sources agree |
| Smithy | 6 | Medium | **Scan reading = 6**; two secondary sources said 5. Same caveat as Laboratory. |
| Stables | 2 | High | EOG+PCO agree; one outlier source said 4 (rejected, minority) |
| Statue | 3 | **Verified from card scan** | — |
| Theater | 6 | Medium | EOG only source with a number; one outlier said 3 (rejected) |
| Thieves' Den | 6 | High | EOG+PCO agree; one outlier source said 4 (rejected, minority) |
| Wishing Well | 5 | High | EOG+PCO agree; one outlier source said 3 (rejected, minority) |

**Methodology for conflicts:** where the publisher's own demo PDF included a scanned
card face, that cost is treated as ground truth, overriding every secondary source
(this happened for Haunted Quarter and Map Room, where two independent secondary
compendia were both wrong). Where no scan was available, the cost used is whichever
value at least two independent sources agreed on; single-source or minority values were
rejected. **Laboratory, Smithy, Factory, Observatory, Poor House, Quarry, and Theater**
carry residual uncertainty and are flagged above — all are plain data in
`config/districts.json` (`costConfidence` field) and trivially correctable without
touching code if a physical rulebook check finds a different number.

## Explicitly Isolated Ambiguities (configurable, not hard-coded)

1. **Unique district cost values flagged "Medium" above** — isolated as data, not
   assumed silently; see table.
2. **Preset scenario casts** (Devious Dignitaries / Illustrious Emissaries / Vicious
   Nobles) are recorded as example `game_rules.json` presets rather than baked into
   engine logic, since a table could choose any legal custom cast.
3. **"School of Magic" interaction with abilities that gain resources for a district
   type** — the rulebook clarifies only the Abbot's case explicitly (gains 1 of either
   resource). The general rule ("counts as the chosen type for resource-granting
   abilities") is implemented generically via the effect system so it automatically
   extends to King/Bishop/Merchant/etc. without a character-specific special case —
   this generalization is reasonable but is called out here since the rulebook only
   gives one worked example.
4. **Simultaneous crown-transfer abilities (King/Emperor/Patrician) combined with being
   killed or bewitched** — fully covered by RULEBOOK text (§6 above), implemented as
   explicit end-of-round crown resolution rather than inferred.
5. **Quarry vs. Magistrate/Diplomat/Marshal interaction** ("owner can build duplicates,
   but opponents' duplicate-acquisition abilities still can't target identical
   districts") — captured verbatim-in-spirit from RULEBOOK clarification, implemented
   as a restriction on those three abilities rather than a general duplicate-check
   bypass, to avoid silently changing other rules.

## Explicitly Out of Scope (not invented)

- Any character or district from expansions beyond the 2016 Revised/Deluxe Edition box
  (e.g., later expansions/promos) — not implemented, not guessed at.
- Card artwork and exact printed flavor/ability text — intentionally not reproduced;
  all in-engine text is an original paraphrase.
