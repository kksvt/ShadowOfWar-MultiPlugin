# Automatic Nemesis missions — v10.75

Generation through the corrected Location route is user-confirmed. V10.75 adds
[scoped premature-cleanup protection](NEMESIS-MISSION-LIFECYCLE.md), awaiting a
new fast-travel test. Native expiry and legitimate completion still operate.

## Current blockers and fixes

The v10.72 live capture reached six ambient-Location candidates and 24 ordinary
category attempts, but never reached the builder wrapper. The v10.74 investigation
identified three further problems:

1. **Retry pacing depended on a native dirty update.** Maintenance
   `0x140FE1CA0` calls the full automatic pass only when runtime `+0x218` is set.
   Checking a 15-second timer inside that pass did not create independent retries.
   The added maintenance hook now offers the bounded supplemental opportunity
   after native upkeep on the same thread. It does not rerun full upkeep, set
   the dirty flag, advance faction turns or trigger expiry.
2. **Allocated empty cooldown tables reject every required cooldown.** All six
   selected captains in the read-only snapshot had the constructor-empty table
   at member `+0x258`: null entries, zero DWORD count and null category owner.
   Native `0x141BC0C2C` accepts a null table, but rejects a missing key in a
   non-null table. All 24 ordinary definitions require `PowerStruggle_CD` or
   `HuntingMission_CD`. This state is sufficient to block their preparation;
   the old log does not prove each failed attempt reached that check.
   The patch calls native initializer `0x141BBF840` only for this exact empty
   state at the ordinary supplemental preparation call site, with matching
   member/category and a verified ambient Location. It then requires the native
   cooldown check to pass. Existing initialized tables and deadlines are kept.
   Initialization also provides slots for future native cooldown deadlines.
3. **The plugin's preservation guard rejected empty optional slots.** Native
   construction retains optional reinforcement slots with no member. These now
   pass only when key=0, index=-1, builder=null, and neither Required nor
   committed-binding flag is set. Every filled optional participant remains
   reserved. Required, malformed or builder-backed unresolved slots still reject,
   and a candidate must have at least one resolved participant.

The same snapshot has StoryState 300, passing the Act2 category range, no active
runtime mission filter, and 70 unbound quest instances associated with the 24
ordinary definitions. Their coarse job-group availability flags are set. This
rules out universal quest occupancy; it does not establish full region, unlock,
job or participant eligibility. Those native predicates remain authoritative.

## Earlier admission blocker

Earlier captures reached category-weight calculations with zero ordinary missions
counted, but no member-assignment, category-attempt or builder calls. Increasing
weights could not fix a rejection before selection.

Read-only process inspection on 2026-11-28 (PID 21832, verified executable)
found 26 hierarchy members in the active Cirith Ungol faction. All 18 living
members already had a current assignment at member `+0x4F0`: 17 `Location`
events and one `FortDefense`. The native automatic pass excludes every non-null
assignment both during collection and before selecting a category. Background
Location placement therefore occupied otherwise usable captains.

The inspected Location events were questless, single-participant, generated
events with job `Location` / participant `Location_01`. Their deadline was 1103
at faction turn 1100. They were not ordinary mission assignments. This snapshot
establishes the admission blocker in that session, not every future selection
failure.

## Current policy

V10.71's live test reached no extra selection: its player-readiness helper
mistook `0x140631B1C`'s player-related object for a gameplay actor. That object's
`+0x26A8` does not satisfy the actor/stats contract, so the added path stopped
before scanning captains. V10.72 uses `0x1402F9F90`, traced from the scripting
`System.GetPlayer` binding returning `CPlayerObj`. Read-only inspection in PID
21944 verified its returned actor's stable stats back-reference, matching
player marker and 742 HP. The rejected object failed those same checks.
This corrects the added readiness gate; it does not relax mission reservations.

The normal native pass still runs. At most once every 15 seconds, an additional
opportunity offers up to six background-Location captains to the native member
selector. Candidate order rotates between opportunities. Requirements are:

