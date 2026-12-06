# Fell Rider beast bonuses — v10.136

## Execution animation prediction

The Fell Rider hit multiplier remains in the damage calculator. Native attack
selection also has a separate `PredicateDamageFormulaWillKill` evaluator at
`140ED78B0`: it calls `14064F24C` directly and compares target health minus that
formula result with zero, then compares this outcome with `RequiredValue`.
It does not call `G_CalculateDamage`, so it previously omitted the beast bonus.

The reported `PC_Bip_Standing_InstaKill_Lvl2_F_Countered` attack explicitly uses
`DmgForm_Plyr_A_Execution_Lvl2_KillCheck_False`, a nonfatal presentation event and
a target-health minimum of 10. Its prediction could succeed while the boosted
hit subsequently killed the captain. A paused read confirmed that the reported
target still resolved to its actor and had zero health. This is separate from
the other preview callers of `G_CalculateDamage`.

[sow_fell_rider_kill_prediction.hpp](sow_fell_rider_kill_prediction.hpp) now scales
the formula result only at that predicate's verified return address `140ED7915`.
It reuses the actual damage multiplier and its equipment, source, beast, range,
configuration and finite-value checks. The native true/false predicate decision,
immunities, other animation requirements and actual hit remain native. Other
callers of the formula evaluator are unchanged. This adds no second multiplier
to the hit and does not change shared database records or target health.

The lifecycle table installs this bridge after Fell Rider rewards and removes
it before that provider. Both entry and caller signatures must match; an install
failure appears as `[Hooks] Fell Rider kill prediction: install failed`.
With `fellRiderDamageDiagnostics` enabled, startup reports `kill-prediction bridge
installed` and prediction lines end with `phase=kill-prediction`; hit-calculator
lines use `phase=damage-calculation`. These are calculations, not measured health
loss. A bonus can still change if beasts enter/leave range or die between the
prediction and the actual hit.

Retest ordinary one- and two-bar lethal executions and chained executions while
the aura is active, then a clearly nonlethal execution. The offline fixture
exercises a real detour/trampoline and the exact native call-site return address,
including corrected lethal/nonlethal comparisons, native other callers, runtime
tuning, NPC/equipment/range exclusions, invalid results, signature refusal and
removal. It does not simulate the game's animation engine.

While the regular Mask of the Fell Rider is equipped, beasts reached by player
Elven Light are sent through the native SetBrand action instead of that tick's
normal attack. This is an independent option; it does not require or enable
the existing Elven Light Orc-brand feature.

```cpp
constexpr bool fellRiderBeastDomination = true;
constexpr bool fellRiderBeastBonuses = true;
constexpr float fellRiderNearbyDamagePercent = 100.0f; // Overall species-weight scale.
constexpr float fellRiderBeastRangeMetres = 100.0f;
constexpr float fellRiderSmallBeastDamagePercent = 5.0f;
constexpr float fellRiderCaragorDamagePercent = 15.0f;
constexpr float fellRiderGraugDamagePercent = 50.0f;
constexpr float fellRiderDrakeDamagePercent = 100.0f;
constexpr bool fellRiderSwordGlow = true;
constexpr float fellRiderSmallBeastWrath = 20.0f;
constexpr bool fellRiderStackDamage = true;
constexpr bool fellRiderWrathFeedback = true;
constexpr bool fellRiderDiagnostics = false;
constexpr bool fellRiderDamageDiagnostics = true;
```

The current package uses additive species weights within 100 metres. The
overall scale is 100%, meaning the listed values apply unchanged.
`fellRiderDamage` can scale all weights during play; it no longer specifies a
uniform per-beast bonus in this configuration.

Use all files in the current package, rebuild x64 C++20 and restart.
The weighted aura and mask bonuses have been confirmed in game. The execution
prediction fix below still needs an in-game retest. Routine feature diagnostics
are disabled; dedicated Fell Rider damage diagnostics remain enabled.
Re-equip the mask after loading
so its affix application is observed. The original elemental-graug summon bonus
remains. The Empress chain-trap trial remains disabled, matching the user's
current project setting. No new key binding is added.

`fellRiderAttackSummons=true` additionally requests friendly spiders on successful
stealth hits and friendly ghuls on successful execution hits. It is independent
of the Elven Light conversion and damage/Wrath bonuses. See the
[mask attack rewards guide](MASK-ATTACK-REWARDS.md) for scope, counts and testing.

## Nearby-beast rewards

