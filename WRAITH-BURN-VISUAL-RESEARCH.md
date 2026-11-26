# Wraith Burn body-fire replacement research

Current implementation: [v10.35 scoped palette trial](WRAITH-BURN.md).
[Native binding/lifetime evidence](WRAITH-BURN-MATERIAL-ISOLATION.md) now
establishes private override blocks for both GPU and model paths. The trial
preserves native fire gameplay and shared assets. On 2026-11-20 the user
confirmed blue Wraith Burn flames and unchanged ordinary orange fire. Three
casts logged one model-clone binding and three GPU bindings per victim.

[Shader analysis](WRAITH-BURN-COLOUR-STATIC-ANALYSIS.md) confirmed stock Wraith
palette slice 1 is blue/cyan. Captured command offsets 64/74/84/94/A4 are
motion/rotation data, not RGB. Existing live captures confirmed all three
GPU emitters resolve to the exact native fire root and validated the wrapper.
The ownership tracker now runs without the old high-frequency packet probe
while the palette trial is enabled.

The sections below retain the state-FX ownership and native creation evidence
that led to this implementation. Earlier observation-only builds are superseded.

## Observations

- User confirmed v10.25 no longer applies poison.
- User confirmed v10.26's Undead_OnFire sequence is green revenant fire layered
  over normal orange body fire. It is not a spectral-blue replacement.
- User reported v10.27's full-radius ticks work better. The green overlay stays
  disabled by default.

## Orange-fire owner found

Normal body fire is selected by `_StructuresCombatStateFX` records associated
with the character's state-FX list. It is not simply the explicit Orc_OnFire
ClientFXSequence used by certain buffs.

Examples from shipped game.gamedb:

- StateFX #16: OnFire_KnockedDown -> orc_onfire_loop.fxp;
  native loop and smooth shutdown, with orc_onfire_out.fxp on exit.
- StateFX #31: OnFire -> the same loop and exit.
- StateFX #35/#36: Wraith_OnFire_KnockedDown -> balefire enter/loop.

Native addresses, preferred base 140000000:

| Address | Traced role |
| --- | --- |
| 1401CBA7C | Enumerates the character's state-FX records into runtime entries |
| 1401CBC10 | Runtime entry constructor; stores the record at entry+50 |
| 1401CB650 | Reads the record's ClientFX path |
| 1401CBA0C | Reads its ExitFX path |
| 1402C2FC4 | Starts an entry's effect; second argument+48 supplies the actor |
| 1402C43AC | Starts its exit effect and requests native shutdown of its active effects |
| 14010F9C0 | Builds the native attached-FX request (five argument slots) |
| 1401BB950 | Submits the FX request using the native client context |

At 1402C2FC4, entry+50 is passed to ClientFX getter 1401CB650. The returned
path, actor render object at actor+58, loop flags and actor are passed to
14010F9C0. The native request is then submitted with the entry's FX handle.
The exit routine uses ExitFX and owns shutdown of that entry's existing effect.

This is a credible interception point for replacement, rather than adding a
second effect. A production hook still needs verified target identity/lifetime
tracking before visual creation, exact calling conventions, matching exit
handling and fallback when a replacement asset cannot be loaded. Merely
tracking the target after applied-state processing returns may be too late for
a synchronous state-FX creation; do not assume the old overlay callback is enough.

## Blue appearance remains unresolved

The normal Orc loop contains a ParentedModel using orc_onfire_flames.fxp and
onfire_newmap_orc.mat, plus sound, smoke and ember components. The child flames
use firecoregpu.mat. Recolouring only one component may leave orange components.

The material exposes k_fBalefire and k_fFireLUT parameters and references an
emissive LUT texture array. These names suggest a colour-selection route but
do not establish the required values or a safe per-instance override.
Native CMaterialOverrideHandle::SetParamFloat is at 1403094FC; its existence
does not prove an override handle for each relevant fire component can yet be
obtained or safely scoped to a Wraith Burn victim.

Legacy StateFX #339/#342 refer to wa_aoe_impact_orc_01.fxp. The legacy ground
hit-FX record refers to wa_aoe_ground_kill_onfire_in.fxp. Neither basename was
found in the scanned existing .arch06 files listed by default.archcfg. This
is an absence from that mounted-archive scan, not proof that no embedded asset
or alternate mount can contain it. aoe_bluefire.tex0 does exist, but the presence
of a texture alone does not provide a complete working body-fire effect.