- Active main-campaign faction, native runtime gate `+0x1F8` clear, runtime
  active byte set, and a validated living player actor/stats pair.
- Hierarchy rank exactly `Captain`, matching roster/faction/index/row references,
  no spawned actor or preset, and no dead/pending/native exclusion flags.
- Current assignment exactly a native type-2 `Location`, with no linked quest,
  nonzero generated deadline, no processing flag, and exactly one resolved
  `Location_01` participant with job `Location` and matching current-assignment
  back-reference. Other type-2 records and permanent Location events are excluded.

The native selector retains row setup, priority ordering, follower filters and
mission/job/quest eligibility. `0x140597F28` still has to accept the captain.
During the extra opportunity only, untuned generation categories return failure;
it can create only `PowerStruggle`, `PowerStruggle_Act2`, `Hunting` or
`Hunting_Act2`. The original pass's other categories remain native.

The native count/weight cache is refreshed before the extra attempts. Below the
configured target, ordinary weight is the larger of the native result and a
positive 10-to-zero taper. Weight becomes zero at the category target or accepted
candidate budget. All accepted ordinary candidates in the combined pass count
toward the budget. No GameDB definition or faction timestamp is changed. Native initialization
of an exact empty per-member cooldown table is the additional runtime repair.

## Preserving existing missions

After successful native construction, before automatic commit:

1. Every populated proposed participant must resolve in the active faction.
   Strictly empty optional/unbound slots are ignored as described above. A current
   assignment is allowed only for the verified background Location form above,
   on an unspawned member. Other current jobs remain reserved.
2. References in existing real missions, including optional and reinforcement
   participants, remain reserved even when their member's current job is empty.
   Exact background Locations are exempt from this blanket reservation.
3. A matching non-null `ClearExistingSimEventGroup` with a real mission rejects
   the candidate. Native quest enumeration must find a free candidate, and the
   scoped quest callback excludes already bound quests during binding too.

The plugin never manually clears `+0x4F0`. A winning native ordinary mission
replaces its participants' ambient Location through native commit/cleanup.
Normal failed-candidate cleanup remains in the automatic caller. The generated
temporary participants do not yet have committed-binding flag `0x20`; the
traced early binding branch is not taken by that construction path.

FortDefense, story/online events and real ordered/natural missions are not
treated as ambient placement. Normal completion, death invalidation, simulation
and expiry still operate. These guards protect the traced generation replacement
paths; unrelated native events can still end a mission. Native predicates can
still reject all offered candidates.

## Configuration and test

Over v10.74 replace `sow_nemesis_generation.hpp` and
`sow_nemesis_mission_audit.hpp`, add `sow_nemesis_preservation.hpp`, rebuild x64
and restart. `hooks.cpp` and its
configuration are unchanged. Earlier builds should use the full source package.

```cpp
constexpr bool enableAutomaticNemesisMissions = true;
constexpr unsigned nemesisMissionTargetPerCategory = 5;
constexpr unsigned nemesisMissionMaxNewPerUpdate = 2;
constexpr bool nemesisMissionDiagnostics = true;
```

Target range is 1..12; budget range is 1..4. Targets are native category counts,
not a guaranteed number of map icons or a separate quota for each allegiance.
Allied and enemy captains benefit where native mission rules allow them.

Startup must show `[NemesisGeneration] v6 installed` and
`[NemesisPreservation] v1 installed`. In a main-campaign region,
note existing ordered/natural missions, then play freely for 30–60 seconds with
living captains available. Check whether new missions appear and existing
assignments remain. No rare ambush, special key or advance-time action is needed
to collect the first extra-opportunity result. Loading/menu states may defer
an opportunity; suitable free quests and native candidates are still needed.

The existing `%TEMP%\SoW-NemesisMissions-....log` is readable while playing:

