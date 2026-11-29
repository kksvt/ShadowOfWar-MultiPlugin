# Nemesis mission diagnostic — v10.69 (v1 lifecycle hooks)

This build observes mission lifecycle calls. It does not change expiry,
simulation, participant validation, mission assignments, or ambush decisions.
The suspected cancellation bug has not yet been reproduced under this probe.

## Install and capture

Over v10.66 replace `hooks.cpp` and `sow_query_gateway.hpp`, and add
`sow_nemesis_mission_audit.hpp`. Preserve your personal configuration while
merging. Rebuild x64 and restart the game.

```cpp
constexpr bool nemesisMissionDiagnostics = true;
```

No key is required. Startup prints:

```text
[NemesisAudit] v1 installed; observation only; background log: ...
```

The file is `%TEMP%\SoW-NemesisMissions-<UTC timestamp>-<PID>-<ticks>.log`.
Paste `%TEMP%` into Explorer to locate it. Each installation uses a separate
file. Detailed events are written only to that file, not the debug console.
The background writer flushes completed records as it runs; Ctrl+C or a special
capture-ending action is unnecessary. An abrupt process kill can still lose
events that have not reached the writer.

V10.69 opens the capture with shared read/write access. It can be inspected
while the game is running. Earlier builds used an exclusive CRT open and may
require a normal game exit before external readers can open that session's file.

1. Have an ordered mission and a naturally generated mission visible in the
   current region. Note their types and participating captains.
2. Fast travel once within that region using ordinary fast travel, rather
   than the separate advance-time action.
3. Check which missions remain. Share the diagnostic file and identify which
   mission vanished, if any. A before/after map screenshot is useful but optional.
4. Capture Cheating Death separately when an ambush occurs naturally. No need
   to force another death solely for this first travel test.

Existing missions are captured when a hooked lifecycle transition occurs;
this is not a full initial roster dump. Existing F8 Uruk exports remain separate.
Set `nemesisMissionDiagnostics=false` and rebuild/restart to disable these five
detours and the writer.

## Records and their limits

- `travel-request`: native map request flag in `argument`; the request schedules
  a later world reset. `travelDepth` is not a tag spanning the loading screen.
- `turn-begin` / `turn-end`: faction timestamp around native progression, with
  caller RVA. Nested clear events can show the new timestamp before `turn-end`.
- `simulate-request`: entry to native mission simulation. This is not by itself
  proof that simulation found/applied a result.
- `add-begin` / `add-return`: incoming mission, then the native return object.
  `argument` is the native player-created flag on these records. An old mission
  cleared inside creation carries the incoming definition in `incoming`.
- `clear-request`: snapshot **before** central native cleanup. It can include
  a no-op request (notably `processing=1`); it is not a claim that the object
  was destroyed or a mission was cancelled. `hint` labels a static caller region,
  not a definitive runtime reason. The exact `callerRVA` is retained.

Mission records contain definition/faction identities, serial, linked quest,
deadline, current turn, and available participants. References are resolved
using bounded memory reads; there are no additional native resolver calls.
Missing names or `member=0` can mean unresolved/transient data, not an invalid
captain. `missionValid` means the selected fields were readable, not that the
engine considers the mission valid. `captured < participants` explicitly shows
truncation beyond 64 participant entries.

The fixed buffer holds 128 transition records. The hook uses a nonblocking
queue attempt; the writer performs file I/O on its own thread and does not read
game pointers. A `dropped=...` record means the capture is incomplete. The hook
still performs bounded memory reads/copies, so this does not promise zero cost.
There is no per-frame mission polling or large trait dump.

The observer is build-specific and checks all five native entry signatures
before detouring. Failure reports `[NemesisAudit] install failed` independently
of existing gameplay features. As with other hooks, unload only after detours
are quiescent, with `RemoveHooks()` outside DllMain's loader lock; removal stops
and joins the file writer.

## Validation

MSVC x64 C++20 `/W4 /WX`: observer fixtures cover readable and malformed
snapshots, checked references, native argument/return forwarding, nested context
restoration, turn ordering, bounded queue overflow/drain, and the generated
gateway's caller-as-fourth ABI. Existing army orders, mask buffs, Cheating Death,
and deferred recovery fixtures also pass. Full `hooks.cpp` syntax checks pass
with and without optional command rage recovery. Actual game installation and
mission-loss reproduction remain unverified.
