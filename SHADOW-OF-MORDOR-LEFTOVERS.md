# Shadow of Mordor remnants in Shadow of War

Current status: [Wraith Burn](WRAITH-BURN.md) is completed/user-confirmed through
v10.57, with diagnostics disabled by default. [Elven Light branding](ELVEN-LIGHT-BRAND.md)
is a new v10.58 prototype using the native SetBrand action on eligible hit victims;
it does not simply enable the orphaned legacy tick or BrandTargetOnHit property.
The original read-only findings below are historical evidence.

Read-only investigation, 2026-11-19. Evidence is from the inspected SoW executable
and shipped `game.gamedb`; build identity is in [DISCOVERIES.md](DISCOVERIES.md).
No items were granted, abilities enabled, or plugin/game memory changed.

Follow-up: [the experimental effect-only prototype](WRAITH-BURN.md) initially
reused an Elven Light cast with F7 held without granting the legacy item. The user
confirmed v10.24's blue burst and balefire, and v10.25's removal of poison.
v10.26's native Undead_OnFire overlay was tested: green revenant flames stack
with orange fire. v10.27 disables it and uses the full normal Elven Light radius
from the first retained tick; the user confirmed the range/timing improvement.
Later captures confirmed exact fire-root GPU ownership. v10.35 adds an
experimental private Wraith-palette override for GPU/model flames; its visible
blue Wraith Burn rendering and unchanged ordinary orange fire were confirmed
by the user on 2026-11-20. The static findings below remain
distinct from observed prototype behavior. The v10.36 animation/AOEOnStart trial
failed in game. v10.37's startup-scoped override also failed to change playback.
v10.38's gated playback trial produced no attributed playback and blocked early
effect creation. v10.39 restored tested v10.35 behavior. v10.40 instead uses
F7 + Raise Dead as the trigger, preserving that ability's native animation and
timing while substituting its resurrection AOE. Normal Raise Dead burning is
now user-confirmed but intermittent. The v10.41 audit shows accepted knocked-
down targets even when fire fails, including unmasked casts. v10.42 observes
the later native hit gates. Instant activation remains deferred. See
[the scoped implementation and test](WRAITH-BURN-CAST-START.md).

## Findings

| Candidate | What remains in SoW | Confidence / practical meaning |
| --- | --- | --- |
| Wraith Burn | GroundKillAoE skill item, player nodes, attacks, expanding AoE, knocked-down/stunned filtering and dedicated ground-fire FX reference | Strong surviving implementation data; current usability and original visuals untested |
| Bright Lord Flash Brand | An orphaned area-brand tick and attack with BrandTargetOnHit enabled | Useful component, but not a verified complete copy of Flash Brand |
| Lord of the Hunt Ghûl domination | Three DLC_GhulBrand_GroundKillAoE records and a hit action setting the victim as a player follower | Strong DLC-specific remnant; no incoming typed record references found to the three outer AoEs |
| Old Wraith Flash upgrades | PS_Wraith_Flash_1/2 and corresponding skill definitions | Mostly disconnected legacy records; distinct from the active Elven Light skill family |
| Deadly / old-game trait migration | Quirk_Deadly plus a NemesisForge/FirebirdFactionTrait mapping to Picker_Deadly | Explicit old-game migration data survives; not proof a particular live Orc obtained the trait legitimately |

