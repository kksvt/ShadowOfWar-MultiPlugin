# Cheating Death — runtime chance control

Console v11 adds `cheatDeathChance <-1|0..100>` for future eligible rolls.
100/50/0 are percentages; -1 selects native chance. An explicit setting takes
precedence over the guaranteed roll from forceCheatDeath, retaining its requested
scar/title after a successful compatible roll. Delay, retries and queued returns
are unchanged. Settings are session-only. See [console syntax](DEBUG-CONSOLE.md).

## Transformation retry and one-shot recovery

Deferred duplicate recovery now includes `RoleTransformation_Ambush` when a
main-campaign death's native marking submits that request before setting the
dead flag. The updater retries the original definition/member after death is
final, with the existing identity, return-count, region, queue and spatial gates.
It does not erase foreign/invasion requests or bypass native transformation rules.

The native transformation event can clear the stored scar during marking.
A callback after original marking captures that final scar, including null;
later changes still invalidate the request. Ordinary return requests continue
to require a named scar. No new detours or boolean settings are added.

The configured return delay also applies to a transformation request constructed
inside captured death marking or its deferred/one-shot retry. Other transformation
requests retain their native 15–25 minute delay. A two-minute setting starts at
request construction; valid location, encounter and presentation gates still apply.

For a previously missed, explicitly verified transformation, F10 first checks
`plugins/SoW-CheatDeath-recover-transform-once.txt`, then the existing ordinary
recovery filename if that file is absent. The dedicated file accepts only
transformation rows. Each row is:

```text
seedHex identityHex returnCount currentRole scarNameOrDash factionName RoleTransformation_Ambush
```

`-` means an expected null scar, only valid for transformation recovery. This
is an explicit recovery manifest for known successful native marking, not an
automatic scan of dead captains. After exact identity/role/count/scar/dead-state
validation, the file is renamed `.claimed` before submission. It will not
overwrite an existing claim. Across restart it may restore the pending bit,
using the existing rollback on failed submission; scars, counters and roles
are not rewritten. Six-column ordinary recovery files remain compatible.

Startup: `[CheatDeath] recovery v2 installed`. Successful retry includes
`queued=1 ... ambush=RoleTransformation_Ambush`. The separate personal Ur-Benu
manifest is not included in public source archives. Native role selection is
retained; queue recovery does not guarantee the Stitch title or an immediate
ambush. Fixtures and syntax checks pass. The user confirmed that Ur-Benu returned
as the Stitch using this recovery; future automatic transformation retries still
need separate gameplay confirmation.

### Other return definitions checked

The shipped database contains 34 resurrection definitions and 98 ambush
definitions. Traversal of resurrection references through faction events and
rewards reaches five return definitions: the four existing `CheatDeath_*`
variants and `RoleTransformation_Ambush`. All five now participate in deferred
death-request retry. This covers the inspected database-reference graph;
script-generated or other dynamic requests require runtime evidence.

Three additional transformation ambushes are separate living-captain paths:
`RoleTransformation_Unashamed_Ambush`, `RoleTransformation_Shamed_Ambush` and
`RoleTransformation_Infested_Ambush`. Their rewards concern shaming/fleeing,
they require matching transformation jobs, and their native definitions allow
four retries with a 9–12 minute initial delay. They are not reached by the
inspected death-event/reward graph and do not use this observed pre-dead
duplicate failure. They retain native handling; blindly adding them to a
dead-captain retry would be incorrect. Story ambushes such as Zog are also
outside the death-marking recovery scope.

## Configuration and scope

Settings in sow_settings.hpp, followed by an x64 rebuild and game restart:

```cpp
constexpr bool enableCheatDeathTuning = true;
constexpr float cheatDeathDelayMinutes = 2.0f;
constexpr float cheatDeathChancePercent = -1.0f;
constexpr bool repeatSpecialDeathScars = true;
constexpr bool cheatDeathDiagnostics = true;
```

Current defaults retain the two-minute request delay and repeat scars, with
native chance restored. Delay accepts -1 for native timing or
0..1440 minutes. Chance accepts -1 for the native selected probability or 0..100
percent. Non-finite and other out-of-range configurations refuse installation.
Zero delay means the earliest eligible queue attempt. Setting the general switch
false installs no Cheating Death hooks. To observe native behavior, use both -1
values, repeatSpecialDeathScars=false and diagnostics=true.

