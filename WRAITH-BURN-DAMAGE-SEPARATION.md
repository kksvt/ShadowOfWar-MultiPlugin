# Wraith Burn: independent damage and immunity research

Static IDA and shipped game.gamedb analysis, 2026-11-22. Addresses refer to the
inspected x64 build at image base 0x140000000. This is a feasibility report,
not an implemented immunity bypass. v10.48 adds only configurable cast radii.

## Latest follow-up

v10.50 adds register-preserving query wrappers after two native inventory-event
crashes and routes owned Wraith primary-body FX through the proven normal-fire
assets. Native combined gameplay and private formula evaluation remain. See
[the crash/visual report](WRAITH-BURN-CRASH-FIX.md). Runtime validation is pending.

## Implementation status

v10.49 implements an experimental broad debuff with restored native Wraith
poison. The follow-up investigation established a private formula-entry
evaluation path that avoids modifying native caches. See [the implementation
and test guide](WRAITH-BURN-VULNERABILITY.md). The analysis below describes the
pre-implementation findings; no runtime success is claimed for the new mode.

## Finding

Wraith Burn-specific damage and immunity handling looks feasible. There are
separate native DoT records and a per-instance tick selection/dispatch path.
However, simply restoring the stock Wraith-fire state would restore poison
and balefire behavior. A fully independent status is a larger change than
applying a damage multiplier or making the existing flames blue.

Current code substitutes OnFire_KnockedDown for Wraith_OnFire_KnockedDown inside
the owned burn application. The palette override is visual. Consequently,
current lasting damage and resistance are ordinary-fire gameplay.

## Verified record chains

| Stage | Ordinary fire | Retained Wraith fire |
| --- | --- | --- |
| State | OnFire_KnockedDown | Wraith_OnFire_KnockedDown |
| Buff, state field 20 | OnFire_DOT | WraithOnFire_DOT |
| DoT, buff field 84 | OnFire | WraithOnFire |
| Tick attack, DoT field 9 | OnFire_DOT_Tick | WraithOnFire_DoT_Tick |
| Attack-core damage formula, field 107 | DmgForm_DoT_FireNatural_AI_PC | DmgForm_DoT_Balefire_Poison_Shared |

Both DoT records have a 0.5-second field-10 interval. The ordinary buff adds
IsOnFire. The Wraith buff adds **both IsOnFire and IsPoisoned**. Both state
definitions use LimitGroups:Fire and Fire_OnFire_GroupLimit_Kill. The ordinary
buff also references Bip_OnFire_AOE; the Wraith buff has no field-70 propagation
AOE. State compatibility and transition links remain shared with fire.

The Wraith tick includes FireWraith_DoT_Tick and FireWraith_DoT_Gear categories.
The former references the poison-tick equipment Might gain and
Resurrection_Balefire; the latter references FireWraith_DoT damage and
OnFire_LongDur. Reusing that attack without checking these paths could preserve
poison-related gear/kill interactions even if IsPoisoned were removed elsewhere.

## Fire immunity is not one check

Inventory Item_Immune_Fire uses Trait_Item_Immune_Fire modifications:

- IsImmuneFire = true.
- Float_Env_Burning_OnFire_CHANCE and Float_Env_Burning_OnFireKD_CHANCE receive -1.
- Float_ResistMod_FireNatural_PCT receives 1.

Item_Resistant_Fire separately sets IsResistantFire and modifies both ignition
chance variables. These records establish distinct ignition and resistance
inputs; they do not establish that every fire attack consults every input.

Applied-state chance function 0x1402DE498 checks category exclusions and optional
required buffs, reads base chance, evaluates an optional formula using target
and source stats, then applies a matching chance modifier. Its result can be
rejected before insertion. A base chance of 1 alone is not proof of immunity
bypass. The retained Wraith applied-state record has base chance 1 and duration
10-15 seconds, but downstream compatibility and chance handling still exist.

