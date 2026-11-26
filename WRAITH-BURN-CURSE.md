# Wraith Burn and Curse — v10.53

## Verified native path

Curse is not only a visual override. Its native buff supplies IsCursed, Curse
combat flags, Cursed_DoT, a cursed FX context and material state. It does not
set DisablesCharacterStateFX. The Wraith states explicitly allow Curse reaction
transitions; their Wraith flags have KeepIfEnterNewState=false.

Buff flag insertion at 140106898 invokes state resolution at 140106D04.
The resolver tests transition candidates with 1401070E0. Selecting a Curse state
can purge the incompatible Wraith flag through 1400F3A50 and notify the state
change through 1402C14C8. That notification removes the previous state's
WraithOnFire_DOT buff via 1406DEAC4. Its teardown reaches 1402E7650 and unlinks
the target's matching DoT instance. This route can stop actual Wraith damage,
in addition to its body flames.

Earlier live captures show premature flag loss from buff flag insertion/refresh
and a separate clear-all path. They do not name the incoming buff, so those
particular losses cannot all be attributed to Curse from the logs alone.

## Current policy — v10.54

v10.53's three-name Curse filter was insufficient. The next capture sampled
14.006 seconds but lost its Wraith flag at 2.171 seconds, in KnockDown, with
zero Curse candidates deferred. Native resolution picks the first accepted
IncludedTransitions candidate. KnockDown precedes Cursed_KnockedDown and only
requires KnockDown, whose flag survives entering other states. The capture
establishes early real flag loss; it still does not identify the incoming buff.

v10.54 retains the signature-checked register-preserving query hook at RVA
1070E0 and removes the three-name restriction. Every accepted candidate is
considered inside the target's native resolution scope. While its current state
is Wraith_OnFire or Wraith_OnFire_KnockedDown and its live owned identity and
actual Wraith flag validate, other ordinary reaction candidates are rejected.
This includes KnockDown before Curse, stun, normal fire, poison, and unfamiliar
readable reaction names. Native false answers remain false. The resolver can
retain the current Wraith state using its normal remain check. Same-current-state
queries retain their native answer. No flags, timers or shared records are edited.

Necessary transitions retain their native answer: death/predeath, bleed-out,
despawn, grabs/binding, domination, resurrection and escape; conservatively,
AI_, Ambient_, GP_ and Fellbeast_ families remain native as possible scripted
or interaction states. These names/families were reviewed against the inspected
112 state definitions; they are exceptions, not a guarantee that every possible
script is identified. Unreadable candidate names fail open. Dead/reused actors,
unowned targets and suspended overrides are excluded. Other Wraith variants
cannot reset the current owned burn via an ordinary candidate transition.

Curse's independent buff, flags, IsCursed, damage and duration are not suppressed.
Its ordinary reaction waits while Wraith fire lasts. Missing/expired Wraith flags
immediately restore native selection. Existing exact Rage replacement protection
remains. No replay, duration reset or broad clear-all bypass is added.

This is priority at the resolver's candidate-selection path, not unconditional
protection against every engine operation. Direct flag clearing, required
interactions, other buff replacement routes and removal outside this resolver
can still end Wraith fire. Keeping a burn through grabs/death/scripted transitions
would need separating its gameplay/FX lifetime from its combat-reaction state;
this build does not attempt that larger change.

## Diagnostics and test

Rebuild and restart after replacing sow_wraith_burn_vulnerability.hpp. No
hooks.cpp/configuration changes or new detours are needed over v10.53.
Expect vulnerability v6 installed. Existing diagnostics emit first-per-cast
reaction-transition-deferred with the candidate name; end records summarize
transitionCandidatesDeferred. Counts represent candidate queries, not hits.

1. Ignite an eligible target and confirm lasting blue body flames and health loss.
2. Apply Curse during the burn. Look for deferred KnockDown or Curse candidates,
   continuing damage/flames, and normal expiry without recasting.
3. Compare ordinary fire, unowned targets, fire-enraged targets and both Might levels.
4. Check that death, grabs/domination and scripted interactions remain functional.
5. Send records through the final flag loss if the burn still ends early.

Sixteen fixtures and full hooks.cpp MSVC x64 C++20 /W4 /WX checks pass with and
without optional command rage recovery. Coverage includes ordered KnockDown
before Curse, general reaction rejection, required-transition exceptions,
unchanged incoming flags/timers, native expiry and nested/dead/reused/unowned
exclusions. Fixtures model resolution, not execution of the game engine.
Live damage, FX and interaction verification remain pending.
