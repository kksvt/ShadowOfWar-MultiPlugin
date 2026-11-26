# Engine AI limits: static investigation

Research date: 2026-11-19. Read-only IDA inspection and decoded shipped
`game.gamedb` records; no plugin, executable or game-memory changes. Addresses
below are RVAs relative to the inspected image base `0x140000000`. Build identity
and evidence conventions are in [DISCOVERIES.md](DISCOVERIES.md).

## Result

There is no single demonstrated maximum number of visible or living entities.
Several independent budgets constrain how many actors can participate in AI,
receive detailed updates, sense targets, animate in simulation, or spawn through
the ambient controller. Raising a spawn or resurrection count does not raise
the corresponding update and task budgets.

| Layer | Verified constraint | What it does not establish |
| --- | --- | --- |
| Shared AI slot allocation | 256 indices; exhaustion returns `0xFFFFFFFF` | A universal 256-entity spawn cap |
| Selection quotas | Profile-dependent High/Medium/Low allocations | Every actor outside detailed selection is completely inert |
| Task grants | Rotating per-task, per-priority token counts | A fixed number of thinking actors per second |
| Ambient population | `MaxAmbientAI`, tracked by a spawn controller | A cap on every mission, summon or resurrection path |
| Corpses | Configured `MaxDeadBodies`, with cleanup exclusions | A living-revenant limit or immediate slot release on death |
| Animation/LOD | Separate simulated-animation quota and render-LOD policy | A universal cap on animated actors or combat AI |

The strongest new lead for crowded command failures is the combination of
selection pressure and task grants. Hard slot exhaustion remains possible, but
the previously captured circling actors had valid indices. Their failure cannot
be explained simply by asserting that their own allocation failed.

## 1. The shared 256-slot subsystem

Allocator `2D5090` scans the 256 occupancy bytes at module+`27C3D60`. It marks
the first free byte and returns its index, or returns `0xFFFFFFFF` when full.
Activation `3F9B1C` stores the result at AI actor+`2BF8`; the inspected function
continues after this assignment rather than immediately rejecting all actor
creation on failure.

Selection registration `70B5B0` uses that same actor field. It refuses indices
outside `[0,255]`, otherwise indexing the 256-entry selection table at
manager+`188`, stride `48`, where the static manager is module+`2A62FF0`.
Selection and perception tables are distinct, but their indices are coupled;
they are not two independently allocated pools of 256 actors.

The perception matrix at module+`26FFC48` has 256 rows with stride `0x4808`.
Each row contains its owner pointer and 256 pair entries of `0x48` bytes.
Readers `11ACDC` and `222B90` guard both actor indices against 256. Task-token
rotation also wraps selection indices through an eight-bit value.

Release `4A26F4` clears a valid occupancy byte; teardown `4A1918` releases the
slot and resets actor+`2BF8` to `-1`. Its surrounding teardown path `4A1764`
marks actor+`2E72`, removes AI membership and invokes cleanup. This is a
lifecycle operation: health reaching zero alone has not been shown to free the
slot immediately.

**Consequences:** an actor can exist without a usable slot for these systems.
Conversely, a valid slot does not guarantee detailed AI updates. Increasing a
single `256` constant would leave matrix dimensions, tables and circular index
handling inconsistent; it is not a reasonable isolated patch.

## 2. Configuration limits are validated by native code

Metadata constructor `8AD9E4`, its field descriptors and the native getters
establish the following exact mapping. This resolves the getter-name uncertainty
in the earlier actor-budget report.

| Configuration field | Getter RVA | Getter fallback |
| --- | --- | ---: |
| MaxAmbientAI | `5C2B28` | 24 |
| MaxHighPriority | `5C2258` | 15 |
| MaxMedPriority | `5C21E4` | 15 |
| MaxLowPriority | `5C2170` | 15 |
| MaxDeadBodies | `5C2AB4` | 15 |

Validator `5C1638` imposes both inequalities:

```text
MaxAmbientAI + MaxDeadBodies <= 230
MaxHighPriority + MaxMedPriority + MaxLowPriority + MaxDeadBodies <= 256
```

The first threshold is computed as `min(0xE7, 0x100) - 1`. The meaning of the
remaining headroom is unresolved; it is not evidence for 26 reserved captain
slots. The metadata additionally annotates MaxAmbientAI with `min=1;max=255`.

