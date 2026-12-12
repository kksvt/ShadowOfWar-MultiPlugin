# Gameplay debug console — v10.152

Experimental debug tools for the inspected SoW build. Rebuild/restart and look
for `[SoWDebug] v24 installed`. Set `enableDebugConsole=true` and
`enableDebugCommands=true`. Command input is independent of
`enableCheatDeathTuning`. hooks.cpp includes, installation and removal are wired.

With tuning off, the shared native hooks and game-thread command service still
initialize, but chance/delay use their native sentinel settings, repeat-scar
changes are off, automatic duplicate retries are off and F10 recovery is off.
An explicit `forceCheatDeath` command still supplies its requested session policy.
It does not implicitly enable the configured 2-minute/100% test preset or
automatic retries. The Forge title offer service belongs to the console module
and remains configurable with `forgeChance`, default 5%.

Click the plugin's Windows console, type a command and press Enter. Input is
queued; return to/resume the game for execution on the native update thread.

## Granting gear

`giveGear <Gear|NG_record> [secondary=<affix|random|none>] [look=<record|native>] [level=<1..90|native>] [unlocked=<true|false>]`
creates one main-campaign item, defaulting to player level and an unlocked primary.
Explicit positive levels are capped at 90. `unlocked=false` retains a native
unlock challenge; recipes without a valid locked challenge are refused. Arguments
may also be positional. Omitted secondary selects a random entry from that
gear's native initial secondary pool; omitted look uses its native builder. The compact
`RangerSword` look alias selects a standard Ranger sword model.

```text
giveGear Humiliator
giveGear NG_1Sword_E_MightUnlimOnEliteKill_4E secondary=1Sword_ChanceApplyFireOnCrit look=RangerSword
giveGear Humiliator - RangerSword
giveGear Humiliator level=90 unlocked=false
listGear humiliator
listGearBonuses Humiliator
listGearLooks Humiliator
listGear - 1
```

Lists show 20 records per zero-based page, support case-insensitive filters,
and show readable English names alongside identifiers. A gear name supplied
to the bonus/look list filters compatible choices. Use compact names without
spaces or the exact listed record identifiers. Unknown/ambiguous names and
incompatible bonuses/slots are rejected. See [giving gear](GIVE-GEAR.md) and
the complete [supported values](GEAR-CATALOG.md).

## Commands, help and current values

Command names and option keywords are ASCII case-insensitive. `CheatDeathChance`,
`cheatdeathchance` and `CHEATDEATHCHANCE` select the same command; `ON`, `Off`,
`NATIVE`, `ALL`, `ORC` and `OLOG` work like their lowercase spellings. Title,
scar and personality lookups and catalogue substring filters also ignore ASCII
case. Native records retain their original canonical names. An exact record
name wins; an ambiguous case-only match is refused rather than selected arbitrarily.

Typing a tuning command without arguments prints its accepted arguments and
current setting, without changing it. This covers `cheatDeathChance`,
`forgeChance`, `fellRiderDamage`, `fellRiderStacking`, `empressChainDamage` and
`forceCheatDeath`. Chance help distinguishes a startup setting from a console
override and reports whether the hooks are available. Native mode displays
`native (-1)` rather than claiming a fixed roll probability.

```text
cheatdeathchance
CHEATDEATHCHANCE 50
help cheatdeathchance
fellriderstacking
EMPRESSCHAINDAMAGE NATIVE
```

For example, after setting 50, bare `cheatdeathchance` prints its syntax and
`current cheatDeathChance=50.00%`. `help <command>` shows the same usage/current
value without executing that command. `help` lists the registered commands.
Optional-argument actions retain their defaults: bare `revealIntel` still
reveals the current region, and bare list commands still show page zero; they
also print their available arguments first. Queries use the same queued
game-thread execution as other commands, so resume play to receive the result.

### Adding a command

The `commandTable` array in sow_debug_commands.hpp is the single source for
dispatch and help. Each entry declares its canonical name, argument synopsis,
description, minimum/maximum argument counts, handler and optional current-value
callback. Argument counts exclude the command name; handlers receive an
`Arguments` vector with the canonical command name at index zero. The parser
enforces each entry's bounds, so adding a command does not require extending
an if/else dispatcher or a separate global token limit. Native gameplay helpers
and their eligibility checks remain separate from these command handlers.

