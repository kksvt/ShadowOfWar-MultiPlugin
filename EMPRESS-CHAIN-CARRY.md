# Empress chain damage — v10.132

The Empress now grants one timed native Raider/Marauder damage contribution.
The original Empress chain-damage formula is suppressed while this feature is
active. There is no post-calculation Empress multiplier, damage attack filter,
float-query override, or Windows damage overlay.

## Configuration and console

```cpp
constexpr bool empressChainCarry = true;
constexpr bool empressDamageGlow = false;
constexpr float empressDamageGlowFill = 0.85f;
constexpr bool empressSwordGlow = true;
constexpr bool empressDamageDiagnostics = false;
constexpr float empressChainSecondsPerKill = 5.0f;
constexpr float empressChainMaxSeconds = 30.0f;
constexpr float empressChainDamagePercent = -1.0f;
```

The percentage is **per confirmed chain kill**. `-1` uses the equipped mask's
original percentage, normally about 33%; it does not re-enable the discarded
native chain formula. `0` disables the replacement's damage contribution.
Custom percentages accept 0..10000. Empress mask buffs, the shared equipment
hook and the player-update hook must be enabled/installed.

```text
empressChainDamage 100
empressChainDamage native
empressChainStatus
```

Commands run on the game thread after returning to the game. Tuning updates the
existing contribution without refreshing its expiry. Settings are session-only;
edit sow_settings.hpp for startup defaults. Status prints the rate, counted kills,
owned bonus and remaining seconds. `empressDamageDiagnostics` logs equipment,
confirmed chain kills, expiry and player chain damage calculations (including zero results and all a3 values),
and other player calculations while the bonus is active
to the existing asynchronous debug console. Calculation results already include
native bonuses and defenses; they are not measured health loss or a simulated
before/after comparison. All mask diagnostics default to false, including Fell
Rider and the sword audit. Explicit console status/tuning replies remain enabled.

## Counting and duration

Only confirmed player-attributed enemy kills in execution, Shadow Strike or
stealth chains count. The native chain counter proves a chain and identifies
resets; it no longer determines damage strength. `PC_InstaKill_CBChain` is
recognized explicitly. Hits, misses, countered attacks and duplicate victims
do not count.

An opener at counter zero is remembered but grants no bonus by itself. The
first confirmed kill with a positive native counter activates the contribution.
If the opener was observed, two confirmed kills at 100% per kill grant +200%
for ten seconds. If its kill notification was delayed/missing, the first
observed positive-counter kill grants +100% for five seconds. Distinct victims
at the same counter count; repeat notifications for the same identity do not.

New qualifying chains add their kills to the existing bonus if its timer has
not expired, including when switching between execution, Shadow Strike and
stealth chains. Each chain credits its observed opener and subsequent kills
only once. For example, a three-kill bonus followed by a new two-kill chain
becomes a five-kill bonus. A shorter chain cannot reduce an active bonus.

Each accepted chain kill refreshes duration to
`min(accumulatedKills * secondsPerKill, maxSeconds)` (default five seconds per
kill, capped at thirty seconds from the latest accepted kill). An independent
opener does not refresh or strengthen the existing bonus unless it develops
into a chain. Expiry resets the accumulated count before a new kill is handled. Death,
expiry and unequipping remove the owned contribution. The original chain stat
is restored before native gear removal/reapplication and explicit plugin shutdown.
Reused/stale actor contexts are not written through.

## Verified native mechanism

The Raider set uses `Float_DmgPCT_DmgAll_MirianBoost` and
`Oper_Dmg_MarauderGear_MirianScalar`. The operation multiplies damage by
`1 + stat`. Sixteen float-formula nodes use its exact equipment predicate,
`Equip_Has_5Lgnd_Mrdr_DmgBoost_OnMirianPickup`.

The replacement adds only its own delta through native AddVariable at RVA
`0x1A105D8`. That helper notifies dependencies and dirties cached formulas.
The exact predicate is accepted for the player's current variable container
while an Empress contribution is active. Other predicates and actors call the
native evaluator unchanged. The underlying Mirian-pickup bool is never enabled,
and no currency-triggered items, global timeout records or GameDB records are
modified. Native Raider contributions in the same stat remain additive and are
preserved when ours expires.

The original `Float_DmgPct_PerWraithChain` is neutralized with a reversible
negative contribution through the same helper. The native chain counter remains
available for identification. This avoids stale cached custom chain formulas
and applying a second damage multiplier to selected attack categories.

Native lookup/evaluation paths for the inspected executable:

| Item | RVA / detail |
|---|---|
| Float stat read | `0x362144`; original Wraith Burn trampoline reused when installed |
| AddVariable | `0x1A105D8`; float delta in XMM2 |
| Variable predicate evaluator | `0x276AEC` `(predicate, sourceVariables, targetVariables)` |
| Dependency notification | `0x1E540C` → `0x1C726C` → `0x1C72E8` → `0x740A94` |
| Native scalar consumers | melee, execution/CB execution, stealth, ranged, ground, shoulder/bash, flurry and related player formulas; Shadow Strike needs the adapter below |

`Float_DmgMod_All_PCT` is **not** used: its verified consumers are AI formulas.
Native immunity returns, scripted minimum-health rules, guaranteed kills and
other engine caps remain in force. A large percentage does not override those
rules. Native gear still applies normally, alongside this single Empress source.

## Shadow Strike adapter and chain diagnostics

The Raider scalar is absent from `DmgForm_Plyr_A_ShadowKill`. Its final native
node instead consumes `WraithChain_Shadowstrike_DmgScale`, originally computed
as chain counter times the old per-link stat. Suppressing the latter made that
scalar zero, so v10.108 did not boost this damaging Shadow Strike path.

While an Empress contribution is active, v10.120 supplies the current total
Raider stat to that exact scalar query. The native damage node applies it once.
This is a delivery adapter for the same stat, not a second bonus or a return to
counter-based damage. It reads the live stat on each query, bypassing a clean
cached old chain formula. Other actors/formulas and inactive casts forward to
the previous policy. Existing Wraith Burn/mask formula hooks are shared and
restored on removal. No new detour or post-damage multiplier is introduced.

Both `DmgForm_Plyr_A_Execution` and `DmgForm_CB_A_Execution` already reach Raider
through `Check_M_Execution_Scalars`; they do not receive the Shadow Strike adapter.
The user subsequently confirmed that chained executions and Shadow Strike both
receive the bonus correctly. Some attack
variants use fixed zero, healing, story-specific or guaranteed-kill formulas;
their existence does not prove the user's attack used one of them.

Console calculations include family (0 ordinary, 1 execution, 2 Shadow Strike,
3 stealth), raw `a3`, counted kills and owned bonus even before activation.
`raiderGates`, `shadowAdapters`, `execQueries` and `otherExecQueries` count native
gate/adapter calls and execution-base queries during that calculation. The last
counter identifies queries using another variable container. A zero gate count
can mean a cached formula; it does not prove a missing bonus. These are native
calculation records, not measured damage/health changes. No a3 value is discarded
as a presumed preview.

Bonus increases happen after confirmed kills, so they cannot affect damage
already calculated. First build a bonus with a short chain, then start another
execution or Shadow Strike chain against a captain while status shows it active.
Capture `[EmpressDamage]` lines from before the opener through the final hit.
This distinguishes missing paths from delayed kill dispatch or precomputed damage.

## CurseSword weapon indicator (blue blade/purple trail; Might coexistence)

`empressSwordGlow=true` requests a cosmetic sword effect while the Empress
damage contribution is positive. It is independent of the green body outline
(`empressDamageGlow`), currently disabled. Damage diagnostics also default to
false. No curse damage/status or combat buff is granted.

V10.132 swaps the mask colour assignments: Empress now uses the stock blue
blade palette 1 with dark-purple smoke/flames, while Fell Rider uses the red
blade/trail palette 5. The earlier red-colour findings below describe the shared
implementation, which remains available as Rider's scheme. Damage, intensity
scaling, native Might coexistence and the v10.131 lifetime fix are unchanged.

The shipped CurseSword sequence is also Dark Talion's native Might-ready sword
effect. Its material controller sets WeaponEmissiveScale=1 and EmissiveLUT=4.
The user's v10.124 capture confirmed 68 private ownership/property/colour checks
and RGB setter submissions, while the sword still appeared green. The setter
worked; that did not establish the shader consumed the parameter.

Extracted Ranger, Rohan and Rhovanion sword materials use talion_weapon.fxo and
expose k_fWeaponEmissiveScale, k_vWeaponEmissiveMaskModifiers and k_fEmissiveLUT,
but no EmissiveTintColor. Both inspected talion_weapon pixel-shader variants
write emission intensity and an encoded palette index into the deferred buffer.
The global emissive_lut.texa is a 16-slice R11G11B10_FLOAT array. Slice 4 is
green (emissivelut_4_nazgul), and slice 5 is predominantly red
(emissivelut_5_cursed). At midpoint, their linear RGB samples are respectively
(0, 0.248, 0.068) and (0.199, 0, 0). This explains why RGB overrides had no
visible effect on these materials.