Overrides require the native world faction to be an exact shipped MainGame
faction. Member overrides additionally require that member's own faction to
match this list: Faction_volcano, Faction_island, Faction_desert, Faction_MtnPass,
Faction_snowMtn, Faction_desert_Real, Faction_MinasIthil. Faction_None, invasion
factions and DLC campaign factions are excluded. No imported defender repair,
inventory, scar-cache, role-cache, saved counter or shared database writes are
performed by this module. Native routines still make their normal changes.

The preset does not guarantee every killed captain will return. The native death
table, preset/eligibility rules, marker-specific entries, compatible scars,
excluded inventory items and ambush conditions remain active. In particular,
the shipped beheaded-Orc death definition has no return-odds table; Olog head
removal has a separate path. It is not a useful first test to behead an Orc.

## What the native system does

Findings below come from the inspected executable and shipped game.gamedb,
rather than assuming community estimates are exact for this build.

1. A captain's death is checked for eligibility and a compatible resurrection
   table. Its campaign resurrection total and personal return count select an
   odds record, then marker/follower predicates and interaction-score ranges
   select an entry. The original random comparison is performed.
2. Passing that roll is followed by scar selection and additional compatibility
   checks. No available scar can still prevent marking the captain for return.
3. Successful marking increments the world and member resurrection counters and
   stores a pending scar. These counts advance at marking, not necessarily when
   the player sees the captain return.
4. Rewards/ambush scheduling and deferred role selection arrange the actual
   return. Missions, combat, region and spotlight/ambush conditions can postpone
   or prevent an appearance after the nominal delay.

The chance setting changes the selected entry's probability to the configured
value, including entries with included/excluded marker requirements and entries
whose native chance is zero. Use -1 to retain all native probabilities. The
existing random call remains; this is a probability override, not a multiplier
or additive bonus. With a configured value, a matching raised-undead or other
special zero-chance entry is also overridden; there is no separate exemption.

IDA confirms that `0x1406DBD4C` checks included markers at `0x1406DC026`,
excluded markers at `0x1406DC042`, follower status and score bounds before
calling the probability getter at `0x1406DC0C1`. A mismatching entry is skipped;
another entry can still match. The plugin does not force marker/predicate
matches, change which entry is selected or bypass scar/ambush eligibility.
Diagnostics retain `markerEntry=1` to describe the selected entry, even though
that no longer exempts it from the override. An eligible repeat-Olog-head-removal
entry can now report `markerEntry=1 chance=0.4000->1.0000`.

`Marker_SpecialButterfly` is an internal special-character marker. Shipped role
definitions including Singer, Poet, Tower, Whisperer and Ocker Baz/Gaz reference
it, alongside `SpecialButterfly_*` personality records. It is not itself the
Deranged flag: `MarkerList_Deranged_or_Butterfly` contains both `Marker_Deranged`
and `Marker_SpecialButterfly` as alternatives. Some transformations exclude
that combined group, preserving their special character/personality setup.
The preservation purpose is an inference from usage; it is not a UI trait name.

V10.73 startup reports `[CheatDeath] v4 installed; selected-entry chance includes
marker entries`. Over v10.72 replace `sow_cheat_death.hpp`, rebuild and restart;
configuration and the latest Nemesis-generation fix are unchanged.

## Interaction weights and apparent frequency resets

The shipped faction events support weighted interactions:

| Event | Interaction points |
| --- | --- |
| Captain kills player (named/grunt event variants) | 100 |
| Kill-player assist | 20 |
| Distance/clash showdown given | 20 |
| Gain interrogation intel | 10 |
| Set interrogation subject | 20 |
| Despawn while fleeing | 10 |

Rewards and score maintenance/decay also participate. These are event values,
not a promise that every spoken line grants a particular score. The diagnostic
observes the score query the game already makes, avoiding extra queries that
could themselves update score maintenance.

Ordinary entries for the earliest world-return band include 0%, 30%, 80%, 100%
across increasing score bands. Later world-count bands use different tables;
the world-total >=5 band includes ordinary 10%, 20%, 25%, 20%, 60% bands plus a
marker-specific lucky entry. First matching ranges win at overlapping endpoints.
Personal-repeat tables and death type add further variation. Frequency is not
simply one probability that decreases after each visible return.

