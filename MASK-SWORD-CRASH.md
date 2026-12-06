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