V10.125 replaces the ineffective RGB write with k_fEmissiveLUT=5, after native
material-controller initialization/update (RVAs 0x2E94EC/0x249988). The exact
prefixed scalar hash is 0xA8F210E9. The eight native float entries start at
props+0xB0 with stride 0x20; CurseSword's palette is its second entry. The
native CMaterialOverrideHandle type and SetParamFloat vtable +0x18 are checked.
Constant curves are accepted without requiring the animated masks. Native
intensity/mask, other parameters and the global palette texture are unchanged.
The user confirmed the red blade, black/red PolyTrail smoke and the scoped
native Might coexistence described below. The mask buffs are marked complete.

The PolyTrail uses curseswordtrail_lut.mat and fx_curse_trail_lut.fxo. Its
textures include nazgul_smoketrail and nazgul_greentrail. Extracted pixel shader
variants combine lookup emission with `DiffuseMult * vertex colour`, then apply
the existing alpha/wipe/falloff controls. Balefire can force palette 2 instead
of FireLUT. V10.126 adds a fresh per-draw override: FireLUT=5, Balefire=0,
DiffuseMult=0 and neutral RGB Tint=(1,1,1). This selects red emission and removes
the green diffuse term; opacity/lifetime curves are not edited. The visible
result was confirmed in gameplay after the static analysis and fixtures.

New sow_empress_sword_trail.hpp observes native PolyTrail creation 0x6D9168
and synchronization 0x1ACDBC after their original calls. Creation normally
returns false, which is forwarded and does not gate object validation. The
key type is 0x1DB7EE8, props type 0x2682810, frame at key+8 and draw at key+0x90.
It uses the same exact private sequence/group ownership validation as the blade.
If the group is not registered at creation, later synchronization can bind it.
The receiver's C8 setter must be native 0x1B4564; its queue owner is at +0x140.
Other layouts are rejected. Native 0x4C37C4 creates the parameter handle;
SetParamFloat and SetParamVector populate it, C8 retains its queued block and
V10.131 releases our temporary handle through 0x1BF718 before the FX callback
returns. Activation cleanup clears only cached identities and makes no material
handle calls. The v10.130 retained-handle update path has been removed. No shared
material or texture edits.

A bounded key/frame/draw cache prevents duplicate overlays and repeated native
allocation attempts after a failure. New draw objects receive fresh overlays;
expiry/player change clears the cache. Native render objects own retained
blocks until destruction, with no callbacks or borrowed data stored in them.
Trail-hook installation failure retains the selected blade palette and reports it.
Unrelated actors and other curse effects remain outside this private scope.
The player's normal Might visuals follow the scoped sequence bridge below.

V10.130 shares this controller with Fell Rider's weighted-beast bonus. Only the
mask that owns the active indicator can clear it; an inactive Empress update
does not cancel Rider's effect. V10.132 uses palette 5 (red) for Rider; Empress
uses blue blade emission and a dark-purple trail because no native purple blade palette
exists. Both use `1 + min(3, log2(1 + activeBonusPercent/100))` visual strength.
The blade writes k_fWeaponEmissiveScale only when its private controller exposes
that exact hashed parameter; the trail samples a scaled RGB tint at draw
creation. Existing trail draws are no longer retinted as the bonus changes.
This does not alter
damage, alpha, lifetime, or global palettes. New appearance/intensity awaits
gameplay confirmation; the earlier red colour is user-confirmed.

### Native Might coexistence

V10.127 adds sow_empress_might_fx.hpp. The native charge-weapon updater
0x44F5A8 reads its owner stats at component+0x20, evaluates the normal Might/
entry predicates, resolves weapon slots/models and requests either the drawn
or sheathed sequence. Its getters are 0x44FAC8 and 0x6F9038. A thread-local
scope around that updater allows only those two getters to substitute the
private CurseSword/CurseSword_Sheathed aliases, only for the currently live
player wearing the active Empress bonus. All other sequence results, nulls,
actors and calls outside that scope are forwarded unchanged. Getter gateways
preserve the native scratch-register convention. Nested scopes restore their
prior owner.

