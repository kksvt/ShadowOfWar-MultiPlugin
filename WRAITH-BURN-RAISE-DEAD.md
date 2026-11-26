# Wraith Burn through Raise Dead - v10.49

v10.49 additionally provides [native poison and temporary elemental vulnerability](WRAITH-BURN-VULNERABILITY.md), enabled by default and awaiting live validation. Range settings remain.

Current behavior (mask policy confirmed in v10.47): F7 + Raise Dead performs Wraith Burn without spawning
mask wights or invoking the mask cleanup AOE. The existing summon request hook
has an optional exact-request suppression callback. Wraith Burn registers it
only while installed; it checks F7, the player, matching mask action/root level,
exact wight records and availability of the burn records. Missing prerequisites
retain native requests. Native summon actions still execute; only matching
spawn requests are omitted. Normal no-F7 mask casts and doubling are unchanged.

The mask cleanup record is now an exact Wraith Burn creation match under F7.
Replacing it before the bridge sees it creates one burn directly, without old
wight cleanup or bridge-added resurrection. Both cleanupOldGhosts settings,
Fear variants and Might levels are covered; this no longer requires populated
resurrection bindings. No global summon limit/count or shared record is changed.
Request preflight cannot guarantee a subsequent native AOE allocation succeeds.
Keep F7 held through the cast, as required by the existing modifier behavior.

The v10.46 state-only fix remains active and was user-confirmed in captured
High/Low casts during Standing_B/F. Current install versions: gameplay v7 and
mask-audit v6. v10.48 adds separate one/two-bar radius settings in metres. See
[current behavior and test](WRAITH-BURN.md). Older capture sections below retain
historical observations and previous mask-summon policy.



This is a source-only routing trial. Build x64 and restart. Native animation
and event timing are retained. The user confirmed lasting blue body flames
without the mask. With the mask, summons work and resurrection is replaced,
but burning fails intermittently. The v10.41 comparison now establishes that
unmasked casts can also fail after accepting targets. v10.42 extends the passive
audit to downstream hit gates; it does not claim to fix the intermittency. Existing blue GPU/model palette code is
unchanged from the user-confirmed Elven Light implementation.

## Behavior

| Input / equipment | Selected area effect | Other behavior |
| --- | --- | --- |
| Raise Dead without F7 | Original resurrection | Existing ring/skill boosts remain |
| F7 + Raise Dead, no mask | Wraith Burn instead of selected resurrection AOE | Native Raise Dead animation, timing and Might cost |
| Mask without F7 | Existing bridge-added resurrection | Native doubled wight summons and cleanup setting remain |
| Mask + F7 | Burn effect created instead of bridge-added resurrection; hit/application failure unresolved | Wight spawning remains functional |
| Elven Light, with or without F7 | Original Elven Light | No Wraith Burn substitution |

Hold F7 through the cast, not only at initial input. There is no startup hook
or modifier latch. One native resurrection request creates one substituted
effect; the mask bridge does not create a second burn for its cleanup request.

The mask route requires the existing restoreRaiseDead setting and a validated
normal/ghost record binding. If restoration is disabled or the binding cannot
resolve, native mask behavior is retained and no added burn is requested.
cleanupOldGhosts controls the same mask recast cleanup as before. It does not
disable unrelated despawn rules. Summon count code and its hooks are unchanged.

Burn targets must still satisfy the retained stunned/knocked-down requirements.
Native damage, immunities, fire duration and hit-once logic remain active. The
existing Wraith Burn radii are 650/900 units, or 6.5/9 m. Ring resurrection
count/radius bonuses do not enlarge this replacement effect.

## Verified shipped records and routing

The local game.gamedb has these exact level-1/2 Raise Dead suffixes:
base, _Fear, _Bigger, _Bigger_Fear, _Ghosts and _Ghosts_Fear. The separate Lvl3
record is not intercepted. No prefix-only matching accepts unknown variants.

Normal variants use one of four PC_NecroAOEs_Lvl1/2[_Bigger] pickers. Their
entries select MoreUruk, RaiseOlogs or RaiseMonsters AOEs with matching level
and size and optional _Fear, or the shared PC_NecroAoE_Named[_Fear] records.
The direct core fallback is PC_NecroAoE_Lvl1. The new matcher accepts only these
exact verified outputs. This covers purchased resurrection upgrades and the
existing multi-equip feature without assuming every cast uses the base AOE.