The two remembered abilities are [Wraith Burn](https://shadowofwar.fandom.com/wiki/Wraith_Burn)
and [Flash Brand](https://shadowofwar.fandom.com/wiki/Brand), the latter used by
Celebrimbor in The Bright Lord DLC. The identification is historical context;
the implementation findings below come from the local SoW files.

## Wraith Burn: a substantial retained chain

The strongest match is not named WraithBurn in the attack records. It is:

```text
Inventory/Skill/Skills:PSS_GroundKillAoE
  -> Inventory/Items:PS_GroundKillAoE

Combat/Node:PC_GroundKill_AoE_Auto / PC_GroundKill_AoE_KBM
  -> Combat/Pool:PC_GroundKill_AoE
  -> Combat/Attack:GroundKillAoE_HC_Low / Medium / High
  -> Combat/AOE:GroundKillAoE_Lvl1 / Lvl2 / Lvl3
  -> Combat/AOE/Tick:GroundKillAoE_HC_*_T*
  -> Combat/Attack:GroundKillAoE_Tick_HC_*
  -> Combat/Category:GroundKill_AoE
```

Evidence that this is more than a coincidental name:

- The attack requires the inventory predicate CSP_GroundKillAoE, which checks
  PS_GroundKillAoE, and a charged hit counter. Low/medium/high variants remain.
- The initiating attack consumes the charge and references an animation named
  `PL_AOE_KDKill_HeadUp`.
- The outer AoE has TickDelay approximately 0.2 and staged tick records. For
  example, the low tier expands from raw radius 100 to 500 over five ticks.
- Those ticks explicitly include `KnockedDownAndStun_All` and living targets.
- Their category applies `Wraith_OnFire_OnGround_100Pct_long`: BaseChance 1,
  duration 10–15, and flag `Wraith_OnFire_KnockedDown`.
- The dedicated FX record Player_Wraith_AOE_Ground_Fire references
  `fx/characters/player/wraithability/aoe_ground_kill/wa_aoe_ground_kill_onfire_in.fxp`.
- Skill UI data references `fellthefallen.tex`; the skill references the
  `fellTheFallen` preview movie. The old action alias AA_Chord_WraithBurn also
  survives.

The nodes are still referenced from current WraithAoE-related nodes and several
DLC player-node families. Their input predicates use internal actions
`CombatHidden03` and `CombatKBM02`; these are not a recommendation to bind an
arbitrary physical key or assume it will avoid current input conflicts.

The item/skill is present in broad player skill-setup data, but this does not
establish that it is equipped, available in the current skill tree, or reachable
through the current input configuration. Granting its item alone has not been
tested. Its data damage formula also includes modern damage/immunity checks and
an initial value of 180; do not assume it retains SoM's exact instant-kill rules.

The pool's predicate contains a zero raw Chance value, but EvaluateRandomChance
is false. That zero alone must not be mistaken for proof the pool is disabled.

## Important caveat: Wraith fire is partly repurposed

The legacy state names do not guarantee blue fire in SoW.
`Combat/States/Definitions:Wraith_OnFire` and its knocked-down counterpart use
`Combat/Buffs:WraithOnFire_DOT`. That buff sets both `IsOnFire` and `IsPoisoned`,
and is referenced by poison buff predicates and poison objectives.
Some WraithFire explosion records point to poison FX assets; other old fire
state records are used by drakes/graugs and current attacks.

Consequently, the GroundKillAoE chain is strong evidence of the old mechanic's
survival in data, but not proof its original blue-fire presentation survives
unchanged. FX paths were read as references; asset availability and rendering
were not tested.

The executable still registers `WraithFireFXContext` at RVA `168598C`, within
the schema construction at `840434`, and contains a WraithFire-related field
handler at `19C773C`. These demonstrate retained native support for the data
vocabulary, not that an intact SoM ability can simply be called by name.

## Flash Brand: an area-domination component, not yet an intact ability

The most relevant chain found is:

```text
Combat/AOE/Tick:SBrnd_AoE_Brand
  -> Combat/Attack:Atk_SBrnd_AoE_Brand
  -> _StructuresCombatAttackData:#6006
       BrandTargetOnHit = 1
```

The tick has raw radius 600, selects living, unnamed Orcs, and references the
attack. The attack excludes already-branded targets and uses categories
Rune_SBrnd_AoE_Brand and PC_BrandApply_Generic. Its animation record references
an Orc morale recoil rather than a complete player casting animation.

This is real area-branding configuration, not merely a text label. However:

- No incoming typed database references were found to the outer tick. The attack
  is referenced by that tick, but a complete triggering outer AoE/cast chain was
  not identified.
- The SBrnd and Rune names suggest a Shadow Brand/rune connection; they are not
  sufficient to identify this as the original Bright Lord implementation.
- The executable retains a MaxBrandAOE field schema, registered by `16FAD78`
  through constructor `898F94`. A runtime consumer for that specific legacy
  field was not established in this pass.

The current PC_WraithAoE pool contains 16 normal/fire/freeze/poison variants.
A scoped walk through their attacks, AttackData, AoEs, ticks and categories
covered 112 records and found no nonzero directly authored branding fields in
that chain. This is a defined search scope, not proof that no script or generic
native mechanism could ever add branding.

It looks feasible to investigate reusing the existing area-brand attack in a
new optional Elven Light effect. That would be a new integration requiring
eligibility, allegiance, captain-exclusion, input and runtime tests; it is not
currently a verified one-boolean restoration.

## Lord of the Hunt: Ghûl branding

The three `DLC_GhulBrand_GroundKillAoE_Lvl*` AoEs contain ordinary ground-kill
ticks excluding Ghûls, alongside a separate Ghûl-branding tick. That tick reaches
`DLC_GroundKillAoE_BrandGhul_Tick`, whose ActionsOnAttackHit_Target includes
`Combat/Actions/SetPlayerFollower:True`.

This closely matches the [Lord of the Hunt version of Wraith Burn](https://shadowofwar.fandom.com/wiki/Wraith_Burn),
which brands Ghûls. The explicit follower action makes this a particularly
recognizable DLC remnant. No incoming typed references were found to the three
outer AoEs. Runtime reachability and Ghûl follower behavior remain untested.

## Other legacy records and false friends

`PS_Wraith_Flash_1/2`, `PSS_Wraith_Flash_1/2` and their UI/prerequisite records
remain. The old skill definitions have no incoming typed references in the
inspected database, and their UI records lack the descriptive content of the
active skill family. Do not conflate these with PSS_WraithFlash_Parent and
Child1/2/3: those current records lead to Elven Light previews and its poison,
freeze and fire upgrades. An old internal name can remain in an active skill.

Likewise, CombatMaster naming is spread throughout current class, equipment,
reward and skill-challenge data. Its presence alone is not evidence that a
secret SoM-only class can be restored.

Deadly has a more explicit historical link:
`NemesisForge/FirebirdFactionTrait:Quirk_Deadly` maps to
`Faction/Traits/Picker:Picker_Deadly`. The trait also retains an item, buff,
boolean and damage formula references. Its scalar constant's raw value is 0.5,
but that value alone does not establish the final multiplier without following
the formula. This finding does not change defender-repair policy.

## Evidence and reasonable next step

Record extracts, incoming typed-reference results, scoped Elven Light graph and
selected IDA disassemblies are retained under `work/som-leftovers/`.
`work/research_som_leftovers.py` reproduces targeted record/reference extracts.
No incoming typed references means exactly that: scripts, string-based lookups,
native lookups and external assets can evade that test.

Wraith Burn is the best restoration candidate from this pass because its cast,
eligibility, AoE and effect data form a substantial surviving chain. The next
step would be a narrowly scoped probe of the item/input gate and native attack
selection, followed by a controlled local test with stunned ordinary grunts.
Flash Brand's area-branding component is a second candidate, with more assembly
work needed to integrate it into a player cast. Neither feature was enabled.

The subsequent paired capture passed combat/type gates on both failure and
success. v10.43 adds passive applied-fire chance and state-flag compatibility
observations; a knockdown-transition timing difference is a lead, not a proven
cause. See WRAITH-BURN-RAISE-DEAD.md for the exact observations.

The v10.43 paired capture observes no fire-chance/flag call on failure; both
are allowed on retry. v10.44 traces earlier reaction/state-list dispatch. No
state compatibility or probability denial has yet been measured on failure.

Correction after v10.44: the user reports lasting flames despite zero scoped
counters. These counters do not prove ignition failure. v10.45 adds victim
fire-event correlation outside tick TLS and native flag snapshots; no gameplay
fix is inferred from the zero counts.

The 2026-11-22 static dive identified the native incoming property
`AllowAppliedStateChangeIfCannotInterrupt`. Retained GroundKill roots leave
it false, so non-interruptible Shadow Strike reactions can skip applied-state
dispatch despite passing target/damage gates. See
[the static report](WRAITH-BURN-STATIC-ANALYSIS.md). No gameplay change was made.

v10.46 implements the native state-only property route for tracked Wraith Burn
hits on the four verified Shadow Strike KD reactions. Diagnostics are optional;
the native hit and downstream state guards remain. Fixture/compiler validation
passed; the new gameplay trial awaits in-game confirmation. See
[current Wraith Burn behavior](WRAITH-BURN.md).

v10.47 changes modified mask casts to burn only: exact wight spawn requests
are omitted and the old-wight cleanup AOE is replaced directly with one burn.
Normal mask casts without F7 keep summons/doubling, cleanup and resurrection.
The confirmed Shadow Strike state-only route remains unchanged.


The user confirmed the v10.47 mask policy works. v10.48 adds independent
one/two-bar radius settings in metres. The new [damage separation analysis](WRAITH-BURN-DAMAGE-SEPARATION.md)
traces normal and legacy Wraith DoTs: the latter retains poison flags, balefire
damage formulas and shared Fire limit groups. It is not a clean independent
element. Current gameplay continues using normal fire with private blue visuals;
no immunity bypass or damage change is included.


v10.49 optionally restores the native Wraith fire/poison combination. It adds
a temporary all-source elemental vulnerability using query overrides and
private native formula-entry evaluation, while extending owned blue-palette
tracking to the balefire loop. This supersedes the fire-only default above;
the prior mode remains configurable. See [scope, validation and limits](WRAITH-BURN-VULNERABILITY.md).