The ordinary damage formula calls Oper_DmgAll_DoT_FireNatural, whose inputs
include Env_Fire_PrevDmg_x_DiffScalePCT and Check_AllResistFireNatural_PCT.
The resistance graph includes Float_ResistMod_FireNatural_PCT through
Oper_AllResistant_EnvFire_PCT, difficulty fire resistance, outpost immunity and
resistance, healing-from-fire, and equipment defenses. This report does not
claim a complete algebraic reconstruction of that evaluator.

The legacy Wraith formula is explicitly a shared balefire/poison formula. It
contains a Trait_ImmunePoison_AND_ImmuneFire_Target zero-damage branch, both
fire and poison mortal-vulnerability branches, the same ordinary-fire DoT
operation, fire/poison equipment zeroing, and both fire/poison healing paths.
It is therefore not an independent resistance-free damage formula.

Multiplying the final G_CalculateDamage result cannot recover damage that
was already reduced to zero. Bypassing ignition alone also does not establish
that lasting ticks damage an immune captain.

## Native DoT identity and dispatch

| Function | Observed responsibility |
| --- | --- |
| 0x14019D894 | Find/reuse or allocate a DoT instance, then initialize it |
| 0x14019DA2C | Store its configured DoT record at instance +0x38 and initialize timing |
| 0x1402E76B8 | Update active instances, collect ready tick packets, then dispatch them |
| 0x1402E78B4 | Check timing and choose the tick attack from the configured record |
| 0x1402E7828 | Build a ready packet; copy record to packet +0x50 and attack to +0x58 |
| 0x1402E7BA4 | Dispatch that packet through the native attack path |

The packet and active instance are different layouts. Do not treat packet
+0x58 as a field of the persistent DoT instance. The execution path reads
packet target stats at +0x20, optional source at +0x48, and tick attack at
+0x58. It dispatches via 0x140EADE70 for absent/self source or 0x1402EE394 for
the other-source branch. Group matching in creation can reuse an existing
instance, so instance refresh/ownership collisions need explicit handling.

These are useful static attribution points, not a complete callable ABI or
a validated new hook. Decompiled register-derived arguments are incomplete in
places. Assembly/signature validation is required before implementing them.

## Proposed implementation boundaries

1. Identify Wraith Burn-owned applications and their lasting DoT instances,
   including refresh/reuse and cleanup. A victim-only boolean is insufficient:
   later ordinary fire on that actor must retain ordinary damage and immunity.
2. For owned applications only, handle the relevant ignition and compatibility
   decisions. Do not remove a captain's immunity trait or change shared stats.
3. Route owned ticks through a distinct damage policy before ordinary-fire
   resistance zeroing. Make its damage scale independent. Retain native source,
   kill credit and unrelated scripted/death safeguards. A private attack/formula
   record or validated scoped formula override is a candidate, not yet proven.
4. Decide how overlapping normal fire, propagation, healing, gear procs, death
   attribution and shared Fire limit groups should behave. Full status isolation
   may require distinct buff/state data as well as distinct damage ticks.

No new shared-record writes, tick hooks, immunity exceptions or damage scaling
are included in v10.48. The next implementation should first establish precise
instance ownership and mixed ordinary/Wraith fire behavior, then test a known
fire-immune captain alongside an ordinary-fire control. Native state rejection
and scripted protections remain unresolved until that runtime validation.

## Follow-up: restoring poison and comparing both scopes

The requested design now permits native poison/balefire gameplay while retaining
blue visuals. That removes a major objection to restoring Wraith_OnFire states
and WraithOnFire_DOT. This follow-up is research only; no plugin sources change.

### What the terror lead established

Fear_Terrified has no field-51 stat modification record. Its reverse references
include FearTerror_OrFireProtection and FearTerror_OrPoisonProtection, but tracing
those predicates leads to Terror_Fire/Terror_Poison catalyst definitions. The
TerrifiedOrMounted variants lead to Fear_Burning/Fear_Poison catalysts. These
links are not evidence of a general two-element immunity-disable API; they also
control whether fear reactions should trigger. No such reusable selective API
was established in this dive. Giving Fear_Terrified itself would add native fear
semantics rather than just an elemental debuff.