Define the handler/current callback before the array, then append an entry:

```cpp
Command{"example", "<value>", "description", 1, 1, &RunExample, &CurrentExample},
```

Use a null/omitted current callback for actions without a persistent setting.
The reader thread still only queues text; native work stays on the game thread.

Empress chain damage can be tuned during play:

```text
empressChainDamage 75
empressChainDamage native
empressChainStatus
```

The value is percentage per confirmed chain kill. The replacement uses one
native Raider damage stat, with the original Empress chain formula suppressed.
Accepts `native`, `-1`, or 0..10000; 0 disables the replacement bonus. `native`
selects the equipped mask's original percentage (normally about 33%), not its
original chain formula. Existing strength updates without extending duration.
Changes are session-only; `empressChainDamagePercent` sets the startup default.
`empressChainStatus` reports owned contribution and remaining time.
`empressDamageDiagnostics` enables relevant `[EmpressDamage]` console output.
There is no damage overlay. See [Empress damage](EMPRESS-CHAIN-CARRY.md).

Fell Rider damage can also be tuned during play:

```text
fellRiderDamage 50
fellRiderStacking on
fellRiderStacking off
fellRiderStatus
```

The percentage accepts 0..10000 (0 disables damage only). In the current weighted
configuration, 100 applies the configured species weights and 50 halves them.
Stacking adds the weights; with stacking off, the strongest single nearby
species weight applies. The status/argument-free query reports both the
configured scale and active bonus. Both
commands require installed/enabled Fell Rider beast bonuses, apply without
re-equipping and reset on restart. They do not change Wrath rewards or radius.
See [Fell Rider](FELL-RIDER.md) for configuration and the native Wrath-meter pulse.
This is not the game's internal console and does not accept arbitrary scripts.
The queue holds 16 lines, each at most 255 characters. Database names resolve
case-insensitively as described above. Output can interleave with other diagnostics.
Existing console mouse/selection flags are retained; only line/echo input modes
change while the input reader is active, and those modes are restored on removal.

## Console selection and output

All plugin console messages and input echo go through a bounded asynchronous
writer. Game threads format and try to enqueue messages; they never wait for the
console host or its stdout lock. Selecting text can pause the console display,
but gameplay continues. Press Esc to end selection and resume the display.
Mouse selection/QuickEdit is not disabled.

The queue holds 256 chunks of up to 2047 bytes. If output stays blocked or
producers contend, console-only messages can be dropped; a summary is printed
when the writer resumes. Existing per-feature file logs remain separate and
unchanged. This is best-effort console output, not a guarantee of complete log
history, and does not make unrelated file I/O asynchronous.

Shutdown cancels blocked synchronous output and waits within a bounded interval.
If the writer cannot stop, removal fails instead of permitting DLL unload with
a live worker. Pending console messages are discarded on removal. Restart does
not replay them.

```text
help
status
revealIntel
revealIntel all
listAmbushes
listCheatDeath
listAmbushes 1
listTitles Destroyer
listTitles - 1
listScars Head
listScars - 1
listPersonalities
listPersonalities - 1
listPersonalities Twisted
spawnCaptain NemesisForge_Role_Destroyer
spawnCaptain Role_Lithlad
spawnCaptain Role_ManHunter orc Orc_Professional1
spawnCaptain Role_ManHunter Orc_Twisted2
spawnCaptain Role_Stitch olog
forceCheatDeath ScarBookmark_Role_Machine Role_Machine
forceCheatDeath Role_StormBringer
forceCheatDeath CutsHead
forceCheatDeath off
cheatDeathChance 100
cheatDeathChance 50
cheatDeathChance 0
cheatDeathChance -1
forgeChance 0
forgeChance 5
```

## Listings

### Captain intel

`revealIntel` grants the current region's highest native intel tier to living
army captains, both Warchief ranks and the Overlord, including followers and
undiscovered captains already assigned to the army. `revealIntel all` applies to
supported loaded main-campaign rosters and the active invasion roster, if any.
It does not load absent regions, affect every stale imported roster, reveal DLC
mercenary campaign factions, or continuously reveal future new captains.