The world resurrection total is a 32-bit field at faction-system+21C. Its loader
reads the serialized `Resurrected` key with default zero. This does not support
a small-counter overflow explanation for a reset after a modest number of
captains. A missing key would load zero, but we have no evidence that happened
in the user's save. The cause of that reported reset remains unproven. Diagnostics
report a decreasing total observed at the same world-object address, without
claiming why it changed or altering the counter.

## Return delay

The four native Cheating Death ambush definitions use a shipped **15–25 minute**
delay range, not a fixed 25–30 minutes. Their retry delay is 0.25 minutes. Native
conditions can explain a longer apparent wait, although no particular observed
wait has been diagnosed here.

The module changes the constructor's caller-owned delay pair for
CheatDeath_Ambush, CheatDeath_Betrayal, CheatDeath_Bleedout_Betrayal and
CheatDeath_FollowerStillLoyal. The preset supplies 2..2 minutes. The native
constructor converts that to its world timer. Existing queued return requests
keep their old due times; kill a fresh eligible captain after restarting to test.
Army views and paused gameplay do not represent elapsed active world time.
Stay in a suitable region with the world running and allow native ambush gates
to clear; two minutes is the earliest attempt, not a forced exact appearance.

## Repeating special scars and titles

Two separate usage penalties matter:

- Scar-cache weights decline with use. Machine/Stormbringer/Claw bookmarks start
  at 10000, then 1, 0.01, 0.0001. Many ordinary scars start at 1000 and decline
  through 10, 1, 0.01, 0.0001.
- The role picker applies a separate per-use weight reduction. Machine and many
  other special roles have base weight 1 and per-use reduction 99, preventing a
  later ordinary weighted pick even if its scar is selected again.

With repeatSpecialDeathScars=true, eligible scar queries inside native death
marking use the shipped first-use weight for 21 reviewed decreasing-weight scar
records. Fixed-weight records, compatibility checks and existing-scar rules stay
native. The role picker ignores its usage penalty for this reviewed list:

Role_Machine, Role_StormBringer, Role_FlameOfWar, Role_PlagueBringer,
Role_Infested, Role_Stitch, Role_Beast, Role_Unashamed, Role_Claw, Role_Hook.

This makes repeat compatible transformations possible. It does not force a
particular title, remove death/scar/personality/class requirements or promise
every unique title can repeat. The 21 scar-policy names and first-use values are
listed in sow_cheat_death.hpp. No global once-per-campaign history is erased.

The role query substitutes a private read-only zero-penalty pair only for the
verified role-picker return address. The role setter and save loader receive
the real writable cache entry. Real use counts continue to increase and remain
available to the save and diagnostics. Role selection may be deferred, so its
candidate log cannot always be tied to the initial death's member address.

## Diagnostics and first gameplay test

Since v10.80, console commands can run with `enableCheatDeathTuning=false`.
The shared hooks then use native chance/delay/scar-use policies; automatic retry
and F10 recovery are disabled. Only explicit console policies override deaths.
See [console commands](DEBUG-CONSOLE.md). Console output uses a bounded worker so
text selection does not block a game-thread console write.

With cheatDeathDiagnostics=true, output goes to the debug console/debug output
and `%TEMP%\SoW-CheatDeath.log`. The file is appended across launches; identify
the latest `v3 installed` boundary when sharing a capture. Messages include:

| Message | Meaning |
| --- | --- |
| decision | Member/role/death, world/personal counts, observed score, selected chance and native roll result |
| scar-candidate / scar-selected | Queried eligible candidate weights and native selected record |
| mark-finished | Pending bit, personal/world counts and stored scar after native marking |
| return-delay | Native and effective requested delay; existing queue entries are untouched |
| role-candidate / role-applied | Usage penalty decision and eventual native role assignment |

Scar candidate logs represent weight queries, not a dump of every rejected
predicate. A failed pre-chance decision cannot identify every rejection reason.
Role candidate observations are deduplicated by role/use count/change to reduce
noise. No per-frame scan, polling thread or actor memory writes are added.