Likely implementation routes are a verified per-instance material/particle
override for all relevant flame components, or a custom blue body-fire asset
used through the native state-FX replacement path. No global material edits,
IsOnFire suppression or return to the poisoned WraithOnFire gameplay state are
justified by the evidence obtained so far. Exact restoration is not confirmed.

Raw extracted proprietary assets remain research files and are not included in
source packages.

## Material and GPU follow-up / v10.28

The embedded GADB records in orc_onfire_flames.fxp and undead_onfire_loop.fxp
were decoded. Both use white InitialColorMin/InitialColorMax curves and the
same ColorOverLife curve; their material references differ. This supports a
material-based colour difference. It does not prove that multiplying particle
RGB by blue will produce usable blue fire.

The GPU property loader at 1403E3084 reads shared property data. Preparation
at 1403E58B4 fills props+320 from prepared data at +328. Runtime GPU wrapper
creation at 1401B92A8 retains props at renderer+E8 and copies the prepared
resource handle into renderer+48. Patching those shared source objects has not
been established as a per-target operation and is not implemented.

Runtime GPU command generation is 14024AF14, with five native argument slots:
key, output span, time data, context, boolean. It returns the output span.
Key+8 is the properties pointer, key+18 the renderer wrapper. The type descriptor
for StandardGPUParticleSystem is module+26822D0, referenced by props+78.

At native FX group initialization 1401AA5EC, the request's actor pointer at +10
is bound into a weak reference at group+150 (live pointer at group+170). The
parent FX link is copied to +218. Runtime-context+8 -> group is a static-analysis
candidate requiring live validation. The probe checks its actor against
validated stats/actor/manager/handle identities before attributing a GPU instance.
Failed ownership checks only skip observation.

The probe wraps the exact legacy state application, including synchronous
visual creation, then retains identities only after a changed application with
a normal fire flag present. State-FX starts report native path, group and actor
ownership. GPU records report key, props, renderer, shared resource, renderer
props and interface slots without invoking unknown methods. CombatState is
read through the same native generic record getter and field descriptor used
by 1402C2C9C, not through an invented or guessed state-application API.

GPU inspection has a three-second window refreshed by eligible applications;
identified instances are deduplicated in bounded storage. Native packet data,
visual requests, shared materials and game state are not modified by the probe.
It introduces two signature-checked detours. Hook installation still changes
executable code, as do the existing features; observation-only refers to its
behavior beyond interception and the existing Wraith Burn feature.

To capture: rebuild/restart v10.28 with wraithBurnDiagnostics=true, stun or knock
down a few ordinary grunts, hold F7 through Elven Light, allow roughly three
seconds of unpaused play, and provide the new lines in
%TEMP%/SoW-WraithBurn.log. Expect "FX ownership probe installed", followed by
"fx-probe state=" and, if the candidate ownership route resolves,
"fx-probe GPU". Missing GPU lines are also useful feedback; recolouring is not
yet enabled, so this is not a test of the final blue appearance.

Fixtures cover exact native forwarding, state observer entry/exit, synchronous
and nested attribution, stale identities, failed-state retention, GPU filtering,
deduplication, capture expiry and unchanged particle properties. Existing
regression fixtures and complete C++20 /W4 /WX syntax checks also pass.

## v10.28 capture and v10.29 correction

The user's capture confirmed the native orange loop: OnFire_KnockedDown,
orc_onfire_loop.fxp, with groupActor equal to the traced Wraith Burn victim.
It showed one fire-only flag substitution on the first tick, radius 900 on all
nine ticks, and no GPU records. Absence of GPU records alone did not identify
which filter failed.

Further static tracing disproved context+8 -> FX group: the context vtable is
module+22F3190. Constructor 1417799AC stores an update-data object at context+8;
its caller 141779B20 supplies frame-update data. The old attribution fixture
only exercised a synthetic candidate layout, not a verified engine relationship.

An alternative actor-backed spatial source is built by 1405DB694: kind word
0x0201 at source+4, actor weak reference at +28 with vtable module+1DAA9D0,
and live actor at +48. Native cache lookup 1405DB57C compares that live actor
against the requested character. The particle updater reads its spatial source
from key+20. v10.29 checks these fields and the actor's stats/manager/handle
back-links. This per-key ownership route still needs live verification.