- `generation-location candidates / attempts / promoted`: eligible ambient
  captains found, native assignment attempts, and observed assignment changes
  to native type-1 missions. Native eligibility failures can leave attempts zero.
- `opportunity`: increasing sequence identifies independently paced retries,
  including retries with identical results at the same faction turn.
- `generation-preparation calls / cooldownChecks / emptyTableRepaired /
  cooldownRejected`: separates native preparation from the specific cooldown
  gate. Zero preparation calls means rejection earlier in category selection.
  Preparation without cooldown checks can stop at an earlier native quest gate.
  A repair count confirms initialization and successful native recheck; rejected
  initialized cooldowns remain rejected. Builder calls with zero native success
  instead point to native participant construction or its predicates.
- `stage`: `idle` means no extra opportunity was reached on that call (for
  example, its 15-second cooldown). Otherwise it identifies `runtime-gated`,
  `runtime-inactive`, `wrong-faction`, `player-not-ready`,
  `unreadable-hierarchy`, `no-location-candidates` or `selection`.
- `generation-selection-*`: source member, role, row and category, deduplicated
  by identity/result/turn. Failure can precede construction.
- `generation-candidate-accepted`: constructed candidate passed the new guards.
  This is distinct from the subsequent native `add-return` commit record.
- Explicit rejection records distinguish budget, participant/group conflicts,
  unresolved/unreadable state and no free quest.
- Summary weights report category count and native/effective weight at refresh.

Details use the buffered background writer, not per-candidate console output.
Assignment/category hooks are required even with diagnostics disabled because
the category hook scopes the extra opportunity. Disabling diagnostics removes
the lifecycle observer/writer, not the gameplay hooks.

Disable `enableAutomaticNemesisMissions`, rebuild and restart to restore native
generation policy. Already created missions remain native objects.

## Native map and validation

| Address | Role |
| --- | --- |
| `0x140FE1CA0` | Maintenance; full automatic pass is dirty-flag gated |
| `0x140597A9C` | Automatic pass, also called by per-frame maintenance |
| `0x140597D7C` / `0x140597F28` | Collection / member eligibility |
| `0x1405924EC` / `0x1405935DC` | Row-based member selector / category attempt |
| `0x140596270` / `0x1405963E0` | Recount and refresh / category weight |
| `0x140596C38` / `0x1407DFF2C` | Automatic generation / native builder wrapper |
| `0x14061DE2C` / `0x14061E814` | Commit / existing-event conflict handling |
| `0x14061F604` / `0x14061EE80` | Participant construction / conditional binding |
| `0x14061E9DC` / `0x14059785C` | Clear-group getter / quest enumeration |
| `0x1419EFAB4` | Quest candidate callback |
| `0x1401E4F54` / `0x14059662C` | Row rank / event type getters |
| `0x1402F9F90` / `0x1407A97DC` | CPlayerObj getter / native snapshot refresh |
| `0x141BC0C2C` / `0x140596DCE` | Cooldown check / scoped preparation return address |
| `0x141BBF840` / `0x141BB7578` | Native cooldown-table initialization / setter |

Nine hook entry signatures and seven added helper signatures are checked before
installation. Builder and preparation gateways forward their two/one native
stack arguments and include unwind metadata. The cooldown gateway also preserves
the original caller address used to restrict the repair.

MSVC x64 C++20 `/W4 /WX` fixtures cover ambient identification, real mission
reservation, unspawned/living/rank filters, native selection/construction and
failure, free-quest rejection, bounded attempts, rotating retries, accepted
budget, readiness, unchanged Location bytes, effective weights, shared log
reading and added counters. Added cases cover maintenance-only retry/pacing,
exact empty-table initialization and subsequent native acceptance, preserved
future deadlines, malformed/context exclusions, and empty optional versus
required/committed/filled participant slots. Machine gateways execute, including
five/six arguments, caller capture and exception unwinding. Full combined hooks syntax passes with and without optional
command rage recovery. Fixtures model native calls; they do not execute game
spawning or prove live mission preservation.
