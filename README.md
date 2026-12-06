# Shadow of War gameplay plugin

Windows x64 plugin using PolyHook2 and build-specific native paths. Configuration
is in sow_settings.hpp; changing it requires rebuilding and restarting the game.

See [SETTINGS.md](SETTINGS.md) for category namespaces and the hook lifecycle table.

## Features

| Feature | Current behavior |
| --- | --- |
| Damage | 16x finite positive Orc/Olog grunt damage to captain candidates; 16x wight damage to identified non-player targets |
| Native damage HUD (prototype) | Active Fell Rider/Empress plugin bonus centered above the level label in the native font; two rows grow upward, with horizontal/vertical/size settings. [Details and first test](DAMAGE-HUD.md). |
| Mask of the High King | Six/twelve wights at one/two Might bars alongside Raise Dead; configurable old-wight cleanup |
| Isildur's Ring | 4x enhanced resurrection limits including mask casts; ally-hit Might proc configured to +4 |
| Blackened Servant Armor / Urfael | Equipped resurrection-chance contribution raised to 100%, retaining native eligibility |
| Raised-grunt weapons | Selected Ringwraith element on ordinary, mask and supported gear resurrections |
| Aggression | All-faction Orc-grunt walk-only redirection and post-play cooldown multiplier 0.4 |
| Group attack | Nearby friendly Orc grunts receive one target; candidate override below 2m; scoped target-cooldown bypass; compile-time experimental rage fallback |
| Rally | Allied Orc/Olog grunts approach the player, with temporary participant markers |
| Multi-equip | Selecting purchased upgrades preserves already-equipped purchased siblings |
| Wraith Burn | Y + Raise Dead; native animation/timing; modified mask casts omit summons/cleanup; native fire/poison with private blue palette; temporary all-source elemental vulnerability; configurable radii (6.5/9 m) |
| Elven Light branding | Complete and user-confirmed; surviving enemy Orc grunts, non-elemental/freezing only; temporarily disabled in current configuration |
| Fell Rider | Non-damaging Elven Light beast domination, allied-beast death Wrath and spider/ghul summons. Additive species-weighted damage within 100m; v10.132 red blade/black-red smoke, scaled brightness and native unbroken caragor/graug/drake clauses. Diagnostics off. See [Fell Rider](FELL-RIDER.md). |
| Empress / General mask buffs | Free chains, General curse rewards, Empress Brutalize-kill slow motion, execution Elf-shot and timed native chain damage. V10.132 Empress uses a blue blade/purple smoke with Might coexistence; optional green outline retained. Diagnostics off. See [mask attack rewards](MASK-ATTACK-REWARDS.md). Unreliable Empress chain traps remain disabled. |
| Army orders (experimental) | User-confirmed Warchief/Overlord orders and expanded reinforcements; configurable additional slots, default six; expanded mission save/reload remains unverified |
| Ally loyalty (experimental) | `army::preventAllyBetrayal=true` blocks ordinary campaign betrayal encounters and combat defection; hostile follower Cheat Death uses the native loyal encounter. Explicit shunning and preset/story characters retain native handling. [Scope and tests](ALLY-LOYALTY.md). |
| Nemesis mission diagnostic | Optional lifecycle observation and transition-only generation gate/activity summaries; background-written file readable during play; cancellation cause still under investigation |
| Automatic Nemesis missions (experimental) | Ordinary target five, budget two; user-confirmed generation; maintenance-driven attempts every 15s, native empty cooldown-table repair; v10.75 adds scoped absent-position cleanup protection, awaiting travel test |
| Cheating Death (experimental) | Native chance by default (`-1`); two-minute request delay and repeat scars remain enabled; ordinary/transformation retry and optional F10 recovery. Console chance overrides remain available. |
| Plague-Bringer hood | Protect an equipped native Blight hood from the poison scar's higher-priority empty helmet; user-confirmed working |
| Stormbringer additions | Future native transformations gain cursed skin and Raise Dead/self-resurrection; preserve title and arm; gameplay test pending |
| Higher-level recruitment | Talion can recruit otherwise eligible higher-level Orc/Olog captains; configurable displayed follower cap, default 85, bounded by native character maximum. See [recruitment](RECRUITMENT.md). |
| Captain trait growth (experimental) | Native rolls through level 85; restores entirely missing progression metadata for eligible existing garrison followers on their next level change. See [trait growth](TRAIT-GROWTH.md). |
| Debug captain console (experimental) | Full captain intel, native ambush/return queues, role/scar/personality/tribe listings, runtime CD chance, optional spawn personality and `tribe=<name>`, protected native dead-seat reuse and forced returns. All 110 shipped Forge roles are offered through native compatibility/weighting at a configurable 5% total offer chance. [Console details](DEBUG-CONSOLE.md). |
| Defender repair | Automatic imported-roster normalization, trait/effect cleanup, outgoing-damage suppression, optional Awe/mortal vulnerabilities |
| Support export | Automatic imported-roster JSONL snapshots and additional F8 captures |