The game-thread command calls the native setter `0x140353EC4` with requested
tier 255, optional faction intel-gain event false and force/downgrade false.
The setter clamps to the faction's supported maximum, updates the intel flags
and native UI/actor notifications. The inspected Default setup has three tiers;
the command does not hardcode the maximum to tier 2. It does not directly write
the intel byte or manufacture an interrogation sequence. Intel may persist
through the game's normal save path. Dead/mock-dead and unassigned members are
skipped. The summary reports changed, unchanged and skipped members; unchanged
does not by itself prove every native reveal condition succeeded.

Roster keys, owner, index/identity and array bounds are checked before execution.
Shared pool entries belonging to other factions are normal and are filtered.
An incomplete initial roster capture refuses the reveal before making changes.
A profile card already open may need reopening after the native update.

### Ambush and Cheating Death inspection

`listAmbushes [page]` shows all native pending ambush requests, including the
primary list and the staging list used during processing. The active ambush
controller is reported separately; it is not another queued request. Pending
entries show definition, origin region, referenced member region/index, resolved
member address/current role when available, raw timer deadline and earliest
remaining delay in seconds. Memberless scripted requests legitimately have a
null reference and index 4294967295. Unknown records are marked unavailable.

`listCheatDeath [page]` shows:

- native requests for the four Cheating Death ambush definitions and
  `RoleTransformation_Ambush`, plus a matching active controller;
- loaded members with the native CanResurrect flag, their dead state, scar,
  return count and whether a matching pending native request was observed;
- the plugin's separate deferred-retry backlog and automatic-recovery status.

Role transformation requests can also serve living-captain transformations;
their presence alone does not prove a Cheating Death return. A marked captain
is not necessarily queued. The plugin retry backlog is not the native queue.
Active controllers expose their definition here; this command does not infer
their member targets from the pending-request layout.

Pages start at zero and contain up to 25 entries per section. Stored order does
not promise execution order. Remaining delay is the earliest timing threshold,
not an exact appearance prediction: region, mission, presentation and other
native gates still apply. Zero seconds does not prove a request can fire now.
Minus one means the timer could not be read. Clock conversion mirrors native
`0x1406819B0` using its world clock; it is not wall-clock time. Captures are
bounded and best-effort, with incomplete/changed bounds reported explicitly.

These listings read game data only. They do not enqueue, dequeue, retry, clear,
reset timers, force an event or change death flags. They work with automatic
Cheating Death tuning disabled, provided console commands are enabled.

The native manager is `world+0x30`: active controller at `+0`, primary request
vector at `+0x338/+0x340`, staging vector at `+0x350/+0x358`. The base request
contains origin faction `+0x18`, definition `+0x20`, member key/index
`+0x28/+0x30`, earliest timer `+0x38`. Active definition is at controller `+0x90`.
No new engine detour is added. The intel setter signature matches IDA, disk and
read-only live process reads. A live queue read also confirmed five named
requests across ordinary, return and transformation categories. No live reveal
was executed during preparation.

### Role, scar and personality catalogues

`listTitles [filter|-] [page]` lists the loaded role-definition category.
`listScars [filter|-] [page]` lists the loaded scar category.
`listPersonalities [filter|-] [page]` lists Faction/Personalities. Pages start at zero
and contain 25 matching entries. Filtering is an ASCII case-insensitive substring search.
The footer gives total matches. `-` means no filter. All named category records
are listable; listing does not establish that a record is safe for creation or
forced resurrection. Unknown identifiers are rejected rather than guessed.

## Captain creation

`spawnCaptain <Role> [orc|olog] [Personality] [tribe=<name>] [tint=<name>]` uses the native Captain/Captain_Olog builder,
then native hierarchy assignment. It requires a loaded main-campaign region,
validated living player and clear runtime gate. Empty unlocked Captain seats
are preferred. If none exist, v10.84 may vacate one unspawned dead Captain's seat
through the native removal routine, then rescan and require a genuinely empty
unlocked seat before creation. The old member remains in the roster history;
the command does not delete it or clear death/return flags.

