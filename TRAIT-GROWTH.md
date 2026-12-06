# Captain trait progression — v10.79

Configuration in sow_settings.hpp:

```cpp
constexpr bool extendCaptainTraitGrowth = true;
constexpr unsigned captainTraitGrowthMaxLevel = 85;
constexpr bool restoreGarrisonTraitGrowth = true;
constexpr bool traitGrowthDiagnostics = true;
```

The ceiling uses the displayed level. Ordinary living main-campaign Orc/Olog
captains retain native progression rolls through level 85. This applies to
allies and enemies. It permits rolls; it does not guarantee a new trait on every
level. Existing trait requirements, exclusivity, probabilities, reward weights
and learn-speed remapping remain native. This does not raise the captain's
actual level or the native character-level maximum.
The separate `followerMaxLevel` setting controls the custom follower level cap;
its effective value cannot exceed the native character maximum.

## Existing garrison captains

Live inspection of the user's Garl the Knower confirmed an empty
`levelchange_reward_list`, a normal trait cursor at his current level and no
`DisableTraitChanges` flag. A comparison captain retained three progression
bundles. An empty list gives the native level-up loop nothing to draw from.
This identifies a concrete failure condition; it does not prove that every
reported garrison trait lock has the same cause.

On the next native level change, the patch restores an entirely missing list
for eligible living followers whose initial faction is `Faction_Player` and
whose current faction is an ordinary main-campaign region. That matches Garl's
imported-follower state. It uses the game's native vector append operation:

- `Default`, the reward setup specified by `Faction_Player`;
- the corresponding native base-class setup;
- the unambiguous advanced-class setup, plus `BER_Hate` for Berserkers.

Tank reward definitions can explicitly remove `Traits_Tank`. A Tank marker does
not reveal whether that removal happened, so reconstruction retains Default
and the base-class setup without inventing a Tank-specific attachment.
Missing records or conflicting class markers cause reconstruction to be skipped.
Nonempty lists are retained, including custom or partial lists.

This works for captains already deployed in the army; sending them through the
garrison again is unnecessary. Opening a card does not trigger a reroll. Existing
traits, level, progression cursor, seed and learn-speed remap are not rewritten.
Missed historical levels are not replayed. The restored list is an ordinary
native member field and is included by the native save/export serializer;
save/reload and another garrison round trip still need gameplay verification.
Disabling the feature stops future reconstruction but does not remove already
restored progression metadata or traits subsequently earned.

Undead, dead/mock-dead, preset/history-preset, mercenary and explicitly
trait-change-disabled members retain native restrictions. The general
`DisableTraitChanges` flag is not treated as proof of a garrison lock.
Online invasion factions and DLC campaign factions are outside this feature.

## Native findings

| Boundary | Verified behavior |
| --- | --- |
| `0x14035188C` | Actual level change calls progression; shared recruitment detour is not duplicated |
| `0x14034F9F0` | Draws bound reward setups from `member+0x4C0` through `member+0x4B8`, inclusive, then advances the cursor |
| `0x140F847A0` | Trait stop chosen deterministically from initial faction range and member seed; default range 50–80 |
| `0x1403513DC` / `0x140352DC4` | Bound setup selection, per-row level bounds, remapping and native chance |
| `0x140353014` / `0x140353084` | Row maximum/minimum; stored level bounds are converted to zero-based values by the caller |
| `0x140105AEC` / `0x14079A6AC` | Reward eligibility and separate `MaxXPLevel` restriction |
| `0x14114C2F4` | Native vector append, used by the native reward and import paths |
| `0x141BC21B4` / `0x141BC5044` | Online member import/export includes cursor and progression list |

The patch raises a lower native stop to internal 84 for displayed level 85.
Within eligible native progression only, broad terminal rows ending at 60 and
reward definition maxima of 60 extend to the configured ceiling. Earlier bands,
single-level checkpoints, unlimited bounds and all other maximums remain native.
The row field `CanRemapLevel` controls remapping; it is not a general
creation-versus-level-up switch. Lower one-level entries naturally fail the
level comparisons on later progression passes.

Four QueryGateway detours preserve the small native queries' register
expectations. Six entry signatures, including the unhooked minimum getter and
native append function, are verified before installation. No shared GameDB
record is changed. Restoration runs in the native progression call, on its
calling game thread.

## Validation and first test

After v10.79, read-only inspection confirmed the same Garl at displayed level 85
with cursor 84 and restored `Default`, `Traits_Infantry`, `Traits_Trickster`
setups. His resolved trait count remained 39 and his distinct marker set matched
the earlier capture. This confirms metadata restoration and cursor advancement,
not an individual trait gain: the earlier capture did not retain trait names,
and an unchanged count cannot rule out replacements. A named current trait
snapshot was retained privately for future comparisons. His actual level gain
is explained by the separate follower-cap bypass; see RECRUITMENT.md.

MSVC x64 C++20 `/W4 /WX` fixtures cover nested scope restoration, native forwarding,
row checkpoints, missing-list reconstruction, class ambiguity, Berserker/Tank
handling and protected populations. Recruitment regression fixture and full
hooks syntax checks pass with Cheating Death off/on and optional command rage
recovery. Live inspection was read-only; hook installation and progression
changes have not yet been tested in game.

Rebuild and restart. Prefer a living former-garrison captain below his native
level maximum. Record his current traits, then cause a real level gain.
Expect `[TraitGrowth] ... restoredGarrison=1 ... rewardBundles=...` once; later
passes should retain the restored list. Compare traits after several gains,
then save/reload and inspect again. A pass with no new trait is normal. The
diagnostic reports progression, not a guaranteed successful trait addition.
For a level-80 captain who cannot gain another level, the feature does not
manufacture a level-up; use a lower-level test captain instead.
