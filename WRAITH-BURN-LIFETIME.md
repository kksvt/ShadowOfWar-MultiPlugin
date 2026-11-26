# Wraith Burn secondary fire and lifetime diagnostics — v10.52

Source-only patch over v10.51. Replace both included headers, rebuild x64,
deploy the rebuilt DLL and restart. hooks.cpp and configuration are unchanged.
With diagnostics enabled, expect native Wraith poison + vulnerability v4.
The core still reports v7 and blue palette v2. The new change awaits a live test.

## Gameplay change

WraithOnFire dispatches WraithOnFire_DoT_Tick at native half-second intervals.
That attack includes FireWraith_DoT_Gear, which requests OnFire_LongDur alongside
its damage. OnFire_LongDur has a separate 0.5–1s Trait_IsEnraged override and
normal-fire replacements capable of clearing flags. v10.51's initial Wraith
application guard does not cover those normal-fire entries.

The existing ApplyState detour now has one shared continuation. The vulnerability
module omits a state request only when all of these match:

- Applied state: OnFire_LongDur.
- Incoming attack: WraithOnFire_DoT_Tick.
- Target: identity-validated, live actor retaining our owned Wraith fire.
- Source: the caster stored when that target's tracked burn was registered.

The damage tick itself still runs. This does not skip the native hit dispatch,
change its return, remove its damage/procs, restart a timer, replay a hit or
force an animation. Other states, attacks, targets and sources forward all seven
ApplyState arguments unchanged, including the three stack argument slots.
Nested requests clear/restore the attribution context. Native Rage and ordinary
fire requests from other sources follow their existing paths. The initial
Shadow Strike/grab-release handling, mask behavior, radii and blue-FX routing
are unchanged. The same policy runs with diagnostics disabled.

The source match is deliberately conservative: if the engine supplies a
different source/attack context, the request is forwarded and can be identified
by the diagnostic. It is preferable to verify that mismatch rather than silently
suppress unrelated fire.

## What the new records mean

Keep wraithBurnDiagnostics=true for the next test. Records use the existing
console, debugger output and %TEMP%/SoW-WraithBurn.log destinations.

- lifetime sampled-duration: the actual float returned by the native initial
  duration calculation. seconds is the sampled state budget, not an estimate
  from the visible effect. The original sampler still executes exactly once.
- lifetime replacement-candidate-skipped: the first protected replacement-Buff
  query in that cast. This is a candidate query, not proof its remaining native
  predicates would all have passed. The counter counts skipped candidates.
- lifetime state-retained: native resolution retains Wraith flags, with the
  resulting current state. Further records require a state change.
- lifetime secondary-fire-skipped: the first matching secondary request omitted;
  source and caster allow verification of attribution. Additional requests
  increment secondarySkipped without printing one line per half-second tick.
- lifetime ordinary-fire-forwarded: the first OnFire_LongDur request observed
  on an owned burning actor that did not meet the complete skip rule. Its actual
  attack/source are printed. Ordinary external fire is intentionally forwarded.
- lifetime flags-lost-after-native-resolution: a traced target no longer has
  Wraith flags when an existing native state resolution returns.
- lifetime flags-lost-after-state-request: loss is observed when an application
  returns, if it was not already reported by nested native resolution. An initial
  application that retains no flags can also produce this record.
- lifetime target-no-longer-live: identity/handle/liveness validation failed;
  this is distinct from readable Wraith flags expiring on a live target.

End records summarize secondary/replacement counts and wallMs. Wall time includes
pauses and measures time until observation; it is not the engine clock or a
precise timestamp of a previously unobserved removal. Unreadable/malformed flag
vectors are not reported as confirmed flag loss.

resolutionCaller is the native return address entering the existing state
resolution hook. In the inspected build, 1402B0050 identifies resolution invoked
by the flag-expiry loop (1402AFF5C). It establishes that an expiry pass caused
that resolution, not which individual flag expired or that no other effect
participated. State-request records also include the enclosing applied-state
and incoming-attack names when available. A zero/unknown name means that scope
was unavailable, rather than proving no attack occurred.

This trace does not continuously poll actors, install new native detours, log
every damage tick, or guarantee observing a despawn that never re-enters those
paths. A 128-entry diagnostic map retains entries for bounded capture; stale
entries older than 60s are reclaimed on later applications. Trace retention
never controls the gameplay lifetime or vulnerability registry.

## Test

Use the same fire-enraged captain and compare with an ordinary target. Apply
Wraith Burn once, avoid recasting until it ends, and let the target remain in
game view during the effect. Send the output from the cast through its end.
Look for the sampled duration, any secondary-fire-skipped/ordinary-fire-forwarded
record, and the flag-loss record with its resolutionCaller. Note whether Rage
stays active and whether health loss continues while the blue flames are visible.
A normal fire source on a different enemy should retain its native appearance.

The native knocked-down Wraith state can reject ordinary OnFire before it is
inserted; the static route does not prove every short burn comes from secondary
fire. The new skip is an experimental closure of that route, and the trace
allows us to check the actual lifetime instead of inferring it from animation.

Fifteen regression fixtures cover the new shared continuation, exact attribution,
full seven-slot forwarding, outer tick damage retention, no synthetic retries,
nested isolation, initial/published caster ownership, stale/dead/unowned targets,
selected-duration reporting, deduplicated counters, readable/unreadable flag
loss, diagnostics-off behavior and teardown, alongside existing Wraith, query,
FX and group-command fixtures. Full hooks.cpp passes MSVC x64 C++20 /W4 /WX
with and without optional command rage recovery. Live gameplay remains unverified.
