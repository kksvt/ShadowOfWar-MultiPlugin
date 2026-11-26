# Wraith Burn: private palette binding — v10.35

2026-11-19, inspected executable only. Static IDA analysis and read-only process
checks establish the native interfaces below. The source trial is implemented;
its blue rendering and separation from ordinary orange fire were user-confirmed
on 2026-11-20. Three casts logged one model-clone and three GPU bindings each.

## Resolved ownership path

The native C8 material binding **appends** an override block to an owned draw
object. It does not replace the particle cache, material asset, curve texture
or inherited actor appearance reference. A private block containing only the
two palette scalars can therefore select the stock Wraith palette while the
original native settings remain bound.

The implementation is [sow_wraith_burn_blue.hpp](sow_wraith_burn_blue.hpp).
The earlier private-cache/whole-material-copy approach is unnecessary.

## Handle, queued binding and retained block

1404C37C4 allocates a 0x20-byte handle through 1404C3878, which separately
allocates a 0x28-byte parameter block through 1404C38B8. The handle vtable is
141DC47B8; +8 holds its block, +10 its native command owner, and +18 its handle
reference counter.

1403094FC queues a float update. Its callback 140177D7C records the low 28-bit
identifier with the float type tag, updates the parameter list and advances
the dirty/version counter. The material identifiers use the engine fold table
and multiplier-919 hash at 140423E70:

| Parameter | Full native hash | Requested value |
| --- | --- | --- |
| k_fBalefire | 69BE0489 | 0 |
| k_fFireLUT | 2616F4DA | 1 |

The existing native SpriteAlignment identifier E565CCD3 independently matches
this hash algorithm. Material/shader names explicitly include the `k_` prefix.

1401B4564 (GPU) and 1401B46DC (model) implement the C8 binding:

1. 1401B4768 extracts handle+8 and retains **block+1C**.
2. The queued command retains that block again through 14015532C/14015536C.
3. 1401B4078 invokes callback 1401B4838, then releases its command reference.
4. 1401B4838 obtains the receiver's override list and calls 1401B4894.
5. 1401B4894 appends `{channel, block}` and retains **block+1C** in that list;
   an identical channel/block pair is deduplicated.

The local handle can consequently be released through 1401BF718 after these
queued bindings. The persistent block is held by native owners, with no DLL
callback required for cleanup. The +1C ownership counter is distinct from
the +8 counter on inherited draw-side view objects. No view-object pointer
substitution is used.

## GPU route

1401B8138 initializes a fresh particle render object and invokes key virtual
+50, 1401B9538. That function binds the cached particle override through
`[key+18]` virtual +C8, with the channel from properties+B0.

The created object's vtable is 141DAAFF0 (1401B24F8 -> 1401B25D8). Its C8 slot
is 1401B4564. Its command owner is object+140, copied from description+30.
The trial forwards 1401B9538 first, then appends a new palette-only block
using the same channel and owner. No original cache entry is copied or changed.

The exact fire root must resolve from key+20 through an embedded group+F4
source or the verified ParentedModel attachment route. Actor-associated
sources without an exact root are excluded.

## Parented model route

1403E97E8 uses a **loading context**, distinct from the larger rendering
context. The inspected loading-context vtable is 1422F32A8. Its virtual +78,
14077D9CC, copies context+18 into the new model's description+30 command owner.
Do not read +3028 from this shorter context.

For an actor source, 1404C5700 creates a separate rendering actor and wraps
it through 1403E9720/1403E9768:

| Object | Vtable / fields |
| --- | --- |
| Source wrapper | 141DB4888; original rendering actor at +28 |
| Owned clone wrapper | 141DB48C0; clone at +28; key backlink at +30 = key+20 |

The owned wrapper's +40 method is **1403EA70C**, which applies the properties'
material-slot resources through 140304E58. It is not the source wrapper's
visibility method 1403EA7D4. Tracking the source and owned wrappers separately
resolves the earlier apparent signature mismatch.

The trial calls 140304D74 on the clone with a new palette handle and channel
zero. 1401BF228 retains that handle at clone+238 and propagates the overlay to
render objects. The source clone must differ from the original rendering
actor, and an occupied clone+238 slot is preserved. 1404C73B8/1404C7464 and
1404DCAFC release this native ownership when the clone is removed.

The actor-backed model's inherited draw data is independently submitted by
140307B44 through render-object +1D0. It is not replaced by the palette block.

For the standalone route, 14077DA8C constructs wrapper 141DCA400, holding the
owned render object at +20. That object has vtable 141FFE3E8, C8 setter
1401B46DC and command owner +680. The trial appends an overlay only when a new
wrapper was created. 1406501DC continues to submit the original +1D0/+1C8
draw views, flags and transforms. Late ownership resolution can leave a
standalone instance unmodified rather than allocating duplicates each frame.

## Cache findings retained for reference

The GPU renderer cache is manager+100, exposed by 1401B9650. 141779B20 allocates
0x30 bytes and constructs it with 14177A11C. Its two vectors are initialized
explicitly. 141D3013C requires both vectors empty before freeing their storage;
14177AF00 then frees the cache itself.

1401B9690 keys entries by properties pointer. Entry layout is +0 reference
counter, +8 retained properties, +10 cache owner, +18 override handle. Last
release at 1401B9658 removes the entry from both vectors via 1406C22C8 and
frees it through 1406C2338. Copying an entry or retaining an entry that points
to a temporary stack cache would be invalid.

The render-update context is 1422F3190, constructed by 1417799AC. Its +68 is
1404C354C, which creates a fresh override using context+3028 as command owner.
Its +30 is 1401B2F64, which puts that same owner into the particle description.
This is not the loading context used to obtain attachment sources.

## Evidence and remaining validation

Raw native disassembly is retained locally in
`work/wraith-visuals/native_material_binding_v1035.json`; earlier cache/handle
disassembly remains in `native_material_override_static_analysis.json`.
Read-only process checks confirmed the inspected build, renderer vtables,
native prologues and initialized identifier constants. No game-memory writes
or native calls were performed through the process MCP.

Fixtures and strict compilation pass. These do not establish on-screen colour,
overlay precedence under every vision mode, or exact visual identity with SoM.
The v10.35 user test confirmed Wraith Burn is blue and ordinary fire stays
orange. Its capture covers two level-2 casts and one level-1 cast with both
model-clone and GPU bindings. Native effect expiry and prolonged rendering
stress were not separately confirmed.
