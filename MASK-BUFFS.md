# Empress and General mask additions — complete (v10.128)

The mask buffs are user-confirmed and marked complete. Routine diagnostics,
including startup and temporary sword-audit output, are disabled by default.
The Empress chain-trap trial stays disabled after unreliable results. Requires
the inspected Windows x64 build and the existing shared
equipment/area-effect infrastructure. No DLL or game data is included.

`empressBrutalizeSlowMo=true` applies the native slowdown buff after an enemy
Brutalize kill while Empress is equipped. All added stealth/execution Vanish
triggers and the old invisibility option are removed. Free chains and General
effects remain. See [mask attack rewards](MASK-ATTACK-REWARDS.md), including the
native slowdown's AI-detection protection and gameplay test.

`empressExecutionElfshot=3` also restores three Elf-shot on successful execution
hits, capped by native capacity; zero disables it. It stacks with sword recovery
and requires `buffMaskOfTheEmpress=true`. See the same guide for native evidence.

Empress also has configurable [timed native chain-damage bonus](EMPRESS-CHAIN-CARRY.md)
for execution and Shadow Strike kill chains. This replaces the original chain
formula with one native Raider damage contribution.

## Behavior and configuration

```cpp
constexpr bool buffMaskOfTheEmpress = true;
constexpr bool buffMaskOfTheGeneral = true;
constexpr bool maskBuffDiagnostics = false;
```

Change settings in sow_settings.hpp, rebuild x64 and restart. Routine installation
messages require diagnostics; failure warnings remain visible. Equip each mask after loading;
if already wearing it, switch to another cloak and back for the first test.

Empress uses the timed chain-damage replacement described above. Its extra Focus costs and
Focus thresholds become zero for Chain of Shadows (chained Shadow Strike),
Wraith Execution (chained execution) and Wraith Chain (chained stealth kills).
This does not unlock skills, refund resources or waive the initiating attack's
native ammunition/Might costs. Other Focus drains, including aimed slow motion,
retain their native behavior. The change applies to the equipped player only.

General retains its native Consume/Drain-kill curse explosions. It additionally
requests the shipped curse explosion on native glaive-hit explosion events and
on plain, non-elemental Elven Light. Both Might levels and the plain low-hit-
counter/wide variants are covered. Freezing, fire and poison Elven Light are
excluded, as are the separate destructible-object explosion AOEs. The added
effect uses the mask's native curse AOE (450 engine units / 4.5 m radius),
alignment and eligibility; it does not bypass curse immunity or terror/rage rules.
The Elven Light explosion is an additional effect, not a replacement of Elven
Light or its branding extension. Already branded allies remain subject to the
native AOE alignment rules rather than being forced to receive Curse.

### General explosion visual trial — v10.148

The added glaive and plain Elven Light explosions now request the shipped
`fx\weapons\grenades\curse\curse_gren_explo.fxp`: black smoke, red flash/rings
and red dynamic light in the installed asset data. Live appearance is awaiting
testing. Rebuild and restart, equip General, and compare both Elven Light Might
levels and glaive hits. No extra asset installation is needed.

A checked hook at RVA `0x4EAD54` substitutes only the FX-path argument of these
specific native AOE requests, including a tick performed during construction.
Delayed requests are bounded to 64 entries, consumed once and expire after five
seconds. Exact caster/equipment, AOE root, tick and original FX-path checks are
required; failure retains the original visual. Curse gameplay, target collection,
radius and native FX placement remain unchanged. Consume/Drain explosions and
the melee-retaliation addition retain their existing visuals.

General also creates a curse explosion whenever a successful native melee hit
lands on the wearer (100% trigger chance). It uses the Darkest Armor's
`AI_HitPlayer` predicate plus the native attack's `M_Generic_Melee` category.
Projectile hits, missed attacks, damage previews and ordinary poison/fire ticks
do not trigger this addition. The explosion still obeys its native target,
alignment, immunity and state rules: 100% refers to requesting the explosion,
not guaranteed curse application to every nearby enemy.

Each successful player-attributed `Curse_DoT_NoRequiredBonusKind_NoRecoil` hit
against an enemy grants 1 Might while General is equipped. Player/allied targets
are excluded. The shipped Dark-set resource-gain record is reused, with its
quantity formula returning 1 only inside this synchronous grant. The normal
Dark-set poison bonus and its variables remain unchanged. Native meter limits
and notifications remain active. This is per native curse damage hit, not per
curse application or a custom per-frame timer. Damage from unrelated sources
does not grant passive Might.

Curse morale/fear is unchanged. Static data shows normal curse's initial
adjustment uses `Curse_LoseAllMorale` (normally -9999 for eligible grunts), weak
curse uses -3, ongoing adjustment defaults to zero, and the initial adjustment
excludes named enemies. These rules do not establish a general incremental fear
meter shared by every captain. The user chose to leave these rules native.