Reclamation requires matching faction/index/full identity, row and seat. Living
captains, pending returns, special follower states, active actors, presets,
assigned jobs, mission references, any matching native queued event and plugin
recovery/title reservations are excluded. An active ambush or incomplete queue,
mission or hierarchy read prevents dead-seat reuse. These checks can also refuse
a harmless grave with stale assignments; the console reports the blocking reason
instead of guessing. Warchief/Overlord seats and locked slots are not candidates.

Native removal can update rank, location, UI and army bookkeeping. It is not a
single array write and is not the broader roster-deletion or kill/despawn path.
If removal is unconfirmed, creation stops. If later creation fails, a successfully
vacated seat remains empty; there is no unverified rollback. Gameplay verification
of this fallback remains pending. Move a follower to the garrison if every seat
is still reserved.

Without an explicit body argument, the role's native class predicate is sampled
against standard Orc models and an Olog model to select the body builder. This
is a coarse choice, not a guarantee about personality or individual archetype.
The native role picker evaluates the requested role through a private one-entry
role list during initialization. V10.87 also covers the initial builder picker
call, which precedes the later generation routine. Native class, personality, appearance and other
role predicates still run. A rejection retains native fallback generation and
prints the actual title; it does not falsely report the requested role as applied.
Use the optional body argument for an explicit Orc/Olog test.

A native builder can assign a Captain seat before returning. The command verifies
that assignment against the live hierarchy and identity, then retains it instead
of placing again. Otherwise it rescans for an empty unlocked seat before calling
native placement. Completion requires a verified Captain seat; a mismatching
title is explicitly reported as native fallback rather than requested-title success.

Pending requests are tracked by seed/identity/faction. One unfinished spawn is
allowed at a time. If native creation succeeds but placement fails, the command
reports that outcome and retains tracking instead of making repeated captains.
There is no unverified manual deletion/rollback of native members. No physical
actor is spawned next to the player. Normal discovery/spawning rules still apply.

An optional exact personality record can follow the role, or the body argument:
`spawnCaptain Role_ManHunter Orc_Professional1` and
`spawnCaptain Role_ManHunter orc Orc_Twisted2`. Omitting it retains native random
personality generation. Unknown records, extra arguments and a personality
excluded by the requested title are refused before seat removal or creation.
Listing includes special/story personalities; listing alone does not establish
body, dialogue or gameplay compatibility.

The native personality picker at `141BDA7AC` runs in the initial Captain builder
before role selection and before markers/equipment are initialized. A scoped
hook supplies the requested record on the first matching current-faction picker
call inside an explicit creation. It calls the native picker normally otherwise,
including ordinary spawns without the argument. The regular initializer receives
the selected record and builds the captain; no existing captain or shared builder
record is rewritten. The temporary scope restores on exit. The personality owner
at module+2701A88 is resolved afresh. `builder personality selected` and
`spawn personality requested=... actual=... pickerReached=...` show what happened.
Later native title rules may impose a different personality; actual output wins.

## Runtime Cheating Death probability

`cheatDeathChance <value>` changes future eligible main-campaign chance rolls:

| Value | Behavior |
| --- | --- |
| `100` | 100% at the selected native probability query |
| `50` | 50% at that query |
| `0` | 0% at that query |
| `-1` | Use the selected entry's native probability |

Finite fractional percentages within 0..100 also work. Other negatives, values
above 100, NaN, infinity and trailing junk are refused. `status` shows the current
effective setting and whether a console override is active. This session setting
can be changed with tuning disabled if console commands/hooks are installed.
It leaves delay, repeat scars, retries and existing queued returns unchanged;
it does not replay older deaths. Restart/removal restores the build's configured
behavior, rather than persisting this console setting to disk.

Once explicitly set (including -1), this probability also takes precedence over
the guaranteed decision normally supplied by `forceCheatDeath`. The forced
scar/title still applies after a successful compatible roll. Thus 0 prevents
that guarantee, 50 uses a 50% eligible roll, and -1 tests native probability
while preserving the requested scar/title. Without an explicit chance command,
the previous forced-return guarantee remains. Native eligibility, death/sever
restrictions, reward prerequisites and ambush gates still apply; this command
does not promise that every killed captain returns, or alter scripted returns.

## Forced future returns

