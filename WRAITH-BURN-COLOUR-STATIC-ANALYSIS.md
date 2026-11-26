# Wraith Burn: static colour analysis

2026-11-19, following the v10.34 / probe v7 capture. This pass used IDA plus
static analysis of the installed compiled shaders and texture array. It made
no plugin source changes, game-memory writes or native game calls during that
initial pass. The subsequent [v10.35 source trial](WRAITH-BURN.md) implements
private palette bindings. The user confirmed blue Wraith Burn fire and unchanged
ordinary orange fire on 2026-11-20.

## Result

The captured command fields are motion data. Actual colour curves are sampled
into a shared GPU lookup texture. More importantly, the fire pixel shader does
not use those curves' green/blue channels as a conventional RGB tint: it gets
its final hue from an emissive palette array. That array contains a genuinely
blue/cyan Wraith slice. The next implementation should select that palette on
private/scoped fire materials, rather than modify the captured command fields.

## Command-field identities

Native 1401812A4 reads properties from key+8 and simulation data from key+10.
It fills the C8-byte command returned by 14024AF14. Its data flow establishes:

| Command offset | Source | Meaning |
| --- | --- | --- |
| +64/+68/+6C | Properties curve +158 | InitialVelocityMin |
| +74/+78/+7C | Properties curve +168 | InitialVelocityMax |
| +84/+88/+8C | Data vector +78/+7C/+80 times data scalar +84 | Scaled inherited-motion vector; not RGB |
| +94/+98/+9C | Properties curve +268, scaled by native constant | InitialRotationMin |
| +A4/+A8/+AC | Properties curve +278, scaled by native constant | InitialRotationMax |

Named property identities were followed through the generated getter and
descriptor registration paths, rather than inferred from live numeric values:

- 1403E3084 loads +158/+168 through 140770F20 / 140770EC0. Their descriptor
  offsets are +1418/+1460 from the StandardGPUParticleSystem descriptor base.
  Descriptor initializer 140821130 binds these to InitialVelocityMin/Max.
- +268/+278 are loaded through 140771460 / 140771400. Their descriptor offsets
  are +800/+848, whose initializers 1415F223C / 1415F21DC explicitly name
  InitialRotationMin/Max. The multiplier at 14202E57C is approximately 2*pi;
  the surprising 2261.95 in the capture is motion/rotation data, not HDR RGB.
- The +84 vector multiplication is explicit at 140181619 onward. The GPU
  property family also explicitly defines InheritedVelocityScale (descriptor
  initializer 1415F1A7C, getter 14076DF04, properties+E0). The command-field
  exclusion from RGB does not depend on guessing that vector's producer.

Changing these fields would risk changing particle motion or rotation.

## Where the real colour curves go

Properties+178/+188 hold InitialColorMin/Max; properties+258 holds ColorOverLife.
Their descriptor registrations in 140821130 call 1415F2004, 1415F1F5C and
1415DD850, respectively. The names and CurveColor types are explicit.

14073C234 allocates the lookup source at properties+328, configures a width
of 32 and nine rows, and fills these rows:

| Lookup row | Property |
| --- | --- |
| 0 | InitialColorMin (+178) |
| 1 | InitialColorMax (+188) |
| 2 | ColorOverLife (+258) |

140383C80 samples each colour curve at 32 positions. It interpolates packed
colour bytes, normalizes them and converts the four channels to half floats
via 140383F98. It writes eight bytes per sample. 1403E58B4 submits the prepared
source and retains the resulting resource at properties+320. The native GPU
wrapper copies that retained reference into wrapper+48.

The compiled vertex shader samples rows at normalized y coordinates 1/18,
3/18 and 5/18. It interpolates the min/max colours, multiplies by ColorOverLife,
and outputs COLOR0. This agrees with the native preparation code.

## Why an ordinary blue particle tint is the wrong route

The inspected GPU fire material references:

```text
shaders/shadertrees/translucent/particle/ps_addsoftdistlut_smoothstep.fxo
```

The compiled pixel shader inputs declare COLOR0 as used only in x and w.
The shader consumes the particle colour's red/intensity channel and alpha;
it does not multiply final output RGB by COLOR0.xyz. Final output RGB comes
from a sampled emissive palette, multiplied by scalar intensity and atmospheric
terms. Both extracted pixel-shader variants show this same behaviour.

