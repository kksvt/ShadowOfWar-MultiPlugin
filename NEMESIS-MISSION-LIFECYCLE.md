# Nemesis mission removal investigation

Investigation updated for v10.75, 2026-11-28. Applies to the inspected executable
and local `game.gamedb`; addresses are preferred-image VAs. The original static
findings are followed by live capture evidence and a scoped source patch. No
save editing or process writes were performed by the inspection tools.

The reported symptom affects both ordered and generated missions after travel
within one region, and sometimes around a Cheating Death ambush. The branches
below explain possible removals, but do not identify which branch caused an
individual reported disappearance. A mission disappearing from the map is not
by itself proof that its underlying SimEvent was cleared.

## Confirmed data and code paths

### Cheating Death deliberately requests new missions

`Faction/Ambush/Definition:CheatDeath_Ambush` uses:

- `FactionEventPreSpawn = Resurrection_PreSpawn_Ambush`.
- `FactionEventOnSuccess = Resurrected_Presented`.
- `FactionSimEventPickerOnSuccessNotInHierarchy = Ambush_EnterHierarchy`.

`Resurrected_Presented` has `Resurrect=1`, `PickNewSimEvent=1`,
`EjectIfWarchief=1`, and `EjectIfOverlord=1`. Its `PickNewLocation` and
`ForcePickNewLocation` values are zero. This directly supports a returning
captain causing a new mission request; it does not say to clear every mission.

`Ambush_EnterHierarchy` offers `PromoteEmpty`, `PromoteDead`, and
`DuelAmbusherIntoHierarchy`, using job `PS_Subject`. A returning captain outside
the hierarchy therefore has a native promotion/duel route. Conflicts with that
captain's existing assignments are plausible; unrelated cancellations remain
unproven.

The pre-spawn event has `PickNewSimEvent=0`. Do not attribute the success event's
mission request to every stage of spawning the ambush.

### Mission expiry is measured in faction turns

`0x141B5EE88` increments the FactionSystem's 16-bit timestamp at `+0x218`,
then calls faction progression `0x140FDEC20` for active factions. This is
separate from the Cheating Death ambush's minute-based scheduling interval.

Mission commit `0x14061DE2C` computes a deadline at mission `+0x98` using
`LifeSpanPlayerCreated` for the player-created path and `LifeSpanGenerated`
for the generated path. The generated path can also use difficulty adjustment;
there is additional staggering for early created missions. A zero deadline is
handled separately. Do not infer an exact universal lifespan from one record.

For example, `Faction/Events/SimEvent:Duel` has both lifespans set to 3 and
uses `SimEvent_LifeSpan3_DiffAdjust`. These are turns, not three real minutes.

During faction progression, `0x141BF00C0` checks the deadline against the
current timestamp. At expiry it dispatches participant-related events, calls
native simulation `0x140622A84`, then clears the mission through
`0x14061DB24`. Expiry can therefore resolve a mission rather than merely hide
or cancel it.

### Fast travel and advancing time must be distinguished

`0x1418ED364` processes a pending map travel request. It passes a request flag
at its object `+0x420` to `0x1418921A8`, which schedules world reset through
`0x14178A4AC`. The flag is stored at world `+0xF51`.

World reset `0x141789F0C` calls faction timestamp advancement at
`0x14178A0A9` only when this flag and other native gates allow it. Map telemetry
also distinguishes action 2 (`FastTravel`) from action 3 (`AdvanceTime`), as
shown by `0x141B2A30C` and the travel request path.

The investigation has **not** established the request flag's value for the
user's ordinary same-region fast travel. It would be incorrect to conclude
that every fast travel advances a faction turn, or that the observed removals
must be expiry. World reset performs other work even when it does not advance
the timestamp.

`0x141B5E024`, called by world reset, leads through `0x140625FEC` to
`0x1404B1410` / `0x1404B27C0`. The inspected latter routine reconciles faction
bundles (including `Unloading bundle` diagnostics); it is not itself evidence
of a direct mission-clear loop.

Quest post-active entry `0x1419F8C34` has another conditional timestamp path,
controlled by `FactionIncrementTimeStampOnFinish` and its player-alive policy.
Many quest records set it. The examined data does not establish that every
Cheating Death ambush finishes through such an advancing quest.

### Missions can be removed without reaching expiry

| Native path | Confirmed behavior |
| --- | --- |
| `0x14061E814` | Before adding a new mission, checks existing missions for the configured `ClearExistingSimEventGroup`, optionally applies a specified result, otherwise clears the conflicting mission; also checks participant overlaps. This field is not `UniqueSimEventGroup`. |
| `0x1405969A4` | A changed participant can invalidate a mission. One participant flag causes whole-mission removal; other cases use native job validation and participant removal/replacement. |
| `0x141BF00C0` | Has participant invalidation branches before its expiry check. |
| `0x141BEFFB8` | Validates supported mission types on faction activation, including position and participant/job validity; can clear invalid missions. |
| `0x1405975F4` | Mission-to-quest binding can clear a previously linked mission when a selected quest is reused under the relevant branch. |
| `0x141C26E38` | Faction-runtime reset clears its missions. Reaching this function in a particular travel/ambush case has not been demonstrated. |

`0x14061DB24` is the central mission clear routine. It handles quest links,
participant links, `EventOnClear`, and object cleanup. Blocking all calls would
also block legitimate cleanup. `0x140622A84` is the separate native simulation
path, with a `Simulate - %s (%s)` diagnostic. Simulation/result application may
lead back to the same clear routine.