`forceCheatDeath <Scar> [Role]` enables a session-only override for subsequent
ordinary main-campaign Captain deaths. A compatible request forces the decision (unless an explicit
`cheatDeathChance` is active) and selected stored scar; native marking, excluded-item handling, death event,
delay, ambush scheduling and return gates remain. Preset/special actors,
unsupported bodies, incompatible class/personality and blocking sever effects
are not forced. It is not an unconditional resurrection of every entity.

The structural policy covers the reviewed physical Orc scars and mapped Olog
return paths. Other scars remain listable but are refused until compatibility
is established. Native marking may still reject an effect; `forced mark` prints
requested/stored scar and pending status.

`forceCheatDeath <Role>` selects the mapped default scar for 31 reviewed special
titles, or CutsHead for other accepted role IDs. Explicit scar plus role remains
available. Machine/Claw/Stormbringer bookmarks and HeadRemoved_Olog imply their
mapped title; ordinary Burns/Poison and physical scars do not imply a special role.

Mapped special roles now queue their complete native transformation reward after
accepted death marking and consume it during native return spawn setup. This
includes the reward's own trait cleanup, elemental pickers, personality and role
operations. An explicit requested-title duplicate exception permits another copy of that
regional title and bypasses the old title replacement-priority threshold;
other native prerequisites remain. Rejection does not fall back to a late
cosmetic title override. See [the mapping and test guide](FORCED-RETURN-REWARDS.md).

For an unmapped title, the console explicitly reports a title-only debug override.
That older path tracks identity, observes death/revival, checks class/personality
and calls the native role setter. It does not claim full transformation rewards.

`forceCheatDeath off` disables future overrides. Already marked return requests
and their recorded title targets remain pending for this session. Restarting
clears debug configuration/tracking; it does not undo normal saved game changes.
Created captains and native trait/title changes can be saved normally.

## Forced-return status at death

When forceCheatDeath is active, the console prints a death-status summary during
native death handling, even with general Cheat Death diagnostics disabled:

- eligible-and-queued: native reward prerequisites/picker passed and the full
  transformation reward was confirmed in the pending reward list.
- transformation-rejected: the native reward, requested role picker, identity,
  reward list, service or scheduling validation rejected it; the reason follows.
- not-marked: explicit chance control retained a rejected native decision;
  full transformation eligibility was not evaluated.
- not-eligible-for-forcing: scope, body/class/personality, sever effect or death
  event prevented forcing; the ordinary native decision is retained.
- mark-not-accepted: the requested stored scar and pending-return flag were not
  both confirmed after native marking.
- scar-marked: no title was requested. title-only-tracked has no mapped full
  transformation reward and is explicitly not a full eligibility confirmation.

The summary includes member, current/requested title, personality and class.
For a Stormbringer full-prerequisite failure, a bounded read-only marker snapshot
also reports missing Professional1/Twisted2 or excluded Deranged/SpecialButterfly
when observed. Otherwise it says another prerequisite failed or the snapshot
was unavailable. This diagnostic neither guesses an unobserved blocker nor
changes eligibility. There are no extra native eligibility/selection calls:
the report comes from the existing post-mark preparation check. Queued means
eligible at that point, not guaranteed to return: native timing, later state and
ambush gates still apply. The result is in the plugin console, not an in-game HUD
notification; the existing optional Cheat Death file logging also receives it.

## Forced spawn tribe

```text
spawnCaptain Role_ManHunter tribe=Marauder
spawnCaptain Role_ManHunter orc Orc_Professional1 tribe=Marauder
listTribes
listTribes mystic
```

The named tribe argument can appear before or after the optional body/personality.
Names and the `tribe=` keyword ignore ASCII case. Supported aliases are Dark,
Feral, Machine, Marauder, Mystic, Outlaw, Slaughter, Terror, Warmonger and Undead.
Canonical records such as `tribe=TribeDef_Marauder` also work; story/tribeless
records are refused. Duplicate tribe/body arguments are refused before creation.

The first builder tribe picker `141BBEE10`, called from `141BBFA3E`, supplies the
requested tribe during explicit spawning. Native initialization then uses it for
role context, tribe items, armor and appearance; no late record-pointer swap or
shared database write is used. The existing explicit title picker can drop its
preferred-tribe restriction, allowing the requested Manhunter/Marauder combination.
Title-locked individual items, such as Manhunter's helmet, can remain.
The console reports requested/actual tribe and whether the picker was reached.
This changes only the new captain, not an already existing captain.