With the mask equipped, an **allied** standard beast dying within 100 metres of
Talion requests native Wrath recovery, regardless of who killed it. A graug or
drake requests enough to fill the native Wrath meter; other supported beasts
grant 20 Wrath units. Native capacity, restrictions and meter notifications
remain. This reacts to new death events, not nearby corpses. Orc/Olog follower
deaths do not qualify. Arena-disabling exclusions in the native ally-death
predicate remain.

`fellRiderWrathFeedback=true` requests the native Wrath-meter pulse after the
reward measurably increases the meter. No pulse is requested for duplicate,
rejected or fully capped gains. This is the game's meter effect, not a numeric
"+20 Wrath" toast; visibility still follows the native HUD's enabled state and
FX availability. It does not change the reward amount or grant it twice.

Living standard beasts in range contribute **5% per ghul/spider, 15% per
caragor, 50% per graug and 100% per drake**. This aura counts friendly or hostile
beasts; only the death reward is ally-only. The weights add, rather than multiply
each other: one of each plus a spider gives +175%, or 2.75x total damage.
`fellRiderStackDamage=false` selects the strongest single nearby species bonus.
Dead/out-of-range beasts do not count. Healing and other actors' damage remain
unchanged. The multiplier applies to player-attributed damage calculations,
including damage-over-time where the native source is Talion, rather than only
melee attacks. Native defenses can still reduce or reject an attack afterward.

The float settings control species weights, their overall scale, shared radius
and small-beast Wrath reward. `fellRiderBeastBonuses` controls both rewards separately
from Elven Light domination; equipment tracking remains available if domination
is disabled. A zero damage percentage disables just the damage bonus; zero small
beast Wrath disables just that reward, retaining full graug/drake recovery.
No Slaughter aura, ally health drain or mount stamina change is installed.

### Console tuning

With debug commands enabled, type these in the plugin console and resume play
for the queued command to execute:

```text
fellRiderDamage 50
fellRiderStacking on
fellRiderStacking off
fellRiderStatus
```

`fellRiderDamage` accepts a finite percentage from 0 to 10000; 100 applies the
configured species weights, 50 halves them, and 0 disables only
the damage bonus. `fellRiderStacking` switches the same per-beast additive rule
as the configuration boolean. Changes affect subsequent damage calculations
without re-equipping and reset to sow_settings.hpp defaults after restarting. Commands
cannot enable a feature disabled at installation. Beast allegiance rules,
radius and Wrath rewards remain as configured.

Presence uses a bounded 256-beast cache observed through native NPC buff
application, seeded from the existing actor cache when available. It validates
actor handles/backlinks, health, death flags and 3D distance; presence is refreshed
at most every 250 ms. Actor cleanup invalidates entries. This avoids a world or
army scan, but an actor never observed by these paths cannot activate the aura.
The death-event reward also validates its target directly, so it does not depend
on the proximity cache having observed that beast first. Each cached actor
identity can receive one death reward; native cleanup or a new handle resets it.

For the first test, equip the mask with low Wrath and let an allied caragor die
nearby, then repeat with a graug/drake. Compare damage near a living beast and
away from all beasts. Diagnostic messages report requested rewards and aura
transitions, without logging every hit. Actual meter behavior and each species'
native death-event delivery need gameplay verification.

The earlier beast buffs were reported working. The v10.130 species weights,
100-metre radius and new visual/domination additions need gameplay testing.

## Damage diagnostics

`fellRiderDamageDiagnostics=true` independently enables `[FellRiderDamage]`
output in the asynchronous debug console and OutputDebugString. It does not
enable beast conversion, reward, sword ownership or other mask diagnostics.
It is enabled in the current package; set it false in sow_settings.hpp and rebuild
when finished testing.

Aura lines report ghul, spider, caragor, graug and drake counts, each group's
unscaled percentage contribution, base sum, strongest weight, overall scale,
stacking mode, effective bonus and radius. They follow the existing 250-ms cache
refresh and print when composition, scale, mode or effective bonus changes,
rather than on every frame. Re-equipping resets the summary deduplication.

Damage lines report the attack-definition name, target character type/stats,
input damage, effective bonus, multiplier, output and non-finite fallback.
These are each eligible positive player calculation while Fell Rider is worn,
including a zero bonus when no beasts qualify. Healing, zero/non-finite inputs,
foreign sources, unequipped masks and a disabled percentage retain their normal
early returns. No hard entry quota is applied. The values describe the plugin's
calculated multiplier; they do not measure actual target health loss.

For example, one ghul, one spider, one caragor, one graug and one drake produce
`activeBonus=+175.00%`; an input of 100 logs `multiplier=2.7500 output=275.000000`.

## Sword indicator and intensity

