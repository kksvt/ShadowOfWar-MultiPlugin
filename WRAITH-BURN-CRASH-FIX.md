# Wraith Burn follow-up — v10.50

## Captured crash and fix

The two 2026-11-22 dumps for PIDs 26508 and 28052 both record a read access
violation at ShadowOfWar.exe+0x4F395C, reading address 0x256. RDX and R8 are
0x246; RAX is 0x24E. The nearby stack return addresses match native inventory
event construction (1C1C40 -> 1C1A94 -> 1C1224). Plugin stack candidates resolve
through the matching local PDB to grunt_aggression::AddDetour's native forward
at source line 113. This was stack-memory inspection, not a complete debugger
unwind, and does not establish the exact projectile/event that triggered it.

IDA assembly at 1C13F0 calls inventory Has (24DF7C), then uses R11 at 1C141E
as the initial event-context pointer. The native inventory-add caller expects
the small original query to preserve R11. The C++ Has policy has no such ABI
guarantee, especially after invoking the new registry/identity logic. A changed
R11 can therefore become an invalid linked-list pointer in event construction.
This is a concrete hook-boundary defect consistent with both captured failures;
it is not proof that poison boulders themselves are broken.

sow_query_gateway.hpp wraps the Has policy and the three new vulnerability
query policies. It preserves RCX/RDX/R8/R9/R10/R11 plus volatile XMM values
other than a float result's XMM0. RAX or XMM0 still carries the policy result.
It does not change the aggression inventory-add signature or implementation.

The generated x64 wrapper uses RW allocation followed by RX protection and an
instruction-cache flush. A registered Windows runtime function/unwind record
describes its stack allocations. The entry has only register arguments (these
queries use at most three); it is not a general wrapper for stack-argument APIs.
Unhooking must be quiescent, as before; wrappers are released only after detours
are removed. Installation failure retains the existing fallback behavior.

A machine-code fixture deliberately clobbers R11 to 0x246, confirms the failure
without the wrapper, and verifies GPR/XMM preservation and integer/float returns
through the wrapper. RtlLookupFunctionEntry and RtlVirtualUnwind verify the
runtime metadata and recovery of the caller stack. Live crash resolution still
requires testing the rebuilt plugin; other crash causes remain possible.

## Green body flames

The restored native Wraith states select bale/orc_onbalefire_in.fxp and
bale/orc_onbalefire_loop.fxp. Merely applying the earlier palette to that
different effect family did not yield the intended color in the user's test.

Native state-FX start 2C2FC4 obtains the primary effect path through 1CB650 at
2C3001 before handing it to the FX request constructor. v10.50 scopes a path
override to an exact owned Wraith body-FX record while that native start runs:
the Orc entry/loop paths use their normal-fire equivalents. The existing private
blue palette then operates on the previously tested normal-fire asset family.
The new path-query detour also uses the register-preserving wrapper.

Only successful blue-palette installation enables the path override. Unowned
balefire, ordinary fire, impact bursts and unrelated nested FX starts retain
their native requests. No shared FX record or packaged asset is edited. Native
Wraith flags, poison, DoT and temporary vulnerability remain as in v10.49.
Native exit effects and uncommon model/effect variants have not been separately
recolored or validated. This is a targeted primary-body-flame trial.

## Install and test

Over v10.49 replace the five headers in the patch, rebuild x64 and restart.
No hooks.cpp change is required. Keep the existing range and vulnerability
settings. New messages identify vulnerability v2 and blue palette v2.

First confirm ordinary loading/gameplay remains stable. Then repeat a local
cast on a stunned target, followed by an immune captain. Check lasting blue
body flames, health loss and ordinary elemental attacks before/during/after
the effect. An enraged captain may no longer meet the native stun/knockdown
eligibility; no new acceptance or interrupt bypass is added here.

Thirteen fixtures and both MSVC x64 C++20 /W4 /WX full hooks.cpp configurations
are the validation set. Fixtures cover the wrapper, private formula copies,
path ownership, mask/range routing and existing command/rally behavior. These
checks do not establish in-game color, complete immunity bypass or crash freedom.