The participant/job validation path `0x141BF0A64` reaches `0x140621834`, also
used by army-order validation. This is a reason to include leader rank and job
names in any capture, not evidence that the expanded army-order feature caused
the reported issue.

## Captured fast-travel removal and v10.75 protection

The verified PID 14520 capture reproduced the disappearance after a travel
request with flag 0. Stakuga (Role_FaceEater) was subject of Duel serial 15345,
with Gorger as opponent and Tasty/Poisoner as backups. Its deadline was 1102.
At monotonic ms 630178250 the central clear hook recorded that Duel, another
Duel, GraugHeist and Trial_Ghuls, plus ambient/fort events, being cleared from
return address `0x14061B588`. Current turn remained 1101. This was premature
actual cleanup, not ordinary expiry or just lost icons. Two ordinary missions
were created immediately afterward. The log contains dropped-event notices.

The enclosing Add context was a FortDefense for Faction_island while the cleared
events belonged to Faction_MtnPass. That is an observed outer context, not proof
that the FortDefense definition requests wholesale cancellation.

The captured return address belongs to `0x14061B274(runtime, member)`, which
removes a hierarchy member and, for a dead member, clears missions whose
participants match the member's old position. Its query at `0x14061B575` calls
`0x14061E930`, which can compare participant position bytes directly. The cold
chunk at `0x141115604` returns true on matching row and seat without rejecting
the `FF/FF` absent-position sentinel or comparing faction identity on that branch.
Participant construction initializes those bytes to FF/FF. Fresh live reads also
found populated captain references still using FF/FF. An unplaced dead captain
can therefore appear to match unrelated missions that have no position either.
The previous observer did not capture the removed member/query, so that final
value in this particular incident remains an inference.

V10.75 adds `sow_nemesis_preservation.hpp`, installed/removed by automatic
Nemesis generation. It captures the dead member's faction/index/address before
native removal, with main-campaign active-region and roster identity checks.
The native removal and predicate still run. Only a native-true predicate at the
exact `0x14061B57A` return address can be changed, and only when:

- The query is FF/FF with the captured faction key.
- The mission belongs to that faction and an ordinary PowerStruggle/Hunting
  category, including Act2 variants.
- Every populated participant has an absent position and resolves to a different
  captain with matching faction/index. A reference to the removed captain keeps
  the native result.
- Empty slots are strictly optional, unbound and uncommitted; at least one real
  participant resolves. Unknown, malformed, positional or foreign references
  leave the native result intact.

The guard returns false for a proven unrelated absent-position match. It does
not block central clear, native removal, valid position matches, other callers,
expiry, simulation or ordinary completion. This does not restore already-cleared
missions or establish protection against every possible cancellation route.

With `nemesisMissionDiagnostics=true`, the background log adds:

- `hierarchy-remove-begin`: captured member identity; query fields are not yet
  available and display sentinel defaults.
- `hierarchy-position-match-native`: native-true predicate retained.
- `hierarchy-empty-position-protected`: unrelated absent-position match rejected.

The `hierarchy-removal` detail line includes member, faction key, index, role and
query row/seat. Diagnostics disabled still retains the gameplay guard. Both
features follow `enableAutomaticNemesisMissions`; no extra boolean was added.
Startup adds `[NemesisPreservation] v1 installed`; generation remains v6.

Rebuild/restart, wait for several missions, then fast travel within the region
to one of them. Check that existing missions remain and inspect the background
log. If the predicate never receives an absent-position query, the guard does
nothing and the identity trace can locate a different cause. Live validation
of this new protection is pending.

## Other unresolved paths

- Other disappearance reports may involve map visibility rather than actual removal.
- Other travel paths may advance a faction timestamp; the captured flag-0 incident did not.
- The exact removed captain/query in the captured cleanup, and other removal callers.
- Whether a new mission reused the same participant/group/linked quest.
- Whether any unrelated mission disappeared with no valid native reason.

There is currently no evidence for a blanket Cheating Death "cancel all
missions" operation. Its explicit new-mission request is confirmed; the cause
of the reported existing-mission losses is not.

## Observation build (implemented in v10.67)

Capture transitions rather than per-frame polling or every GameDB query:

1. Observe central clear `0x14061DB24` before cleanup. Record caller RVA,
   mission definition and address, faction, serial `+0x94`, deadline `+0x98`,
   current faction timestamp, linked quest, and participant identities/jobs.
2. Tag native simulation `0x140622A84` separately, so a later clear is not
   mistaken for unexplained cancellation.
3. Observe timestamp advancement `0x141B5EE88` and the map travel request flag.
4. Observe new mission commit `0x14061DE2C`, preserving its player-created flag,
   to correlate a removal with the incoming mission and its participants.

Keep native arguments, return values, and gameplay behavior unchanged. Avoid
synchronous large roster/trait dumps in these hooks; buffer compact events.
The subsequent v10.67 implementation and
capture instructions are documented in [NEMESIS-MISSION-AUDIT.md](NEMESIS-MISSION-AUDIT.md).

A useful first reproduction is an existing ordered mission and a natural
mission, with their names/participants noted, followed by one ordinary travel
within the region. Compare against a Cheating Death ambush separately. No new
deaths or waiting for a rare special scar are needed for the travel test.

The v10.75 guard addresses the subsequently captured removal path. Changing
expiry, preventing participant conflicts, and preserving a quest/map binding
are different fixes with different consequences.