`fellRiderSwordGlow=true` shows a private sword effect when the actual nearby
beast bonus is positive, including while idle. It clears when beasts die/leave
range, the mask is removed, or the player dies. Cache refresh can take 250 ms.
V10.132 assigns Fell Rider the **red blade and black/red smoke** (palette 5).
Empress receives the blue blade and dark-purple smoke previously used by Rider.
The purple trail uses neutral palette 7 tinted RGB (0.025, 0.001, 0.06); it does
not imply a purple blade palette. Both trails disable their green diffuse
contribution. No global shader, texture or palette is edited.

Both masks scale blade strength by
`1 + min(3, log2(1 + activeBonusPercent / 100))`: +100% gives 2x visual strength,
+300% gives 3x, and +700% or more reaches the 4x visual cap. This curve changes
cosmetics only. Trail RGB brightness samples this value when its draw is first
created; it no longer updates an existing draw's tint as the bonus changes.
Empress retains its accumulated streak behavior with the new colour scheme.
The native Might bridge follows the currently active mask indicator and restores
ordinary Might visuals afterward. One shared controller avoids competing hooks.

Each trail draw receives one override through a temporary material handle,
released before its FX callback returns. The native draw retains the parameter
block. The 64-entry cache stores identities only, and game-thread cleanup makes
no native handle calls. Retaining those handles until activation cleanup was
removed after the render-queue crash investigation; see
[the crash note](MASK-SWORD-CRASH.md). Colour, brightness and stability still
need gameplay confirmation.

## Unbroken beasts

While Fell Rider is worn, the native caragor/graug/drake broken-or-perk clauses
accept an observed, live beast of the matching species. These are the Feral
set's graug/drake clauses and the caragor Shadowmount equivalents. Native
PredicateStatPredicateTarget passes subject variables as A2 and attacker
variables as A3; the override requires A3 to match the live mask wearer.
No beast's IsBroken flag, player's Feral gear ownership, or GameDB is modified.
Mounted-state, graugapult, range, skill, navigation and other clauses still run.

This extends native domination/Shadow Dominate/Shadowmount selections that use
those clauses; it does not invent an animation or target-selection route for
ghuls/spiders. Elven Light already dominates unbroken supported beasts of all
those species, including ghuls/spiders. Native domination needs gameplay testing
for each mount type. It shares the existing Empress predicate detour when
available; otherwise it owns a signature-checked gateway and restores it on exit.

## Scope and first test

Normal, freezing, fire and poison Elven Light are supported, at both Might levels
and with their native radii, timing, target collection and cast costs. Only the
standard beast recipient's hit changes: the attack handler is skipped before
damage or elemental states are applied. Orcs, Ologs and captains retain their
usual behavior; healing ticks, Wraith Burn, AI Talion and other skills forward
unchanged. The optional Orc-brand feature remains disabled in the current config.

Explicit native character types cover caragors (`Warg_*` standard variants),
graugs (`Troll_Cave/Rare/Tame/Fire/Poison/Ice/Legendary`), drakes (`AI_FellBeast`),
ghuls/matrons/spitters (`Goblins`, `Goblin_Rare`, `Goblin_Spitter`), and AI spiders
(`Spider_AI`, `Hunting_Spider`, `Spider_Drone`). Story Carnan variants, player
spider, bait/cages/projectiles and other names are not guessed by substring.
Roster-registered, dead, invalid or guarded actors are not converted. Recognized
beasts with failed actor validation receive no native hit from this policy.
Already branded beasts are not rebranded and also receive no native hit.

First test one ordinary caragor, then a graug/drake, then ghuls/spiders if available.
Observe health before/after and whether they turn friendly and attack enemies.
Optional diagnostics print the exact character type and confirmed/unconfirmed native
branded flag. Conversion is immediate at the hit handoff. If it is unconfirmed,
this handler still skips the Elven Light attack; it does not damage the target
as a fallback. Other attacks, existing damage-over-time effects, allied attacks
and world hazards remain able to damage it. No resurrection of dead beasts.

Native AOE filtering still applies before our callback, including range/height,
alive/alignment and any tick-specific exclusions. A distant airborne drake or
an actor never collected by the native AOE is not scanned or pulled in globally.
Native branding is not a promise of
permanent following, extra mount controls or preservation through region unload;
ghul/spider behavior still follows the native AI. No custom follower AI is
installed by this feature.

## Native evidence and implementation

Elven Light ticks have broad target collection and hand off their selected
recipients through `1402E6534` to `1402E6BFC` before damage/effect execution.
The module participates in the existing hit-policy continuation and handles
only an exact player tick list and a live equipped Fell Rider affix
`5Cape_5Lgnd_SetProp_Ringwraith_Nazgul_Hmrhand`. Equipment instance, definition,
player/actor backlinks, stat variables and manager are revalidated.

