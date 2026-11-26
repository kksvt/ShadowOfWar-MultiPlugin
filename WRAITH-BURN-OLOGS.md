# Olog Wraith Burn — v10.57 / blue body effects

**User-confirmed complete:** v10.57 Olog body flames are blue. Native Olog
ignition and approximately sampled lifetime were confirmed in the preceding
capture. Wraith diagnostics default off from v10.58. Historical test notes below
distinguish what was established by logs from visual gameplay confirmation.

## Colour follow-up — v10.57

The v10.56 gameplay test entered Wraith_OnFire, sampled 12.550 seconds and lost
its flag after 12.531 seconds through the native expiry loop. The user confirmed
ignition but observed normal balefire colour; no blue palette bind was logged.
This supports successful ignition/lifetime, not an independently measured DoT
rate. The colour follow-up leaves all gameplay source byte-identical.

The body-path map previously covered only orc_onbalefire_in/loop.fxp. Native
Olog FX entries #49/#50 use ologhai_onbalefire_in/loop.fxp, while ordinary fire
entries #2/#3 use ologhai_onfire_in/loop.fxp. All are under the inspected
shared/onfire paths, with balefire variants under shared/onfire/bale. v10.57
adds these two exact Olog-to-Olog entry/loop mappings. It does not substitute
Orc-sized particles or broaden matching to Troll/Graug effects.

Existing ownership, native Wraith-state and scoped record gates still determine
whether the path is redirected. Recognized Olog roots then enter the existing
private GPU/model blue-palette pipeline (k_fFireLUT=1, k_fBalefire=0). Ordinary
fire and unowned balefire keep native paths; shared assets/materials are not
edited. State effects' exit paths are unchanged. No gameplay, duration, immunity,
finisher, shader-allocation or hook changes are made by this follow-up.

Over v10.56 replace only sow_wraith_burn_fx_probe.hpp, rebuild and restart.
Expect fire-root ownership tracking v3 installed. Core remains v8, vulnerability
v6 and blue palette v2. Test lasting blue Olog body flames, normal expiry,
ordinary orange Olog fire and an Orc control. Look for blue palette queued
records for the Olog actor. The modified fixture verifies exact entry/loop
redirection, scoped native path restoration, root registration for standing
Olog Wraith fire, and unowned/ordinary/Troll exclusions. Renderer behaviour and
final colour still require gameplay verification.

## Initial ignition capture and cause — v10.56

The supplied OlogHai_Infantry capture reaches the native hit and state request,
samples a 10–13 second duration and inserts Wraith_OnFire_KnockedDown. The actor
remains Stunned, unlike the Orc controls that enter Wraith_OnFire_KnockedDown.
No blue body-fire override is logged for the Olog. Its first two flags disappear
through the update/expiry-loop caller after 0.875 and 3.969 seconds, much earlier
than the sampled 11.789 and 10.121 seconds. The final attempt has no end record.
These observations do not measure damage ticks or identify the exact reason for
those later flag removals. The state mismatch already explains why the state-
owned WraithOnFire_DOT/body flames are not established by this route.

GameDB Combat/States/Setup:OlogHai includes Wraith_OnFire but omits
Wraith_OnFire_KnockedDown. AI_Bip_Shared includes both. Native candidate query
1401070E0 calls 1401072D0, which checks character-state availability, before
checking TransitionIntoFlags. Both Wraith state definitions own the same
WraithOnFire_DOT buff. Stunned includes standing Wraith fire as a possible
transition, so there is a native supported route without forcing the KD state.

## Change

Within the existing exact player-owned Wraith applied-state scope,
sow_wraith_burn.hpp routes the KD flag request to standing Wraith_OnFire only
when manager->stats->characterType is exactly OlogHai_Infantry and native Wraith
poison mode is enabled. It resolves the sibling from the incoming flag's native
owner table and verifies its complete record name. No permanent/shared records,
valid-state lists or character types are edited. No new hook is added.

The original float duration is forwarded unchanged; no secondary cast or replay
is used. Orcs retain their KD flag, unrelated sources/states and Graugs are not
rerouted, and the previous fire-only mode retains its existing mapping. Missing
or incorrectly named sibling records fail open to the original request, without
reporting a successful mapped application. Native availability, immunity and
state predicates remain in effect; no state is forced.

Existing ownership, reaction priority, Rage protections and blue-FX tracking
already recognize both standing and KD Wraith flags/states. This change leaves
those modules byte-identical. The blue palette still depends on native body FX
being created and recognized; the fixture does not validate the actual renderer.

A prior diagnostic naming limitation matters here: lifetime state-retained means
an owned Wraith flag remains, and prints the observed combat-state name. It does
not itself prove that the selected state is Wraith fire or that DoT damage runs.
The capture's state=Stunned therefore must not be treated as successful ignition.

## Build and test

Over v10.55 replace only sow_wraith_burn.hpp, rebuild x64, deploy and restart.
The packaged Y binding and other configuration are unchanged. Expect core v8
installed and, on an owned Olog hit, Olog ignition routed to Wraith_OnFire.
The audit should show requested=Wraith_OnFire_KnockedDown forwarded=Wraith_OnFire,
then a selected Wraith_OnFire state and blue body-FX assignment if native ignition
and rendering succeed. Vulnerability remains v6; finisher retention remains v1.

Repeat the same stun-and-burn Olog test at one/two Might bars. Observe lasting
blue flames and continuing health loss, let it expire without recasting, and
compare an Orc plus ordinary orange fire. Then test fire/poison immunity and
fire-enrage when available. The Olog uses standing burning reactions; preserving
an Olog knockdown animation is not promised. Send the full lifetime record if
it remains Stunned or its flags disappear early.

Eighteen fixtures and complete hooks.cpp MSVC x64 C++20 /W4 /WX checks pass with
and without optional command rage recovery. The new fixture exercises routing,
original duration and all seven applied-state slots, source/type/state exclusions,
missing/wrong sibling fallback, native ownership-callback gating and fire-only
mode preservation. These fixtures do not execute the game's native resolver or
renderer. The v10.56 ignition/lifetime is now user-confirmed as described above; v10.57 colour verification remains pending.