For the first test, rebuild/restart with the preset, kill a fresh ordinary
main-campaign captain without beheading, and look for `decision`,
`scar-selected`, `mark-finished` and `return-delay`. Allow at least two minutes
of active world time in the relevant region outside mission/ambush blocks.
Share the newest log section whether or not a return occurs. Testing repeated
Machine/Stormbringer transformations additionally requires compatible new
deaths; a plain returned captain alone does not validate repeat-special behavior.

## Native locations and validation

All addresses refer to the inspected 140000000-based x64 build:

| Native path | Address |
| --- | --- |
| Death eligibility/roll | 1406DBD4C |
| Existing interaction score query | 140595364 |
| Selected entry chance getter | 1406DC504 |
| Mark eligible death and update counters | 141BC5D44 |
| Scar selection / cached weight | 141B5AA00 / 141B5C97C |
| Return-request constructor / delay getter | 1406DE014 / 1406DE0E0 |
| Role usage query / picker return site | 141B5C18C / 141BD827C |
| Native role setter | 141BC63F8 |
| Faction-system saved counter loader | 141B5D254 |

The module signature-checks nine gameplay hooks plus the two marker accessors.
v10.62 additionally checks and installs three observation hooks only when
cheatDeathDiagnostics=true; those observe death-event lookup, faction-event
submission and ambush-request queuing. Query gateways preserve native volatile-register expectations and
integer/float returns; the scar-weight function is a float return despite the
decompiler's misleading double declaration. Nested scopes restore prior state.

The synthetic fixture covers configuration bounds, campaign exclusions, argument
and return forwarding, nested scopes, marker-qualified probability overrides, native/zero/
configured delay pairs, scar-weight overrides without cache writes, role-picker
private values versus real setter increments, marking and teardown. The full
v10.60 suite contains 20 fixtures and full hooks.cpp MSVC x64 C++20 /W4 /WX
checks with and without optional command rage recovery. These are code checks;
actual captain returns, timer behavior and repeat titles still require gameplay
verification. No DLL was built/deployed or live game memory changed by preparing
the source package.

## v10.62: marked deaths without a queued return

Live v1 testing confirmed ordinary chance overrides, first-use scar-weight
overrides and native pending-return marks. It did not confirm the configured
two-minute return timer: there were no return-delay messages for the tested
deaths. The setting currently overrides a newly constructed request's delay;
it does not itself make the engine construct that request or start a timer at
the moment of death. End-to-end timing remains unverified.

Read-only process inspection found an older CheatDeath_Ambush request tied to
Minas Morgul while the player was in Cirith Ungol. Travelling to Minas Morgul
produced a returned captain, and the request subsequently left the queue. That
captain's decapitation correctly failed another return roll. The four newly
marked Cirith captains remained dead/pending after the player returned, with no
ordinary CheatDeath_Ambush request for their region. No ambush was active, and
the main allow flags and post-quest gate did not explain the missing request.
The faction event dispatcher was not stuck in its processing-busy state and its
deferred event queue was empty in the inspected snapshot. These are snapshots,
not a continuous trace or proof that all native conditions passed.

Native queueing rejects duplicate ambush definitions in several cases without
checking region. Different explicitly supplied members can be allowed through;
it is incorrect to assume every cross-region request blocks every new return.
The old Minas request was viable, but clearing it did not solve the Cirith case.
The Rebellion has not been established as the cause, nor is permanent save
corruption established. Earlier attribution of the stall to that old request
was incomplete.

The new three-hook diagnostic leaves all gameplay policies unchanged:

| Message | Observation |
| --- | --- |
| death-event-submit | Native event name and faction-system processing-busy flag at submission from a tracked death |
| death-handoff | Native death-event getter result, number of event submissions and queue calls observed during marking |
| queue-request | Return definition, supplied member, current marking scope, active ambush pointer and before/after queue counts matching current/other regions |

Each native call still runs exactly once with its original arguments and result.
The hooks do not enqueue, erase, retime or rewrite requests. Queue samples are
bounded to 512 entries and unreadable/malformed envelopes are reported. Native
queue return values are not treated as success: the routine commonly returns
false even after deferring a request. Unchanged counts likewise do not establish
an exact rejection reason. Death events can be processed asynchronously, so
queueCalls=0 during marking alone is not proof of failure; later queue-request
messages must also be considered.