Thus even correctly locating the RGB curves would not establish a useful
blue-tint implementation for this material. The command-field probe served
to establish layout and ownership; further numeric offset probes are not
needed to discover the colour mechanism.

## The shipped blue palette exists

Both firecoregpu.mat and the parented model's onfire_newmap_orc.mat reference:

```text
materials/0dev/engine/emissive_lut.texa
```

The mounted texture array contains DDS data with 16 slices, width 256, height
1 and DXGI format 26 (R11G11B10_FLOAT). Its source-name list explicitly includes:

- slice 0: emissivelut_0_blackbody.tex;
- slice 1: emissivelut_1_wraith.tex;
- slice 2: emissivelut_2_balefire.tex;
- slice 4: emissivelut_4_nazgul.tex;
- slice 15: emissivelut_15_balefire.tex.

Decoding the packed unsigned floating-point channels confirms slice 1 is
blue/cyan, rather than relying on its filename. At sample 128:

| Slice | Linear HDR RGB |
| --- | --- |
| 0, blackbody | (0.301, 0.031, 0.000) |
| 1, Wraith | (0.033, 0.184, 0.305) |

This supplies a concrete stock palette candidate. It does not prove exact
visual identity with Shadow of Mordor's original Wraith Burn body effect.

## Palette selection and both orange components

The GPU pixel shader chooses its texture-array slice with:

```text
if CB3[7].x < 0.5:
    slice = CB3[7].y
else:
    slice = 15
```

These are the tail material controls k_fBalefire / k_fFireLUT. The GPU material
declares them at source-data offsets +74/+78; do not treat serialized material
offsets as interchangeable with packed shader-constant offsets. The material
layout includes non-shader data and GPU packing/alignment.

The parented model uses a second shader:

```text
shaders/shadertrees/translucent/add_distpan2_3dnoise_depth_reveal.fxo
```

Its compiled pixel variants use the same palette array, but select the slice
through CB3[10].z/w and force slice 2 on the balefire branch. Consequently,
merely recolouring GPU particles can leave the model's orange fire visible.
Both materials declare k_fBalefire=0 and k_fFireLUT=0 in the extracted defaults.

The intended visual experiment is to preserve the ordinary-fire gameplay
state and use the selectable Wraith palette (slice 1) on both materials, with
the material balefire branch off. A material parameter named Balefire is a
visual control; this does not require the poison-applying WraithOnFire combat
state used by the old gameplay route.

## Isolation remains the implementation problem

The live captures already confirmed that the three GPU prepared-resource
pointers repeat across casts. Native code corroborates the sharing:

- 1401B4454 retains a resource through its virtual AddRef;
- 1401B9464 moves that retained reference into wrapper+48;
- 1404C2CB8 also only retains the same resource; despite being reachable from
  a properties-copy path, it is not a private clone;
- 141D4AE2C / 1403E2654 copy properties and retain the prepared resource.

Copying a properties structure alone therefore does not isolate its material
or curve texture. Global property/resource edits remain inappropriate for a
per-victim replacement.

CMaterialOverrideHandle::SetParamFloat (1403094FC) is a real native API, but it
queues updates through 141154B34 and the material command queue at 14272E8D8.
The queued callback 140177D7C updates an override-parameter list and a native
dirty/version counter. Release also queues cleanup. This is not an immediate
draw-local float setter, and no exclusive handle for these GPU flame
instances has yet been identified. A temporary global set/restore around a
native call would not establish correct queued rendering behaviour.

Next implementation work should establish either an exclusive native material
override/copy for each owned fire component or dedicated replacement materials
referencing the same stock palette array. Root/actor ownership is already
live-confirmed. No new gameplay capture is required just to identify which
palette or command fields to use.

The continuation in [native material isolation](WRAITH-BURN-MATERIAL-ISOLATION.md)
traces the GPU parameter cache and resolves native override allocation, queued
binding, retention and model-clone ownership. Those findings underpin the
v10.35 scoped palette trial; a new in-game test is now required.

## Reproduction and retained evidence

Raw native disassemblies: work/wraith-visuals/native_colour_static_analysis.json.
Archive lookup entries: work/wraith-visuals/shader_lut_candidates.json.
work/extract_fire_shader_static.py extracts the mounted assets and uses the
local D3D shader disassembler on valid embedded DXBC containers. The resulting
GPU vertex/pixel and model vertex/pixel assembly is retained under
work/wraith-visuals/. Raw proprietary assets are research-only and must not be
included in distributable source packages.
