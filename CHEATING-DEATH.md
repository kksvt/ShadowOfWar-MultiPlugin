# Cheating Death — v10.62 experimental controls and handoff diagnostic

## Configuration and scope

Settings in hooks.cpp, followed by an x64 rebuild and game restart:

```cpp
constexpr bool enableCheatDeathTuning = true;
constexpr float cheatDeathDelayMinutes = 2.0f;
constexpr float cheatDeathChancePercent = 100.0f;
constexpr bool repeatSpecialDeathScars = true;
constexpr bool cheatDeathDiagnostics = true;
```

This is the requested first-test preset. Delay accepts -1 for native timing or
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

The chance setting changes the selected ordinary entry's probability to the
configured value, keeping the existing random call. Entries with included or
excluded marker requirements retain their native probability. Thus the special
mercenary/raised-undead entries are not converted to unconditional 100% returns.
Score bands and other entry predicates are still selected natively; the setting
is a probability override, not a multiplier or an additive percentage bonus.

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

With cheatDeathDiagnostics=true, output goes to the debug console/debug output
and `%TEMP%\SoW-CheatDeath.log`. The file is appended across launches; identify
the latest `v2 installed` boundary when sharing a capture. Messages include:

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
and return forwarding, nested scopes, marker-specific exclusions, native/zero/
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
