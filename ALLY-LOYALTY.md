# Ally betrayal prevention

`sow::settings::army::preventAllyBetrayal=true` enables this experimental service.
Set false, rebuild and restart for native behavior. It works independently of
Cheating Death tuning and console diagnostics. Existing enemies are not recruited
again; this prevents future defection of ordinary owned main-campaign captains.
Preset/story characters, DLC campaigns and imported invasion regions are excluded.

## Native paths and policy

The encounter attempt at `141C5E358` receives the ambush definition and supplied
member. Periodic, bodyguard-summon, level-related, humiliation, blood-brother,
torture and hierarchy-full rebellion definitions are refused before selecting
or spawning an ambusher. Native requests may remain queued/retry while disabled
by this policy; the service does not erase the queue or its cooldown state.

For `CheatDeath_Betrayal` and `CheatDeath_Bleedout_Betrayal`, an ordinary owned
supplied member instead uses the complete `CheatDeath_FollowerStillLoyal`
definition at encounter attempt time. The native chance of death-return, delay,
region, spawn, presentation and completion machinery remain in control. A missing
loyal definition refuses that attempt rather than clearing pending-return flags.
Special transformation events retain their native role/scar/rewards, with a
member-scoped block on their follower-clear call.

The per-member event-effects function `140630644` refuses the identified ordinary
betrayal events, including rescue/blood-brother defection. This avoids applying
their faction change, level/reward effects or Iron Will as a substitute for loyalty.
It does not rewrite saved allegiance or remove existing traits.

The combat `SetPlayerFollower` action handler `141A6F0B8` accepts only `True` and
`False` records in this database. For an owned ordinary captain, its `False`
action is refused before actor allegiance changes and dispatch notifications.
This covers the combat reaction path without blocking every use of the shared
actor/member follower setters. Explicit `Domination_Shun` remains native.
The shared member setter `1407D52B0` is intercepted only to protect the exact
member inside `Active_RoleTransformation`; outside that scope it always forwards.

Four entry signatures are checked before installation. Register-preserving
gateways and the central hook lifecycle table handle the optional service.
Only an installation line is printed; there is no per-frame logging.

## Verification

Offline fixtures cover betrayal-vs-ordinary encounters, both hostile return
redirects, missing loyal definitions, enemies, presets, invasion/campaign scope,
combat False-vs-True, explicit shunning, transformation allegiance, nested events,
exception restoration, full-width native returns, disabled operation and unknown
signature refusal. Normal/optional-rage hooks and DLL entry points compile with
MSVC C++20 `/W4 /WX`; existing gameplay fixtures pass.

Live behavior is unverified. Useful first tests are repeated friendly hits on a
disposable follower, a returning follower, and explicit shunning. Confirm that
the follower stays allied and no hostile encounter begins. Story-scripted
defections are deliberately outside the claimed coverage. Already active hostile
encounters or already lost followers are not retroactively repaired.