Rebuild/restart and expect `[CheatDeath] v2 installed; death-event/queue handoff
observation`. Kill one fresh eligible captain without beheading in the main
campaign and share that death's complete log section. The new hooks cannot
reconstruct event calls from deaths that happened before installation. No long
waiting test is needed to capture the initial handoff. Keep the process server
available if convenient for another read-only queue snapshot.

Additional native boundaries: DeathEvent getter 141BBC468, faction event submit
14040C0AC and ambush queue 1406DDCB8. Their first 12 bytes were checked against
the live inspected executable before implementing the diagnostic. The targeted
fixture adds native forwarding, handoff counts, queue region/bounds,
diagnostics-off behavior and unchanged request-memory checks. Full hooks.cpp
MSVC x64 C++20 /W4 /WX checks pass with and without optional rage recovery. Other
gameplay headers/settings are unchanged from v10.61; its retained regression
suite was not needlessly repeated for this scoped observer addition.

## v10.63: deferred duplicate retry and one-shot recovery

The v2 Pathfinder test established the complete observed path: native 20% chance
became 100%, a CutsHead scar was stored, WillResurrect_PlayerSlash submitted a
CheatDeath_Ambush request, and its delay pair became 2..2 minutes. Live inspection
initially found 2.658 seconds remaining on the world timer. After expiry the
matching request left the queue, dead/pending flags cleared and the captain had
a live actor with 10,368 health. Visual presentation still relies on gameplay
feedback. This validates one request timer and resurrection, not every return
gate, scar/title or delayed situation.

The subsequent Beast Butcher death passed marking but failed to add its request.
Static ordering provides a narrow cause: 1406DB95C calls marking/events, and
only afterward sets member dead bit 2. The native duplicate queue path permits
distinct supplied members when its IsDead helper 14114DFE8 returns true; before
that flag is set it can reject the later same-definition request. No later retry
of that already-processed death event was observed. This explains a reproducible
ordering problem; it does not establish the cause of every missing native return.

The queue hook is now a gameplay dependency even with diagnostics disabled.
It remembers only an original main-campaign return request made inside tracked
marking for the same member, with pending bit set, dead bit not yet set, and an
existing same-definition queue entry. Requests already stored for that exact
member/definition are not remembered. No chance roll or death event is replayed.

A new signature-checked gateway observes the existing ambush-manager update at
1401E2A58. After native update returns, the retry runs on that game thread, at
most once/second, with a fixed 32-entry backlog. It waits for the dead flag,
checks the owned roster, identity, pending flag, scar and personal return count,
and then calls the native queue again. The stored definition is retained,
including betrayal/loyal definitions; this does not turn allies into enemies.
It pauses outside the requested region and while an ambush is active, allow flags
are false or the queue is being iterated. Malformed queue/roster bounds do not
reach native construction. Ten failed native submissions exhaust that entry.
Native predicates, presentation, retry processing and configured delay remain.

The earlier four captains survived the restart as the same dead roster identities
with their scars/counts intact, but their pending bits were now clear. Merely
retrying currently pending members would therefore miss them. The plugin cannot
infer from a scar alone that any arbitrary dead captain deserves resurrection.

For these known incidents a separate personal text file lists exact seed,
identity/index, expected personal return count, role, scar and faction. It also
includes the subsequently verified Beast Butcher, making five entries. This
user-specific file is not part of the general source package.

To use the supplied recovery:

1. Merge hooks.cpp and both Cheating Death headers from v10.63, rebuild x64 and
   restart. Keep enableCheatDeathTuning enabled; no additional boolean is needed.
2. Copy SoW-CheatDeath-recover-once.txt from the separate personal package to the
   game's x64/plugins directory alongside the DLL. Do not rename it.
3. Load this save, enter ordinary free-roam in Cirith Ungol and press **F10 once**
   while the game is focused. No automatic broad recovery occurs at startup.
4. Look for `recovery manifest claimed` followed by five `recovery-request ...
   queued=1` lines and native `return-delay` messages. Each queued timer starts
   at submission, while native gates can stagger or postpone actual appearances.

