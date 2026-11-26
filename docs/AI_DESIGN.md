# AI Design

## 1. Interface

```cpp
class IPlayerStrategy {
public:
    virtual ~IPlayerStrategy() = default;

    virtual CharacterId chooseCharacter(const GameView& view,
                                         const std::vector<CharacterId>& offered) = 0;

    virtual Action chooseAction(const GameView& view) = 0;

    // Generic extension point for every other in-turn decision an ability or
    // construction step needs (assassination target, Thief's name, Wizard's chosen
    // card, Warlord's destroy target, bribe-or-not, discard selection, etc.). Kept
    // generic rather than one virtual per character so the interface never grows when
    // a new character/district is added in config only.
    virtual Decision decide(const GameView& view, const DecisionRequest& request) = 0;
};
```

`Action` (returned by `chooseAction`) is the player's primary resource choice
(`CollectGold` / `DrawCards`) bundled with an optional build intent for that turn, since
a human player picks both in one UI interaction; AI strategies may also defer the build
decision to a subsequent `decide()` call with `DecisionRequest::Kind::ChooseBuild` if
easier to implement incrementally — both paths are legal, `ConstructionManager` doesn't
care which call produced the build.

`DecisionRequest` is a tagged struct: `{Kind kind; std::vector<Option> legalOptions;
/* context fields relevant to kind, e.g. threatening player id, gold shortfall */}`.
`Decision` wraps the chosen `Option` (or "decline" for optional abilities). Every
concrete `IPlayerStrategy` (human CLI prompt, Easy/Normal/Hard AI) implements the same
three methods; `legalOptions` is always pre-filtered by the engine to only legal moves,
so a strategy can never be asked to validate rules itself — it only ranks/selects among
already-legal options.

**Hidden information enforcement**: `decide`/`chooseAction`/`chooseCharacter` only ever
receive a `GameView`, which is per-viewer-redacted (see `ARCHITECTURE.md` §2). This is
true for every difficulty tier and for the human-backed strategy alike, so there is a
single code path to audit for information leaks rather than one per AI tier.

## 2. Difficulty tiers

All three tiers are implemented as separate `IPlayerStrategy` classes sharing a small
`AIHeuristics` helper library (hand value estimation, opponent city-size tracking from
`GameView` public info, character-income estimation) rather than one class with an
if/else ladder — this keeps each tier's code honest about what information/heuristic
depth it actually uses, and makes "no fake AI behavior presented as completed strategic
AI" auditable per-class.

### Easy (`EasyAI`)
- `chooseCharacter`: uniform-random among `offered`.
- `chooseAction`: uniform-random between the two legal resource actions.
- `decide`: uniform-random among `legalOptions`, except it never declines a `must`-use
  ability (engine already excludes "decline" from `legalOptions` for mandatory
  abilities, so this falls out naturally rather than needing special-casing).
- Builds whenever a random affordable hand card doesn't duplicate an existing district
  name.

### Normal (`NormalAI`)
- `chooseCharacter`: scores each offered character by a static heuristic
  (current gold, hand composition by district type, hand size) — e.g. prefers
  Architect/Merchant when hand is large and gold-poor, prefers Warlord/Bishop-family
  when it already holds matching-type districts for passive income — and picks the
  top-scoring option (not purely greedy — weighted random among the top 3 to avoid
  total predictability, since Hard AI will specifically model "what would Normal/Easy
  pick" for opponent-character-guessing).
- `chooseAction`: picks Gold if it can afford something useful in hand this turn or
  next; otherwise Draw.
- Build choice: greedy by "most expensive affordable card that doesn't stall diversity
  bonus progress" — tracks which of the 4 basic types it's still missing and weights
  those higher.
- Uses abilities whenever their immediate numeric payoff (gold/cards gained) is
  positive; does not model opponents for targeting decisions (e.g. Assassin/Thief pick
  the character the Normal AI itself would most want to deny, not a modeled guess of
  who holds it).

### Hard (`HardAI`)
- Maintains a per-round **belief distribution** over which remaining character each
  opponent is likely to hold, built from: what's publicly known to be discarded, each
  opponent's visible gold/city/hand-size trend turn over turn, and a model of what
  Normal/Easy-style heuristics would pick in their position (reusing `AIHeuristics`
  scoring as the "opponent policy model" rather than inventing a second heuristic set).
- `chooseCharacter`: a weighted scoring model combining (a) the character's economic
  value given its own hand/city, (b) assassination/theft risk *this* character would
  expose it to based on the belief distribution over who holds Assassin/Thief/
  Blackmailer, and (c) progress toward completing its city first (tracks all
  opponents' `districtsBuilt` count from `GameView` public info to estimate race
  position).
- Targeting abilities (Assassin/Thief/Spy/Warlord/etc.) use the belief distribution:
  e.g. Assassin targets the rank most likely (by belief weight) to be held by the
  opponent closest to winning, not a fixed rank.
- Construction: evaluates unique-district synergies already in its own city (e.g.
  owns Factory → prioritize cheap-further unique districts; owns Wishing Well →
  prioritize additional unique districts) via a small per-district synergy weight table
  rather than generic "most expensive" greediness.
- Still bounded by the same `GameView`/`legalOptions` contract as the other tiers — the
  belief model is Hard AI's own bookkeeping built from public information across turns,
  not a backdoor into `GameState`.

## 3. Testing implications

- `EasyAI`/`NormalAI`/`HardAI` must be constructible with an injected RNG (same
  `std::mt19937`-family engine used by the rest of the engine) so simulation runs are
  reproducible given a seed, per the project's testing and simulation requirements.
- `HardAI`'s belief-model state is itself unit-testable in isolation (given a fixed
  sequence of public events, assert the belief distribution updates as expected)
  without running a full game.