`140E8B5C0` is the shipped Combat/Actions/SetBrand true action. Its null-source
branch is supported explicitly and avoids the player's ordinary brand-target
whitelist. `1406853F0` performs the native brand operation using the local player
for allegiance/AI changes; `140685124` performs the remaining native updates.
This feature uses that native operation on validated standard beast NPCs; it does
not write alignment, roster entries or the branded flag manually. It checks the
actor handle/backlinks and reads the resulting branded flag for confirmation.

Existing DB examples establish beast branding paths: Shadowmount has
PC_Shadowmount_BrandWargs_AOE, the old ghul effect has
DLC_GroundKillAoE_BrandGhul_Tick, and Blade of Galadriel has
PLBoG_Ranged_BrandBeasts_AOE. Spider/ghul summon data includes player-follower
alignment and AI setup. These establish engine support, not proof that every
species behaves correctly through this new Talion trigger.

The hook shares Wraith Burn's dispatcher, the optional Orc-brand dispatcher,
or General's standalone curse dispatcher. If none owns it, it installs its own
signature-checked dispatcher. A small optional continuation in General retains
its curse scope when it owns the native hook with Wraith Burn disabled. Removal
unwinds Fell Rider before the dispatcher/equipment providers. No shared GameDB
records, damage formulas or global brand restrictions are modified.

The new reward module observes the native event dispatcher at `1402DB5DC` before
its existing listeners. It filters event type 20 using the shipped
`Kill_AnyAlly` predicate through `1402787A8`, then applies its standard-beast and
distance filters. The donor `5Armor_4Epic_Command_OnFollowerDie` links
`ProcDef_WrathRecover_AllyDie` to `Wrath_OnAllyDie` (resource type 10, Wrath).
`140E93AB0` grants that native resource. Only its synchronous quantity evaluation
of `Oper_Wrath_OnFollowerDie` is overridden; unrelated formulas are forwarded.
Large-beast recovery reads the native meter maximum rather than assuming 100.
The damage bonus is applied in the existing final damage hook.

For visual feedback, `140100930` forwards meter values and its pulse flag through
`14188B478` to `1404AABE4`. Native regeneration passes true; the resource-grant
path passes false. The new code signature-checks the HUD function and requests
that same pulse with the actual post-grant value and native maximum, only when
Wrath increased. It does not replay the meter setter or write meter memory.
If the HUD signature is unavailable, rewards continue without extra feedback.

NPC observation/cleanup share the command system's hooks when present; event
and formula policies share the General/Wraith Burn owners when available.
Otherwise signature-checked private gateways are installed. Removal unwinds
these continuations before their providers. No shared GameDB records are edited.

## Passive mount stamina clarification

The earlier research candidate is a mounted bonus, not an aura around Talion.
`6Light_Beast_MightRegen_Mount` enables `Mount_HasRegenStamina`; the native
Mount_RegenStamina_Equipment operation adds Mount_RegenStamina_Equip_PerSec,
whose value is 2, in the mount/caragor/graug/drake stamina formulas. This is
mount stamina rather than Talion's Might. The affix's separately named Might
float is not the rate used by that formula. There is no nearby-beast AOE in
this particular bonus. This mount-stamina research candidate remains unimplemented.

## Validation

Behavior fixtures cover equipment/unequip/duplicate/stale bindings, all supported
species, no native hit or health change on handled beasts, elemental variants,
refused branding, invalid/dead/registered actors, already allied recipients,
recursion, unrelated source/tick/body forwarding and optional Orc branding.
Actual PolyHook tests cover standalone/shared dispatcher ownership, General's
standalone curse scope, removal and signature refusal. Existing Elven Light and
mask fixtures pass. Full hooks C++20 /W4 /WX checks pass in ordinary and optional
command-rage configurations. The user reports the earlier beast buffs working;
ghul/spider conversion remains untested.

V10.97 adds fixtures for damage scope/range/dead actors, native-capacity Wrath
requests, ally-only death filtering, other-killer support, duplicate/reentrant
events, formula isolation, equipment-only tracking, all four actual standalone
detours, provider sharing/removal and partial-install failure unwinding. Existing
Fell Rider, mask and General reward fixtures and both full-hooks compiler checks
pass. V10.98 additionally verifies additive two-beast stacking and live tuning,
runtime input bounds/unavailable refusal, native HUD-call float/bool ABI and
actual-gain/capped/duplicate feedback filtering. Console regressions pass. New
stacking and HUD feedback still need gameplay testing.