Mask variants have summon actions separate from their direct
PC_Kill_OldSummonedGhosts AOE. The outer Wraith Burn callback leaves that cleanup
request unchanged. The bridge then substitutes only its additional
PC_NecroAoE_Lvl1 request using a new extraCreationOverride continuation.

The extra continuation receives the unhooked factory. It does not call the
outer bridge again or repeat cleanup. When cleanup is enabled, the bridge
retains the original cleanup result; when disabled, it returns the created
replacement result, as it previously returned the added resurrection result.
Failed cleanup retains the existing behavior of not adding an extra effect.
Missing burn records leave the original resurrection request in place.

The bridge now recognizes the exact Ghosts_Fear roots as ghost variants too.
Its per-level current-root, owner, core and AOE validation remains in place.
No new native detours, early factory calls, shared record writes or animation
changes are introduced. The retired cast-start header remains inert.

## Accepted-target evidence and downstream audit

The earlier v10.41 capture contains five casts, each with one Orc accepted on T1 in
KnockDown state. Only cast 3 records fireOnlyStates=1 and blue palette bindings.

| Cast | Active variant | Accepted actor type | Tracked fire applications |
| --- | --- | --- | --- |
| 1 | Lvl2_Ghosts | Infantry | 0 |
| 2 | Lvl2_Bigger_Fear | Defender | 0 |
| 3 | Lvl1_Bigger_Fear | Same defender address as cast 2 | 1 |
| 4 | Lvl2_Bigger_Fear | Infantry | 0 |
| 5 | Lvl1_Bigger_Fear | Berserker | 0 |

Thus neither successful routing nor passing the native state/range collector
ensures fire. This capture does not establish an exact 50% rate, a fixed
Might-level rule, or a mask-only failure. The user's broader testing reports
successes at both Might levels. Later ticks accept no additional Orcs here.

Shipped Wraith_OnFire_OnGround_100Pct_long has base applied-state chance 1.0.
It is linked from the GroundKill_AoE category. This is not proof that every
accepted hit must reach state application, nor proof of an upstream random roll.

Static native paths after collection:

- 1402E6534 calls 1402E6BFC(position, sourceStats, targetStats, tick, char, char).
  Its true result can report hit dispatch even if subsequent processing returns
  without damage/state application. Do not interpret it as confirmed ignition.
- 1402E6BFC calls 1402EE394 for an actor target. The latter checks
  1402EF180(targetCurrentAttack, incomingAttack, actionPair) at 1402EE5D8.
  Its false branch has the native diagnostic "Target can not be damaged during
  attack" and returns before building the normal hit context.
- The next gate checks targetStats+445 through 141154478. The audit records a
  read-only snapshot of this byte, not a forced value or an observed gate result.
- 1402EF328(incomingAttack, characterType) is checked at 1402EE63F. A false
  result logs that the attack cannot hit that character type and returns early.
- When the native hit-once registry is active, 1402E5718 registers accepted
  targets before this downstream processing. Rejected later hits may therefore
  not get another attempt on subsequent ticks. This is a possible explanation,
  not a runtime-confirmed cause in the supplied capture.

v10.42 observes all six dispatch argument slots and the unchanged native boolean
result. During only a matching tracked dispatch, it observes the combat and
character-type gates at exact return sites 1402EE5DD / 1402EE644, requiring an
exact GroundKillAoE_Tick_HC_Low/Medium/High incoming root. Nested unrelated hits
clear this scope. No native return value or protection is bypassed.

`hit-audit` adds dispatches/reportedTrue, combatChecks/combatDenied and
typeChecks/typeDenied. T1 samples report target stats/current attack, actual
incoming attack, character type and the raw +445 snapshot/readability. Zero
gate observations do not identify which earlier gate stopped processing.
The v10.42 audit used five signature-checked native diagnostic detours; gameplay,
bridge routing, summons, cleanup and blue rendering are unchanged from v10.41.

Capture one successful cast and one failed cast with the normal Shadow Strike
setup. Either mask state and Might level is useful. Include `hit-audit` as well
as the cast, tick, `mask-audit` and palette lines, and note the visible outcome.