Tribe selection does not guarantee a complete outfit or recolor every locked
role item. In particular, Marauder supplies gold trim while ordinary metal can
remain brown/gray. See [armor and tint research](SPAWN-APPEARANCE.md) for the
separate native equipment/color controls. An explicit tint option is available below;
there is no outfit command.

## Forge title pool

All 110 shipped `NemesisForge_Role_*` records are collected from the loaded role
category into a private list, offered at a default **5% total** rate. It is not
5% per title. The native weighted picker retains class, personality, global
predicates, priority, exclusions and usage penalties. Zero-base Forge Dark/Brown
receive a private 0.1 base weight only during this offer, so they can participate.
No GameDB record or saved usage counter is changed. These imported role records
are distinct from their similarly named normal/scar transformations.

The initial ordinary `Captain` creation path and the existing unresolved ordinary
enemy-Orc generation path are supported. Main campaign only; explicit title
spawns take precedence. Existing titles are not rewritten; presets, followers,
Ologs and unrelated role-change paths are excluded. If no compatible Forge role
is returned, generation falls back to native. A Forge offer cannot drop the
original builder's preferred tribe restriction. Five percent is an offer rate,
not a guarantee that 5% of visible captains receive a Forge title.

`forgeChance <0..100>` changes this offer rate for the current session; zero
disables offers for that session; `forgeChance 100` is useful for testing future
ordinary births. `army::enableNemesisForgeTitles` enables the pool, and
`army::nemesisForgeChancePercent` sets the startup rate. The service is installed
with the debug-console module. Runtime changes do not rewrite startup settings.

## Native map and validation

| Address | Use |
| --- | --- |
| `0x141B5B824` / `0x141C1D240` | Native builder entry / member creation |
| `0x14061E13C` | Native hierarchy placement |
| `0x14061B274` | Native hierarchy seat removal; guarded dead-seat fallback |
| `0x140F859A0` | Initial role generation; scoped detour |
| `0x141BD7934` / `0x141BD7B00` | Original picker / single-list picker |
| `0x141BDB4F0` / `0x141BDB5E4` | Class / personality predicate evaluation |
| `0x141BC63F8` | Existing native role setter |
| `0x1406DE488` | Native blocking-sever policy |
| `0x1401E2A58` | Existing recovery updater; shared command-pump callback |

Eleven added native entry/helper signatures match read-only live process reads.
The console shares existing Cheating Death/recovery hooks through callbacks;
only initialization and role selection add detours. GameDB definitions are not
modified. The background input thread only queues strings and echoes input;
game operations execute in the native update callback.

MSVC x64 C++20 `/W4 /WX` fixtures cover parser/name/page limits, lookup ownership,
queue bounds, structural force exclusions, private role-list layout/native
fallback, body selection, empty-seat creation, identity and death/revival
tracking. Existing Cheating Death/recovery, generation, preservation and mission
audit fixtures pass. Both full-source syntax configurations pass. These use
modeled native functions; actual console interaction, spawning, return visuals
and title application require gameplay testing. No DLL is packaged or deployed.

V10.83 adds fixtures for native full-intel arguments, both Warchief ranks,
current/all-loaded region scope, shared pools, dead-member exclusions and
incomplete-plan refusal. Inspection tests cover primary/staged/active separation,
cross-region resolution, timer units, malformed requests, paging and unchanged
game data after listing. Existing command, native-policy and recovery fixtures
pass, as do full hooks syntax checks with tuning off/on and optional rage
recovery. In-game command execution remains to be verified.


V10.84 dead-seat fixtures cover native removal-before-creation ordering, unchanged
identity/death state, rescan after hierarchy relocation, empty-seat preference,
locked/capacity checks, living/pending/special/preset/actor/job exclusions,
primary/staged event and mission reservations, plugin retry/title reservations,
incomplete state, tracking/builder preflight and failed native removal. Removal's
12-byte entry signature was checked in IDA. No live removal or spawn was executed
during preparation; fixtures model the native calls.


## Shared native removal installation — v10.85

