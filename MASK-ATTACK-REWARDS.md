# Mask attack rewards — complete (v10.128)

The Mask of the Fell Rider requests friendly spiders on successful stealth hits
and friendly ghuls on successful execution hits. The Mask of an Empress now
requests native slow motion **after a Brutalize kill**. All added Empress Vanish
triggers have been removed, including ordinary stealth kills and executions.

```cpp
constexpr bool fellRiderAttackSummons = true;
constexpr bool empressBrutalizeSlowMo = true;
constexpr unsigned empressExecutionElfshot = 3;
```

Both Empress rewards also require `buffMaskOfTheEmpress=true`. The former
`empressAttackInvisibility` option is removed. Existing free chains, mask bonuses,
cast costs and bindings remain. Empress chain traps stay disabled.

Rebuild using all files in the current source ZIP, restart, then switch to another
cloak and back to the mask being tested. Routine startup output is disabled.
`maskBuffDiagnostics=true` optionally logs reward requests; the current setting
remains false. The mask buffs are user-confirmed and marked complete; explicit
console tuning/status replies and failure warnings remain available.

## Empress: execution Elf-shot recovery

`empressExecutionElfshot=3` restores three Elf-shot after a successful execution
hit against an enemy while Empress is equipped. The target need not die. Zero
disables this bonus; 0..1000 is accepted. This also requires
`buffMaskOfTheEmpress=true` and is independent of `empressBrutalizeSlowMo`.
Misses, allies, other masks, ordinary attacks and the later kill event do not
grant this recovery. This does not restore invisibility.

The native epic sword affix `1Sword_E_AmmoRecovExecution` uses
`Equip_1Sword_AmmoRecoveryExecute` → `ProcDef_AmmoRecover_Execute` →
`PlayerHitTarget_Executions` / `AmmoGain_Execution`. Its indexed amount is one,
two or three according to gear level; Empress uses a fixed configurable three.
The trigger uses the same two execution categories already verified in that
native objective.

The module resolves that proc's native resource category, then uses the shipped
`AmmoGain_MoreShadowStrikes` resource (type 2, additive +1, no formula). Passing
the configured count to `140E93AB0` requests the amount without changing the
sword variable, registering a duplicate proc or adding another formula hook.
The native ammo setter `140EE9D40` clamps to maximum capacity and updates the HUD.
It stacks with recovery from an equipped sword or another independent bonus.
No ammo is written directly; native resource notifications remain.

For the first test, spend several arrows, equip Empress, and perform an execution
on an enemy. Expect +3 up to the ammo cap. Repeat against a surviving captain if
available, then check that another mask does not grant the extra recovery. An
equipped recovery sword can obscure the mask-only amount because both contribute.

## Empress: Brutalize-kill slow motion

- Only a player-attributed enemy kill with standing, aerial or ledge Brutalize
  categories qualifies. The normal hit event does not activate it, even when
  the attack is a Brutalize. Ordinary stealth kills and executions are excluded.
- The reward applies `DLC4_SlowMo_OnBrutalStealth` through the native add-buff
  path. Its duration is a fixed raw ten seconds, with native mode/timing rules.
  It does not depend on a Baranor equipment duration variable being present.
- The buff forces the shipped `DLC4_SlowMo_OnBrutalStealth` weapon mode. That mode
  selects `DLC4_Baranor_SlowMo_OnBrutalStealth` and
  `SlowMo:PLBar_SlowMo_OnBrutalStealth`, preserving its native ramps and time scales.
- **The native slow-motion setup also has `PreventAIDetection=true`.** This is
  part of the DLC effect. It is not Vanish: no added Vanish material state or
  Vanish awareness-reset buff is applied. Talion compatibility, noticeable
  strength/duration and mode exit behavior still need gameplay testing.
- Repeated qualifying kills use the native buff-group refresh behavior. No
  additional custom cooldown is imposed. Ordinary other-mask invisibility and
  unrelated native effects are not removed or altered.

The original DLC proc `ProcDef_SlowMo_OnBrutalStealth` uses the hit objective
`PlayerHit_BrutalStealth`. This adaptation deliberately uses the kill event
instead: `PlayerKillWith_AnyBrutalize` is native event type 0 and specifies the
three Brutalize categories above. This prevents rewarding a non-lethal attack
or every intermediate stab in a Brutalize animation.

## Fell Rider: unchanged attack summons

Successful player hits against enemies qualify; the target does not need to die.
Stealth categories include standing, aerial, ledge, mounted and brutal attacks.
Execution categories request ghuls instead. Chained targets can reward separately.
Misses, countered stealth attacks, allies and other masks are excluded. A separate
kill event never adds a second Fell Rider summon for the same attack.

The native spider donor requests two spiders. The ghul donor requests two ordinary
ghuls and two spitters. These are shipped requests, subject to native spawn,
positioning, AI and removal rules. Summons use `BuddyFollower_Beast` alignment
and native follower setup; no manual allegiance or AI writes are made. Large AI
populations can still malfunction; no engine population limit is changed.

## Implementation and validation

The module observes completed native dispatch at `1402DB5DC`. Fell Rider uses
successful-hit event type 16; Empress uses player-kill type 0. Exact attack
categories are read through `1402774E0` / `1402774B4`; malformed iterators and
`PC_StealthKill_Countered` are rejected. Equipped mask identity and player
actor/variables/manager backlinks are revalidated.

`14036A35C(stats,buff,0,0)` owns native duration, group refresh, actions, mode
activation and cleanup. Records are lazily resolved from the verified buff
category; no shared GameDB records are edited. General's or Fell Rider's event
provider is shared when present; otherwise a signature-checked private gateway
is used. Teardown restores observers before providers. A thread-local guard
prevents reward-induced events from recursively granting another reward.

Fixtures cover all three Brutalize-kill categories, non-lethal hits, ordinary
stealth/execution kills, other masks, allies, malformed iterators and native buff
identity. Actual gateway tests verify both hit and kill dispatch, native return
preservation and the add-buff ABI. Existing Fell Rider/General/Empress regressions
and normal/optional rage full-hooks C++20 `/W4 /WX` checks pass.

For the first gameplay test, equip Empress and Brutalize one ordinary grunt.
Confirm the slowdown begins on the kill and ends normally. Then try a normal
stealth kill and execution: neither should grant slowdown or added invisibility.
Free chains and all Fell Rider behavior should remain intact.

See [DLC bonus catalogue](DLC-BONUS-CATALOG.md) for the researched alternatives.

V10.102 adds execution recovery fixtures for default/custom/disabled amounts,
misses and allied targets, missing resources, recursive dispatch and the real
native resource-grant ABI. Previous slowdown/summon/shared-hook tests and both
full-hooks compiler checks pass. Actual recovery still needs gameplay testing.

## Timed chain damage (v10.108)

[Empress damage](EMPRESS-CHAIN-CARRY.md) replaces the original chain formula with
one native Raider damage contribution. Confirmed chain kills determine strength
and duration; default duration is five seconds per kill, capped at thirty.
Console commands control the percentage and report status. Other attack rewards
remain unchanged.