## v10.43: both hit gates passed; fire eligibility audit

The next capture (3048b1fa, two consecutive casts on the same defender actor
21E007B08/stats 21E61DC30) establishes:

| Cast | Incoming root | Combat/type checks | Target active attack | Fire applications |
| --- | --- | --- | --- | --- |
| Two bars, Bigger_Fear | GroundKillAoE_Tick_HC_High | Both observed and allowed | AI_Bip_PC_Sync_WraithDash_KD_Standing_B | 0 |
| One bar, Bigger_Fear | GroundKillAoE_Tick_HC_Low | Both observed and allowed | AI_Bip_KDLoop | 1 |

Both snapshots had flag445=1. Both accepted the same KnockDown defender on T1.
Therefore the earlier suspected combat/type rejection does not explain this
failure. The active attack difference suggests a knockdown-transition timing
lead, but one pair cannot separate timing from the High/Low incoming roots.
Do not conclude that two-bar casts always fail or bypass combat protections.

Further static tracing identifies the normal applied-state path:

- 1402DDC10 iterates attack categories and applied states. Its hit context +88
  can skip processing; a category predicate at 1402DDFAC also precedes the new
  chance observation. These earlier conditions are not individually audited.
- 1402DE498(context, unused, appliedState), return site 1402DDCBD, evaluates
  prerequisites, immunity/modifier logic and final chance. A false result is
  not proof that an RNG roll failed. Context +18/+20 are source/target stats,
  +48 the incoming root and +60 the cached target combat state; assignments
  were verified in 1402E3E50.
- If eligible, 140105704 expands the applied state into flags and calls
  140106AD8(manager, flag), return site 140105772. This checks compatibility
  with the manager's current state via 140724070/140106B80. The actual native
  result is forwarded unchanged, including denial.

v10.43 adds two signature-checked detours to observe these existing calls.
`fire-audit` reports chanceChecks/chanceDenied and flagChecks/flagDenied, plus
last observed cachedState/flagState names. Attribution requires a tracked hit,
exact caller and Wraith fire record; chance attribution additionally requires
matching source/target stats and a GroundKill incoming root. Flag attribution
requires the existing fire-application manager scope. Counts cover the tick;
state names are last samples, not a per-target history or atomic snapshot.
Zero observations mean the corresponding call was not observed, not a denial.

Gameplay remains byte-identical to v10.42 outside this diagnostic header:
no forced chance, compatibility bypass, repeat damage, retry or state edit.
Expect `mask-audit v5 installed`. Repeat the usual Shadow Strike setup and
include `fire-audit` with the existing cast/hit/mask/palette lines. A useful
additional comparison is an immediate cast versus waiting for the victim to
finish the falling reaction and settle on the ground, at the same Might level.
Do not wait long enough for the victim to get up.

## v10.44: fire application skipped before chance/compatibility

The f01b631d capture again uses the same Orc_Berserker_FacA twice. The failed
High cast accepts KnockDown, passes combat/type gates and has flag445=1, but
reports chanceChecks=0 and flagChecks=0. The immediate Low retry reports
chanceChecks=1/chanceDenied=0, flagChecks=1/flagDenied=0 and fireOnlyStates=1.
The active attacks are respectively the Shadow Strike standing-B reaction
and AI_Bip_KDLoop. This is evidence of an earlier skip, not a chance denial or
fire-flag incompatibility. Root High/Low still differs between the two casts.

Static tracing found the entry helper 1402E3AAC(targetStats, hitContext).
Its actual branches are:

1. Call 1402E24D0(manager+18 owner stats). A true low byte skips state-list
   dispatch. This predicate reads a field of the owner's current attack core;
   its property name/meaning has not been established here.
2. Skip if manager+69 is nonzero and manager+58 is nonzero. These are raw
   manager conditions, not a reason to clear the manager or interrupt animation.
3. Require incoming attack's reaction property getter 1402E3B08 to allow
   processing, then call 1402DDC10. This incoming getter is not separately hooked.
4. The list routine skips when context+88 is nonzero; otherwise categories and
   applied-state predicates lead to the already observed chance/flag stages.

