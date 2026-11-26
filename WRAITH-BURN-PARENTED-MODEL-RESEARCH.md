# Wraith Burn: parented-model ownership path

## Live confirmation: v10.32 / probe v5

The user's capture from PID 4656 confirms the new ownership path on two
separate victims: 525 and 531 packets matched the exact registered fire root,
with three unique GPU keys per cast. All six instance lines reported
route=fire-root-model. Each window had zero bad references or other source
kinds. Three instances are consistent with the extracted torso/arm emitter
asset; node-to-emitter assignment has not independently been captured.
Some source addresses were reused between casts, reinforcing the need for
live owner/root validation rather than persistent address attribution.

Ownership attribution is therefore live-confirmed. No further capture solely
to verify this edge is needed. This does not establish a private material
handle or spectral-blue palette.

The capture also exposes a separate diagnostic interpretation error:
key+18, currently printed as renderer, has vtable module+1DAAFF0, a +48 value
of 0x7F7FFFFF and a null +E8 field. Those fields must not be interpreted as
the shared material and properties of the previously traced GPU wrapper.
Native packet builder 14024AF14 explicitly obtains its render interface
through [key+10]+8 (instructions 14024AF31 / 14024AF49). This is the next
renderer/material tracing route. No colour writes are justified from key+18.

2026-11-19. Static IDA follow-up to the v10.31 / FX probe v4 captures.
No plugin source, game memory, materials or gameplay changed in this pass.
IDA comments were added to the six central functions. Raw disassemblies are
retained in work/wraith-visuals/native_parented_model_ownership.json.

## What the capture established

Both casts registered the exact native orc_onfire_loop.fxp root (fireRoot=1).
The first window recognized 56,288 embedded group sources; the second 62,960.
Neither found a path to the tracked root through group+218. The remaining
unsupported sources had tag 0x0204. These are valid render-object sources, not
malformed actor weak references. The actual captured sources have not yet been
attributed to a particular fire root through the new path below.

The second cast requested OnFire_KnockedDown and started the body-fire effect.
This does not prove sustained visible flames or ongoing fire damage. The third
cast requested no fire; the user reported no stunned or knocked-down targets.

## Verified source layout

Native 140412308 constructs the render-object spatial source:

| Offset | Meaning and evidence |
| --- | --- |
| +0 | Reference count initialized to zero |
| +4, byte | Source kind 4 |
| +5, byte | Render object's virtual +28 type result |
| +8 | Transform, refreshed through object virtual +30 or +40 |
| +28 | Intrusive link inserted into the owner's source list; not a vtable |
| +38 | Render-object interface pointer |
| +40 | Node identifier, zero for object origin |

1404121B4 obtains a node source; 140412258 obtains an origin source. The cache
lookup 1404122DC keys the pair by object and node. 1401ADE94 refreshes the
transform: node zero dispatches object virtual +30, otherwise virtual +40.
The source tag is built from two bytes, which explains why searching for a
single immediate 0x204 did not find its constructor.

## ParentedModel implements that render-object interface

The native ParentedModel runtime key has primary vtable 141DB47A8. Its slots
include:

| Slot | Function | Meaning |
| --- | --- | --- |
| +18 | 1401AC500 | Returns the key's properties pointer at +38 |
| +20 | 140412430 | Returns key+58, the source-link list sentinel |
| +28 | 140412440 | Returns type byte 2; with source kind 4 this gives 0x0204 |
| +30 | 1406F6644 | Copies the model's origin transform from key+70 |
| +38 | 140412468 | Checks whether a requested node is available |
| +40 | 1401AD064 | Resolves the requested node transform |

1403E763C constructs the key, storing its owning group update block at +30,
properties at +38, its own attachment source at +50, and initializing the
source list at +58. The properties descriptor at props+78 is 1426826D0
(ClientFX.ParentedModel).

The group relationship is supported by the complete allocation chain:
1401BB2E8 passes group+B8 to 1401BC8A0; that allocator forwards it as the second
argument to the descriptor's +40 loader, 1403E74E0. The loader passes it to
1403E763C, which stores it at key+30. Thus a validated ParentedModel key can
lead back to its containing group by reading key+30 and subtracting B8.

## Missing ownership edge in the current probe

1406CDCC8 obtains a spatial source through the update context's virtual +30
and retains it at GPU-key+20. A supported native route is therefore:

```text
GPU key +20
  -> render-object source, kind 4 / owner type 2
       +38 -> ParentedModel runtime key
                +30 -> containing FX group +B8
```

For a GPU key using an embedded group+F4 source, that group also retains its
attachment source at group+190 (1401AA5EC). This provides another potential
route through a ParentedModel owner. A walker should consider both the native
group parent at +218 and this attachment ownership edge, within one bounded,
cycle-checked traversal. Neither actor equality alone nor tag 0x0204 alone
establishes ownership by the tracked orange-fire root.

The extracted orc_onfire_loop.fxp contains a ParentedModel that references
orc_onfire_flames.fxp. That child asset contains three StandardGPUParticleSystem
keys attached to Torso, L_Bicep and R_Bicep. This makes the newly traced route a
strong explanation for the capture's unsupported attachment sources, but live
exact-root matching is still required to confirm that explanation.

## Lifetime checks

140412308 links source+28 into the owner's list returned by virtual +20.
1401ADBBC traverses this list to refresh attached source transforms.
The ParentedModel destructor 1403EA5A4 invokes 1403EA674 on key+58. Cleanup
unlinks the sources and clears source+38. The source cache may retain the source
storage after the owner has gone; a previously logged source address is not
proof of a live ParentedModel owner.

Any implementation must validate the owner vtable, properties descriptor,
native group header/self-links, source linkage where practical, and the exact
root's reciprocal native handle and full actor identity. Re-read critical
links before attributing a match; snapshots across threads are not atomic.

## Current implementation

Exact-root ownership was live-confirmed by the later v10.32–v10.34 captures:
three flame emitters per cast, including their ParentedModel attachments.
Command samples are motion/rotation fields rather than colour controls.

The v10.35 [private material bindings](WRAITH-BURN-MATERIAL-ISOLATION.md) use
native palette-only override blocks on owned GPU draw objects and cloned/model
renderers. Shared prepared textures and material records are unchanged.
The shader's stock Wraith palette is confirmed blue/cyan; the source trial's
on-screen blue/orange separation was user-confirmed on 2026-11-20; native expiry
was not separately confirmed. The old ownership-only
research instructions are superseded by [current test instructions](WRAITH-BURN.md).
