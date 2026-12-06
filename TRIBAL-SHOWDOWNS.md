# Slaughter and Outlaw Tribal Showdowns — static research

Inspected the installed GameDB, served mission scripts and matching executable
with IDA. No quest, save, archive or game-memory changes were made. This is a
research result, not an enabled repeatable-mission feature.

## Two independent repeatability gates

The single-captain encounters use `TribeFight_*` jobs/quests and the multi-captain
battles use `TribeBattle_*`. Regional quests share the `TribeFight` quest type.
That type has `CanReplay=false`, despite `CanTargetReplay=true`, and the sampled
quests have no `ReplaySettings` record.

Regional quest predicates also exclude a per-mission saved inventory item, e.g.
`TribeFight_MI_Slaughter_00_Blocker`. The database contains 48 TribeFight/TribeBattle
blocker items. The served single-fight script adds `QuestBlockerItem` in `Cleanup`;
the battle script adds `iExclusionItem` in `CleanupQuest`, explicitly describing
it as preventing replay. This is cleanup behavior, not solely the victory path.
Changing only the replay flag or only removing a completion marker is incomplete.
The ordinary story/DLC ownership prerequisites should remain enforced.

## Why existing captains are at risk

The native builders deliberately create new captains. For the inspected Slaughter
builders, `MustHavePossibleCaptainHierarchySpot=false`, `CanSave=true` and
`RemoveAfterQuest=false`. They are not intrinsically temporary mission actors.

More decisively, the shared fight script tags its new captain with `AddTribeFighter`
and immediately requests `TribeFighter_EnterHierarchy` when he spawns. The battle
script does the same for its three invading captains with the numbered
`TribeBattler_EnterHierarchy_01/02/03` pickers. This happens before the outcome.

The fighter picker includes empty-seat promotion, dead-seat promotion, then
`DuelIntoHierarchy_TF_NoFollowers` and `DuelIntoHierarchy_TribeFighter`. The battle
picker additionally has a non-legendary-follower duel route. These are native
simulation events against existing hierarchy members, not just visual actor
placement. Their `SubjectAlwaysWins` chance is clamped to 1.0; the inspected
subject-win simulation result is `OtherKilledBySubject`, dispatching
`Duel_SubSuccess_OthDied_NoReplay_FromBuilder` and `Duel_Sub_Died_NoReplay` to
the participants. The non-legendary-follower job explicitly selects a living
player follower; the unrestricted fallback can select a living Captain.

This establishes a designed route that sacrifices an existing captain to admit
an invader. Death/time advancement is a plausible point at which the pending
simulation becomes visible. It does not prove which particular historical loss
occurred in the user's save, and native simulation must not be confused with a
raw pointer overwrite. The current automatic ordinary-mission generation setting
is not what creates these scripted hierarchy-entry requests.

The script API `Faction:AddFactionSimEventPicker` is bound at `141B74094` and
resolves the active regional runtime before calling `141C1B200` -> `141C28160`.
The latter iterates candidate simulation definitions, constructs an event and
tries `14061EF8C`, clearing failed temporary candidates and accepting the first
successful one. Thus filtering must happen before the destructive event is
admitted, not only after the assault ends or after a captain has been killed.

Cleanup removes event tags and despawns actors. It is not a demonstrated rollback
of completed hierarchy simulations or restoration of their killed opponents.

## Recommended implementation

First isolate only these tagged invasion pickers and refuse every living-member
duel fallback. For the strongest promise of preserving all existing regional
captains, allow **genuinely empty seats only**: even native dead-seat promotion
can displace a corpse important to a pending Cheating Death return. A less strict
policy could reuse verified dead seats only when no return/special protection
exists, using the existing debug spawn checks.

Invaders without a safe seat must remain mission-only. Keep an identity-checked
list of those members and account for death, domination, player death, fleeing,
abort, region change and save/reload. Recruitment needs its own explicit policy:
defer placement until a safe vacancy exists or use a validated garrison handoff;
never evict a living captain to make room. Repeated missions must clean up their
unplaced generated members rather than growing the saved roster indefinitely.

Only after that lifecycle is validated should the plugin bypass the relevant
mission blocker queries and add scoped replay permission/reinitialization for
these exact quests. Completed quest counters and rewards should retain an
explicit policy, avoiding a global reset of DLC/story progress. A full roster
must be a supported test case, not an excuse to choose another occupied slot.

The replay and invader-isolation hooks have not been implemented here. Remaining
static work is the exact repeat activation/rebinding path and the safest native
unplaced-member cleanup/recruitment handoff. Live validation should compare a
full before/after regional roster across victory, death, abort, reload and repeat.