v10.44 adds passive detours for the entry helper, its existing 1402E24D0 query
and the list routine. `pre-fire-audit` reports entry, reactionChecks,
reactionBlocked, raw manager69/readability and state, listCalls/listSuppressed,
and raw context88/readability. reactionBlocked means the observed predicate
had a true low byte at return site 1402E3AC9, not a diagnosed gameplay immunity.
The entire native integer result is forwarded; no extra query is made.
The list's four argument slots are forwarded unchanged. All new hooks are
signature-checked and conditional on diagnostics, bringing the audit to ten.
Attribution checks the tracked source/target/incoming root and isolates nested
unrelated entry/query calls. Zero checks do not themselves prove a rejection.

This remains a diagnostic build, with gameplay identical to v10.43. Expect
`mask-audit v4 installed`; include the new `pre-fire-audit` alongside the
existing hit/fire/mask/palette lines for one immediate failed cast and retry.
A same-Might-level immediate-versus-settled comparison remains useful too.
No new visual or input action is required to collect the new counters.

## v10.45: visible body flames contradict scoped counters

The d6147660 capture contains three casts whose scoped fire, chance and pre-fire
counters are all zero (Standing_F reactions; both Might levels). The user
explicitly reports lasting flames. Those zeros must NOT be treated as proof of
failed ignition. Prior deductions that equated zero fireOnlyStates with no
body flames were too strong. The failed-cast history still includes the user's
own visible failure reports, but counters alone do not establish that outcome.

Code inspection establishes a narrower interpretation: fireOnlyStates counts
successful legacy-to-normal flag substitutions inside the tracked tick TLS
scope. The chance/pre-fire observations likewise require a matching live hit
scope. Blue palette tracking starts from this scoped application and is not an
independent gameplay-fire detector. No deferred path has yet been proven by
this capture; asynchronous application, other native routes and pre-existing
fire remain possibilities to distinguish.

v10.45 adds passive diagnostic callbacks to the existing native applied-state
and flag detours, not additional native detours. Unlike substitution and visual
ownership, these callbacks may observe fire while tick/hit TLS is absent.
A tracked hit registers up to 32 target identities for eight seconds. Every
callback checks actor/stats/manager reciprocal identity, actor handle and expiry.
An unrelated application never acquires substitution or palette ownership from
this diagnostic watch. A subsequent tracked hit refreshes that target's watch.

`lifetime-audit` logs:

- watch: pre-hit native flag snapshot, target actor/stats, tick, whether retained;
- hit-return: a post-dispatch flag snapshot;
- state enter/exit: fire-named applied record, source, sourceMatches, attack,
  inTick/inHit and native flag snapshot;
- flag: incoming and forwarded fire-named flags after the native insertion call,
  inTick/inHit and native flag snapshot.

fireBits is a mask: 1=OnFire, 2=OnFire_KnockedDown,
4=Wraith_OnFire_KnockedDown. readable=0 means unknown, not absent. Even a readable
zero only excludes those three names in that snapshot. Fire-named event logging
matches Fire/Burn/Flame; it does not cover every possible engine fire path.
Callbacks are observational only and retain every native call/argument/return.
Watch matches are temporal correlation, not proof of causation; other fire
sources can affect the same victim. Entry/exit flag snapshots do not confirm
flame colour or rendering. No timer thread or gameplay retry is added.

Expect `mask-audit v5 installed`. Reproduce the visible successful cast and send
the lifetime-audit lines, leaving the game running for roughly eight seconds
after the cast so delayed native events can run. No extra test key is needed.
Do not apply a state/protection bypass based on the old zero counts.

## Deeper static analysis, 2026-11-22

The earlier pre-fire skip now has a concrete shipped-data/control-flow
explanation: native applied-state dispatch is conditional on interruptibility
or the incoming `AllowAppliedStateChangeIfCannotInterrupt` property. Shadow
Strike KD reactions are non-interruptible with no exceptions, while KDLoop
allows interruption. The retained GroundKill incoming roots leave the property
false at all Might levels. See the
[full static report](WRAITH-BURN-STATIC-ANALYSIS.md) for verified field hashes,
registration/getter addresses, assembly, registry timing, evidence limits and
a proposed native state-only route. No gameplay fix has been implemented yet.

## Existing target-filter audit

