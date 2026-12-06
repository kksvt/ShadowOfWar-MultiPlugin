# Higher-level captain recruitment — v10.82

In sow_settings.hpp:

```cpp
constexpr bool allowRecruitHigherLevelCaptains = true;
constexpr int followerMaxLevel = 85;
constexpr bool recruitLevelDiagnostics = true;
```

Rebuild x64 and restart. Startup shows `[RecruitLevels] v1 installed`.
Set the first option false for native behavior. Diagnostics are transition-only
messages for predicate records and members; they can be disabled after testing.
This feature does not require Cheating Death tuning, recovery or console input.
The current source retains the user's temporary `enableCheatDeathTuning = false`.

During Talion's interrogation of a registered, living standard Orc/Olog, the
native positive player-versus-target level clause is omitted. The exact
`Recruit_Fail_Level_DisabledButton` option is suppressed. The remaining native
predicate still checks inventory, story conditions, character requirements and
other restrictions. Iron Will, Unbreakable, required Broken/interaction states
and mission rules are not generally overridden. This adds no direct brand action.

Native conversion to a player follower sets the follower flag, then calls the
level setter with the captain's current level. That setter would cap the level
again, so the patch also handles this path. For a living ordinary Orc/Olog
follower, inside the level setter only, its cap query uses the native character
maximum instead of the player follower limit. Existing ordinary followers and
later level updates use the same policy. Eligible campaign/invasion members can
retain levels on load before the player's actor exists. Presets and unsupported
bodies retain native handling. Explicit lower level requests, including native
shaming changes, are still forwarded unchanged; arbitrary levels are not granted.

Consequently, normal native level-up events can take eligible followers above
Talion's follower cap, up to the configured follower limit and their native
character maximum (observed level 85).
This is a consequence of the recruitment/follower-cap bypass, not the separate
trait-growth ceiling. The trait module never writes their level. Changing
`captainTraitGrowthMaxLevel` does not configure their actual level maximum.

## Configurable follower level limit

V10.82 adds `followerMaxLevel`, using displayed levels:

| Setting | Behavior |
| --- | --- |
| `80` | Eligible followers are capped at displayed level 80 |
| `85` | Default; eligible followers may reach displayed level 85 |
| `-1` | Use the native character maximum without an additional custom limit |

Positive values 1–100 are accepted, but the effective limit is always the lower
of that value and the native character maximum. Setting 100 therefore does not
bypass a character's native level-85 ceiling. This is a follower limit, not a
global enemy level cap. It requires `allowRecruitHigherLevelCaptains=true` and
is independent of `captainTraitGrowthMaxLevel`, which controls trait rolls.

The native level setter applies the cap during recruitment, later level changes
and relevant load-time updates. This includes eligible followers whose native
ignore-player-limit flag already bypasses Talion's cap. No army-wide level rewrite
is performed when installing. An existing above-cap follower can be reduced on
its next native level update; increasing the limit does not automatically grant
levels. Explicit lower requests still remain lower requests, and calls outside
the eligible owned-follower level-update scope remain native. Invalid values
fail installation rather than being silently interpreted as another limit.

V10.81 corrects the ordinary Olog model check to include `OlogHai_Infantry`.
The earlier `Olog_` prefix missed this real record. Live inspection of Ur-Benu
confirmed that model, `AI_Olog_Infantry`, `Role_Stitch` and level 80 after
recruitment. His identity matched the previous recovery capture. This omission
explains why his conversion could still apply the native player cap. The fix
permits future native level updates; it does not restore lost levels directly.

No persistent custom flag or GameDB mutation is used. Turning the feature off
does not immediately rewrite existing followers; subsequent native level updates
can apply the normal player follower limit again.

## First gameplay test

Use a living captain above Talion's level who has no other recruitment blocker.
Break and dominate him normally. Confirm that Recruit is available, that he
joins the army and that his displayed level is retained. Check again after
leaving/reopening the army view, then after saving/reloading. Separately verify
an Iron Will or Unbreakable target still follows native refusal behavior.

Expected diagnostic messages include `player recruitment level clause omitted`
and `native character cap retained above player follower limit`. The latter may
not appear if the requested level is already below the native follower cap.
Native character maximums and special encounter constraints still apply.

## Native boundaries and validation

| Address | Purpose |
| --- | --- |
| `0x1406B8B14` | Interrogation predicate evaluator: record, source inventory, target actor |
| `0x1406B9198` | `CanRecruitTarget` level-clause getter, scoped to the evaluator |
| `0x14035188C` | Member level setter, with a scoped member/requested level |
| `0x1403517E0` | Character/follower cap query; changed only inside that setter |
| `0x1407D52B0` | Native follower conversion; confirmed current-level setter call |

Four QueryGateway detours preserve the native caller's volatile register
expectations. All four entry signatures match IDA and the installed on-disk
executable; installation checks them again. The game was not running during
final verification, so no live hook install or recruitment was tested.

MSVC x64 C++20 `/W4 /WX` fixtures cover source/target identity, player/body and
registration exclusions, native non-level refusal, exact negative option,
positive/negative clauses, nested scopes, character maximum, explicit lower
requests, load-time follower eligibility, disabled forwarding and teardown.
Full-source syntax checks cover Cheating Death disabled/enabled and optional
command rage recovery. Native gameplay and save/reload still need confirmation.

## Gravewalker research

`Role_Gravewalker` is in `All_Roles`. Its native class predicate rejects
`Orc_Defender_FacA` and `OlogHai_Infantry`; its personality filter requires the
ordinary `Orc_Whiner2` personality. Its global predicate requires `StoryState`
at least 200, with DLC3/DLC4 campaign flags false. Its tribe entry assigns
`TribeDef_Sorcerous` (Mystic), with cursed weapon and necromancy pickers.
Specialization markers favor Assassin/Trickster and exclude the other standard
advanced classes. Initial Overlord and several initial lower-army rows exclude
the role; those lists do not establish a universal numeric level minimum.

Base weight 15, per-use subtraction 99 and minimum zero suppress subsequent
ordinary selection after a recorded use. The native picker subtracts uses times
penalty, then applies the minimum. Therefore an undiscovered generated captain
could plausibly consume the role before being encountered. The use counter by
itself does not prove that a particular captain died in a Nemesis mission.