Wrapper `5C1614` invokes this validator. Both normal setter `5C1294` and script
`SetAICount` at `1BA7C8C` skip assigning a rejected configuration. These are real
configuration-application checks, not merely an editor description. They do not
guarantee that arbitrary direct memory edits are clamped.

All 16 extracted shipped configuration records satisfy both inequalities.

## 3. Population and detailed AI selection are different

Examples from the shipped records:

| Profile | Ambient | High / Med / Low | Dead bodies | Simulated animations |
| --- | ---: | --- | ---: | ---: |
| Default | 100 | 10 / 10 / 30 | 10 | unlimited sentinel |
| Assault | 160 | 5 / 5 / 5 | 10 | 75 |
| Gondor1 | 200 | 10 / 10 / 30 | 10 | 75 |
| Demo | 200 | 20 / 20 / 10 | 30 | unlimited sentinel |
| DLC3_MoreBodies | 100 | 10 / 10 / 30 | 55 | unlimited sentinel |

Selection builder `5C1E0C` constructs up to 256 candidates, ranks them, computes
a quota cutoff and invokes `F2FF00`. Comparator `F2DBD0` prioritizes candidate
class, range/frustum flags and distance. Linked partners can cost two credits.

In the quota policy selected by the previously observed zero-valued mode globals
at module+`2A353FC` and `2A35400`, `F2FF00` applies High/Medium/Low passes through
`F2D5D0` at levels 2/1/0. Unused credits carry into subsequent passes. Outside
the selected partition, entries are suspended. This is not a simple claim that
only 15 actors can exist or behave in every game mode.

Earlier live Assault evidence showed 245 occupied selection entries: 15 not
suspended and 230 suspended, with stored quotas 5/5/5. This agrees with the
quota path, while not reconstructing the victim's exact rank when circling began.

Candidate classifier `F28C90` also explains an asymmetry: one ordinary path
returns `(actor+2EB8 != 0) + 1`. A commanded attacker can receive higher candidate
class because it has a command target; being that attacker's victim does not
automatically give the victim the same promotion.

Suspension through `3F6004 -> 4428B0` sets inactive actor+`2F19`, removes AI
membership and clears persistent stimuli via `440F48`. Losing those stimuli
can make native attack admission fail despite proximity and target knowledge.
The separate RunSimulation property has getter `1F604C`; it must not be equated
with the two policy-mode globals or taken as proof that suspended actors are
completely frozen.

## 4. Rotating task tokens are another bottleneck

The default `AI/Count/PrioTokenDefinition` record contains:

| Task | High | Med | Low | Simulated |
| --- | ---: | ---: | ---: | ---: |
| Sensing | 2 | 2 | 2 | 0 |
| AllowReplan | 5 | 2 | 3 | 10 |
| AutomatedHeadTracking | 1 | 0 | 0 | 0 |
| TargetPlayer | -1 | -1 | -1 | 0 |
| UpdateTarget | -1 | -1 | 5 | 0 |
| SimulatedLOS | 0 | 0 | 0 | 4 |
| UpdateRigidBodies | -1 | -1 | 10 | 5 |
| UpdateDynamicGoto | -1 | 5 | 5 | 10 |

Here `-1` is the all-eligible sentinel, not a negative grant count. These values
are grants per token-update pass; neither a per-second rate nor a hard lifetime
limit can be inferred from them.

Configuration setup `5C17DC` and `5C1B08` copy these values into selection-manager
state. Token update `5C1C48` clears entry+`10` and grants tokens, then copies the
mask into actor+`2F1C`. Helper `5C1D98` chooses no grants for zero, all eligible
for negative values, or bounded circular grants for positive values.

Bounded helper `187928` scans the 256 entries, filters by priority and suspension,
sets the relevant bit and retains a cursor after the final grant. `1879BC`
grants all eligible entries. This is rotating allocation, not permanent denial
of all but a fixed handful of actors.

Verified mask bits:

| Bit | Task |
| --- | --- |
| 0 | Sensing |
| 1 | AllowReplan |
| 2 | Not assigned by this inspected definition setup |
| 3 | AutomatedHeadTracking |
| 4 | TargetPlayer |
| 5 | UpdateTarget |
| 6 | SimulatedLOS |
| 7 | UpdateRigidBodies |
| 8 | UpdateDynamicGoto |

