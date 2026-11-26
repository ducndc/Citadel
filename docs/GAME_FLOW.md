# Game Flow (state machine detail)

## Top-level FSM (observable `GamePhase`)

```
GAME_SETUP -> ROUND_START -> CHARACTER_SELECTION -> CHARACTER_REVEAL -> PLAYER_TURN*
  -> ROUND_COMPLETION -> GAME_END_CHECK -> (ROUND_START | GAME_END)
```

`PLAYER_TURN` repeats once per character slot in ascending rank order (see below);
`CHARACTER_REVEAL` happens once per slot immediately before that slot's `PLAYER_TURN`,
not all at once at the start of the round — characters are revealed one at a time as
their rank is called, which is what keeps unrevealed selections hidden in `GameView`.

Transitions are validated by `TurnManager`/`Game`: an explicit table of
`(currentPhase, event) -> nextPhase` rejects any call that doesn't match the expected
next phase (e.g. you cannot call `collectResources()` before `revealCharacter()` has
run for the current slot).

## `PLAYER_TURN` sub-steps (per character slot called)

This is the detail that the coarse FSM intentionally hides, because several character
abilities must interleave with resource collection and construction rather than wrap
around them:

1. **Reveal.** Flip the slot's character face-up (`CHARACTER_REVEAL`). Publish
   `CharacterRevealedEvent` (this is when Thief/Spy/Blackmailer theft and Queen's
   adjacency check resolve, and when a Tax Collector/Magistrate pending marker is
   checked against this slot).
2. **Pre-resource ability window.** Only abilities whose `timing == BeforeResource`
   fire here: currently **Witch only** (gather-then-bewitch is actually the opposite
   order — see step 2b). Most abilities with no explicit timing are available in the
   "anytime" window spanning steps 2–5 and are offered to the player/AI at each of
   those points rather than forced into one slot.
3. **`RESOURCE_COLLECTION`.** The mandatory gold-or-cards choice (`ResourceManager`).
   Characters that modify this step (Observatory's draw-3, Library's keep-both, Gold
   Mine's +1 gold, Navigator/Architect/Scholar's flat bonuses) are applied here via the
   `IDistrictEffect`/ability hooks, not as special cases in `ResourceManager` itself.
   - **Witch exception:** the Witch gathers her *own* resources first (this step, as
     normal), *then* names her bewitch target (ability fires immediately after this
     step, before anything else) and her turn is suspended; when the target's slot is
     later called in rank order, the target performs *only* this step (and only
     resource-gathering effects apply) and their turn ends immediately — control
     returns to resolve the rest of the Witch's suspended turn (steps 4–6) using the
     target's character identity/abilities but the Witch's own hand/gold/city.
   - **Blackmailer/Magistrate threat resolution:** if this slot has a pending threat or
     signed warrant, it must be resolved (bribe-or-reveal / build-triggers-confiscation)
     as part of this step before any ability or build proceeds, per rulebook.
4. **Ability window (post-resource).** Any "anytime" ability not yet used this turn may
   fire now (most abilities: Assassin's naming, Thief/Spy naming, Magician, Wizard,
   Seer, King/Emperor/Patrician crown transfer, Bishop/Abbot/Cardinal/Merchant/
   Alchemist(deferred, see step 6)/Trader passive income is computed at scoring-of-turn
   time but the *declaration* of e.g. Abbot's resource split happens here, Warlord/
   Diplomat/Marshal district actions, Artist beautify, Tax Collector collect-pool,
   Queen is purely passive/event-driven).
5. **`DISTRICT_CONSTRUCTION`.** Zero-or-more builds up to the turn's build limit
   (`ConstructionManager`), each publishing `DistrictBuiltEvent` (this is what the Tax
   Collector, Great Wall check, and Museum-tuck hook listen for).
6. **Post-build ability window.** Abilities explicitly timed "after building"/"end of
   turn" resolve here: **Alchemist** (refund build spend), **Poor House** (if stash is
   now 0), **Park** (if hand is now empty). Order within this step is: Poor House/Park
   district checks first (they key off end-of-turn state), then Alchemist refund last
   (so Alchemist's refund doesn't make Poor House's "stash is 0" check pass/fail
   incorrectly — Alchemist explicitly only refunds *build* gold, so this ordering is
   belt-and-braces, not load-bearing, but is fixed and tested either way).
7. **`TURN_COMPLETION`.** Mark the slot `hasCompletedTurn = true`, publish
   `TurnEndedEvent`.

After the last slot (highest rank present, across all players, flattened in the 2–3
player case), the round moves to `ROUND_COMPLETION`, where:
- Any crown transfer pending from a killed/bewitched King/Emperor/Patrician that
  "resolves at end of round" is applied now, revealing that character card if it wasn't
  already.
- `GAME_END_CHECK` evaluates every player's city against the completion size (§8.1); if
  met, the game proceeds to final `ROUND_COMPLETION`→`GAME_END` instead of looping back
  to `ROUND_START` — note the triggering round is always finished first, which this
  flow already guarantees since the check happens only after all slots complete.

## 2–3 player flattening

In 2–3 player games each player owns 2 character slots instead of 1. The round's turn
order is still a single ascending-rank pass, but now iterates over the union of all
slots from all players (e.g., with 2 players holding ranks {2,6} and {1,4}, the call
order is 1,2,4,6 regardless of which player holds which). `TurnManager` builds this
order once per round from the resolved selections — it does not need separate logic
from the 4-8 player case beyond "iterate slots, not players."

## Character selection phase detail

Implemented entirely in `CharacterSelectionSystem`, driven by the tables in
`config/game_rules.json::selectionPhase` / `twoPlayerVariant` / `threePlayerVariant`.
State during this phase (`GameState::selection`) tracks: remaining face-down character
pool, face-up discard pile (public), face-down discard pile (hidden count only), and
each player's secret pick(s) so far. The crowned player is always the first to pick in
a round; the pass direction is fixed (left) per §3.