The engine already compares the requested sequence pointer to instance+0xD0
at 0x44F86F. On change it stops/reconfigures the visual through 0x15874C and
0x15AC30, then resumes it using native playback. Expiry/unequip clears the
published owner, so the next native update requests the canonical sequence
again and rebuilds normally. No raw cached render-object restoration, global
record edits, Might-stat changes or forced eligibility/spawning are needed.
Only canonical CurseSword variants are substituted; other weapon FX remain
native. The existing private blade/trail colour checks recognize the aliases.

The body outline and all mask diagnostics remain disabled by default. Unit
fixtures verify player-only scope,
drawn/sheathed mapping, native identity transitions, nested-owner restoration,
expiry restoration, stale-player rejection, null/eligibility preservation and
unchanged stats. The user confirmed the native Might coexistence works: the
indicator stays red during the bonus and ordinary Might returns to green
afterward. Native transition fades may
briefly overlap; the code does not forcibly kill unrelated FX.

Ownership requires the MaterialController key type, native group/frame type,
two-way group/sequence-instance link and exact private sequence-header identity.
Canonical sequence identities are excluded from direct colour writes; the
player's eligible Might requests are redirected to private aliases as above. Enter/loop/exit handle
layouts are recognized while active. Refresh reuses the controller; expiry,
zero damage, unequip or player identity changes release only that controller.

The native equipment-FX controller is created through 0x733F48, initialized
through 0x158B70 and released through 0x158988. Native item callbacks resolve
the Melee slot and actual weapon render models. Immutable complete canonical
header copies retain original metadata/payload/owner. A narrow getter gateway
at 0x452DF8 maps only the private configuration to its private CurseSword
sequence, including later equipment callbacks. No ApplyBuff path or synthetic
buff-duration record is used. At most sixteen header pairs remain process-live
for asynchronous exits. Canonical records are not modified.

The donor is resolved through the affix schema at module+0x264CF60, field
+0x2A8: hash 0x5D94FA03, record type 10. Its linked record must be
Equip_5Cape_Chameleon; the owner's sibling must be PC_Buff_Weapon_Ability_Sword.
The descriptive label EnteringBuff hashes to a different key and must not be
used for lookup. Exact names, Melee attachment and sequences are validated;
configuration rejection leaves damage active and creates no visual controller.

Routine installation, equip, expiry and FX messages are quiet by default.
`empressDamageDiagnostics=true` optionally enables the bounded first-bonus
`[EmpressSword]` audit after about three seconds (or earlier expiry/setup
failure), together with the existing damage traces. Its two lines report setup, initial/
update calls, up to 4096 ownership samples, rejection stages, palette fields
and float-setter submissions. Trail attempts/binds and receiver type/setter are
also included in the second line. A sample from the deepest ownership stage is
included. Other material effects may contribute rejected samples. `writes>0`
confirms a setter call, not final visible colour. Later bonuses do not repeat
the audit that launch. Additional transition messages report controller
registration and palette submission. With diagnostics false, the audit is not
armed, controller-count polling is skipped and trail/Might audit counters remain
idle. Ownership checks and every visual callback still run. Explicit console
commands and installation/failure warnings remain available.

Compiler and regression fixtures cover schema lookup/rejection, canonical
header preservation, private mapping/ownership, native-first scalar palette 5,
constant curves, unrelated RGB/strength rejection, optional one-shot audit, refresh,
expiry, failure/reuse and cleanup. Trail fixtures cover native-false creation,
deferred ownership, parameter ABI/values, cache/replacement, bounded allocation
failure, private scope and retained-handle release. Existing marker/shared blue
checks and full normal/optional C++20 /W4 /WX checks pass.
Diagnostic-off regressions verify that red palette writes, trail binds and
native Might redirection still work without collecting the optional audit.
For a future visual regression, enable `empressDamageDiagnostics`, rebuild and
include the two audit lines, especially mightRedirects and trailBinds/trailSetter.
The green body outline can remain disabled. The older
gamechanger_sword.fxp asset is absent from the inspected SoW archives, so the
retained PC_WeaponAbility_Sword sequence is not used as the visual asset.

## Green outline indicator

The user confirms the green outline works. `empressDamageGlow=true` creates an owned `Combat_Marked` HUD marker bound
to the player's object while the owned damage contribution is positive. The
previous `_BrightLord` material-state trial caused user-observed clipping and
is removed. No spectral material state, armour visibility transition, Wraith
Vision activation, combat buff or particle-sequence prototype remains here.