There is a direct gameplay connection: source-eligibility path `122354` calls
`6920B0`, which rejects an actor without Sensing bit 0, an inactive actor, or an
actor with its separate `23BD` guard set. `1227A4` tests bit 6 in perception
processing; `1919C8` tests bit 1; `2F58F4` tests bit 4; `15D964` and `444510`
test bit 8.

**Reader correction:** actor+`2F1C` is a WORD mask. Existing external snapshots
that read only one byte omit bit 8 (`0x100`). A single paused sample with no
Sensing bit does not establish starvation; the grants rotate. Future captures
should read 16 bits and sample over time. No reader or plugin was changed here.

## 5. Ambient spawning, corpses and resurrection

Setter `5C133C` transfers MaxAmbientAI to a controller's `180` field.
`1A91C44` returns that field minus its tracked count at `190`. Ambient spawning
`1A93428` checks the remaining allowance and can emit:

```text
Spawner set '%s' unable to spawn - already at max AI
```

The successful path increments the count. This demonstrates a native spawn
budget; it does not show that every special summon uses this controller.
The setter also walks 200 controller records of stride `0x148`. Their presence
does not establish a global 200-actor limit. Other schemas expose
MaxConcurrentAI and MaxAICount; their complete runtime scopes remain unresolved.

Corpse cleanup `40538C` reads MaxDeadBodies, walks native lists, excludes some
protected cases and chooses removals. Its temporary ten-entry candidate buffer
is not proof of a universal ten-corpse capacity. Living undead are not simply
counted as retained corpses by virtue of their appearance.

Resurrection worker `1A92558` collects corpse identity through `1A9ADA0` and
calls creation helper `1036D0` with request name `ResurReqGrunt`, then operates
on the returned actor. Therefore resurrection should not be assumed to have
zero creation/allocation cost. The complete allocation and old-corpse retirement
overlap was not established, so this does not prove that every resurrection
always allocates a second independent AI actor.

## 6. Animation and render LOD are separate again

`F2FF00` reads MaxSimulatedAnimations, recognizes the `-1` sentinel and applies
the quota to simulated/outside-full-selection candidates, using visibility flags
and linked-partner handling. Assault's 75 is not established as a limit on all
animated actors, much less all living actors.

`F2DC60` separately handles MaxLODConfiguration, a PhotoMode override, load and
distance/character-count thresholds. Its render-LOD decisions do not demonstrate
a universal combat-AI capacity. Raising animation or LOD settings alone is not
a demonstrated fix for missing perception or pending activation.

## Interpretation and next experiment

Crowded AI failures are plausible without hard allocation failure: there can be
many valid actors competing for detailed selection and a much smaller rotating
set of sensing/replan opportunities. More commanded followers can increase both
competition and the attacker's priority advantage over its victim. This is a
mechanistic explanation to test, not proof that it caused every CircleTarget
episode or the separate broken/running-in-place captain cases.

The two captured native failure states must remain distinct:

1. Selection suspension: inactive actor, suspended selection entry and missing
   persistent stimuli.
2. Pending-reactivation stall: selection entry no longer suspended but actor
   still inactive/pending, with a frozen sensing deadline.

Neither is explained conclusively by a single population count. The healthy
v10.23 activation capture completed four two-stage cycles with matching handles;
it did not reproduce the second failure.

The most informative next capture would correlate slot occupancy/allocation
failure, occupied selection entries, active configuration, target/source priority
and suspension, the full WORD task mask, sensing progress and activation events.
Use fresh actor identities and samples while the game advances. Comparing a small
group with a large group under the same configuration would then distinguish
selection pressure, rotating task delay and failed reactivation.

A later reversible experiment could modestly change selected quotas or sensing
grants independently and compare those measurements. Raising MaxAmbientAI alone
may increase demand without providing more AI work. Blindly lifting 256,
globally disabling selection, or forcing every actor active is not justified by
this evidence. There is still no measured safe maximum number of revenants.

## Evidence retained

Complete selected disassemblies and decoded configuration evidence are in
`work/ai-limits-20261119/`. `work/research_ai_limits_db.py` extracts the relevant
records and checks all 16 configurations against the native inequalities.
Earlier contextual live evidence is linked from
[the native-selection follow-up](COMMAND-NATIVE-SELECTION-FOLLOWUP-20261118.md)
and [the activation guide](COMMAND-ACTIVATION-TRACE.md). This report supersedes
the earlier uncertainty about getter mapping and independent slot allocation;
it does not supersede the raw historical captures.
