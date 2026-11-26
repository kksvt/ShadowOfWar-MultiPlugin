# Wraith Burn animation/timing investigation - retired trials

Historical v10.36-v10.39 findings, 2026-11-20. The failed cast integration is
not installed; its compatibility header is inert. v10.40 avoids animation
replacement by using Raise Dead as the trigger and substituting its native
resurrection AOE. See [the new route](WRAITH-BURN-RAISE-DEAD.md). Instant
activation remains deferred.

## What the game tests established

- v10.36: the ground smash remained. The initial small blue burst happened
  earlier, but both logged level-2 effects ran nine ticks with fireOnlyStates=0.
  Targets had been stunned/knocked down by non-lethal Shadow Strike.
- v10.37: two startup resolver requests returned PL_AOE_KDKill_HeadUp, but
  playback still looked like the ground smash and all nine ticks applied no
  fire state. Returning that name during startup did not establish substituted
  playback. Moving creation after startup returned did not fix the regression.
- v10.38: level-1 and level-2 starts each logged two matching startup names and
  AOErequested=0. There were no attributed playback lines, no creation/tick
  lines, and no visible blue burst. The new ready/played gate prevented emission.
  No target-audit data was generated because no tracked effect ran.

The missing playback log does not establish that 0F7990 never executed: its
hook only logged after matching the task actor, reciprocal stats and cast root.
The candidate path or its attribution assumptions may be wrong for this player
ability. Treating it as the confirmed Elven Light playback path was premature.
The exact reason early effects in v10.36/v10.37 applied no fire remains unknown.

## Static evidence retained

Addresses refer to the inspected build, not universal engine offsets.

- Shipped WraithAoE_Lvl1/2 AnimationData names are PL_WraithAOE. Normal
  NecroAoE_Attack_Lvl1/2 names are PL_AOE_KDKill_HeadUp, also referenced by
  retained ground-burn attacks. This does not prove original SoM equivalence.
- 1402E297C starts animated attacks with eight ABI arguments. 1402E17D8
  reads the root AnimationData link. Substituting that return only within the
  startup scope failed to control observed playback.
- 1404CA9A0 resolves animation names, preferring a supplied override before
  root AnimationData. Removing that preference for scoped startup requests
  yielded matching names but still did not alter the observed animation.
- 1400F7990 constructs an animation request and calls 1400F7B78 / 140419E6C.
  It is reached by constructor 1400F7944 and update/restart path 1400F9B24.
  Its relevance and actor/root attribution to player Elven Light are unverified.
- Another native route exists through 140573D34 -> 140573F14 -> 1402C545C.
  The latter resolves a name at 1402C54FE and sends it through 1402C614C
  at 1402C55B0 when a receiver is available. A separate branch uses
  141BDE970. These are static leads, not runtime-confirmed replacement points.
- 1406B8470 reads AOEOnStart; the shipped roots default false. The true branch
  in 1402DED44 reads the direct AOE using 14056FE88 and calls 140E8AA30.
  Forcing this branch caused an earlier burst but no successful sustained fire.
- Native animation AOE events also call 140E8AA30; the current-AOE route at
  1404CF4B1..1404CF4F9 selects through 14056FD8C. The helper creates the
  native effect through 14015BD0C. Tested v10.35 uses that event-driven timing.
- 1402E5718 filters AoE objects and increments context+10C on acceptance.
  Included/excluded state lists are at context+30/+38. The discarded audit
  never produced runtime evidence, so no rejection reason has been identified.

## v10.39 recovery and further investigation boundary

In v10.39, hooks.cpp and sow_wraith_burn.hpp were byte-identical to v10.35. Blue rendering,
FX ownership tracking, normal duration, fire-only state substitution and the
6.5/9 m radii are unchanged. sow_wraith_burn_cast.hpp is an inert stub so a
stale include cannot reinstall the failed hooks. Old binaries still require
replacement/restart; editing source does not remove hooks from a running game.

That recovery passed seven maintained fixture executables and complete hooks.cpp MSVC x64 C++20
/W4 /WX checks cover the restored implementation, with and without optional
command rage recovery. Previous passing mock fixtures did not establish which
native playback route this player skill actually uses.

Further animation work needs a passive comparison of real Elven Light and
Raise Dead playback requests, including caller, receiver and resolved animation
identity. Do not gate working effect creation on an unconfirmed callback.
Investigate early-effect eligibility separately from animation substitution,
using the verified non-lethal Shadow Strike setup as a regression case.