The scoped cooldown bypass has been observed allowing native rejections in live
group commands. It does not eliminate every delay: later captures showed nearby
followers tracking the target while native attackability remained false. Its
cause is unresolved. Grunts engaged elsewhere can still delay obeying an order.
**Too many active wights or revenants may break their AI.** No safe population cap
is known.

## Controls and defaults

| Input | Action |
| --- | --- |
| Hold Left Shift+X; release X | Aim and issue the group attack |
| Z | Rally allies, without Shift |
| Hold Y + normal Raise Dead input | Replace resurrection with Wraith Burn; keep Y held through the cast; modified mask casts omit summons/cleanup |
| F10, game focused in free-roam | Consume an optional personal Cheating Death recovery file; otherwise no recovery |
| F8, game focused | Uruk snapshot; in menus, hold while opening a profile card if needed |
| Open conquest overview/cards | Automatic imported-roster repair; no repair hotkey |

Attack sources must be within 30m of the player and 40m of the target. Rally
selects within 30m and stops tracking at 4m arrival or after 20 seconds.

Current defaults: bypassCommandTargetCooldown=true and forceCloseCommandAttack=true.
Routine grunt/skill logs are off. v10.61 removes the superseded command
activation/perception/planner observers, unused LOS trial and green Wraith Burn
overlay. Shared helpers used by working commands/blue FX remain. The optional
release/enrage fallback remains behind SOW_ENABLE_COMMAND_RAGE_RECOVERY; its
delay/runtime settings appear in sow_settings.hpp only when compiled in.

Forced Awe, defender diagnostics and support exports remain configured;
enableDefenderRepair=false for the current local trial. Re-enable it for
imported-defender repair. Console initialization no longer overrides mouse
selection/QuickEdit; normal console-host selection preferences apply.
V10.80 routes plugin console output and input echo through a bounded background
writer. Text selection can pause the display without blocking gameplay; prolonged
backlogs drop console messages. Existing file logs remain separate.

The v10.21 experimental `prioritizeCommandTarget=true` gives the current owned
enemy first consideration in native actor selection, addressing observed target
suspension. It preserves global budgets and restores its temporary candidate
list after each native policy call. Another actor can lose selection priority.
This remains enabled because it can preserve target selection; it is not a general
circling fix. Crowded captures distinguish native target suspension from a
separate pending-reactivation stall.
See [the trial notes](COMMAND-TARGET-PRIORITY-TRIAL.md) for scope and live testing.

Current configuration has debugPlayerInvincibility=false and
enableElvenLightBrand=false, as requested. The optional damage protection only
suppresses finite positive calculated player damage; it does not prevent every
scripted death or environmental failure. Other options are grouped in sow_settings.hpp.

Army orders default to enableArmyLeaderCommands=true, missionAmbusherLimit=6
and armyOrderDiagnostics=true for the v2 test. The limit counts additional
followers in AmbushGroup, BackupGroup and Backup2Group, excluding
the main attacker; 2..20 is supported and -1 retains the native list. See
[the prototype guide](ARMY-ORDERS.md) before testing expanded missions.