V10.84 incorrectly required the original seat-removal entry bytes after Nemesis
preservation had already detoured that entry. This caused the entire console
module to refuse installation. A read-only live capture confirmed the patched
entry at 0x14061B274. This was an installation-order conflict in the plugin.

V10.85 recognizes its installed preservation hook by image, active hook object,
original-function/trampoline agreement and the copied first instruction. The
preservation installer already validates the full native signature before hooking.
The console calls the preservation wrapper, retaining removal context and the
unrelated-mission guard; it does not bypass that wrapper through the trampoline.
When preservation is absent, all 12 original entry bytes must match before a
direct native removal call is enabled. Unknown patches are not accepted as the
plugin's hook. No extra detour or hooks.cpp setting was added.

The regression fixture installs a real PolyHook detour on an executable native-
shaped stub, resolves the shared wrapper, calls the stub through it and confirms
context restoration. It also rejects mismatched image, original pointer and
copied instruction, and verifies the unhooked signature path. Existing dead-seat,
console, native-policy and recovery tests pass. Full C++20 /W4 /WX syntax checks
pass with tuning off/on and optional rage recovery. The rebuilt plugin still
needs an in-game startup and command test. Signature failures now print the RVA
or the shared-removal check that rejected installation.


## Dead and mock-dead grave correction — v10.86

The v10.84/v10.85 dead-seat guard incorrectly treated bit 21 as an independent
reservation. Native import 0x141BC2503 labels it `is_mockdead` and passes bit index
0x15 to the flag setter; `is_dead` separately uses bit 2. A read-only live capture
found four dead army-seat occupants with both flags, no CanResurrect mark, no
actor/preset/job and no matching primary/staged request or local mission reference.
The blanket bit-21 exclusion prevented their seats from being reused.

V10.86 permits IsDead+IsMockDead while retaining the positive IsDead requirement.
IsMockDead without IsDead is still refused. Both flags are left intact; no member
is resurrected or deleted. Pending returns and all other existing reservations
remain protected. The owned preservation removal path from v10.85 is unchanged.

On an explicit spawn command, each skipped protected seat now reports member,
index, seat, current role, raw flags/readability and a distinct reason. Living
occupants remain summarized. This avoids hiding all rejections behind lastBlock.
Regression tests use all four captured flag patterns plus dead-only, dead+mock,
mock-only and pending-return cases, verifying unchanged flags and the existing
native detach/creation sequence. Existing protection and real-hook tests pass,
as do full-source syntax checks. Rebuilt in-game spawning remains unverified.


## Initial builder title scope — v10.87

The user's v10.86 command created Role_IronFist while requesting the Forge
Destroyer, with no scoped-generation/rejection message and placed=0. A read-only
live inspection confirmed that new member already had a valid Captain row.
IDA shows initial creation 0x141BBF928 calls 0x141BD7934 directly at 0x141BBFB2E;
it does not first enter the later 0x140F859A0 hook that previously established
the requested-role scope. The missing scope let the ordinary picker run.

V10.87 passes the picker's native return address through QueryGateway. Only the
exact initial builder caller 0x141BBFB33, while the explicit native create call
has a requested role, uses that role without requiring the later-generation
scope. Nested/unrelated picker callers retain their prior policy. The native
single-list picker still evaluates its predicates and weights, with an explicit
rejection/fallback log. There is no post-creation raw title write or reroll of
existing captains. The separate automatic Forge trial is unchanged.

Regression fixtures cover initial-builder selection without generating scope,
wrong-caller exclusion, native predicate rejection, synchronous native seat
assignment and inconsistent seat metadata, plus existing grave protections.
Real-hook and other console/recovery tests and full-source syntax checks pass.
New in-game creation/title verification remains pending. No existing Iron-Fist
was changed during preparation.

## Forced spawn tint and palette list — v10.147

```text
spawnCaptain Role_ManHunter tribe=Marauder tint=Gold
spawnCaptain Role_ManHunter tribe=Marauder tint=AllGold
spawnCaptain NemesisForge_Role_Destroyer tint=Gold
spawnCaptain Role_ManHunter tint=AllRed
spawnCaptain Role_ManHunter tint=PurpleGold
spawnCaptain Role_ManHunter tint=IT_AllDarkGreen_Tint
listTints
listTints - 1
listTints purple
```

