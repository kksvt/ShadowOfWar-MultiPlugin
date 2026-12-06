# Wraith Burn — v10.57 / Olog blue body effects

**Completed for the requested scope**, confirmed by the user through v10.57:
blue Orc/Olog body flames, Olog ignition, native duration, Curse/Rage handling,
Fury/Ground Finisher retention and mask behavior. Y remains the modifier.

v10.58 sets wraithBurnDiagnostics=false in hooks.cpp. Routine console/debug/file
logging and the optional Wraith audit hooks are disabled; gameplay, ownership
tracking and private blue-palette hooks remain active. Existing limitations
around scripted interactions and native clears are documented in the linked
guides. The new [Elven Light branding prototype](ELVEN-LIGHT-BRAND.md) is separate
and has its own temporary diagnostic setting.

The sections below preserve implementation evidence and earlier test context.

v10.57 extends owned body-FX path mapping to the native Olog entry/loop assets,
so their fire can receive the existing private blue palette. Gameplay files,
Y binding and native durations are unchanged. The prior Olog test confirmed
standing ignition and approximately its sampled lifetime, but showed green
balefire. See [Olog colour follow-up](WRAITH-BURN-OLOGS.md). Live colour verification
of this addition is pending.

v10.56 routes owned Olog hits to the supported standing Wraith fire flag; their
native setup does not support the KD variant used for Orcs. Original duration,
Y binding and finisher retention remain. See [Olog evidence and test](WRAITH-BURN-OLOGS.md).
This addition requires live verification.

v10.55 adds scoped Ground Finisher/Fury/Ground Drain clear protection and changes
the packaged binding to Y. Existing owned-burn timers are retained without
reignition. See [evidence, scope and gameplay test](WRAITH-BURN-FINISHERS.md).
The prior user capture retained its Wraith flag for exactly its sampled 10.656
seconds; it contained no deferred reactions and did not establish Curse timing.
The new finisher extension still requires live verification.

Source-only Windows x64 build. Rebuild and restart. Grab-release ignition and
blue body flames are user-confirmed. Two v10.52 burns on a fire-enraged captain
ended at approximately their native sampled durations (13.7 and 10.0 seconds).
That capture did not exercise the secondary-fire omission, so it does not prove
that omission caused the improvement.

v10.54 gives the active owned Wraith state priority over ordinary reaction
candidates, including KnockDown before Curse. Death, interactions and scripted
state families remain native. Curse buffs/damage remain. Native expiry restores
normal selection. Direct flag clearing is not intercepted. Live verification
is pending. See [transition protection and exceptions](WRAITH-BURN-CURSE.md)
and [lifetime diagnostics](WRAITH-BURN-LIFETIME.md).

The earlier initial fire-enrage replacement/duration/FX handling remains.
Rage itself stays native. See [original evidence and limits](WRAITH-BURN-RAGE.md).

Hold **Y through native Raise Dead** to substitute retained GroundKillAoE.
Raise Dead supplies the animation, timing and Might cost. One/two-bar radii default to 6.5/9 metres and are configurable independently. Elven Light is not intercepted. Without Y, Raise Dead retains its
normal behavior. With the High King mask, Y casts now omit wight summons and
replace the cleanup AOE directly with one burn. Existing wights are not cleaned
up by that cast. Without Y, normal mask summons/doubling, cleanupOldGhosts and
added resurrection retain their existing behavior. The user confirmed the v10.47 mask change works in game.

## Crash and green-flame follow-up (v10.50)

Both recent dumps show the same native inventory-event fault. A small query
hook failed to preserve R11 as expected by its native caller. The affected
query policies now use a tested register-preserving x64 wrapper. Owned Wraith
body entry/loop effects also request the known normal-fire assets before the
private blue palette is applied; native poison gameplay remains. See [dump
evidence, scope and next test](WRAITH-BURN-CRASH-FIX.md).

## Native poison and vulnerability (v10.49)

The default `wraithBurnNativePoisonAndVulnerability=true` restores native
Wraith fire/poison while applying the private blue palette to its owned body
flames. Affected live Orcs/Ologs receive a temporary all-source fire/poison
immunity debuff while their native Wraith fire lasts. Traits remain intact;
resistance formulas are evaluated in private entry copies. There is no new
damage multiplier. Set false to keep the previous fire-only mode.
See [implementation, limits and first test](WRAITH-BURN-VULNERABILITY.md).

## Range configuration (v10.48)

In sow_settings.hpp, set:

```cpp
constexpr float wraithBurnOneBarRangeMeters = 6.5f;
constexpr float wraithBurnTwoBarRangeMeters = 9.0f;
```

Both values are **radii in metres**, not diameters. Rebuild x64 and restart.
These settings affect substituted Wraith Burn ticks only. Native Raise Dead,
Elven Light, Might cost, timing and ordinary fire are unchanged. Each created
cast snapshots its radius, which is used from its first native tick. There is
no requirement for the two-bar setting to exceed the one-bar setting.