The native marker uses `characterselection_marked.fxp`, embedded in the HUD's
`ingame_navmarkers.embb`. Its ParentedModel component copies the marked model
and applies `orcoutline_red_pulse.mat`; a MaterialController animates rim/falloff.
The material uses `overlay_selection.fxo`, whose `k_cObjColor` parameter supplies
the colour. This trial overrides that parameter with RGB (0.12, 1, 0.38).
The initial v10.116 outline was user-confirmed visible but red. Its override
incorrectly used SetParamVector4 (RVA 0x3E2518), while the material stores three
colour floats. Override lookup masks the hash and tags Vector with 0x20000000,
versus Vector4 with 0x30000000; those entries cannot substitute for one another.
The corrected setter is resolved from native handle-vtable slot +0x38, with
signature checks for its 12-byte copy. Its unpacked runtime address is not
hardcoded. The +0x48 Vector4 slot is checked only as a layout anchor.

`empressDamageGlowFill` controls the shader's independent `k_fFalloffAmt`,
default 0.85 versus the native material's 1.1. The pixel shader uses this to
remap the rim into output alpha. Lower values reduce interior opacity and rim
coverage; the very edge can remain opaque. This is not a uniform opacity
percentage. 1.1 restores the previous native fill. Accepted values are 0.05..2;
rebuild/restart after changing the setting. RGB stays (0.12, 1, 0.38).
The scalar is applied to the same private handle before the model bind, with
no edits to shared materials or enemy command markers. Native rim animation
remains; it animates RimStart and FalloffPower, not FalloffAmt.

Only the owned FX model clone receives a fresh native override handle. The
original player's rendering actor and the shared red material are not modified.
Native marker creation, visibility, FX lifetime and deletion remain in control.

Marker APIs use RVAs 0x60CE2C/0x4EE4C8/0x3576A4/0x357C2C/0x2F47B0.
Native group registration 0x4EE144 links the exact group to marker+0xD8. The
model callback at 0x3E97E8 requires this two-way link plus live player identity,
known wrapper/context types, a distinct cloned rendering actor and an empty
clone override slot. Unrelated FX and markers are excluded. It uses the same
native retained-handle binding already verified by Wraith Burn's blue palette;
the native SetParamVector virtual slot +0x38 sets RGB, bind 0x304D74 queues/retains it, and
0x1BF718 releases our temporary handle. Relevant API signatures are checked.

The user still saw red with v10.117 and only the marker-enabled line. Static
analysis exposed another concrete blocker: the native model routine's ordinary
completion path ends at RVA 0x3E9CF1 with `xor al,al`, including after successful
wrapper creation. Both observer dispatch paths incorrectly required a true
return. v10.120 runs the observer after the native call regardless of its bit;
all live identity, instance ownership and clone checks still apply, and the
native return value is forwarded unchanged. A regression creates a valid clone
while returning false and checks both standalone and shared dispatch.

When Wraith Burn owns the model-creation detour, an optional observer shares it;
otherwise the indicator installs that entry itself. Teardown restores the
previous observer. Wraith Burn's palette/root checks remain unchanged. Expiry,
zero damage, unequip and player identity changes delete only our HUD marker.
Repeated service updates do not recreate it every frame. Missing marker or
palette setup does not disable the damage contribution.

## Validation and next gameplay check

Normal/optional C++20 /W4 /WX checks and existing damage, Wraith vulnerability,
blue palette, mask rewards and console regressions pass. Marker fixtures cover
exact instance ownership, clone-only colour changes, preservation of original
render parameters, expiry, repeated updates, stale actors and callback removal.
A regression checks RGB-slot selection and rejects the wrong Vector4 function.
These simulate engine callbacks; green appearance was subsequently user-confirmed.
The optional softer fill defaults to 0.85; the current configuration uses the
sword indicator and leaves the body outline disabled.

Rebuild/restart and equip Empress. Expect `[EmpressDamage] v24 installed`.
Build a chain bonus and look for `green outline marker enabled` followed by
`RGB green outline palette bound to owned marker clone`. Check for a green outline
with intact armour, disappearance on expiry/unequip, unchanged red enemy command
markers, normal Wraith Vision and normal blue Wraith Burn. If the palette line
never appears, include the marker startup/activation messages in your report.
The switch `empressDamageGlow=false` disables the indicator independently.

## Removed files

The current package omits `sow_damage_overlay.hpp`,
`sow_damage_overlay_catalog.hpp`, `sow_text_overlay.hpp` and `DAMAGE-OVERLAY.md`.
Delete those obsolete files from an existing checkout if desired. They are no
longer included or initialized. Keep the supplied dllmain.cpp: asynchronous
initialization outside the loader lock is still required by console workers.