With General alone, the enabled native Machine glaive event becomes a curse
explosion. With an independent Machine/Threshing Sword contribution present,
the normal explosion is retained and a curse explosion is added. Native hit
limits and collision processing remain; empty swings do not create a new custom
damage proc. New curse AOEs cannot recursively create glaive explosions.

## Native findings

The official [July 2018 patch notes](https://store.steampowered.com/news/posts/?appids=356190&enddate=1531837285)
describe the masks' original successive-chain damage and Consume/Drain explosion
effects. The inspected GameDB affixes distinguish them explicitly:

| Mask | Exact native affix |
| --- | --- |
| Empress | `5Cape_5Lgnd_SetProp_Ringwraith_Nazgul_Sisters` |
| General | `5Cape_5Lgnd_SetProp_Ringwraith_Nazgul_ArPharzn` |

The alternate Sisters chain-trap affix is not treated as the regular Empress
affix. The optional [chain-trap trial](EMPRESS-CHAIN-TRAPS.md) enables its native
Wraith Stun behavior alongside the regular mask bonuses. The equipped
affix instance is observed through the existing FE68F0 hook; no item name or
appearance guessing is used. The new observer wraps the armor/Urfael observers
and restores them during removal.

Each chain has two separate float formulas:

| Chain | Resource charge | Focus availability threshold |
| --- | --- | --- |
| Execution | `InstantDrain_SloMoEnergy_CBChain` | `Value_SloMoEnergy_CBChain` |
| Stealth | `InstantDrain_SloMoEnergy_StealthChain` | `Value_SloMoEnergy_StealthChain` |
| Shadow Strike | `InstantDrain_SloMoEnergy_WrathDashCombo` | `Value_SloMoEnergy_WrathDashCombo` |

The native ResourceGain definitions reference the InstantDrain formulas.
`IsExecutionChain_Available` and `IsStealthChain_Available` use the corresponding
Value formulas as minimum Focus values. 30ECD8 resolves a stat-value option to
its formula, then calls 363DB0, which can return a cached value. The new policy
intercepts only those six exact formula identities for a live Empress variable
context, including cached answers. It returns zero without changing caches or
the underlying meter. If Wraith Burn's vulnerability module already owns the
363DB0 hook, it shares that hook through an optional policy callback; otherwise
it installs its own register-preserving query gateway. No second detour is
stacked at the same address.

The Machine sword affix `1Sword_5Lgnd_SetProp_Machine` contributes 1 to
`C_Machine_ExplodeOnGlaiveHit`. Glaive AttackPostData records pair that chance with
`5Lgnd_Machine_GlaiveExplode_AoE`. Native 2C732C processes the on-hit AOE/roll lists
and uses FDEFC to create an effect with the supplied hit transform. General adds
its own balanced +1 roll contribution through 1A2B314; 1A2B654 removes it before
native unequip. This follows the existing gear-resurrection lifecycle rather
than calling explosions from calculated/predicted damage.

77DADC reads the roll table at chance-manager+228 (16-byte entries, count+230,
owner+238). This is distinct from the ordinary chance-stat query table at +210.
The new code checks the roll entry before substituting the native glaive AOE.
If another positive contribution remains beyond its own +1, it retains the
original explosion too. Unreadable or mismatched entries retain the original
request. Generic unrelated AOEs retain their original arguments and result.

The curse record is `PC_CurseAoE_OnHoGKill`; its tick uses
`CurseAoE_OnPerfectCounter` and the Suladan decimate FX. The General's native
Consume/Drain procs use this same record. Plain Elven Light requests an extra
instance through the existing 15BD0C creation continuation after successful
native creation; it does not replace the Wraith Burn/Raise Dead creation policy.
The position factory also preserves its native return value when adding an
independent second effect. No GameDB record is patched or copied.

## Validation and first gameplay test

MSVC x64 C++20 /W4 /WX checks pass for full hooks.cpp with and without optional
command-rage recovery. Eight fixtures pass: mask buffs, gear resurrection,
Cheating Death, deferred recovery, Wraith Burn vulnerability, Raise Dead routes,
mask summon suppression and Elven Light branding. The new fixture covers six
free cost/threshold results, unrelated queries, stale player contexts, shared
formula dispatch, duplicate equipment notifications, balanced grant removal,
original observer forwarding, both AOE factory routes, plain/elemental filtering,
failed creation, Machine coexistence, unreadable roll fallback, recursion and
callback restoration. These fixtures use mocks; they do not establish live FX,
Focus UI or actual attack-event coverage.

Suggested test:

1. Equip Empress, perform each of the three purchased chain skills, and watch
   Focus across repeated links. Also try chaining with very little Focus. Change
   masks and confirm native costs return.
2. Equip General with a non-Machine sword. Land normal and repeated charged
   glaive hits near enemies; look for the curse explosion. Empty swings should
   not trigger it. Change masks and repeat.
3. Use plain Elven Light at one and two Might bars, then an elemental variant.
   Only the plain variants should add the new curse explosion. With branding
   enabled, use a captain or another eligible enemy to observe Curse, since
   surviving grunts can become allies through branding.
4. Optional: equip General with the Threshing Sword and check both explosion
   effects; remove General and confirm the sword's normal explosion remains.

## Curse application on stunned/knocked-down targets

On 2026-11-28 the user reported intermittent missing Curse from General glaive
and possibly plain Elven Light explosions, particularly on stunned/downed
enemies. The shared `PC_CurseAoE_OnHoGKill` tick uses
`CurseAoE_OnPerfectCounter`; its AttackData #441 has
`AllowAppliedStateChangeIfCannotInterrupt=false`. The inspected actor-hit path
at `0x1402EE746..0x1402EE77B` can skip applied-state processing when interrupt
eligibility and that property both fail, even though impact FX occurs. This is
a concrete explanation consistent with the report, not a live proof of the
failed branch. The narrow Wraith Burn exception did not cover General's curse root.

V10.70 adds a General-specific exception only at the verified incoming-property
call site. It requires a live equipped General grant on the source player, the
exact `PC_CurseAoE_OnHoGKill_Tick` / `CurseAoE_OnPerfectCounter` pair and matching
core, a distinct non-player actor with validated stats backreferences, and an
active `Stunned` or `KnockDown` state. Native true results remain true. It does
not change CanInterrupt, repeat hits, replay explosions, or bypass downstream
Curse immunity/chance/state guards. Other causes of failed application can remain.

With Wraith Burn enabled, a shared callback uses its existing hit/property
detours and a separate nested hit scope. The original Wraith Burn exception is
retained. With Wraith Burn disabled, the mask module installs its own checked
hit/property pair; it does not enable Wraith Burn gameplay. Mask buffs must be
removed before the shared Wraith Burn hooks, as `RemoveHooks()` already does.
Dynamic installation of Wraith Burn after the mask owns the standalone pair
is refused; rebuild/restart with the desired configuration instead.

Fixtures cover the General/equipment/site/tick/root/core/state/actor guards,
native-true preservation, mask unequip, standalone nested dispatch forwarding,
shared callback restoration and Wraith Burn hit-scope isolation. Actual game
installation and the new Curse application behavior remain unverified.

First test: wear General (re-equip it after startup), stun or knock down an
ordinary enemy grunt, and try glaive hits and plain Elven Light. Compare with
an unstunned enemy and with General unequipped. Keep Wraith Burn enabled for
the initial shared-route test; its normal behavior should remain intact.

If a path fails, enable maskBuffDiagnostics and share the equipment/cost/AOE
messages. Cost messages are printed once per formula per Empress application;
glaive/Elven Light messages appear only with diagnostics enabled. No live game
memory was accessed or modified while preparing this source patch.

## Native successful-hit rewards (v10.92)

`2DAC84` emits successful-hit events 15 for AI-source and 16 for player-source
attacks, setting source (+128), target (+158), attack (+68), hit (+1D9) and
type (+1D4). `2DB5DC` dispatches registered equipment procs; the added observer
runs after that dispatch and preserves its native return/register state through
the query gateway. It does not add/change the Darkest Armor's poison proc or
chance, and does not invoke the damage calculator to award resources.

Retaliation evaluates the shipped AI_HitPlayer predicate through `2787A8`.
Native category iteration (`2774E0`, `2774A8`, `2774B4`) verifies melee status.
The curse AOE uses the existing bridge creation trampoline with wearer source.
Curse Might calls native resource gain `E93AB0`; the formula at `363DB0` is
shared with the existing mask/Wraith Burn policies, including when only General
is enabled. `MightGain_PoisonTick` and `MightGain_Dark_PoisonTick` remain real
category-owned records; no persistent synthetic GameDB records are inserted.

Fixtures cover successful/missed and non-melee events, unrelated event types,
curse-vs-poison attribution, allied targets, stale equipment, recursion,
scope restoration, unequip and real detour/gateway install/forwarding/removal.
The prior mask/Wraith Burn/gear fixtures and full C++20 /W4 /WX checks pass.

Gameplay test: re-equip General after startup, allow a normal enemy melee hit,
then compare projectile hits; curse an enemy with some Might space available
and watch for tick gains. Repeat with General unequipped. If necessary enable
`maskBuffDiagnostics` for retaliation and curse-Might messages.

## Empress chain-trap trial (v10.93)

`restoreEmpressChainTraps` enables the separate shipped spectral-chain path on
the regular Empress mask; `empressChainDiagnostics` controls its binding and
first-path messages. Existing chain damage and free-chain costs remain active.
See [the trial guide](EMPRESS-CHAIN-TRAPS.md) for native gates, exact scope and
the in-game test. The alternate mask itself does not need to be acquired.