Every entry must match the current region's owned roster, complete saved identity,
role, stored scar, personal count and dead state before the file is claimed.
Any mismatch refuses the whole batch without rearming flags. This prevents
matching merely by title or reusing old process pointers. The parser allows
1..8 distinct bounded entries and rejects malformed/extra fields. Normal gameplay
without the optional file or F10 is unaffected by the one-shot recovery path.

The file is renamed to .txt.claimed, without overwriting an existing claim,
before any game changes. It is never replayed automatically after restarting.
Each legacy submission re-arms only native pending bit 4 via 141156740, then uses
the native queue. If insertion is not observed, that newly restored bit is rolled
back when identity/count/scar remain unchanged, and a bounded retry can follow.
Original pending bits are not cleared by a failed retry. Existing counters,
selected scars and death types are not rerolled or incremented by this module.
Missing role-reward side effects are not replayed; a particular transformed title
is not guaranteed by this queue recovery.

If the process exits after claiming but before successful submissions, the file
remains claimed to avoid repeating an uncertain operation. Share the log before
manually restoring it. The native queue's false return is still not a success
indicator; exact queued faction/index/definition matches establish insertion.
This is an explicit main-campaign recovery utility, not imported defender repair
and not a general mechanism for resurrecting legitimately ineligible deaths.

Startup reports `v3 installed` and `recovery v1 installed`. New normal retries
use `deferred-request remembered` / `deferred-request ... queued=1`. The existing
handoff observations remain behind cheatDeathDiagnostics. Game logic works with
that switch off; the new manager update and queue hooks remain installed.

Targeted fixtures cover owned roster resolution, identity reuse, scar/count/dead
guards, duplicate avoidance, native false return, premature-duplicate then
post-death acceptance, legacy rearm/rollback, unchanged counters/scars,
processing gates, retry bound, strict manifest parsing, actual claim rename/
non-overwrite/restart behavior, native update return forwarding and teardown.
Full hooks.cpp passes MSVC x64 C++20 /W4 /WX with/without optional command rage
recovery. Initial live confirmation is recorded below. No DLL
or game-memory write was performed while preparing this package.

## Recovery feedback, 2026-11-27

After the user pressed F10, the manifest was claimed and all five exact recovery
entries reported queued=1 on attempt 1. The user subsequently witnessed the
Beast Butcher, Guardian of Mordor (AxeHead scar), Stoneskin and Literate One returning. This
confirms four of the five targeted returns; it does not establish that all five
have appeared. Killing the returned Beast Butcher again selected Metal_Head,
advanced its native personal counter from 1 to 2 and triggered a deferred native
queue retry which reported queued=1. Its next visible return is not yet confirmed.

The user subsequently shamed the returned Guardian of Mordor, who became the
Unashamed; this is separate from his confirmed AxeHead return.


## Forced special-role rewards — v10.88

Explicit console requests for the 31 mapped special return titles now schedule
their complete native spawn reward, replacing the late title setter for those
requests. This supplies each family's native marker/picker/personality/scar
changes while preserving native prerequisites and queue timing. Ordinary scar
requests retain ordinary behavior. See [forced return rewards](FORCED-RETURN-REWARDS.md)
for mappings, session/reload limits and the gameplay test; voice/weapon results
are not yet confirmed in this build.


V10.89 distinguishes repeat-scar usage penalties from native regional title
exclusion. Explicit mapped forced returns omit only their requested title from
a private query context; ordinary generation and other compatibility gates
remain native. The first rejected Flame of War attempt found an already-indexed
Nazu of that title, despite his death. See the forced-return guide for evidence
and retesting. ForcedReturn diagnostics now also reach SoW-CheatDeath.log.


V10.90 also omits the current-title replacement threshold for explicit mapped
forced-return queries. Native title selection normally requires a strictly
higher RoleReplaceValue, which rejects Wise (20) -> Flame of War (20), regardless
of the region. The exception changes a temporary context only and retains
other compatibility checks. New policy invocation counts accompany ForcedReturn
messages; see the forced-return guide for the exact native branch and tests.


## Blight hood and poison scar - v10.91

The poison face scar can overwrite Blight_Helmet with a higher-priority empty
helmet. A separate cosmetic insertion fix now retains an already-equipped role
hood while allowing native scar-history bookkeeping to finish. It adds no hood
roll, changes no return odds and does not retrofit old appearances. See
[the poison/hood evidence and test](PLAGUE-HOOD.md).
