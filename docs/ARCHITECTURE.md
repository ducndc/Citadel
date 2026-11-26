# Architecture

## 1. Layering

```
cli/        -> presentation only, no game rules
ai/         -> decision-making, talks to engine only through GameView + Action
systems/    -> orchestrates rules; the only layer allowed to mutate GameState
abilities/  -> one class per character ability + one per district effect, pure rule units
models/     -> plain data holders (Player, CharacterCard, DistrictCard, City, Deck<T>)
core/       -> Game (facade/FSM driver), GameState, GameConfig, GamePhase, Event bus
```

Dependency direction is strictly downward (cli → ai/systems → abilities → models →
core data types). `core` has no dependency on `cli` or `ai`. `models` never depend on
`systems`.

## 2. Hidden information model

`GameState` is the single source of truth and holds **everything**, including other
players' hands and secretly-selected characters. It is never exposed directly to AI or
CLI rendering for "other player" data.

`GameView` is a redacted, read-only snapshot built fresh for a specific
`viewerPlayerId` by `GameView::build(const GameState&, PlayerId viewer)`:

- The viewer's own hand, gold, city, selected character(s): full detail.
- Other players: gold (public per rules), city (public), **hand size only** (not
  contents), selected character **only if already revealed this round** (otherwise
  `std::nullopt`).
- Character selection phase: the viewer sees only cards that passed through their own
  hands; discarded-face-up cards are public; the face-down discard and other players'
  final picks are not visible until revealed.
