# Validation and remaining limits

## Gear level and unlock options — v10.150

`giveGear` adds optional `level=` (positive integer, saturates at 90) and
`unlocked=` (defaults true). Locked mode uses the native challenge constructor,
requires a real tier/objective and keeps the primary out of the active affix
list. The native inventory clone must rebind the challenge owner to its new
item. Unsupported locked recipes are refused before inventory mutation.
Defaults and existing secondary/look choices remain intact.

MSVC C++20 /W4 /WX fixtures pass for both unlock states, level 90 saturation,
invalid numeric/boolean options, four positional options, duplicate options,
challenge failure cleanup and unchanged console registry behavior. Full hooks
normal and optional rage compilation checks pass. No live grant, objective
completion or save/reload was performed; test those after rebuilding.

## Native gear grant console — v10.149

`giveGear` uses native temporary construction/baseline building, affix value
computation, origin allocation, inventory cloning and temporary destruction.
No additional hook is installed. Exact helper signatures and any owned
add-item trampoline are checked before use. The grant's returned item, NG
origin, primary/secondary and appearance are checked and logged as `verified`.

Fixtures cover known Humiliator/NG/affix aliases, catalog compatibility, native
argument forwarding, cleanup after native rejection or malformed construction,
specific affixes/look, destination capacity and another overfull slot, plus
case-insensitive help/list commands, pagination, invalid options and unavailable
player refusal. Catalog generation checked all 60 supported baseline builders
for absent embedded Nemesis challenges and fixed level overrides. Full normal/
optional-rage hooks syntax passes MSVC x64 C++20 /W4 /WX. All existing startup
settings and central damage routines are preserved. Live item naming/model,
bonus behavior, gear-menu refresh and save/reload remain to be tested.

## General red/black explosion trial — v10.148

IDA confirms RVA `0x4EAD54` accepts the AOE instance, tick, FX path and position;
the native tick calls it before target collection. The visual hook preserves
the other arguments and all gameplay dispatch. Its entry signature is checked.
The replacement asset's black smoke/red sprites/red light are present in both
installed Patch_01 and Patch_DLC3 variants.

Mask lifecycle/AOE and General retaliation/Might fixtures pass, along with
Wraith state-only regressions. The new fixture checks construction-time and
deferred visual requests, forwarding, one-shot consumption, unrelated ticks,
paths, sources and roots, unequip and cleanup. Full hooks compile checks pass
with and without optional rage recovery (MSVC x64 C++20 /W4 /WX). Startup
settings and existing central damage routines are preserved. Live visual
appearance and asset loading remain to be tested; no DLL/game deployment.

## Sword threshold levels and Might coexistence — v10.144

Sword fixtures verify faint under-50% strength, intermediate 50/75% levels and
strong 100%/200%/300% levels; inactive zero, same-level retention, 500ms bounded
owned-controller refresh, coalescing and cleanup. Material fixtures verify
green blade parameters with an independent colored trail while native Might
is observed. Might fixtures verify unchanged canonical drawn/sheathed requests,
nested/other-actor scope isolation, stale-player refusal, missing bindings,
eligibility transitions and clearing after native updates with no getter calls.

Existing trail ownership/release, mask/native damage, Wraith vulnerability and
damage-cap console regressions pass. Normal and optional-rage hooks plus DLL
entry points pass MSVC C++20 /W4 /WX. All 111 startup settings and central damage
routines are unchanged. No project/game deployment was performed. Live visual
checks remain: compare 30/50/75/100% bonus, gain/spend Might, swing sword/glaive,
switch masks, expire bonuses and check drawn/sheathed states.


## Mask damage caps / sword intensity verification — v10.143

Both startup caps default to +300%; -1 means unlimited. Empress native-stat tests
verify bounded owned contribution, preservation of a native +25% addition,
dependent-cache invalidation, immediate zero/unlimited/runtime changes, unchanged
kill count/expiry and malformed value rejection. Fell Rider tests verify uniform
and weighted cap application before final damage, zero/unlimited and unchanged
healing. Console tests verify case-insensitive options, current-value help,
unavailable-service refusal and finite bounds.

Existing native HUD, sword, console/mask/damage and Wraith fixtures pass. Full
normal/optional-rage hooks and DLL entry points pass MSVC C++20 /W4 /WX. The 109
previous startup settings remain unchanged; two new cap settings bring the count
to 111. Existing central damage hook routines are unchanged. No game/project
deployment or live visual test was performed.