GPU records now report the spatial source, and state-FX records include the
native group's source pointer at +190 for comparison. A summary reports calls,
GPU type matches, actor-source matches, tracked-target matches and unique
instances. This distinguishes a bypassed packet path from failed attribution.
Summary output occurs after expiry on a packet callback, or at the next eligible
cast if the packet path was never reached. For a definitive capture, perform
one cast, wait at least four unpaused seconds, then perform a second cast.

The already-captured native effect address was inspected read-only in the same
PID. Its ownership link changed during later reads, indicating address reuse.
Those later contents are not attributed to the original effect. No runtime
pointers from that capture are embedded in the plugin.

v10.29 changes the diagnostic header only. It does not recolour flames or alter
v10.27 gameplay. Fixtures now deliberately give the frame context no group,
and check actor-source type/vtable filters, unrelated actors, stale identities,
summary expiry, exact forwarding and unchanged properties. Existing checks pass.

## v10.29 captures and v10.30 attachment-node support

Two user captures, performed on different grunts, each showed the native orange
body-fire loop, a first-tick fire-only request and radius 900 throughout. GPU
summary counts were 41418 and 38601; every packet matched StandardGPUParticleSystem,
but none passed the combined origin-type/actor-reference filter. Different
victims do not invalidate this test: the casts have independent identity tracking.

The prior source filter accepted only the actor-origin tag 0x0201. Native
4307EC constructs an actor attachment-node source with tag 0x0202, the same
actor weak-reference vtable module+1DAA9D0 at +28 and live actor pointer at +48;
the node identifier is at +50. Native 430590/430734 select/create these sources.
The fire particle asset uses NodeAttach with Torso/L_Bicep/R_Bicep attachments.
This is a concrete missing case, although a live capture is still needed to
prove that these particular fire packets use this source route.

v10.30 accepts those two verified actor layouts. Counters now distinguish
origin, node, missing source, other source kind and rejected weak-reference
class. Up to eight unique unsupported type/reference pairs are sampled per
window, with key/data/renderer addresses. These samples are explicitly
unattributed; they are not claimed to belong to a Wraith Burn target.

Once an eligible application with a normal fire flag has been confirmed, its
actor identity is kept for the short capture window even if the combat fire
flag disappears during death. Native flames can continue on a corpse. Full
stats/actor/manager/handle checks remain; targets and deduplication state reset
for each new capture window. Captured GPU packets on an affected actor can
include other effects and are not yet proven to be exclusively its body fire.
No material change should be based on actor identity alone.

Read-only checks in PID 11768 found both recorded root groups detached, with
null ownership links and cleared actor fields. Cached source storage contained
other/released weak references. Those addresses were therefore not treated as
live copies of the effects in the user's log. Nothing was written to the game.

Only the diagnostic header changes from v10.29. No blue recolouring is enabled.
The same two-cast test works on separate grunts: cast, allow at least four seconds
of unpaused play, then cast again. Supply fx-probe GPU, unassigned and summary
lines. Expect FX ownership probe v3 installed. Source-layout, missing-reference,
unknown-type sample deduplication, corpse-attribution expiry and existing
regression/syntax checks pass; the revised live route remains unverified.


## v10.30 captures and v10.31 exact fire-root ancestry

The latest two windows observed 57436/55264 GPU packets, including 5344/4358
valid actor attachment-node sources, but zero target packets. Waiting longer
than four seconds and using different victims did not invalidate the capture.

Read-only inspection found a different source layout: subtracting F4 from the
two sampled source pointers recovered FX groups with both native vtables
(module+1DAB360 / module+1DAB350) and self-links at +178/+1D0. Native constructor
1BB368 and updater 24F1FC establish the embedded update block at group+F4.
The misleading source tag/reference readings fell inside this block, rather
than an actor-source object. These historical addresses had been recycled;
their later actors are not attributed to the original casts.

Native 1AA5EC copies request+B8 to group+218. Native 1BD0D0 subtracts B8 from
that parent-block pointer to recover a parent group. v10.31 uses this route to
follow at most eight groups, rejects cycles and validates every group header.
Only the exact orc_onfire_loop.fxp root observed on a Wraith Burn victim is
registered. It must retain its reciprocal native link and full live actor
identity. GPU lines label this route fire-root; the actor-source fallback
remains separately labelled and is not exclusively body-fire ownership.