Install accepts the two values after the key and diagnostic arguments, with
backward-compatible 6.5/9 defaults. Non-positive or non-finite values, including
overflow when converted to native centimetres, reject installation. The gameplay
install log is v7 and prints the configured radii. Large radii can increase the
native candidate workload; no practical maximum has been measured.

The range settings do not change damage. v10.49 adds the optional native
poison/vulnerability mode described above. See [damage separation research](WRAITH-BURN-DAMAGE-SEPARATION.md)
for the verified normal/Wraith DoT chains and implementation limitations.

## Retained Shadow Strike fix

A failed immediate Shadow Strike burn accepted its KnockDown victim and passed
damage/type checks, but skipped applied-state dispatch. Its target reaction
was non-interruptible. The native incoming property
`AllowAppliedStateChangeIfCannotInterrupt` provides a state-only route and was
false on all retained burn roots. See the
[static analysis](WRAITH-BURN-STATIC-ANALYSIS.md) for the verified branch/data.

v10.46 supplies true for that property only at the verified ordinary actor-hit
read site, inside a tracked player burn dispatch, with the exact incoming
GroundKill Low/Medium/High core and a live Orc target in KnockDown playing one
of these reactions:

- AI_Bip_PC_Sync_WraithDash_KD_Standing_B
- AI_Bip_PC_Sync_WraithDash_KD_Standing_F
- AI_Bip_PC_Sync_WraithDash_KD_OnGround_L
- AI_Bip_PC_Sync_WraithDash_KD_OnGround_R
- AI_Bip_Grabbed_Release_F (v10.51)

The native getter is still called once. Existing true answers stay true;
nonmatching calls retain their answers. Nested unrelated dispatches clear the
permission and restore the outer scope on return. The target is revalidated
at the property read. The native hit is forwarded exactly once, with all six
argument slots and its boolean return preserved. Downstream state/block,
chance and compatibility guards remain active. No shared record, native
CanInterrupt/sync decision, hit-once list or damage value is edited.

The gameplay feature now owns the 1402E6BFC dispatch detour and the new
1402EFA34 property-getter detour. Optional diagnostics wrap the shared dispatch
continuation, without another hook at the same address. The exception operates
with diagnostics disabled; hooks.cpp needs no new initialization call.

The user-confirmed private blue palette bindings are retained and extended to
the restored Wraith-fire body loop in v10.49. The new combined effect requires
in-game confirmation. Ordinary fire remains on its native visual path. The small impact
burst is separate from lasting flames. Expiry/corpse rendering and prolonged
stress testing have not been separately established for this new trial.

## Controls and current test

1. Find ordinary enemy grunts in a local area. Avoid existing poison for the
   fire-only comparison. Have enough Might for Raise Dead and a nearby corpse
   so a native resurrection cast is available. Begin without the mask.
2. Knock down or stun living enemy grunts with non-lethal Shadow Strike. Hold
   **Y** while using the normal **Raise Dead** input; keep Y held through the
   cast. Y alone does not cast.
3. Check whether lasting body flames become blue/cyan rather than orange.
   The small blue impact burst is separate and already worked before this build.
4. If practical, compare a nearby enemy set on fire by an ordinary source.
   Its flames should stay orange. Check the corpse is not raised by the modified
   cast. Without Y, confirm ordinary resurrection still works.
5. Repeat at both Might levels with the mask: Y casts should burn without
   spawning wights or invoking old-wight cleanup. Summon wights with a normal
   no-Y cast first, then check that a burn does not dismiss them. Normal mask
   casts should still summon/double wights, raise corpses and honor cleanupOldGhosts.

Expect `[WraithBurn] v6 installed; ... modified mask casts omit summons/cleanup` and
`blue palette v1 installed`. Successful native bind requests log:

```text
blue palette queued component=GPU ...; LUT=1 balefire=0
blue palette queued component=model-actor-clone ...; LUT=1 balefire=0
```

The standalone model route uses `component=model`. These messages prove that
the scoped binding call was issued; the visible result must be checked in game.
If the result is still orange or mixed, include those lines and describe which
components changed. Logs go to the debug console, OutputDebugString and
`%TEMP%\SoW-WraithBurn.log` when diagnostics are enabled.

The old packet/command-field probe is disabled while the blue trial is enabled.
Ownership tracking remains active independently of diagnostic capture windows.
With wraithBurnDiagnostics enabled, expect `mask-audit v6 installed` too.
First try an immediate burn after non-lethal Shadow Strike, at each Might level.
When the scoped exception is used, diagnostics print `state-only exception`.
That line proves the property was overridden, not that downstream fire succeeded.
Compare with an ordinary delayed cast and no-Y resurrection. If fire still
fails, include that line and the existing native-stage observations. Include `lifetime-audit`, `pre-fire-audit`, `fire-audit`, `hit-audit` and `mask-audit` lines; see the
routing document for their interpretation. Either equipment configuration is useful.

## Configuration

In sow_settings.hpp:

```cpp
constexpr bool enableWraithBurn = true;
constexpr int wraithBurnModifierKey = 'Y';
constexpr bool wraithBurnDiagnostics = false; // Complete; enable only for investigation.
constexpr bool wraithBurnBlueFire = true;
```