- District deck: card count only, never the order/contents.
- Special per-card hidden state (Museum's tucked cards, a held Secret Vault) is treated
  like hand contents — hidden until end-game reveal.

This is the *only* channel `IPlayerStrategy` implementations (human or AI) can read
from — engine code never hands a raw `GameState&` to AI or CLI. This satisfies "AI
players must only access information a real player is allowed to know" structurally,
not by convention.

## 3. Core classes

- **`Game`** (`core/Game.hpp`): facade. Owns `GameState`, `GameConfig`, the systems, and
  the RNG. Exposes `runRound()` / `runUntilGameEnd()` and is driven by `main.cpp` (CLI)
  or the simulation harness.
- **`GameState`** (`core/GameState.hpp`): round number, `GamePhase`, crown holder id,
  bank (conceptually infinite — tracked only for display), `Deck<DistrictCard>`,
  `Deck<CharacterCard>` for the round, per-player `Player` objects, current round's
  turn order (`std::vector<CharacterSlotRef>`), discard piles, Tax Collector pool,
  pending-threat/warrant marker state.
- **`GameConfig`** (`core/GameConfig.hpp`): loaded from `config/*.json` at startup —
  chosen character cast, chosen unique district cast, player count, per-player
  human/AI + difficulty, RNG seed. Immutable once a game starts.
- **`GamePhase`** (`core/GamePhase.hpp`): the FSM enum from the spec (§7): `GameSetup,
  RoundStart, CharacterSelection, CharacterReveal, PlayerTurn, AbilityResolution,
  ResourceCollection, DistrictConstruction, TurnCompletion, RoundCompletion,
  GameEndCheck, GameEnd`. `PlayerTurn` is further subdivided internally (see
  `docs/GAME_FLOW.md`) because several abilities must resolve *before*
  `ResourceCollection` (Witch) or strictly *after* `DistrictConstruction`
  (Alchemist, Park, Poor House) — the coarse FSM phase is what's reported/observable
  externally; the fine-grained sub-steps live in `TurnManager`.
- **`Event`** (`core/Event.hpp`): a small closed set of event structs
  (`DistrictBuiltEvent`, `ResourceGatheredEvent`, `TurnStartedEvent`,
  `TurnEndedEvent`, `CharacterRevealedEvent`, `PlayerKilledEvent`,
  `PlayerBewitchedEvent`) plus an `EventBus` (subscribe/publish, synchronous,
  in-process — no threading). Used so reactive district effects (Tax Collector, Great
  Wall, Museum, Park, Poor House, Alchemist) don't need to be special-cased inside
  `TurnManager`; they subscribe once at game setup and react generically.

## 4. Models

- **`Player`**: id, name, gold, hand, city (`City`), `isHuman`, `isAlive` (reserved —
  Citadels has no permanent elimination, kept for forward-compat/testability), per-round
  `std::vector<CharacterSlot>` (size 1, or 2 in 2–3 player games) where each
  `CharacterSlot` holds `characterId`, `revealed`, `killed`, `bewitched`,
  `abilityUsedThisTurn`, `buildsThisTurn`. Modeling the slot per-character (not per
  player) is what makes the 2–3 player "two characters, two turns" variant fall out of
  the same turn-order machinery as the normal game instead of needing a parallel code
  path.
- **`CharacterCard`**: static data view over a `config/characters.json` entry (id, rank,
  name, timing, targeting, restrictions) plus the resolved `ICharacterAbility*`.
- **`DistrictCard`**: id (stable per physical card instance, not per name — duplicates
  of "Manor" are distinct instances), name, `DistrictType`, `buildCost` (mutable: the
  Artist can permanently +1 it), `isUnique`, `effectKey` (empty for basic districts),
  small instance-state blob (`beautified`, `tuckedCards`, `paidWithCardsThisTurn`,
  `builtThisTurnBy` — used by Alchemist's end-of-turn refund).
- **`City`**: owns `std::vector<DistrictCard>`, provides `hasDistrictNamed`,
  `countByType` (type-override-aware, consulting `effectKey=="countsAsChosenTypeForIncome"`
  and `"endGameChooseDistrictType"` via a passed-in resolver rather than hardcoding
  School of Magic/Haunted Quarter inside `City`), `totalBuildCost`,
  `effectiveDistrictCountForCompletion` (Monument counts as 2).
- **`Deck<T>`**: shuffle(rng), draw(n), returnToBottom(card), `size()`. Used for both
  the district deck and (per-round) the character deck.

## 5. Systems (the only mutators of `GameState`)

- **`CharacterSelectionSystem`**: implements all of §3 (8-char/9-char tables, rank-4
  exception, 7-player rule, 2p/3p variants) from `config/game_rules.json`. Pure
  function of `(GameState&, GameConfig, RNG&, player decisions)` → mutates
  `GameState::currentRoundSelections`.
- **`ResourceManager`**: gold bank math, district deck draw/keep/return, validates
  insufficient gold / empty deck / already-acted-this-turn.
- **`ConstructionManager`**: validates and applies builds — cost, duplicate-name
  (consulting the Quarry exemption), per-turn build-limit (consulting
  Architect/Navigator/Scholar/Seer overrides and the Stables/Trader "doesn't count"
  exemptions), alternate payment methods (Necropolis/Framework destroy-to-build,
  Thieves' Den card-payment, Cardinal borrowing).
- **`AbilityManager`**: looks up the active character's `ICharacterAbility` by id and
  invokes it at the declared `timing`; also owns dispatch of `IDistrictEffect` reactive
  hooks registered on the `EventBus`.
- **`TurnManager`**: drives the per-round ascending-rank loop (§4, §4.1 for 2–3p),
  calling the above systems in the fixed sub-order from `docs/GAME_FLOW.md`.
- **`ScoringManager`**: implements §8 end-game scoring as a pure function
  `(const GameState&) -> std::vector<PlayerScoreBreakdown>` — no mutation, fully unit
  testable in isolation from turn flow.

## 6. Ability & effect system (data-driven, extensible)

Two parallel small registries, both keyed by the string ids already present in the
JSON config, so **adding a new character or district needs no engine changes** — only
a new JSON entry plus (if it has unique behavior) one new small class registered by id:

```cpp
class ICharacterAbility {
public:
    virtual ~ICharacterAbility() = default;
    virtual AbilityTiming timing() const = 0;
    virtual void resolve(AbilityContext& ctx) = 0; // ctx exposes the acting player,
                                                     // GameState&, RNG&, and a callback
                                                     // into IPlayerStrategy for any
                                                     // decisions the ability needs
};
// registered: std::unordered_map<std::string /*characterId*/, std::unique_ptr<ICharacterAbility>>
```

```cpp
class IDistrictEffect {
public:
    virtual ~IDistrictEffect() = default;
    // Effects are reactive (subscribe to EventBus) and/or scoring-time
    // (contribute to ScoringManager) and/or passive query hooks (type-override,
    // build-limit exemption). An effect implements only the hooks it needs via
    // optional virtuals with empty default bodies - not every effect needs every hook.
    virtual void onDistrictBuilt(EffectContext&, const DistrictBuiltEvent&) {}
    virtual void onTurnEnd(EffectContext&, PlayerId) {}
    virtual void onEndGameScoring(EffectContext&, PlayerId, PlayerScoreBreakdown&) {}
    virtual std::optional<DistrictType> typeOverride(const EffectContext&) const { return std::nullopt; }
    virtual bool exemptFromBuildLimit() const { return false; }
    virtual bool allowsDuplicateNamed() const { return false; }
};
// registered: std::unordered_map<std::string /*effectKey*/, std::unique_ptr<IDistrictEffect>>
```

Mechanically-identical rank variants share one `ICharacterAbility` implementation
parameterized at construction (e.g. a single `NobleIncomeAbility` class, constructed
with `{resource: Gold, mustTakeCrown: true}` for King, `{resource: Card, mustTakeCrown:
true}` for Patrician, and composed with a `ForcedCrownTransferAbility` decorator for
Emperor) instead of 27 near-duplicate hand-written classes — this is what satisfies
"abilities as independent components" (§4.2) without an unmaintainable class count. Ids
that need genuinely unique logic (Assassin, Witch, Magistrate, Thief, Spy, Blackmailer,
Magician, Wizard, Seer, Warlord, Diplomat, Marshal, Tax Collector, Queen, Artist,
Alchemist, Cardinal, Abbot) get their own class; the simple "N gold per district type (+
flat bonus / + crown)" family (King, Patrician, Bishop, Merchant, Trader, Architect,
Navigator, Scholar) is generated from 2–3 small composable building blocks.

## 7. AI interface

See `docs/AI_DESIGN.md` for the decision model and difficulty tiers. The headline
constraint repeated from the spec: every `IPlayerStrategy` entry point receives a
`GameView`, never a `GameState&`, so an AI (or a human CLI prompt, which implements the
same interface) is structurally incapable of reading hidden information.

## 8. Error handling

- Illegal player actions (insufficient gold, duplicate district, wrong phase, invalid
  target) are rejected via a `Result<T, GameError>`-style return (no exceptions for
  expected rule violations — only for programmer-error invariant breaks, e.g. an
  out-of-range player id). CLI and AI layers must check and loop/report rather than the
  engine ever silently clamping/guessing player intent.
- `GameConfig` validation (player count range, cast completeness, player-count-specific
  character restrictions from §3.4) happens once at `GAME_SETUP` and fails fast with a
  descriptive error rather than at some arbitrary later point mid-round.
