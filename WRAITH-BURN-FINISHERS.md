# Wraith Burn and Ground Finishers — v10.55

## Native evidence

Ground Finishers use more than the transition-candidate path protected in v10.54.
Combat/Category:M_Generic_ClearAllCombatStatesOnStart is present on the Fury
victim loop attacks AI_Bip_PC_GTD_Flurry_Loop_L/R and explicitly clears states.
PC_GrabbingAI_Generic can request target-state clearing on the player's side.
The Ground Finisher skill children map to Ground Drain, Reprisal/Fury and Elven
Shield movie/skill records under PSS_FastGroundTakedown_Child1/2/3. The similarly
named Orc infantry Fury upgrade/counter attacks are a different feature.

Attack-category start handler 1402DDE70 and end handler 1402DDD20 iterate the
incoming attack's categories and evaluate applicable category predicates. Native
source/target clear booleans can call 1400F3BCC. That function clears previous
state bookkeeping, empties the active flag list and resolves states. This can
remove WraithOnFire_DOT, not just hide its palette. Target/source clear-call
return addresses are 1402DDF6C/1402DDF2F on start and 1402DDE43/1402DDE11 on end.
The start helper returns char and both helpers have five register/stack arguments;
wrappers preserve all five and the native start result.

Inspected paired syncs connect PC_Bip_GroundTakedown and its Upgrade variants to
AI_Bip_PC_GroundTakedown variants; PC_GTD_Flurry actions to AI_Bip_PC_GTD_Flurry;
and PC_Bip_GroundHOG_L/R to Bip_PC_GroundHOG_L/R. Basic/upgraded finishers, Fury,
its throw-off/resist branches and ground-drain actions are covered by these
reviewed name families. Standing drains, mounted/caragor actions and ordinary
melee are outside this trial. Elven Shield's separate counter behavior is not
altered; this preserves the ground-finisher route it accompanies.

## Implementation and scope

sow_wraith_burn_finishers.hpp adds three signature-checked detours: both category
handlers, plus the native clear helper. An immutable registry fast rejection
precedes name/identity reads on unrelated actors. A thread-local scope identifies
a recognized ground action, the live owned burning participant and its recorded
player caster as the other participant. Nested unrelated helpers replace that
scope temporarily, then restore it.

Only the exact matching category clear call site is omitted, and only while the
same live identity retains an owned Wraith flag and Wraith combat reaction.
The native category helper continues: attack animation setup, damage, drains,
rewards, return values and its other bookkeeping are not skipped by the wrapper.
This omits that scoped clear-all request in its entirety, retaining the other
existing combat flags too; it is not selective deletion of individual flags.
There are no flag/buff/database writes, burn replay or duration reset. Native
expiry, unrelated clears, ordinary fire, other participants, dead/reused actors,
non-Wraith current states and ownership failures retain native clearing.

The clear wrapper uses the register-preserving QueryGateway with an optional
native-return-address argument in R8. This is necessary because _ReturnAddress
inside a gateway callback points inside the gateway. The optional gateway mode
loads the entry return address from RSP+0xB8 after its existing saves; original
R8 is restored afterward. Existing gateways use unchanged default behavior.
Unwind registration, W^X and instruction-cache flushing are retained. Caller
identity is checked against the exact phase/participant call site.

Installation follows vulnerability installation and requires it. Removal runs
before vulnerability removal; hooks must be installed/removed with game threads
quiescent, as with the rest of this plugin. No DLL was deployed by this update.

## Configuration and test

The packaged hooks.cpp sets wraithBurnModifierKey='Y', matching the user's new
binding. Hold Y through normal Raise Dead. Existing other settings are retained.
Over v10.54, update hooks.cpp, sow_query_gateway.hpp,
sow_wraith_burn_vulnerability.hpp and add sow_wraith_burn_finishers.hpp.
If retaining a customized hooks.cpp, merge the new include, Install/Remove calls
and removal-result aggregation rather than discarding personal configuration.

Expect ground-finisher retention v1 installed. With Wraith diagnostics enabled,
the first omitted clear per burn prints finisher-clear-deferred with the attack
and native caller. The final lifetime record adds finisherClearsDeferred. No
per-punch logging is added. Vulnerability installation remains v6.

Ignite a captain who can survive the test. Try basic Ground Finisher, Fury,
Ground Drain and Elven Shield-equipped Ground Finisher; also test purchased
upgrades together. Observe surviving targets' blue flames and health loss after
the animation, the original burn expiry, finisher/drain/reward behavior and
normal recovery. Compare an unburned target and ordinary orange fire. Death
must still work. Send the full lifetime record if flames end early or an
animation hangs. Paired-animation FX suppression can be independent of state
removal, so uninterrupted visible flames during every animation are not promised.

Seventeen fixtures and complete hooks.cpp MSVC x64 C++20 /W4 /WX checks pass
with and without optional command rage recovery. New coverage exercises both
participants and phases, five-slot forwarding, native result, unchanged flags
and timer bytes, invalid caller/death/reuse/expiry/current-state exclusions,
nested scopes, diagnostics-off retention, deduplicated logs, removal and the
actual executable gateway's native caller capture. Fixtures model category
cleanup; they do not execute native finisher animations. Live verification is
pending. This is a targeted experimental extension, not a universal clear bypass.