Set `wraithBurnBlueFire=false` to return to tested fire-only visuals. With
diagnostics enabled this restores the observation-only packet probe. The tested Undead_OnFire overlay was green and
stacked with ordinary fire; its hook/configuration were removed in v10.61. Set `enableWraithBurn=false` to disable the entire
prototype. Changes require rebuilding and restarting.

## Gameplay retained

- The selected resurrection AoE of an identified player's modified Raise Dead
  becomes GroundKillAoE_Lvl1 or GroundKillAoE_Lvl3. Twelve exact attack roots
  cover both Might levels, ring size, fear and mask variants. Exact picker
  outputs cover grunts, named Uruks, Ologs and monsters. Animation, native Might
  cost and separate summon actions remain native. Native timing is retained;
  instant activation is deferred.
- Native stunned/knocked-down eligibility, immunities, damage and hit-once
  processing remain active. The plugin does not force every nearby enemy to burn.
- Each tracked tick uses the cast's full radius: 650/900 engine units (6.5/9 m).
  Nested unrelated ticks retain their normal radius and item-query answers.
  These are the existing Wraith Burn radii; Isildur's Ring resurrection limit
  and larger resurrection radius do not multiply the burn effect.
- Only the tracked Wraith_OnFire_OnGround_100Pct_long application substitutes
  OnFire_KnockedDown for Wraith_OnFire_KnockedDown, retaining native duration.
  It uses ordinary OnFire_DOT/IsOnFire without adding IsPoisoned. Existing poison
  can still combine with fire naturally. Other balefire requests are preserved.
- A scoped query exemption supplies PS_GroundKillAoE without granting or saving
  the item. Delayed AoE tracking is identity-checked, bounded, and expires after
  ten seconds of wall time; long pauses can end that temporary exemption.

## Blue visual implementation

The stock emissive texture array contains blue/cyan Wraith palette slice 1.
Both the GPU fire material and parented flame-model material expose
`k_fBalefire` and `k_fFireLUT`. The trial requests 0 and 1 respectively using
new native material-override handles. It adds no poison gameplay state.

Only the exact `orc_onfire_loop.fxp` root belonging to a Wraith Burn victim is
eligible. Reciprocal native root handles, actor/stats/state-manager identity,
group headers and the bounded parent/attachment walk must validate. Actor-only
matches do not authorize recolouring. Up to 64 live tracked victims/roots are
retained; unresolved or exhausted ownership leaves ordinary visuals in place.
New fire roots can only be claimed during the scoped state application or a
three-second per-victim grace period. Established roots retain their identity
checks for the native effect lifetime; an old victim is not eligible indefinitely.

- GPU: native 1B9538 binds the original particle parameters first. The trial
  appends its private palette block through that owned draw object's native
  C8 binding, preserving the shared cached parameters and stock textures.
- Actor-backed model: the owned wrapper represents a separate cloned rendering
  actor. The trial binds only to that clone, checks it differs from the source,
  and preserves any already-occupied clone override slot. Inherited draw-side
  appearance references remain untouched.
- Standalone model: a private overlay is added once when its owned wrapper is
  created. Creation before root registration can leave this route unmodified;
  no actor-only fallback or repeated per-frame override allocation is used.
- Native queues and render objects retain the parameter blocks; cloned actors
  retain their handle. Native cleanup releases them. No DLL callback, private
  cache, asset replacement or borrowed shared-material write is required.

Already-bound overrides can last until the native fire effect ends, even if
hooks are removed. Installation/removal requires quiescent game threads.
This is a stock Wraith-palette experiment, not a claim of exact SoM visuals.

## Validation and evidence

The new fixture verifies original-call/result preservation, exact-root gating,
stale identities, incompatible receivers, clone/source separation, occupied
slots, one-time standalone binding, parameter values, local handle release and
unchanged shared properties. Ownership-only tracking is tested without a
diagnostic deadline. Engine queue retention is established by static analysis;
the fixture does not execute the actual renderer.

Existing Wraith Burn, overlay, FX ownership, ring, group-command and rally
fixtures pass. Complete hooks.cpp passes MSVC x64 C++20 `/W4 /WX` checks with
and without optional command rage recovery. In-game blue/orange colour
separation is user-confirmed; native effect lifetime remains a separate check.

An additional Raise Dead fixture passes 88 routing cases, including normal
picker outputs, mask/Fear/both Might levels, cleanup on/off, no-Y behavior,
missing records/bindings and failed cleanup. These fixtures do not run the
game. Burning is intermittent and the downstream rejection cause remains
unconfirmed. The ninth fixture now also verifies six-slot hit dispatch,
post-filter gate observations and unchanged native boolean returns.

See [material binding and ownership](WRAITH-BURN-MATERIAL-ISOLATION.md),
[shader/palette evidence](WRAITH-BURN-COLOUR-STATIC-ANALYSIS.md),
[parented-model ownership](WRAITH-BURN-PARENTED-MODEL-RESEARCH.md) and
[SoM remnants](SHADOW-OF-MORDOR-LEFTOVERS.md).