The existing defender repair explicitly removes immunity traits/items and adds
mortal weaknesses under its separate policy. It is not a temporary suppression
mechanism suitable for direct reuse here.

### Native readers and the formula-cache complication

IDA and assembly identify these additional candidates:

| Address | Verified behavior |
| --- | --- |
| 0x140276AEC | Evaluate variable predicates, select source/target stats and compare bool/int/float values |
| 0x1402783E8 | Bool reader wrapper; use actor stats or record default |
| 0x1401E48DC | Read an indexed bool value from a 24-byte entry table |
| 0x140362114 / 0x140362144 | Float reader wrapper and indexed float-value reader (80-byte entries) |
| 0x140363DB0 | Read indexed float-formula results from 64-byte entries; recalculate when dirty |
| 0x140362688 | Recalculate a float-formula entry and store its result/clear dirty flags |
| 0x140362C34 | Evaluate arithmetic operation inputs, including nested variables/formulas |

The formula cache matters: changing a variable only during one call may cause
a nested resistance formula to cache a bypassed result. Conversely, a previously
cached resistance result may ignore an overridden variable reader entirely.
Thread-local scope alone does not solve either problem. An implementation must
avoid contaminating those caches and handle existing cached results.

Overriding a final resistance-formula query can avoid editing its cache, but
blindly returning 1 would also discard the other defenses/healing/difficulty
contributions in that formula. That is broader than ignoring the two ordinary
immunity traits. A selective solution needs a validated alternate evaluation or
a dedicated damage policy preserving the other desired modifiers. Suppressing
only IsImmuneFire/IsImmunePoison is insufficient because float resistance and
chance modifications remain.

### Comparison

**Wraith-only bypass:** enter a validated source/target scope for the initial
GroundKill application and for owned WraithOnFire DoT packets. Override only
the relevant elemental checks/results within those scopes. The existing packet
dispatch at 0x1402E7BA4 exposes the DoT record and attack, making this practical
to investigate without a global damage override. A registry must additionally
establish player-cast ownership; the Wraith record name alone is not ownership.
Reentrant unrelated attacks must clear the scope. Cache handling and any gates
outside that dispatch still need validation.

**Temporary vulnerability to every source:** keep a live-identity registry from
accepted Wraith Burn application until the actual Wraith state/buff ends. The
same relevant queries could be overridden for those actors regardless of attack
source. It avoids per-hit ownership checks after activation, but still needs
cache-safe resistance handling, initial-application scope and accurate expiry.
All sources would then exploit the loss of immunity. Removing native inventory
items and later restoring them is another possibility, but must account for
counts, derived grants, concurrent changes and despawn; it is not automatically
the simpler route. Neither approach needs to edit stored captain traits.

Both scopes remain realistic. The broad debuff is simpler in attribution, while
the two share most of the immunity/query and lifetime work. Restoring poison
makes a native Wraith DoT implementation substantially more attractive; it does
not eliminate the formula-cache problem.

The blue implementation also needs adjustment: its current ownership probe
accepts only OnFire and OnFire_KnockedDown and the ordinary orc_onfire_loop FX
path. Merely removing the gameplay flag substitution would leave restored
Wraith states outside that visual ownership filter. Native Wraith FX paths and
expiry must be checked before promising identical blue body flames.

Recommended prototype sequence: restore/verify native Wraith poison and blue
ownership first, then validate a cache-safe immunity policy with an unaffected
ordinary-fire control. Broad versus Wraith-only eligibility can be chosen after
that shared mechanism works. Test immunity before/during/after burn, refresh,
overlap, failed application, death and world reload. No runtime success or
complete immunity bypass is claimed by this static follow-up.