New state lines include fireRoot=1 when registration succeeds. Summary counters
include groupViews and fireRootPackets. This is observation only: native GPU
arguments/results are forwarded unchanged, and no visual/material data is
written. Synthetic tests cover direct/child roots, cycles, invalid headers,
broken native links, stale actor handles and unchanged GPU properties. Existing
regressions and full C++20 /W4 /WX checks pass. A new live capture is needed to
confirm exact-root GPU attribution before investigating a private colour override.


## v10.32 / probe v5 implementation

The existing GPU observer now recognizes a source with kind 4 / type 2 and
validates its ParentedModel owner through vtable module+1DB47A8, properties
descriptor module+26826D0 and reciprocal source-list links. Owner+30 points
to group+B8. Detached owners, wrong descriptors, invalid groups and stale
root identities are rejected. Both group+218 parents and group+190 attachment
sources participate in a bounded traversal (16 visited groups / queue slots).
Cycles on one branch do not suppress a valid match on the other branch.

Direct model matches report GPU route=fire-root-model. Summary counters add
renderSources and modelOwners (direct GPU model-source counts). Unmatched
model-source samples report owner/frame/group/attachment fields without target
attribution, within the existing eight-sample bound. Fixtures cover direct GPU
model ownership, group attachment ancestry, cycles, detached sources, wrong
owner classes/properties, broken links/frame pointers and stale actor handles.
Forwarding and shared GPU properties remain unchanged. Full regression and
C++20 /W4 /WX checks pass. Live matching and private blue overrides remain
unverified; there are no additional hooks or native calls.


## v10.33 / probe v6: corrected render interface and command data

The v10.32 user capture live-confirmed exact-root model ownership: 525/531
packets, three instances per cast, no bad references. The printed renderer
fields were interpreted through the wrong object (key+18). Native 24AF14
loads [key+10]+8; 1B8374 installs the interface there using key virtual +30,
which dispatches to 1B91C8. The factory constructs an F8-byte GPU wrapper
through 1B93E4, with vtable module+1DBC6B8 and properties pointer at +E8.
Wrapper+48 retains props+320's prepared resource through 1B4454/1B9464.
It is shared, not a demonstrated private material-override handle.

Native 24AF14 allocates a C8-byte command. 24AE5C / 1812A4 populate it.
Renderer virtual +28 (30C61C) passes command+4 into 30C754/30C778; 30C850
copies BC bytes into an individual GPU parameter slot (index from wrapper+78).
This establishes per-instance command storage, but not the shader's palette
semantics. Candidate three-component fields at command+64/+74/+84/+94/+A4
are logged numerically rather than claimed to be verified RGB controls.

The existing observer now reads the correct interface, validates its vtable
and properties identity, and logs those command fields once per confirmed
instance with a one-element readable output span. It neither modifies the
commands nor invokes unknown virtual methods. Blue recolouring remains off.
Tests reject unrelated interfaces and property mismatches, deliberately put
an invalid pointer in key+18, and verify unchanged command/wrapper/property
data. Existing regressions and both full C++20 /W4 /WX syntax configurations
pass. The output package changes only the diagnostic header and documentation.

Read-only inspection in PID 4656 found the last recorded key storage already
recycled (no valid native key header, no data pointer). That historical address
was not used as a live original-fire instance. Fresh capture-time logging is
needed for corrected wrapper and command values.


## v10.33 capture / v10.34 delayed command sampling

The user performed one no-hit cast (all fireOnlyStates=0), then two successful
casts with fire roots and 528/531 attributed packets. All six distinct emitters
reported rendererValid=1, native vtable module+1DBC6B8 and matching properties.
The three shared resource pointers repeated across casts, supporting their
shared-resource interpretation. The later window also observed the previous
victim's still-live model sources; those correctly received no target
attribution because that root was not registered in the current window.

No packet-field lines appeared. The v6 observer attempted command sampling
only after first-emitter deduplication. An initial empty/unreadable span could
therefore permanently suppress that instance's sample. The capture did not
record the span pointer/count, so this is a confirmed sampling limitation,
not proof of which native readiness condition caused the missing lines.

v10.34 / probe v7 retries on every matching callback within the bounded capture
window until it reads a one-element command span and the complete C8 bytes.
A separate bounded identity-aware sample cache then suppresses duplicates.
Cache and commandSamples reset per window. GPU lines now show spanReadable,
command and commandCount. All argument/result forwarding, particle/material
and gameplay data remain unchanged. A delayed-ready fixture marks an emitter
seen, supplies an empty command, then a valid command and checks exactly one
sample with unchanged bytes. Existing regression/compiler checks pass.
