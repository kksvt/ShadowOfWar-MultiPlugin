# Army leader orders and expanded reinforcements — v10.66

The user confirmed Warchief orders in v1. A supply cache raid still stopped at
two reinforcements, and Overlord assassination orders remained unavailable.
V2 addresses the separate backup groups and the early Overlord failure rule.
The user subsequently confirmed v2 working, including Overlord orders and
expanded reinforcements. The captured log identifies both AmbushGroup and
BackupGroup expansion. Backup2Group and expanded mission save/reload still
need isolated gameplay verification.

## Configuration

```cpp
constexpr bool enableArmyLeaderCommands = true;
constexpr int missionAmbusherLimit = 6;
constexpr bool armyOrderDiagnostics = true; // Temporary v2 test default.
```

Rebuild x64 and restart. The limit accepts 2 through 20; -1 keeps the native
list. Disable leader commands separately if desired. Startup reports
`[ArmyOrders] v2 installed; owned leader commands=1; reinforcement limit=6`.

This concerns army-screen mission orders, independently of Shift+X combat
commands. Owned living Warchiefs and Overlords in the main campaign can pass
the Captain-only assignment rank clauses while retaining their actual ranks.
For an eligible owned leader targeting a living main-campaign enemy, the exact
`CaptIsOverlordFollower_HLIsNotFollower` failure rule no longer wins first.
Its positive Overlord predicate remains native elsewhere. Empty/dead target
slots and other owned targets retain this restriction.
Other native ownership, quest, preset, mission and allegiance checks remain.
It does not unlock orders for hostile or imported defenders, dead captains,
or DLC campaign factions. An initial Command button with some other native
restriction can still remain unavailable.

The limit counts additional AmbushGroup, BackupGroup and Backup2Group
participants, excluding the main
attacker/mission subject. The inspected native group contains two slots, so
the familiar three allies can include a separate main attacker. Default six
therefore means up to six additional followers in the selected group.
Native assignment selects AmbushGroup against an enemy mission participant,
or BackupGroup/Backup2Group to reinforce an allied participant. The supply raid
reported by the user uses that route; v1 left it unchanged.
Natural mission generation retains its native
quantity weights; it does not automatically fill six slots.

Complete expanded missions before lowering the limit or disabling the feature
until persistence/reload behavior has been tested. Twenty is the number of
shipped job roles used by this implementation, not a verified safe AI limit.

## Native evidence and implementation

All addresses below are RVAs for the inspected build.

- Menu predicates `IsAliveCaptainFollower` and
  `IsAliveCaptainOrWarchiefFollower` contain Overlord/Warchief exclusions.
  During the member predicate evaluator (0x18AA56C), only these exact predicates
  and eligible owned leaders receive empty rank-condition links from
  0x18B0140 / 0x18B051C. Remaining predicate checks execute normally.
- Explicit player-job candidate validation (0x621834) scopes the RowRank view
  constructor (0x797180). A sole `Captain` row requirement is omitted for that
  eligible candidate; other rank lists and non-`PS_` jobs remain native. The
  general job matcher, member rank and hierarchy row are not changed.
- Hierarchy evaluator 0x18AB270 scopes only the failure rule
  `CaptIsOverlordFollower_HLIsNotFollower`. Position resolver 0x188CE30 verifies
  a living enemy member. Within that evaluation only, eligible owned leaders
  fail `IsAliveOverlordFollower`, removing this early failure branch. Other
  preset, locked-position and mission restrictions continue to execute.
- `Quest/Jobs/Group:AmbushGroup` lists `PS_Ambusher_01` and `_02`. The database
  also ships `_03` through `_20`. These are real, distinct roles; their
  relationship constraints are not all identical.
- BackupGroup and Backup2Group likewise list two jobs, with their own shipped
  `PS_Backup_01..20` and `PS_Backup2_01..20`. Three independent immutable
  bindings preserve those job identities. The Raid_Supplies assignment picker
  selects BackupGroup for an allied PS_Subject and Backup2Group for an allied
  PS_Other; Ambusher roles are not substituted for Backup roles.
- Job-list view constructor 0x189CC50 supplies both first-free-slot resolution
  (0x189D5E0) and actual native insertion (0x1BF02E8). Menu validation and army
  action submission share this resolution path. Native request processing
  (0x18911B0) invokes insertion, which appends a 64-byte participant entry to a
  variable-length vector. No separate three-participant cap was found here.
- The hook substitutes a stable private array of shipped roles in the caller's
  transient 48-byte iterator. Group records, source arrays, quantity weights,
  and mission participant storage are not patched. Unsupported/dynamic views,
  unresolved records and unexpected binding identities retain native behavior.
  With diagnostics enabled, each group's status change reports `expanded`,
  `unsupported-view` or `record-resolution-failed`, native count and flags.
- Immutable bindings survive until quiescent hook removal. Scoped rank changes
  restore nested state; there is no persistent demotion or global rank override.

## Verification and first test

MSVC x64 C++20 /W4 /WX passes for full hooks.cpp with and without optional command
rage recovery. Mocked tests cover leader/faction/dead exclusions, the exact
Overlord failure scope, empty/dead/owned/foreign target exclusions, unrelated
native rejection, nested/exception restoration, independent six-slot enumeration
in all three reinforcement groups, original
metadata and arrays, native/dynamic fallback and teardown. They simulate slot
selection; they do not execute the game's mission spawning code.

1. Use a local owned Warchief, then an Overlord, to order a suitable mission.
   Confirm their ranks remain intact and ordinary Captain orders still work.
2. Revisit the supply raid with an allied main attacker. Check whether Current
   Reinforcements reaches six and the next assignment is rejected when full.
   Also test adding ambushers against an enemy-led mission.
3. Launch it and count actual participants. Complete it and check the leaders'
   return to normal army roles. Save/reload a separate expanded pending mission
   to test persistence once basic spawning is confirmed.

Diagnostics are enabled for this build. If blocked, provide the menu action, mission
type, selected rank, number assigned, and `[ArmyOrders]` messages. No live game
memory was read or written while preparing this patch.
