# Fell Rider beast bonuses — complete (v10.128)

While the regular Mask of the Fell Rider is equipped, beasts reached by player
Elven Light are sent through the native SetBrand action instead of that tick's
normal attack. This is an independent option; it does not require or enable
the existing Elven Light Orc-brand feature.

```cpp
constexpr bool fellRiderBeastDomination = true;
constexpr bool fellRiderBeastBonuses = true;
constexpr float fellRiderNearbyDamagePercent = 50.0f;
constexpr float fellRiderBeastRangeMetres = 20.0f;
constexpr float fellRiderSmallBeastWrath = 20.0f;
constexpr bool fellRiderStackDamage = false;
constexpr bool fellRiderWrathFeedback = true;
constexpr bool fellRiderDiagnostics = false;
```

The current package matches the user's local 50% damage setting; stacking remains
off. `fellRiderDamage` can change it during play.

Use all files in the current package, rebuild x64 C++20 and restart.
The mask buffs are marked complete. Routine startup/conversion/reward diagnostics
are disabled; explicit console tuning/status replies and failure warnings remain.
Re-equip the mask after loading
so its affix application is observed. The original elemental-graug summon bonus
remains. The Empress chain-trap trial remains disabled, matching the user's
current project setting. No new key binding is added.

`fellRiderAttackSummons=true` additionally requests friendly spiders on successful
stealth hits and friendly ghuls on successful execution hits. It is independent
of the Elven Light conversion and damage/Wrath bonuses. See the
[mask attack rewards guide](MASK-ATTACK-REWARDS.md) for scope, counts and testing.

## Nearby-beast rewards

With the mask equipped, an **allied** standard beast dying within 20 metres of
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

While at least one living standard beast is within the same range, Talion's
finite positive calculated damage gains a single **50%** multiplier. This aura
counts friendly or hostile beasts; only the death reward is ally-only. More
beasts do not stack the damage bonus by default. With `fellRiderStackDamage=true`,
the percentage is added once per nearby living beast: at 50%, two give +100%
(2x total damage), three give +150% (2.5x), rather than multiplying by 1.5 for
each beast. Dead/out-of-range beasts do not count. Healing and other actors' damage remain
unchanged. The multiplier applies to player-attributed damage calculations,
including damage-over-time where the native source is Talion, rather than only
melee attacks. Native defenses can still reduce or reject an attack afterward.

The three float settings control the damage percentage, shared radius and small
beast Wrath reward. `fellRiderBeastBonuses` controls both new rewards separately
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

`fellRiderDamage` accepts a finite percentage from 0 to 10000; 0 disables only
the damage bonus. `fellRiderStacking` switches the same per-beast additive rule
as the configuration boolean. Changes affect subsequent damage calculations
without re-equipping and reset to hooks.cpp defaults after restarting. Commands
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

The user reported the earlier beast buffs working; ghul/spider Elven Light
conversion remains untested. The new pulse and stacking need gameplay testing.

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