With wraithBurnDiagnostics=true, hooks.cpp installs sow_wraith_burn_audit.hpp.
With diagnostics false, the audit is not installed. Failure to install the
observer leaves normal gameplay active. No gameplay hook return value, target
state, damage, eligibility, summon count or cleanup setting is changed.

The audit wraps native candidate collector 1402E5718 and the state-list
membership query 140275B94. Only candidates whose context+28 matches the
currently tracked Wraith Burn tick contribute. It observes the existing
context+10C acceptance counter before and after native processing.

Included-state rejection is recorded only from native query return address
1402E5AF2 when the included list query returns false. Excluded-state rejection
uses 1402E5B3B when its query returns true. The original membership call/result
is preserved, and no extra query is made. Nested unrelated candidates clear
membership attribution. A bounded eight-frame stack handles nested tick scopes.

The per-tick `mask-audit` summary distinguishes:

- examined=0: the wrapped collector saw no matching candidates in that tick;
  this is not proof of a particular distance or allegiance failure.
- stateRejected: native included/excluded combat-state membership rejected
  those candidates. These are observed gate results, not guesses from names.
- otherRejected: candidates reached the collector but were not accepted and
  no observed state-list rejection explained it. Earlier/later gates may apply.
- accepted>0 with no fire: continue into subsequent attack/state processing.
- unreadable: the acceptance counter could not be compared reliably.

Only T1 prints detailed samples: the last accepted, state-rejected and other-
rejected object, its type/state/list names and position fields. These samples
do not describe every candidate. Actor stats are decoded only with reciprocal
object+26A8/stats+28 identity; unrecognized object kinds remain undecoded.
For a state rejection the actual query's state argument is used when captured.
Input position and cached attack are also logged on T1. They are snapshots,
not an atomic game-state dump.

Rebuild and restart. Expect `mask-audit v5 installed` along with gameplay v4
and blue palette v1. Capture a successful and a failed non-lethal Shadow
Strike -> F7 + Raise Dead cast; either mask setting and Might level is useful.
Send the cast, tick, mask-audit and hit-audit lines, including T1 samples,
and whether lasting blue body flames appeared. Gameplay is unchanged.

## General regression test and evidence

1. Start without the mask. Keep a corpse nearby, stun living enemy grunts with
   non-lethal Shadow Strike, and have enough Might for a native Raise Dead cast.
2. Hold F7 through Raise Dead. Check its normal animation, a single burn effect
   on eligible living targets, blue body flames, normal Might expenditure and
   no resurrection from that cast.
3. Repeat with both Might levels. Without F7, confirm ordinary Raise Dead still
   resurrects. Elven Light should behave normally even with F7 held.
4. Equip the mask and repeat. Check wight counts (6/12 with doubling enabled),
   normal cleanup behavior on recast, and burn instead of added resurrection.
   If convenient, test cleanupOldGhosts=false in a separate rebuilt run.
5. Test with Isildur's Ring and purchased resurrection upgrades. Do not spawn
   excessive followers: large active groups can still break native AI.

Expect WraithBurn v4 installed with the Raise Dead instruction, plus blue
palette v1 installed. Successful substitutions log active=NecroAoE_Attack_...
and effect=GroundKillAoE_Lvl1/Lvl3, followed by retained tick/state counters.
Send those lines and the visible outcome. No cast-start/playback/target-audit
lines should appear. Logs remain in the usual Windows temp SoW-WraithBurn.log.

Eleven fixture executables pass, including mask-request suppression and the scoped state-only fixture. The routing fixture covers 88 route cases, exact
picker outputs, mask/Fear/both levels, both cleanup settings, no modifier,
disabled restoration, unresolved bindings, missing burn records, failed cleanup
and callback removal. Existing native state forwarding, blue ownership, ring,
group-command and rally fixtures pass. Complete hooks.cpp passes MSVC x64
C++20 /W4 /WX with and without optional command rage recovery. The additional
audit fixture verifies native argument/result preservation, actual gate-site
matching, acceptance/rejection counts, sampled identities, unrelated calls,
nested frames and bounded overflow. It now also tests six-slot hit dispatch,
unchanged boolean returns and post-filter combat/type-gate attribution. The
intermittent failure has a static interrupt/state-dispatch explanation in the
linked report; a targeted gameplay change remains unimplemented and untested.
