# Native mask damage HUD — v10.139

This first native HUD prototype shows the current positive plugin damage bonus
centered above the level label, for example `Fell Rider +215%` or `Empress +100%`. Inactive
bonuses disappear. It does not show native gear damage or a universal combined
damage percentage. The display reads the existing bonus state and never grants
damage, modifies health, extends a streak or changes the real hit counter.

The text uses `$HydraHUD`, the font used by the native counter. It is smaller
than the hitstreak, white and center aligned. Placement is calibrated against
the user's 1920x1080 screenshot, relative to the counter's native position and
scale; it is not attached directly to the level-text object. Extra active rows
grow upward so they do not extend into the minimap. The counter's AllowVisible/Enabled flags hide the
extra rows when that HUD section is unavailable, independently of whether a
hitstreak is currently active. This allows the Empress carry-over bonus to remain
visible after the hit counter fades. Menu, cutscene and resolution behavior
still need live visual verification.

## Configuration

Under `sow::settings::hud` in [sow_settings.hpp](sow_settings.hpp):

```cpp
inline constexpr bool enableNativeDamageHud = true;
inline constexpr float damageHudOffsetY = -60.0f;
inline constexpr float damageHudTextSize = 20.0f;
inline constexpr float damageHudOffsetX = -220.0f;
```

Offsets and font sizes are native HUD units before its scale is applied.
Rebuild and restart after changing them. Startup reports `[DamageHUD] native HUD
installed ... awaiting HUD`; successful creation reports `native hitstreak-font
display created`. An unavailable native symbol/API logs a failure while gameplay
bonuses remain unchanged. `enableNativeDamageHud=false` omits this service.

## Native paths and ownership

[sow_damage_hud.hpp](sow_damage_hud.hpp) runs before the UI manager's movie
advance/capture at `1402A9228`, called by `14188AA28` from the main-thread UI
render path. Its one-pointer argument and full-width return are retained. The
similarly placed widget debug-dump virtual method is not used as a frame tick.

The current Combo object is `[[UIManager+0x30]+0xD0]`, with vtable
`141F85878`. Its ComboCount child is at `+0x318`; `140468008` obtains the child's
reference-counted node handle. The served `sphud.gfx` exports `SPH-ComboCount`.
The stock number uses `Content.Count.Field`; the movie imports `$HydraHUD`.

The plugin attaches its own `SoWPluginDamageBonus` instance under the native
counter's parent and stops that instance's timeline. It hides the stock artwork
only inside its own copy, then creates two nonselectable text fields there.
All property/text changes target these owned objects. Existing HUD nodes and
the shipped movie/archives are never edited. No font or movie asset is shipped.

Node handles are initialized/destructed through the native API and kept in
stationary storage: their intrusive reference links contain self pointers.
Child lookup handles are released before the owned clip and parent. The native
attachment owns an unload listener, so HUD replacement can safely release the
old handles. Creation retries are bounded, text is rewritten only when changed,
and a reentrancy guard prevents timeline callbacks recreating partial state.
Signature checks guard every entry point used. The lifecycle table removes the
HUD service before its bonus providers during explicit, quiescent shutdown.

## Validation and first test

Offline tests cover handle lifetime, owned-only writes, layout/scale, numeric
formatting, active rows, visibility flags, unchanged-text suppression, failed
partial creation, reentrancy, HUD replacement/disappearance, teardown and a real
gateway's full-width return. Full normal and optional-rage configurations pass
MSVC x64 C++20 `/W4 /WX`. These tests use mock UI objects; they cannot confirm
actual GFx rendering or final visual placement.

After rebuilding, activate each mask's bonus, let Empress's timer expire and
open/close pause and army screens. Check that the normal hitstreak is unchanged,
the new text is centered above `Lvl 80`, inactive bonuses vanish, and no text survives over
menus. Test one resolution/UI scaling change and region reload when convenient.
