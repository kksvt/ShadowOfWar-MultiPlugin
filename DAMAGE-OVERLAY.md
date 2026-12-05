# Damage bonus text overlay

The Windows text overlay supports borderless/windowed play. It does not
hook DirectX or modify game HUD assets. The window is click-through, does not
activate, and hides when the game loses focus, is minimized, or player samples
stop arriving. Text has a shadow and transparent background.

**Copy the supplied `dllmain.cpp` as well as `hooks.cpp` and the headers.** The
old entry point runs initialization inside DllMain. The new overlay must start
and await its window thread outside Windows' loader lock. The replacement entry
point starts initialization asynchronously. Normal process exit abandons worker
handles without waiting or calling the engine. An explicit injector unload must
first quiesce detours and call exported `ShutdownSoWPlugin` outside DllMain; only
unload if it succeeds. Calling FreeLibrary directly on a running plugin is not
supported. No new source file needs adding to a project that already builds
`dllmain.cpp`; replace its contents. User32/Gdi32 are linked with header pragmas.

## Readout

- Active Fell Rider bonus, using the current configured percentage and beast
  count/stacking option. This shares the existing bounded beast cache.
- Active Empress ordinary-melee/ranged carry-over, with its remaining seconds.
  Equipment identity and expiry are checked; reading the display does not extend
  the timer or change chain state.
  Runtime `empressChainDamage` changes update the displayed strength on the next
  sample; the countdown is not refreshed by changing the percentage.
- Optional native damage-percentage stats, labelled with their conditions and kept
  separate. Four nonzero entries are shown at a time; pages rotate every six
  seconds. Native gem, critical, melee/ranged/stealth, target-status, health,
  Hitstreak, Might, follower/beast and supported set-bonus variables are covered
  by the 62-entry catalog. Initial discovery is incremental and may take several
  seconds; the header says `scanning` until the first pass completes.

V10.105 defaults to **plugin-only** rows at the user's request. Native-stat
sampling/discovery is skipped entirely while `damageOverlayNativeStats=false`.
The earlier native-stat capability remains available if explicitly re-enabled.

Native rows are **stat values**, not assertions that their conditions are met
against the current target. For example, `damage against poisoned enemies` may
be visible while fighting an unpoisoned enemy. Shared gear/buff variables do not
identify each contributing item separately. Per-link/per-Mirian/per-missing-ammo
entries retain those units rather than pretending to be current total bonuses.
Critical chance is a probability stat, not additional damage.

There is no summed universal percentage. The native calculation combines
conditional formulas, critical rolls, level adjustments, target defenses and
caps. Flat weapon damage, on-hit explosion damage, every possible proc and
bonuses represented only in other formulas are not exhaustively inventoried by
this percentage-variable catalog. This display is not a full damage debugger.

## Configuration in hooks.cpp

| Setting | Default |
| --- | --- |
| `enableDamageOverlay` | `true` |
| `damageOverlayNativeStats` | `false` (plugin-only display) |
| `damageOverlayRight` | 24 logical pixels from right edge |
| `damageOverlayTop` | 160 logical pixels from top edge |
| `damageOverlayFontPixels` | 16; valid 10..48 |
| `damageOverlayOpacity` | 220; valid 1..255 |

Font and offsets scale with the game window's DPI. The worker changes only its
own DPI context. Configuration changes require rebuilding/restarting. The first
version shares the existing grunt-command player-update hook; if that hook is
disabled/unavailable, overlay installation fails with a console message. It does
not replace the existing Uruk-export hotkey callback.

## Implementation and evidence

The inspected float getter at RVA `0x362144` reads variables `+0x60` (table),
`+0x68` (count) and `+0x70` (record owner). Each entry is 80 bytes, with its record
at `+0` and current float at `+0xC`. The HUD mirrors that read with checked memory
snapshots; it never invokes the getter or a damage formula. Table count is bounded
and name discovery examines at most 32 entries per 250ms sample. Cached slots
verify record identity; zero/nonfinite/stale values are omitted. Discovery is
repeated periodically and resets when the table/player/owner changes.

The native catalog labels were checked against the shipped English affix
descriptions and percentage UI scaling. Notable names: `WeakFear` means Dazed
Captains in these affixes, `RangedDmgBonus_HC` means Hitstreak above ten, and
`Float_DmgMod_RedRing` affects followers.

All game data is read on the existing game-thread callback. The presentation
worker receives copied strings only, samples its own window/focus state and
performs GDI painting. No damage hook is added or changed for the display, no
damage calculation is replayed, and no game memory is written by the overlay.

Fixtures cover native table discovery/values/reuse, pagination, stale samples,
equipment/countdown/stacking rows, actual window styles and hit testing, window
restart/removal, and real DLL load/explicit unload/process-exit lifetimes.
Full normal/optional-recovery C++20 `/W4 /WX` checks pass. The font layout was
rendered and visually inspected, and the user confirmed the overlay works well
in-game. The v10.105 first-chain-kill activation change still needs gameplay
verification. Exclusive fullscreen is not supported.

For a first test, rebuild/restart in borderless/windowed mode, verify
`[DamageOverlay] v1 installed; plugin-only damage bonuses`, then enter gameplay.
Switch masks, trigger an Empress chain, and alt-tab to verify the text hides.
The first confirmed positive-counter kill should show the bonus within the next
250ms sample. Delayed native kill delivery can still delay the notification; the
display itself does not control damage activation. If native stats are enabled,
check a gem/gear percentage against its description; conditions are not summed.