Sword source review verifies logarithmic selected strength but confirms that
existing trail draws retain their creation-time RGB. Native bindings append
different parameter-block identities; dynamic rebinding/retained handles are
not introduced. The visual is not a calibrated damage meter. See the
[intensity verification](MASK-SWORD-CRASH.md#intensity-verification--v10143).


## Tint propagation and explicit duplicate titles — v10.142

Read-only live inspection found gold inventory colors but zero corresponding
appearance colors on the two reported spawns. IDA traced the missing native
inventory-to-appearance composition. The revised tint fixture distinguishes
inventory success from appearance propagation, checks the two native compose
arguments and detects an intentionally omitted copy. Identity/death/reentry,
invalid arguments, scoped finalization and cleanup tests still pass.

The explicit-title retry fixture checks removal of only the requested title
from a private exclusion list, unchanged original lists/context, preservation
of other native compatibility rejection and no natural-generation override.
Console/tribe-Forge/mask/native damage/Wraith regressions pass. Normal and
optional-rage hooks plus DLL entry points pass MSVC C++20 /W4 /WX. All 109 startup
defaults and existing damage routines remain unchanged. Live rebuilt Gold/
AllGold visuals, duplicate-title selection and save/reload remain untested.


## Spawn tint — v10.141

Mock fixtures pass for native grant arguments, palette/pair/channel confirmation,
refused/partial grants, dead member exclusion, identity changes, reentry,
invalid/duplicate/empty/unavailable tint rejection before spawn, case-insensitive
options, spawn-only completion and cleanup. Existing console and tribe/Forge
fixtures pass. Full normal and optional-rage hooks and DLL entry points compile
under MSVC C++20 /W4 /WX. Native damage, Wraith vulnerability and Fell Rider
fixtures pass. All 109 startup defaults and the existing damage routines remain
unchanged. No project/game deployment has been performed.

Live test needed: spawn with Gold/AllGold, inspect compatible armor, leave/reopen
the card, then save/reload. Native-state logging cannot prove visible tint.
Later complete appearance regeneration may replace overrides. Tint does not
address missing armor pieces.


## Smaller HUD font / appearance investigation — v10.140

The font default is reduced from 22 to 20, retaining the user-confirmed placement.
The native HUD mock fixture passes, including centered text and upward spacing.
Appearance research distinguishes tribe outfits, locked role items and metal vs
trim tint channels, and identifies native Gold/AllGold tint items. No appearance
behavior changes are included. The reported missing chest still needs a matching
member inventory/trace; see [research](SPAWN-APPEARANCE.md).

## HUD relocation / spawn tribes / all Forge titles — v10.139

HUD mock checks cover centered text, scale-aware X/Y offsets and upward growth
of simultaneous bonuses. Placement is calibrated against the user's screenshot;
actual placement across resolutions remains a live test.

Tribe/Forge fixtures cover case-insensitive argument ordering, invalid/duplicate
arguments, first builder-only tribe selection, requested/actual state, scope
restoration, owned-category Forge lists, native selection rejection/fallback,
preserved preferred tribes, initial creation/Orc scope, zero-only weight floors,
and real float/four-register gateway returns. Native schema/IDA inspection found
110 Forge role records, two with zero base weight; Marauder uses Regal_Base_Outfit.
The full normal/optional-rage hooks, DLL entry points and existing mask, damage,
Wraith and console regression checks pass MSVC C++20 `/W4 /WX`.

No live creation, armor inspection or natural Forge birth has been performed
with this build. Native compatibility can still reject an offer. Check the
requested/actual tribe line and inspect the resulting new captain's card.

## Native CD chance / ally loyalty / Showdown research — v10.138

The startup death-return chance is now native (`-1`); two-minute delay and
repeat-scar tuning remain enabled. The new independent ally-loyalty service is
enabled by `army::preventAllyBetrayal`. Offline policy/gateway fixtures and full
normal/optional-rage C++20 `/W4 /WX` checks pass; live betrayal/loyal return/shun
tests remain pending. See [scope](ALLY-LOYALTY.md).

Static Showdown research found both saved cleanup blocker items and disabled
replay, plus scripted hierarchy-entry pickers with living-captain killing
fallbacks. No Showdown behavior changes are included. See [research and proposed
implementation](TRIBAL-SHOWDOWNS.md).

## Native damage HUD — v10.137

IDA confirms the main-thread UI movie advance/capture entry `1402A9228`, Combo
widget and native node/handle API. The served HUD movie exports `SPH-ComboCount`
and its counter's font is `$HydraHUD`. The new service creates one owned copy
with private text fields; it does not change the existing hitstreak or damage.

The UI mock fixture covers stationary native-handle storage, children-before-
parent release, owned-only mutation, text/formatting, scale/offset, active rows,
visibility, unchanged-text suppression, failed partial construction, reentrancy,
HUD replacement/disappearance, removal and invalid settings/signatures. A real
generated gateway preserves the UI advance's full-width return. Normal and
optional-rage full hooks and DLL entry points pass MSVC C++20 /W4 /WX; existing
Empress/native damage, Wraith vulnerability and Fell Rider/console fixtures pass.
All 102 previous startup defaults are unchanged; three HUD defaults were added.
GFx drawing, menu transitions, reloads and final placement remain live tests.

## Fell Rider execution prediction — v10.136

IDA confirms that the damage-formula kill predicate (`140ED78B0`) calls
`14064F24C` directly at `140ED7910`, bypassing the mod's damage-calculator hook.
The reported nonfatal execution's database predicate uses that path. A read-only
snapshot of its still-valid actor/stats pair found health zero. No live memory
writes or game function calls were performed.

The new fixture installs the actual gateway/detour against a synthetic native
entry and executes the verified call-site return address. It covers changing a
nonfatal decision to lethal, false/true comparison semantics, single native
evaluation, unchanged unrelated callers, NPC and unequipped sources, no nearby
beast, runtime tuning/disabled state, negative/zero/NaN/infinite/overflow results,
signature refusal and hook removal. Weighted Rider, native Empress damage,
shared Wraith vulnerability and Fell Rider/console fixtures pass. Full normal
and optional-rage hooks plus DLL entry points compile with MSVC C++20 /W4 /WX.
Settings and actual-hit scaling are unchanged. Live animation validation after
rebuilding remains pending.

## Console command registry — v10.134

One constexpr command array now supplies handlers, usage, descriptions, argument
bounds and optional current-value callbacks. Dispatch, keywords, catalog filters
and unique record-name lookups are case-insensitive; canonical native records
are preserved and ambiguous case-only names refuse fallback selection. Bare
tuning commands report current values without mutation; help <command> does
not execute the selected action. Existing optional action/list defaults remain.

Registry/capture tests cover mixed-case names/options/titles/personality,
current startup/override/native values, read-only queries, help/table coverage,
duplicate names, numeric/page limits, invalid-input nonmutation and a native
spawn with an explicit mixed-case body option. Personality creation/picker ABI,
dead-seat reuse, native chance restoration and Fell Rider/Empress console
regressions pass, plus full normal/optional C++20 /W4 /WX checks. No startup
configuration, gameplay hooks or FX policy changes; live console testing pending.

## Fell Rider damage diagnostics — v10.133

Dedicated damage diagnostics default on; general mask/Fell Rider diagnostics
remain off. Aura summaries track per-species contributions and relevant changes
on the existing cached scan. Per-calculation lines show attack/target context,
before/after values and multiplier, including eligible zero-bonus calculations.
There is no entry quota. These are calculated values, not measured health loss.

Capture fixtures verify exact mixed-species counts and +175%/2.75x arithmetic,
attack/target labels, unchanged results, summary deduplication, zero-beast output,
healing/foreign-source exclusions and silent output when disabled. Existing
native/mask/Wraith/console regressions and full normal/optional C++20 /W4 /WX
checks pass. No damage or FX policy changes; runtime gameplay capture is pending.

## Mask colour assignments — v10.132

Fell Rider now uses red blade/black-red smoke; Empress uses blue blade/dark-purple
smoke. Only the style-to-palette selection changes in source. Brightness, damage,
Might ownership and the temporary-handle crash mitigation remain unchanged.
Fixtures verify both mask palette/tint assignments and owner-specific cleanup.
The user reports the v10.131 hotfix appears to work; that is encouraging but not
proof of the original crash's exact cause or long-term stability.

## Render-queue crash mitigation — v10.131

The latest dump has an execute AV in native command-queue dispatch, targeting
heap object data. The dump's plugin CodeView identity matches the local DLL.
It omits the failing command ring, so it cannot identify the writer or prove
the precise cause. The last sword style is Empress; the controller and trail
cache have already been cleared. The user reports Empress was equipped.

Static tracing finds an unsafe new path: v10.130 retained native material
handles and released them from game-thread Clear. Handle construction borrows
its queue owner, Release enqueues work through that owner, and the explicit
queue allocator uses unsynchronized cursor stores. Retention does not establish
queue-owner lifetime or permission to write from that other thread. This is a
plausible contributor, not a proven reconstruction of the captured crash.

The hotfix restores temporary handles: create/configure/bind/release entirely
within the owning FX callback. Cleanup stores/clears identities only. Blade
brightness scaling, mask colours, weighted damage and domination remain; trail
brightness is sampled at draw creation instead of updated afterward. The new
fixture rejects foreign-thread Release and checks no native calls occur during
cache cleanup. Earlier fake-native fixtures missed this ownership restriction.
Retest executions and buff expiry/mask switches in game. See
[the crash note](MASK-SWORD-CRASH.md).

## Weighted Fell Rider and mask sword FX — v10.130

Default species weights are 5% per ghul/spider, 15% per caragor, 50% per graug
and 100% per drake, additive within 100m. The existing percentage command now
scales these weights (100 = unchanged); stacking-off selects the strongest
single weight. Existing ally-only Wrath reward amounts are retained, using
the same configured 100m radius. Dead, stale, out-of-range and other actors
remain excluded. The bounded observed-beast cache is reused.

Rider requests a dark-purple trail around a stock blue-glowing blade while its
actual damage bonus is positive. Both mask indicators scale brightness with
bonus strength, capped at 4x. Stock blade palettes do not contain purple; a
fully purple blade emission is not implemented. Shared private ownership and
the native Might bridge remain. V10.131 uses one temporary material handle per
draw, released within its FX callback; no handle is retained for cleanup.
These visual changes need gameplay confirmation.

## Fell Rider unbroken mount clauses — v10.130

Static GameDB and IDA tracing identify six caragor/graug/drake broken-or-perk
predicates and the target/attacker variable ordering. A scoped policy accepts
only matching live observed beasts and the equipped player. Other predicates,
species, skills and targeting clauses remain native. No global broken flags or
Feral set ownership are written. Elven Light already handles unbroken beasts;
native Shadow Dominate/Shadowmount coverage still needs each species tested.
No new ghul/spider native targeting animations are introduced.

Fixtures cover weighted arithmetic, mixed groups, strongest mode, global scale,
100m edge, death/identity, foreign/reversed contexts, exact predicate species,
shared/standalone detour lifetime, FX owner isolation, bounded brightness and
retained-handle colour updates. Full normal/optional C++20 /W4 /WX checks and
current mask/native/Wraith/console regressions pass. No live deployment occurred.

## Empress streak accumulation — v10.129

New qualifying chains accumulate into an unexpired Empress bonus rather than
replacing it with the latest chain's kill count. A per-chain credited count
prevents prior kills being added again. Opener-only attacks do not extend or
strengthen the grant. Duration uses the accumulated count and the existing cap;
expiry, death and equipment changes clear the contribution and credited count.
Diagnostics and all configuration values remain unchanged.

Regression coverage includes same-family and mixed-family restarts, observed/
missing openers, duplicate notifications, per-kill credit, capped duration,
expiry inside event handling without a player update, native damage/cache
updates, runtime tuning and contribution cleanup. Gameplay retest is pending.

The current native/Wraith/console/mask regressions and full normal/optional
C++20 /W4 /WX checks passed, including the targeted same-family counter-reset
and exact-expiry cases. Only the chain-carry header changes gameplay behavior.

## Completed mask buffs — v10.128

The user confirmed the mask buffs work and requested they be marked complete.
This includes Empress free chains, Brutalize-kill slowdown, execution Elf-shot,
timed native Raider damage across ordinary/chained attacks, and the red sword
with black/red smoke and native Might coexistence; General curse rewards and
Fell Rider beast bonuses/summons are also complete. Unreliable Empress chain
traps remain disabled, and the optional body outline remains disabled.

All mask diagnostic defaults are false. Routine install/equip/reward/FX traces
are gated, including the formerly independent first-bonus sword audit. Quiet
mode skips controller-count polling and trail/Might audit counters without
changing native visual callbacks. Explicit console commands and installation/
failure warnings remain available. No gameplay settings were changed.

Quiet/enabled audit fixtures verify native palette writes, trail binds, Might
redirection and lifecycle; sword/trail/Might/marker/shared blue tests and full
normal/optional C++20 /W4 /WX checks pass. Gameplay confirmation precedes this
diagnostic-only cleanup; a new broad gameplay retest is not claimed.

## Other prepared changes and validation notes

- Empress chain traps were observed disappearing almost immediately on living
  grunts and remain disabled in the current settings. Their gameplay effect
  is unreliable. The user confirmed a successful Stormbringer transformation;
  individual new rewards/persistence still need separate confirmation.

- V10.95 console v12 reports forced-return status during death handling. Tests
  cover queued/rejected/deduplicated native rewards, scoped report restoration,
  rejected marks/rolls, sever/event guards and bounded Stormbringer marker hints.
  All 31 mapped transformation variants, console personality/chance behavior and
  full hooks C++20 /W4 /WX checks pass (normal/optional rage recovery).
  No extra native eligibility calls or changed transformation policy. Gameplay
  output needs verification.

- V10.94 console v11 adds optional spawn personality, a paginated personality
  catalog and runtime Cheat Death percentages (-1 native). Parser/bounds,
  title/personality rejection, scoped native creation and actual four-argument
  PolyHook/gateway tests pass. Native probability restoration, forced-return
  precedence and dead-seat reuse regressions pass. Full hooks C++20 /W4 /WX
  checks pass in normal and optional rage-recovery configurations. In-game
  personality voice/markers and new chance commands still need verification.

- V10.93 appends native spectral-chain Wraith Stun behavior to the regular
  Empress mask. Exact equipment predicate and temporary trap-filter hooks are
  fixture-tested, including active real detour/gateway paths and unchanged
  source/other filters. General/Stormbringer regressions and full C++20 /W4 /WX
  syntax checks pass. Native chain visuals, attack selection and release still
  need gameplay testing. See [the trial guide](EMPRESS-CHAIN-TRAPS.md).
- The user reported the v10.92 General buffs working; Stormbringer's new
  transformation additions still await their gameplay test.

- V10.92 adds guaranteed General melee retaliation and +1 Might per native
  player-attributed curse hit, plus cursed skin/full necromancy after native
  Stormbringer transformation. Native data and call paths were traced in IDA.
  New policy/lifecycle/native-gateway fixtures and existing regression checks
  pass; full hooks compile checks use C++20 /W4 /WX. New gameplay behavior and
  Stormbringer save/reload need testing. Curse morale is unchanged by request.
  See [mask behavior](MASK-BUFFS.md) and
  [Stormbringer additions](STORMBRINGER-NECROMANCY.md).
- V10.91 Blight hood protection was reported working by the user. The separate
  claimed 50/50 hood roll remains unconfirmed. See [the hood guide](PLAGUE-HOOD.md).

- V10.90 fixes a second independent blocker in the explicit return selector:
  native title replacement is strict-greater, while Wise and Flame of War both
  have priority 20. A private-context threshold exception now accompanies exact
  title duplicate filtering. Fixtures reproduce equal/higher-old-priority
  rejection, successful scoped queuing/consumption, combined duplication,
  untouched source context and unchanged ordinary/native rejection behavior.
  All existing regression fixtures and full C++20 /W4 /WX checks pass.
  The user confirmed the forced Flame of War return now works. Individual
  reward/voice details and the other families are not all isolated tests.

- V10.89 addresses the first live v10.88 rejection: Tuhorn kept his Forge
  Destroyer title because no reward was queued. Native regional duplicate-title
  exclusion is separate from the repeat-scar usage penalty; read-only inspection
  found dead Nazu still indexed as Flame of War. A scoped private context omits
  only the requested title. Fixtures cover duplicate/full reward preflight,
  consumption, unchanged buffers, wrong filter/context and native refusal.
  Existing regression fixtures and full-source C++20 /W4 /WX checks pass.
  The correction still requires a rebuilt gameplay test.

- V10.88 adds native forced-return rewards for 21 families / 31 title variants.
  All-variant fixtures cover deferred scheduling, exact scoped title selection,
  duplicate/conflict handling, unrelated rewards, native refusal, identity,
  tracking loss, Olog scar/body policy and scoped Unashamed ambush cleanup.
  Existing console/removal/spawn/native-policy/recovery fixtures and full-source
  C++20 /W4 /WX syntax checks pass with tuning on/off and optional rage recovery.
  These model native dispatch; they do not execute game rewards. Weapons,
  appearance, voice and save/reload need gameplay testing. See
  [forced return rewards](FORCED-RETURN-REWARDS.md).

- V10.86 corrects the dead-seat guard: IsDead+IsMockDead graves can be reused;
  IsMockDead alone cannot. The native serialization flag mapping and four live
  grave patterns were checked read-only. Fixtures reproduce those flags, preserve
  them through removal and retain pending/event/mission exclusions. Existing
  regression and full-source syntax checks pass. Rebuilt native spawn still
  needs gameplay verification. Per-protected-seat reasons are now printed.

- V10.85 corrects console installation with the pre-existing Nemesis preservation
  detour. A real PolyHook fixture covers shared-wrapper dispatch, native fallback,
  hook ownership, copied-instruction checks and context restoration. Existing
  regression fixtures and full-source syntax checks pass. Read-only live bytes
  confirmed the v10.84 signature conflict. Rebuilt startup/input and dead-seat
  reuse still require gameplay testing.

- V10.84 `spawnCaptain`: native seat-removal fallback for validated, unreserved,
  unspawned dead Captains when no empty unlocked seat exists. No new engine hook
  or hooks.cpp option. Offline fixtures cover reservations, identity, lock/capacity
  checks, relocation and removal failure. Full source syntax checks cover tuning
  off/on and optional rage recovery. Actual native removal/creation still needs
  a user gameplay test. See DEBUG-CONSOLE.md.

## User-confirmed behavior

- V10.90: the user confirmed the requested return works after the explicit
  title-priority correction. This confirms the Flame of War test, not all
  31 mapped title variants or every weapon/audio/save behavior.

- V10.87: the requested NemesisForge Destroyer spawned successfully after the
  initial native builder picker correction.

- V10.83 console inspection: native intel setter verified in IDA, installed disk
  executable and read-only live process bytes. Native primary queue readback
  confirmed five named requests. Fixtures cover full-intel invocation/scope,
  shared roster pools, native queue/staging/active distinction, cross-region
  references, timer calculation, malformed data, paging and read-only listings.
  Existing commands/native-policy/recovery fixtures and full hooks syntax checks
  pass. No live intel grant or new console command was executed in preparation;
  gameplay verification remains. See DEBUG-CONSOLE.md.

- V10.82 configurable follower limit: recruitment fixture covers displayed
  1/60/80/85/100, the native-character-max sentinel, invalid settings, explicit
  lower requests, native maximum and the ignore-player-limit follower path.
  Full hooks syntax checks pass with tuning off/on and optional rage recovery.
  Configured gameplay limits await user testing; no live levels were changed.

- V10.81: live Ur-Benu identity/model inspection identified the missing
  `OlogHai_Infantry` case in follower-cap eligibility. The model is now covered
  by the recruitment fixture. User-reported Orc followers reached level 85;
  live Garl readback confirmed level 85, cursor 84 and three restored progression
  setups. Specific trait gain is not yet established. See RECRUITMENT.md and
  TRAIT-GROWTH.md. The Olog correction awaits gameplay verification.

- The user confirmed that ending debug-console text selection with Esc released
  the mission-start freeze. V10.80 routes all plugin console writes to a bounded
  worker. A real blocked-pipe fixture verifies nonwaiting producers, overflow
  drops, cancellation and restart. Settings/native-policy fixtures verify command
  infrastructure with tuning off, native probability/timer/scar-use behavior and
  command updates with automatic recovery disabled. Core Cheating Death, recovery,
  command, recruitment and trait-growth fixtures pass. Gameplay selection/copying
  and actual command input in this build still need verification.

- V10.79 trait growth: read-only inspection of Garl the Knower confirmed empty
  progression bundles, a normal level cursor and no general trait-change lock.
  Reconstruction and scoped level-85 policy pass MSVC fixtures; recruitment
  regression and full hooks syntax checks pass. Native hook install, gained
  traits and save/reload remain untested. See TRAIT-GROWTH.md.

- V10.78 higher-level recruitment passes its scoped MSVC fixture and full-source
  syntax checks with Cheating Death off/on and optional command rage recovery.
  Entry signatures match IDA and the installed executable. Native recruitment,
  retained level after conversion, online transfer and save/reload await gameplay
  confirmation. See RECRUITMENT.md.

- V10.77 transformation retry: core Cheating Death, recovery and debug-console
  fixtures pass, including post-mark callback order, foreign-definition duplicate
  rejection before death, native acceptance after death, cleared-scar handling,
  spatial gating, duplicate avoidance, typed manifests and pending-bit rollback.
  Configured transformation delay is scoped to observed deaths/recovery; unrelated
  transformation construction retains native delay. Full hooks syntax checks
  pass in both configurations. The user confirmed Ur-Benu returned as the Stitch
  using transformation recovery; future automatic retries still need separate
  confirmation. Static traversal of 34 resurrection and 98 ambush definitions found
  five death-return paths; three separate living-captain transformation variants
  remain native. See CHEATING-DEATH.md.

- V10.74 produced many ordinary Nemesis missions in-game. A subsequent same-region
  fast travel reproduced premature native cleanup; generation itself is confirmed.

- V10.66 army orders were confirmed working after the revised supply-raid
  reinforcement and Overlord-order fixes. Logs show AmbushGroup and BackupGroup
  expansion. Backup2Group and expanded mission save/reload need isolated tests.
- Empress free chains and General added curse explosions were reported working.
- Damage multipliers, mask one/two-bar doubling alongside Raise Dead, ring
  enhanced resurrection caps, gear resurrection and elemental grants work.
- The ring ally-hit Might effect was observed working; exact per-hit accounting
  has not been isolated in a controlled test.
- Aggression changes, group targeting, rally including Ologs, participant markers
  and purchased-upgrade multi-equip were confirmed in game.
- The close-command override initially seemed helpful, but follow-up testing
  did not reliably eliminate circling. Engaged grunts can still ignore an order.
- Flagged imported defenders received trait cleanup, Awe, mortal vulnerabilities
  and outgoing calculated-damage suppression; affected warchiefs fled after the
  native morale/behavior cleanup.
- Structural normalization and throne-room prevention succeeded on tested
  unsupported Mystic and tribeless forts. Tested assaults had valid geometry,
  corrected theme and no observed oversized defenders.
- Automatic/manual exports were used for real captures. Recent repair builds
  were reported without noticeable lag spikes; this is not a universal latency
  guarantee.

## Static and fixture coverage

V10.76 adds the [debug console](DEBUG-CONSOLE.md). Eleven new native function
signatures match the running inspected executable. The native builder, hierarchy
placement and scoped role picker were traced in IDA. Fixtures cover command,
identifier, page and queue bounds; owned database lookup; private role-list
layout; native refusal/fallback; class/personality/body exclusions; empty-seat-only
creation; identity-checked death/revival title application; and unchanged existing
captains when no seat is empty. Existing preservation, Location, generation,
mission-audit, Cheat Death and recovery fixtures pass, plus both full combined
C++20 `/W4 /WX` syntax checks. Windows console interaction and real native spawn,
forced scar visuals, return/title behavior and Forge generation are unverified
until the rebuilt plugin is tested. Force policy deliberately retains structural,
sever, native marking and ambush constraints.

V10.75 scopes absent-position cleanup protection to the captured dead-member
removal predicate caller. The log proves actual pre-deadline clears at turn 1101
for missions expiring at 1102. Static matching accepts FF/FF positions; current
live populated references also use FF/FF. The removed member/query from that
incident remains unobserved; the new identity trace is intended to verify it.
Both new hook signatures and the exact call sequence match the live executable.
The preservation fixture covers native forwarding, exact caller/query scope,
real involvement, valid positions, unresolved/foreign/malformed references,
optional-slot restrictions, identity validation, diagnostics, exception scope
restoration and unchanged game buffers. Location, generation, mission audit,
Cheat Death and recovery regression fixtures and both full hooks syntax checks
pass under MSVC x64 C++20 `/W4 /WX`. New protection requires a gameplay test;
it is not a blanket mission-persistence guarantee.

V10.74 follows the live six-candidate/24-attempt capture with zero builder calls.
IDA establishes dirty-gated automatic updates and the native empty cooldown-map
rejection; all six selected live captains have that exact empty map. Read-only
checks also found StoryState 300 and 70 unbound ordinary quest instances with
coarse-ready job groups. These exclude several universal blockers, not all
native suitability predicates. Four new function signatures match the live
verified process. Native construction retains empty optional participant slots,
which the previous preservation guard would reject.

The patch adds maintenance-driven bounded retries, native initialization only
for exact empty cooldown maps in scoped preparation, and acceptance of strictly
empty optional/unbound slots. Location, generation, mission audit, Cheat Death
and recovery fixtures pass under MSVC x64 C++20 `/W4 /WX`, plus full hooks syntax
with/without optional command rage recovery. Coverage includes original-call
forwarding, retry pacing, native preparation-to-build flow, retained cooldown
deadlines, strict scope/identity exclusions, filled/required/committed participant
reservations, five/six-argument gateways, caller capture and exception unwind.
The two-header patch preserves hooks.cpp/configuration and v10.73 Cheat Death.
Live new mission creation and preservation still need a rebuild/restart test.

V10.73 applies the configured Cheat Death probability to marker-qualified and
native-zero entries too. IDA verifies native marker/follower/score checks occur
before the hooked getter, and mismatches skip the entry. Fixtures cover marker
entries at native 0/40/100%, configured 0/25/100%, native mode, main-campaign
scope and unchanged native rejection without a probability query. Cheat Death
and deferred-recovery fixtures and both full-source `/W4 /WX` syntax checks
pass. New live Olog behavior still needs testing. A matching special zero-chance
entry is intentionally no longer exempt; native eligibility remains active.

V10.72 corrects the added readiness gate. The v10.71 live capture recorded zero
candidates/attempts/promotions. Read-only process inspection established that
the selected helper's object fails actor/stats identity. IDA traced the actual
`System.GetPlayer` / `CPlayerObj` getter to `0x1402F9F90`; its live result has
stable back-references, matching player marker and positive health (742 HP).
The checked helper signature now targets that getter. Added stage diagnostics
distinguish an early prerequisite from an empty candidate scan. Location,
generation and audit fixtures and both full combined `/W4 /WX` syntax checks
pass. Live generation still awaits the corrected build; mocks alone did not
establish the previous native getter's return type.

V10.71 addresses the live-confirmed Location admission blocker: all 18 living
hierarchy members in the inspected session had assignments (17 Location, one
FortDefense). The extra native opportunity admits only validated generated,
questless single-member Locations on unspawned Captain-rank members, every
15 seconds with at most six candidates. Actual missions stay reserved; untuned
categories are excluded only from the extra opportunity. Location/generation/
observer fixtures pass, including retry rotation, native refusal, free-quest
rejection, accepted budget, readiness and log counters. Both full combined
C++20 `/W4 /WX` syntax checks pass. Live new mission creation and preservation
through this route still require a rebuild/restart test.

V10.70 adds General's scoped stunned/KD Curse state-only exception, sharing
Wraith Burn hooks or installing an independent pair when Wraith Burn is off.
Extended mask and Wraith state-only fixtures cover scope, native true results,
unequip, nested dispatch and callback restoration. Generation fixtures cover
allied/enemy assignment/attempt counters, effective weights and selection-log
deduplication. Wraith secondary/vulnerability/audit, Elven Brand, observer,
army orders, Cheating Death and recovery fixtures pass. Both full-source C++20
`/W4 /WX` checks pass. New in-game curse behavior and successful enhanced
ordinary generation remain unverified.

V10.69 changes diagnostics and file sharing, retaining v10.68 generation policy.
The first live capture contained only Location/FortDefense commits and no
ordinary candidate decisions. Per-entry begin/end spam is replaced by
transition-only gate/activity summaries. The updated fixtures verify deduplication,
turn changes, and real shared reading while the capture writer is open. Updated
generation/observer fixtures and both full-source `/W4 /WX` syntax checks pass.

V10.68 adds the [bounded generation trial](NEMESIS-MISSION-GENERATION.md).
Its fixtures cover count/budget policy, participant/group/quest conflicts,
native forwarding, unchanged existing mission bytes, and execution/unwinding
of the six-argument builder gateway. Full x64 C++20 `/W4 /WX` syntax checks pass
with/without command rage recovery. In-game mission generation and preservation
have not yet been verified.

V10.67 adds the observation-only [Nemesis mission diagnostic](NEMESIS-MISSION-AUDIT.md).
Its snapshot/reference, argument/result forwarding, nested context, turn order,
nonblocking overflow/drain, and generated gateway ABI fixtures pass. Full x64
C++20 `/W4 /WX` syntax checks pass with/without command rage recovery. Existing
army orders, mask buffs, Cheating Death and deferred recovery fixtures also pass.
Actual in-game installation and a mission-loss capture remain pending; this
build does not fix or suppress mission cancellation.

The v10.66 army-orders fixture passes owned-leader exclusions, scoped rank
clauses, the exact early Overlord restriction with living-enemy scope,
empty/dead/owned/foreign target exclusions, native rejection forwarding,
nested/exception restoration, independent private six-slot iteration in all
three reinforcement groups, unchanged source data, fallback and teardown. Full hooks.cpp
passes MSVC x64 C++20 /W4 /WX with/without optional command rage recovery. Mask,
Cheating Death and deferred recovery regression fixtures also pass. Actual
leader orders, additional mission participants and persistence remain untested
in game; see [Army orders](ARMY-ORDERS.md).

The v10.64 Empress/General additions pass the new equipment/formula/AOE fixture
and seven related regression fixtures, plus full C++20 /W4 /WX syntax checks
with and without optional command-rage recovery. Their in-game Focus costs,
glaive event coverage and curse FX still need confirmation; see MASK-BUFFS.md.

MSVC C++20 warning-as-error syntax checks cover the combined hooks source.
Targeted fixtures cover command scope/range, original fallback ABI and score
outputs, group/rally ownership, structural allowlists, trait/picker capacity and
readback, identity matching, journal validation/atomic writes, and background DLL
worker lifetime. Fixtures establish tested contracts, not every engine state.

The close override skips the whole native candidate function only in its narrow
scope. Outside it, original arguments, return and score behavior are retained.
Heavy command tracing and the experimental LOS bypass are disabled by default.

The stalled-order fallback passes targeted timer, hysteresis, pause/progress reset,
borrowed-registration preservation, native release and existing-rage fixtures.
Full hooks pass MSVC C++20 /W4 /WX syntax checks. Native rage mapping/lifetime
were traced in the shipped database and IDA. A subsequent live capture confirmed nine command releases with the native rage
buff present for all nine. Subsequent attack behavior remains unverified.

The initial cooldown scope fixture had mirrored an incorrect context layout.
The corrected v2 fixture independently models constructors 0x2DA938/0x30D1A4,
rejects that old layout, and checks weak-reference target-value sampling.
The corrected scoped target-cooldown bypass passes exact record/link, active-pair,
mode/registry identity, liveness/allegiance, original-result/ABI and no-memory-write
fixtures. Existing close-gate, group/rally and stall fixtures also pass. Live captures confirm scoped bypasses, including larger groups, but not complete
elimination of circling. A later capture showed sustained attackable=0 despite
correct target tracking and occasional attack permission. No causal producer
condition was identified. Recovery is now compile-time optional, and planner
audit output is enabled only for the current slot/perception investigation.

Read-only perception fixtures cover the last native row/column, full/free slot
counts, invalid indices, pair identity, separate evidence flags, strict expiry
timing, missing/non-finite clocks and unchanged input buffers. The native clock
chain was checked against 0x2FE5A8 assembly. Live slot/perception capture showed
181-184/256 occupied slots, valid sampled pairs, 0.330-second persistence, and
missing/expired first evidence flags during circling. Slot exhaustion did not
explain those pairs; the refresh gap's cause remains unresolved.

Focused observation fixtures verify separate listener/sensor/stimulus layouts,
stable focus and generation changes, native job-vector growth, all native
arguments/returns/output preservation, transition rejection and disabled
forwarding. Six native signatures and boundary call sites were checked in IDA.
Live v1 trace installation and a healthy ranged pipeline were confirmed. Its
stalled pair had zero matched calls, but an alternate target field was not covered.
The revised trace covers both native kinds and source-wide activity. Fixtures
verify metadata/envelope indirection, native return preservation, simple gate
branches, cache version/pending/interval, and unchanged input buffers.
Live eligibility-extension results remain pending.

Full hooks compile with and without SOW_ENABLE_COMMAND_RAGE_RECOVERY. The recovery
fixture explicitly opts into the macro; its existing behavior is retained. Normal
builds omit the recovery implementation and installation.

## Still unresolved

v10.23 activation-trace fixtures verify native request arguments (including the
fifth float), original return values, nested callback correlation, both resolver
failure paths, final activation that leaves flags set, ownership/identity checks,
tracking after command expiry, pending-state edge detection, contention and
stale/ambiguous ticket rejection. Mock game buffers remain unchanged apart from
explicit fake-native writes. Existing command fixtures and full hooks compile
with `/W4 /WX`, both with and without optional rage recovery. Live installation
and callback correlation were subsequently observed in four completed cycles,
with matching lookups and no recorded drops or pending waits. That crowded run
did not reproduce circling; it does not establish a general fix. See
[the trace guide](COMMAND-ACTIVATION-TRACE.md).

v10.21 target-priority fixtures cover owned command scope and exclusions,
temporary list promotion/restoration, unchanged actor and manager data, native
cutoff preservation, duplicate/slot-reuse/malformed input rejection, exception
cleanup and original forwarding when disabled. Initial live samples showed
selection retention and target stimuli; later captures exposed a separate
pending-reactivation stall. Circling also reproduced with the trial disabled,
with native target suspension. This does not establish a general fix.

The v10.20 direct planner fixture checks exact arguments/results for CircleTarget
start/update/end and Attack start/update, nested native permission scope,
untracked-source and stale-epoch exclusion, chronological transitions, failed
admission, native nonzero start-flag semantics, sampled circle deadline, unchanged
inputs and disabled forwarding. New signatures and vtable method mappings were
checked in IDA. Live installation and incident interpretation remain pending.

Native assembly verifies a 256-slot actor allocator, pair-table lookup guards,
and separate cached flags feeding visible and attackable. Visual obstruction and
update starvation remain hypotheses, not verified causes. High population may
still affect scheduling even when the sampled actors have valid slots.

- Large wight/revenant populations can break AI. No safe population limit is known.
- Candidate eligibility is one layer: earlier admission and downstream path,
  animation and attack selection can still prevent an attack. There is no proven
  general fix for switching an already-engaged grunt's target.
- Necromancy has legitimate counterexamples to simple stored-skin checks.
  Slayer/frost-immunity generation is ambiguous. These remain review-only.
- Mortal vulnerabilities do not guarantee instant death from every damage source.
  The damage hook does not cover every hazard, unattributed effect or scripted death.
- Model regeneration can reset stored equipment, colour and look. Preview caches
  may remain stale. Not every exotic model combination has been tested.
- Tribe correction prevents tested bad throne-room construction; it does not
  rebuild missing geometry inside an already-running assault.
- Journal inheritance across a real invasion reload with the same Cloud ID still
  needs controlled verification. Rejected ambiguous identities are intentional.
- Hacked Online Vendetta coverage has static/fixture support, not live end-to-end
  confirmation. Exports are synchronous and may briefly pause the game.
- Hooks require the inspected game build and quiescent lifecycle operations;
  arbitrary hot unload is unsupported.

## Useful feedback

Record the build/configuration, observed source and target, mission/capture stage
and behavior. Attach an automatic export and, when useful, a post-load F8 snapshot.
Short self-resolving command hesitation is still useful evidence; no minimum
stall duration or exact ranked-fort replay is required.

## v10.135 — Settings namespaces and hook lifecycle registry

All archived startup names/values (including console and optional rage settings)
are preserved. The required/optional fault-injection fixture covers every step
position, failed partial cleanup, reverse dependency retention, shutdown retries,
disabled entries, repeat calls and C++ exceptions. Full hooks compile in both
rage-macro configurations with MSVC x64 C++20 /W4 /WX. Empress/native damage,
shared Wraith vulnerability and Fell Rider/console fixtures pass, including
Empress removal leaving a centrally owned sword FX service alive.
Gameplay defaults and native hook addresses are unchanged. Rebuilt in-game startup,
mask effects and explicit shutdown remain runtime checks; no game deployment was made.

## v10.145 — Mask blade priority and AllGold investigation

Sword fixtures pass for canonical green Might at exactly +50%, private mask
drawn/sheathed aliases above +50%, both mask palette values and return below the
threshold. Private trail/material ownership tests pass. Full normal and optional
rage hooks and DLL entry points compile with MSVC C++20 /W4 /WX; existing mask
damage, Wraith vulnerability and Fell Rider console regressions pass.

All 111 startup defaults and the +300% mask caps are preserved. No damage
calculation change or game/project deployment is included. Actual sword color
transitions need a rebuilt live test.

AllGold remains a known visual failure on the user's Dark Manhunter card despite
matching gold inventory/appearance channels and tint-capable pieces. The final
card material binding is unresolved; no gold fix is claimed. See
[the live findings](SPAWN-APPEARANCE.md#remaining-allgold-rendering-failure--2026-12-06).

## v10.146 — Explicit captain tint synchronization

Read-only inspection found Grom's instantiated model had gray/brown color words
while inventory and saved appearance contained gold, with identical armor pieces.
The new fixture reproduces that divergence, discovers an existing saved tint
without another spawn, queues its native refresh and verifies channel-only
synchronization before the original material build. Matching preview copies are
covered, as are equal-color/no-refresh behavior, exact source-byte parsing,
malformed alpha, changed identity/seed/parts/cache/faction, duplicate-seed refusal,
dead exclusion, disabled policy, signature refusal and cleanup.

Existing tint grant/spawn/parser tests pass. Normal and optional-rage hooks plus
DLL entry points pass MSVC C++20 /W4 /WX syntax checks; native mask damage, Wraith
vulnerability and Fell Rider console regression executables pass. All 111 startup
defaults and damage calculations are preserved. No project/game deployment or
live process writes were performed. Rebuilt in-game model creation, visible gold,
preview reopening and save/reload are still required runtime checks.

## v10.147 — Native tint catalog and list command

All 60 listed palette records were checked against the shipped GameDB for
color-channel masks and absence of gear/stat/skill/buff/combat-action/model
replacement grants. Catalog fixtures exercise every palette's required channels,
missing/source/opacity refusal, all aliases/full item names and spawn options,
case-insensitive dispatch, Native/default and invalid enum behavior, filtering,
20-entry pagination and invalid pages. Existing tint grant/parser tests pass.
Model fixtures now also verify skin-, hair- and warpaint-only synchronization
while retaining unrelated armor channels, plus the previous identity/cache/parts
guards, existing-captain discovery and native rebuild ordering.

Full normal/optional-rage hooks and DLL entry points pass MSVC C++20 /W4 /WX
syntax checks; mask/native damage, Wraith vulnerability and Fell Rider console
regression executables pass. All 111 startup defaults remain unchanged. The user
reports likely gold on Grom with v10.146; the added palettes' visible results,
per-piece shader support and save/reload remain live checks. No game deployment
or process writes were performed during preparation.

## Explicit secondary pool correction — v10.151

Amaranthine's initial AdditionalNemesisAffixList excludes 1Sword_MightRecovOnAttack,
but that is a supported sword affix whose native high-level value is 3 Might.
Explicit choices now validate against the supported same-slot catalog; random
selection still uses the per-recipe initial pool. Tests cover the user's exact
command reaching context validation, the bonus list, native grant of both affixes
and continued cross-slot refusal. Normal/optional hooks compile checks pass.
Live additive Might gain remains to be verified after rebuilding.

## Origin source-name offset correction — v10.152

The v10.151 source-label attempt was ineffective in the user's live test.
Native named save reader `0x1C019F8` explicitly labels origin `+0x18` as NameHash
and `+0x1C` as RarityHash; binary reader `0x1C0198C` agrees. v10.152 uses a named
OriginData struct with checked layout, puts localized Rewards `0x35548B6C` into
NameHash and restores RarityHash to zero. The normal native clone persists both
fields. This does not migrate earlier items or replay daily/weekly rewards.

Fixtures assert the native field offsets separately for construction and the
returned copy, plus ordinary and locked grants, levels, secondary compatibility,
console validation and prior registry behavior. MSVC C++20 /W4 /WX fixtures and
normal/optional hooks compile checks pass. Live source-label rendering still
needs confirmation on a freshly granted item after rebuilding/restarting.
