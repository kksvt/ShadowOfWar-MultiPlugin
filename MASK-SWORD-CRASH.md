# Mask sword render-queue investigation — v10.131

The December 5 dump records exception 0xC0000005, execute access, at heap address
0x21A979AD0. The return address is ShadowOfWar.exe+0x188E34. Static assembly at
0x188E08 dispatches the next native command through an indirect call. Its caller
at 0x59D0D8 advances the command-buffer cursor. The target contains object data
and a native vtable pointer, rather than executable callback code.

The plugin's dump CodeView signature matches the installed DLL's RSDS record.
No plugin return addresses occur on the crashing thread's captured stack; the
other plugin-containing stacks belong to console/input/audit worker waits.
That does not exonerate earlier asynchronous queue writes. The dump omits the
command-buffer allocation and queue object, so it cannot reconstruct which
producer damaged the stream. Stack scans are candidates, not a full unwind.

The captured sword style is Empress; the controller and trail cache are cleared.
The retained strength value indicates earlier bonus activity, not an active
controller at the exact fault. The user reports wearing Empress and is unsure
whether its glow had appeared. No definitive attribution to an execution,
particular mask, or vanilla behavior is possible from this snapshot alone.

## Concrete lifetime/threading defect found during review

V10.130 introduced persistent material handles to update trail brightness.
Their native constructor, 0x4C3878, stores the supplied command-queue owner at
handle+0x10 without retaining that owner. Native Release at 0x1BF718 enqueues
work through this borrowed pointer. The explicit-queue allocator 0x251E64
updates its cursors using ordinary stores, with no internal locking.

Our cache retained those handles beyond their FX callback, then game-thread
Clear released them on expiry, equipment changes or controller cleanup. A
mutex around our own cache does not synchronize native queue producers or
establish that borrowed queue's lifetime. This is an unsafe path and a plausible
contributor to the captured command-queue failure. It is not proof of the
exact corruption sequence in this incomplete dump.

The scalar and Vector3 setter ABIs were checked. Scalar setters copy their
float payload; the Vector3 setter at material-handle vtable+0x38 copies three
floats into its queued command. An apparent unused fourth parameter in the
decompiler is not evidence that these call sites omitted a required argument.

## Hotfix

Each validated trail draw now creates, configures, binds and releases a
temporary handle within its FX callback. The native binding retains the
parameter block. Only key/frame/draw identities remain cached. Clear and
Remove perform no deferred material-handle release; no later update uses a
cached native handle. Each draw still receives at most one override.

Both masks retain live blade-strength scaling through the native material
controller callback. Trail RGB brightness is sampled when a draw is created;
existing draws are not dynamically retinted. Purple trail/blue blade, red
Empress visuals, weighted damage and unbroken-beast policies remain enabled.
No configuration values change and no live-game deployment was performed.

Regressions exercise immediate release, native-false creation, ownership,
draw replacement, colour snapshot, failed allocations, and cleanup from a
foreign thread that rejects native Release. Existing sword/Might/marker/shared
blue fixtures and full normal/optional C++20 /W4 /WX checks pass. Earlier
fake-native fixtures did not model this queue ownership restriction.

Rebuild/restart and test ordinary executions, chains, bonus expiry and mask
switches. Gameplay stability is not yet confirmed. Another crash would require
its fresh dump; this change must not be presented as a proven complete fix.

## Intensity verification — v10.143

The v10.143 sword controller computed `1 + min(3, log2(1 + bonusPercent/100))`.
At +30%, +200% and +300% it submits approximately 1.38, 2.58 and 3.00;
at +700% and above it saturates at 4. This is a material parameter scale, not
a measured brightness ratio. The blade override is submitted only if the owned
material controller exposes `k_fWeaponEmissiveScale`. Rendering and tone mapping
may further reduce visible differences; no pixel brightness measurement was made.

The smoke/trail is a concrete exception: the safe per-draw cache retains only
identities and samples its palette/RGB at draw creation. A later damage increase
does not retint that same draw. Thus the whole visual effect does not reliably
track the current amount, even though its selected strength changes in code.
The existing fixture explicitly checks this snapshot behavior. The red and
blue/purple mask styles are unchanged in this build.

IDA checks of `1401B4564`, `1401B4838` and `1401B4894` confirm that binding a
fresh parameter block enqueues a native registration and appends a different
block identity. Rebinding fresh blocks every frame would accumulate overrides.
The earlier retained-handle lifetime defect must also remain avoided. That build did not change render hooks/handle lifetime or fix dynamic trail
brightness. Both consumers supply their capped effective damage amounts.

## Threshold brightness and native Might coexistence — v10.144

Both masks now select discrete visual levels from their effective capped bonus:

| Added damage bonus | Private material intensity |
| --- | --- |
| greater than 0, below +50% | 0.10 |
| +50% to below +75% | 0.65 |
| +75% to below +100% | 1.50 |
| +100% to below +200% | 3.00 |
| +200% to below +300% | 3.50 |
| +300% and higher | 4.00 |

Zero bonus clears the owned effect. Crossing a level recreates only the owned
mask equipment-FX controller, using its existing create/destroy lifecycle,
at most once per 500ms. The new trail draw samples the new RGB intensity.
Within a level it is retained. Pending changes are coalesced to the latest
requested level on the ordinary player update. No persistent material handle
or repeated binding of fresh blocks to an existing draw is introduced.

The native charge-weapon bridge now observes drawn/sheathed sequence requests
without replacing them. Each complete native update reports whether a recognized
CurseSword sequence was selected for the live player. Empty/early-return updates
clear that observation; other actors, nested scopes and stale handles cannot
activate it for Talion. Native Might eligibility/weapon slots stay native.

When that Might visual is active, the owned blade layer uses its green palette
(4) at ordinary intensity (1), and the native green FX stays canonical. The
separate mask trail keeps its own color and threshold strength. This aims for a
green blade plus Fell Rider red or Empress purple trail, rather than two colors
competing for one blade palette selector. With Might inactive, the mask blade
returns to red (Fell Rider) or blue (Empress). No Might resources are changed.

Tests verify threshold boundaries, same-level retention, bounded restarts,
coalescing, cleanup, green-blade/private-trail parameters, canonical native
sequence retention, nested/unrelated scope handling and clearing after an
early-return update. Broader lifecycle/damage regressions compile and pass.
Actual brightness, effect transitions and green/color coexistence remain live
visual tests; no rendered brightness ratio or absence of brief blending is claimed.

## Mask blade priority above +50% — v10.145

This supersedes v10.144's always-green blade while Might is active. At exactly
+50% added mask damage or below, canonical Might keeps the blade green. Above
+50%, drawn and sheathed Might requests for the live player select the existing
private mask aliases, and the private blade uses the mask palette: red for Fell
Rider, blue for Empress. Trails retain their respective red/purple colors.
Might eligibility, resource use and native update lifetime remain unchanged.

The policy uses the same capped bonus supplied to the visual intensity logic.
Fixtures cover exactly 50%, 50.01%, both mask palettes, drawn/sheathed selection
and return to canonical Might below the threshold. Existing private ownership,
stale actor rejection and cleanup tests pass. Rebuilt in-game transitions still
need visual confirmation.