`Gold` applies the native gold metal/trim palette, with ordinary enemy cloth and
leather. `AllGold` also colors leather, cloth and faction cloth gold. Omit the
argument (or use `tint=Native`) for generated coloring. Sixty inspected native
palettes are supported; `listTints [filter|-] [page]` prints their aliases, full
item names, affected colors and availability, 20 per page starting at 0. Filtering
matches alias, record and color descriptions, so `listTints silver` also finds
mixed palettes containing silver metal. Both aliases and full item names are
accepted by `tint=`. Keywords/values ignore ASCII case and the named
option can appear before or after body, personality or tribe. Empty, unknown or
duplicate tint options are refused before creation; an unavailable tint service
also refuses that spawn before any dead seat is vacated.

The native grant processes the palette and any paired `TintOverride` for only the
explicitly spawned main-campaign captain, after verified placement and again at
identity-checked generation completion. The native material-build hook then
synchronizes validated explicit color channels in matching live/preview models.
Already saved explicit tints, including earlier Gold/AllGold spawns, are discovered
by the bounded two-second current-region scan. Natural generation gets no new
tint grants. Armor piece, model seed, identity and faction guards remain in place.
Colors affect compatible equipped pieces; they do not supply missing armor.

The grant is followed by native inventory-to-appearance composition, then the
presentation notification. The separate instantiated-model color array is
synchronized during native material rebuild, through the tracked native refresh
queue. No material handles are retained or released directly by the plugin.

Console confirmation reports `nativeReturn`, optional stored palette/override
records, inventory `channels`, native `composed`, appearance color agreement
(`appearance`) and refresh completion. The native item routine may return zero
while applying color-only items successfully. Missing nonequipment records alone
also do not establish failure. Appearance color agreement is still native-state
confirmation, not proof of rendered pixels. Ordinary save serialization includes
colors; new palette appearance/save/reload still needs testing. Some native
palettes contain only hair, skin, warpaint or banner colors. Names such as AllRed
describe a native combination, not a uniform color applied to every surface.
Tribe-named palettes change colors without changing the actual tribe or attacks.
Only supplied color channels are synchronized; empty native clear entries do not
force a channel clear. `tint=Native` leaves a new spawn's generation unchanged;
it is not a command to reset the tint of an existing captain.
Full later appearance regeneration or role changes may replace these overrides.
AllGold's cosmetic color records are not mercenary combat traits.

## Explicit duplicate-title retry — v10.142

If native selection rejects an explicit spawn title, the command checks its
temporary role-selection exclusion list. If the exact requested title appears,
it retries a single-title selection using a private copy of that context with
only that title removed from the exclusion list. The original context, faction
roster, title groups, body/personality checks and native weights are unchanged.
Natural captain generation does not use this retry. Other incompatibilities may
still reject the requested title; the console reports the native fallback.
There is no late title-pointer swap or global uniqueness override.

## Mask damage caps — v10.143

`fellRiderDamageCap <-1|off|0..10000>` and
`empressDamageCap <-1|off|0..10000>` change the maximum plugin-added percentage.
Both startup caps are +300%, equivalent to at most x4 from that contribution.
`-1`/`off` removes the cap, and `0` gives no added damage. These are separate
from `fellRiderDamage` (overall aura scale) and `empressChainDamage` (per-kill
increment). Bare cap commands and help show the current cap without changing it.
Mask status commands also print their respective cap. Runtime overrides are
session-only; see [startup settings](SETTINGS.md#mask-damage-ceilings--v10143).

Empress changes immediately update its owned native stat and invalidate dependent
damage caches while preserving unrelated contributions, streak kills and expiry.
Fell Rider clamps its shared effective bonus after stacking/scale, so preview,
damage calculations, HUD and sword input use the same capped amount.

Explicit secondary choices may use any supported bonus from the same equipment
slot, including bonuses excluded from the item's initial drop pool. Random
selection continues to use that native drop pool. For example:

```text
giveGear Amaranthine secondary=1Sword_MightRecovOnAttack level=90 unlocked=true
```

This pairs the epic Might-on-hit primary with the normal Might-on-hit secondary.
The latter's inspected native value table reaches 3 Might at high levels.