Cheating Death tuning is enabled in sow_settings.hpp with experimental settings
of 2 minutes / 100%. `-1` retains the native delay/chance; repeat-scar tuning and diagnostics
have separate switches. This affects eligible main-campaign members, excluding
imported online and DLC factions. The delay applies when the native engine creates a request, not directly at
death; one captain's live request expiry and resurrection have now been observed.
Four targeted recovery returns were confirmed in game, and a fresh deferred
duplicate request was observed being queued. It is not a
guaranteed appearance time. See [the guide](CHEATING-DEATH.md). Defender repair
remains on hold, with its current configuration unchanged.

## Documentation

| Document | Contents |
| --- | --- |
| [Discoveries](DISCOVERIES.md) | Build identity, entity/member layouts, records and damage |
| [Necromancy](NECROMANCY.md) | Summons, resurrection, ring/gear effects and weapons |
| [Commands](GRUNT-COMMANDS.md) | Aggression, targeting, close eligibility, rally and native paths |
| [Circling research](COMMAND-CIRCLING-RESEARCH.md) | Shared target cooldown and separate native planner gates |
| [Cleanup](CLEANUP-v10.61.md) | Retired experiments/observers, retained dependencies and console selection |
| [Engine AI limits](ENGINE-AI-LIMITS.md) | Shared 256-slot subsystem, selection quotas, rotating task grants and population limits |
| [Shadow of Mordor remnants](SHADOW-OF-MORDOR-LEFTOVERS.md) | Retained Wraith Burn chain, area branding, Ghûl domination and repurposed legacy names |
| [Elven Light branding](ELVEN-LIGHT-BRAND.md) | Complete; non-elemental/freezing scope, native SetBrand integration and guards |
| [Empress chain traps](EMPRESS-CHAIN-TRAPS.md) | Unused Wraith Stun trap restoration, configuration and test |
| [Mask buffs](MASK-BUFFS.md) | Empress free chains, General curse explosions, native paths and first test |
| [Army orders](ARMY-ORDERS.md) | Owned leader command eligibility, configurable ambush slots and first gameplay test |
| [Nemesis mission diagnostic](NEMESIS-MISSION-AUDIT.md) | v10.67 observation build and fast-travel capture instructions |
| [Nemesis mission lifecycle](NEMESIS-MISSION-LIFECYCLE.md) | Captured travel removal; v10.75 absent-position protection, native expiry/conflict and Cheating Death evidence |
| [Automatic Nemesis missions](NEMESIS-MISSION-GENERATION.md) | v10.74 maintenance retries, native cooldown initialization, optional slots and reservation guards |
| [Plague-Bringer hood](PLAGUE-HOOD.md) | Poison empty-helmet conflict, scoped cosmetic fix and test |
| [Stormbringer additions](STORMBRINGER-NECROMANCY.md) | Cursed skin and full necromancy after the native transformation |
| [Forced return rewards](FORCED-RETURN-REWARDS.md) | Special-title reward mappings, native spawn timing, compatibility and test instructions |
| [Cheating Death](CHEATING-DEATH.md) | Native odds, interaction scores, return timer, repeat-scar policy, configuration and first gameplay test |
| [Wraith Burn](WRAITH-BURN.md) | Completed through v10.57; Y binding; diagnostics off by default in v10.58 |
| [Wraith Burn Curse protection](WRAITH-BURN-CURSE.md) | Native transition/removal evidence, scoped reaction deferral and gameplay test |
| [Wraith Burn Ologs](WRAITH-BURN-OLOGS.md) | Standing-flag ignition, native Olog FX mapping and test |
| [Wraith Burn Ground Finishers](WRAITH-BURN-FINISHERS.md) | Scoped category clear protection, Fury/ground-drain routes and tests |
| [Wraith Burn lifetime](WRAITH-BURN-LIFETIME.md) | Secondary state suppression, native duration and removal caller diagnostics |
| [Wraith Burn and Rage](WRAITH-BURN-RAGE.md) | Native replacement chain, scoped retention, tests and limits |
| [Wraith Burn static analysis](WRAITH-BURN-STATIC-ANALYSIS.md) | Native interrupt gating explains the Shadow Strike timing failure; proposed state-only exception |
| [Wraith Burn crash follow-up](WRAITH-BURN-CRASH-FIX.md) | Matching inventory-event dumps, native register assumptions and revised blue FX route |
| [Wraith Burn vulnerability](WRAITH-BURN-VULNERABILITY.md) | Experimental native fire/poison, private resistance evaluation, limits and live test |
| [Wraith Burn damage research](WRAITH-BURN-DAMAGE-SEPARATION.md) | Native DoT identity, fire immunity, poison coupling and comparison of bypass scopes |
| [Multi-equip](MULTI-SKILLS.md) | Purchased siblings and elemental conflicts |
| [Defender repair](DEFENDER-REPAIR.md) | Scope, detection, cleanup, Awe and mortal conversions |
| [Structural policy](DEFENDER-STRUCTURE.md) | Exact AI/class/tribe compatibility and appearance effects |
| [Ability policy](DEFENDER-ABILITY-POLICY.md) | Class/title exceptions and conservative necromancy evidence |
| [Reload provenance](DEFENDER-RELOAD.md) | Local journal, identity matching and persistence limits |
| [Support export](URUK-EXPORT.md) | Automatic/F8 files, inventory fields, bounds and Vendetta status |
| [External audit](URUK-AUDIT.md) | Separate read-only Python utility |
| [Validation](VALIDATION.md) | Evidence and unresolved limitations |

## Build and lifecycle

See [Debug console commands](DEBUG-CONSOLE.md) for v10.76 input, examples and
restrictions. Enter commands in the Windows console, then resume the game.

Use MSVC x64, C++20 and the project's PolyHook2 dependencies. Include hooks.cpp
and the companion sow_*.hpp headers together. Generated command gateways require
no assembler in the plugin project. Offsets target the [inspected build](DISCOVERIES.md),
not every release.

Initialize outside the loader lock. Installation/removal require quiescent game
threads. Check removal results; do not unload while detours execute or removal
failed. Arbitrary hot reload is unsupported. Optional failures report their status
and can retain the working features.

Source packages contain no game executable or extracted full database.
Diagnostic research notes can include example process addresses; these are not
stable offsets. These docs assign no license to code or dependencies.

[DLC bonus catalogue](DLC-BONUS-CATALOG.md) lists researched Galadriel/Baranor
gear effects, reused main-game mechanics and uncertain/dormant records.

[Empress damage](EMPRESS-CHAIN-CARRY.md): one timed native Raider damage stat,
with the original Empress chain formula suppressed. Configurable percentage per
confirmed chain kill, five seconds per kill, thirty-second cap. Console tuning,
status and diagnostics replace the removed damage overlay. The green outline and
damage including chained attacks are user-confirmed; the independent CurseSword
red sword, black/red smoke and player-scoped native Might coexistence are user-confirmed.

Established mask buffs are complete. General mask diagnostic settings remain false,
including the temporary first-bonus sword audit. Routine mask installation,
equip, reward and FX trace messages are quiet. Explicit console-command replies
and installation/failure warnings remain available. V10.130 updates Fell Rider's
weights/radius/stacking and adds mask sword brightness scaling; those extensions
need gameplay testing.

For the current Fell Rider test, `fellRiderDamageDiagnostics=true` enables
dedicated `[FellRiderDamage]` aura and before/after damage lines. Other mask
diagnostics stay disabled. Set that flag false after testing; see
[Fell Rider diagnostics](FELL-RIDER.md#damage-diagnostics).

V10.131 removes retained trail handles after a native render-queue crash. Blade
brightness still scales; trail brightness is sampled at draw creation. This
fixes an unsafe ownership path, while the dump cannot prove the precise crash
cause. See [the crash note](MASK-SWORD-CRASH.md).

Empress chain streaks accumulate across new execution/Shadow Strike/stealth
chains while the bonus timer is active. New qualifying chains add to the
existing count; standalone openers do not refresh it. The default duration is
five seconds per accumulated kill, capped at thirty seconds. Expiry clears
the accumulated streak.

The [debug console](DEBUG-CONSOLE.md) uses a modular command array. Command names,
option keywords, record-name lookups and catalogue filters ignore ASCII case.
Bare tuning commands show usage and current values; `help <command>` inspects
one command without executing it. Existing game-thread queuing is retained.
