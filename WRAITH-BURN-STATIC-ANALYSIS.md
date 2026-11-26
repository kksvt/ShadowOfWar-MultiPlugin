# Wraith Burn: Shadow Strike reaction analysis

Static analysis completed 2026-11-22 against the connected IDA database and the
locally extracted shipped game.gamedb. Plugin code was not changed for this
analysis. Addresses below are image VAs with the usual base 140000000.

## Implementation update: v10.46

The proposed route below is now implemented as a narrowly scoped gameplay
trial in sow_wraith_burn.hpp. It requires the tracked source/tick, exact incoming
core, verified Shadow Strike KD reaction and live Orc/KnockDown identity.
Native dispatch ownership is shared with the optional audit by continuation;
diagnostics are not required. Ten fixtures and full compiler checks passed.
Runtime confirmation for the captured cases is recorded below. The report records the static
analysis that preceded implementation; its no-code-change statements refer to
that analysis task. See [current behavior](WRAITH-BURN.md).

## Runtime confirmation: 490c200f capture

The user reports success with v10.46. The capture records four casts:

| Cast | Incoming root / reaction | State-only overrides | Native fire applications |
| --- | --- | --- | --- |
| 1 | High / Standing_B | 1 | 1 |
| 2 | High / Standing_F | 1 | 1 |
| 3 | Low / Standing_B | 1 | 1 |
| 4 | Low / ordinary Stunned targets | 0 | 3 |

For each of the first three, the victim starts with fireBits=0, the scoped
property override is used, native chance and flag checks are observed and
allowed, Wraith_OnFire_OnGround_100Pct_long is applied from the expected player
source, OnFire_KnockedDown is forwarded, and the hit returns with fireBits=2.
Model/GPU blue palette requests are logged. The fourth cast applies fire to
three stunned victims through the normal path without a state-only override.
This supports the fix and the non-interruptible-reaction explanation for the
reproduced failure. Later environmental-fire observations occur after initial
ignition and do not account for the first player-sourced application.

This capture covers both Might levels and Standing_B/F on Orc_Infantry_FacA
using unmasked Bigger_Fear variants. It does not separately establish mask
regression behavior, OnGround_L/R behavior or prolonged stress stability.
No further gameplay change was made in response to this confirmation.

## Finding

The engine distinguishes accepting an AoE target, damaging it, interrupting its
current reaction and applying combat states. Passing the first two does not
guarantee the fourth. In the ordinary actor-hit path, state application is gated
by interrupt eligibility unless the incoming attack explicitly enables the
native property `AllowAppliedStateChangeIfCannotInterrupt`.

The retained GroundKillAoE incoming attacks do not enable that property. The
Shadow Strike knockdown reactions prohibit interruption by default, whereas
AI_Bip_KDLoop allows it. This is a concrete static explanation consistent with
the paired failed/successful captures; it is stronger than a generic suspicion
about animation timing, but the failing runtime interrupt result itself has
not been directly logged.

## The decisive branch

1402EE394 handles the actor hit after the AoE collector/dispatcher. Its verified
assembly contains:

```text
1402EE746 call 1402EFD44     ; native interrupt eligibility, including sync rules
1402EE750 mov  bl, al
1402EE752 call 1402EFA34     ; incoming core's AllowAppliedStateChangeIfCannotInterrupt
1402EE75A test bl, bl
1402EE75C jnz  1402EE774
1402EE75E test al, al
1402EE760 jnz  1402EE774
...                        ; alternate path if source resolves to same target
1402EE774 ...
1402EE77B call 1402E3AAC     ; entry into applied-state processing
1402EE780 ...               ; other hit processing continues
```

An explanatory reduction, not a recovered source name:

```cpp
if (nativeInterruptAllowed || incomingAllowsStatesWithoutInterrupt || selfHit)
    processAppliedStates(target, hitContext);
// Hit processing continues even when the above call is skipped.
```

The earlier 1402EF180 damage gate and 1402EF328 character-type gate are separate.
Both were measured as allowed on the failed and successful casts. The failed
cast's zero pre-fire `entry` count matches skipping 1402E3AAC at this branch.
The native dispatcher reporting true does not establish that this call ran.

## Property identity was verified, not inferred from a convenient name

1402EFA34 reads a Bool with default false from the incoming attack core.
Its slow-path descriptor getter 141A02254 returns schema+0A40. The schema uses
48-hex-byte field slots, with the field hash at slot+20, so this is field 36.
Its fast path uses the cached index at schema+0A60.

The schema builder 140877144 registers field 36 through 1416900B4, which names
it `AllowAppliedStateChangeIfCannotInterrupt`. The registration's index accessor
1411544A0 returns 24 hex (36 decimal). Independently, the engine's P919 name hash
of that name is 6750588E, exactly the field-36 hash in the shipped records.
All three incoming roots have the field explicitly false:

| Incoming attack | Shipped core | Field 36 |
| --- | --- | --- |
| GroundKillAoE_Tick_HC_Low | AttackData #2142 | false |
| GroundKillAoE_Tick_HC_Medium | AttackData #8710 | false |
| GroundKillAoE_Tick_HC_High | AttackData #11433 | false |

The field is used elsewhere in shipped content: 91 Combat/Attack records enable
it, including selected boss attacks and Shadow Strike mount-entry reactions.
It is an existing native mechanism, not a property invented by the plugin.

## Why the reaction matters even though the target says KnockDown

The AoE's included-state filter sees the combat state `KnockDown`. The interrupt
path instead consults the target's current attack/reaction record, which may
still be AI_Bip_PC_Sync_WraithDash_KD_Standing_F or _B. These are different
pieces of state; adding more entries to KnockedDownAndStun_All does not change
the reaction record's interrupt policy.

1402EFD44 calls 1402EFE3C for the attack-record interrupt decision. The latter
obtains the current attack, calls 140EAAFE0 to resolve its interrupt settings,
and evaluates its default, exception lists and optional buff condition.
140EAAFE0 uses CanInterruptPicker when present, otherwise 140EAB440 reads the
core's ordinary settings. The four shipped Shadow Strike KD reactions have no
picker, so this ordinary path applies to their shipped values.

Native names and shipped field hashes were verified by P919:

| Core field | Name | Hash |
| --- | --- | --- |
| 29 | CanInterruptPicker | D1EC9731 |
| 30 | CanInterruptWhenDead | F18C8A69 |
| 31 | CanInterrupt | 61652833 |
| 32 | CanInterruptExceptions | 0A922F2F |
| 33 | CannotInterruptExceptions | 3676D11C |
| 34 | CannotInterruptExceptionsTargetBuff | FCDD1468 |
| 36 | AllowAppliedStateChangeIfCannotInterrupt | 6750588E |
| 44 | IsBlock | 20CBDAF3 |

Relevant values:

| Current target reaction | CanInterrupt | CanInterruptPicker | Exception lists |
| --- | --- | --- | --- |
| AI_Bip_PC_Sync_WraithDash_KD_Standing_B | false | null | null |
| AI_Bip_PC_Sync_WraithDash_KD_Standing_F | false | null | null |
| AI_Bip_PC_Sync_WraithDash_KD_OnGround_L | false | null | null |
| AI_Bip_PC_Sync_WraithDash_KD_OnGround_R | false | null | null |
| AI_Bip_KDLoop | true | null | CanInterruptExceptions=AI_KD_IntExceptions |

AI_KD_IntExceptions lists PC_Stun_Fear_AOE and PC_Dash_Generic. The retained
GroundKill roots carry GroundKill_AoE, AI_Resurrected_Kill_Generic and
AI_Str_Fear_Wrth_Pwrs. The successful capture independently demonstrates that
the KDLoop route reaches applied-state processing for this incoming attack.

With the shipped false default and null exceptions, the Shadow Strike reaction
does not become interruptible simply because the AoE accepted KnockDown. The
outer 1402EFD44 also evaluates synchronized-action rules when appropriate; it
is not just a fire-immunity predicate. Forcing this function true would change
a broader native interrupt decision than the desired state-only exception.

## What happens after the decisive branch

1402E3AAC still has its own guards:

- 1402E24D0 reads the target owner's current attack core `IsBlock` through
  1402E24F8. The field is false on the four shipped Shadow Strike KD reactions
  and KDLoop. Its name was confirmed through builder stub 1416AE140.
- The manager+69/current-state guard can skip processing. Manager+69 is written
  from an argument during 140106D04 state transitions; it should not be given
  an invented semantic name or forcibly cleared.
- Incoming post-data `AllowStateChanges`, read by 1402E3B08, must be true.
  It is field 0, hash 018A2CE3, true for Low and High GroundKill post records.
- 1402DDC10 can skip on hitContext+88 and then applies category predicates,
  chance checks and native flag compatibility.

The proposed property route would retain these checks. It is not proof that
every conceivable non-interruptible target can safely receive a state change.

## Why the first cast can stay ineffective after the reaction finishes

1402E5718 checks the previously-hit registry at context+8, when attached, and
the current target list at context+10. A duplicate returns before acceptance.
On acceptance it calls 1402E68A0 to add the target to the shared registry and
current list, and increments context+10C. This precedes 1402E6534 dispatching
the accepted target through 1402E6BFC into 1402EE394.

Thus registration is not conditional on fire being applied. No rollback of
that earlier registration occurs around the later skipped state-dispatch call.
With a persistent hit-once registry attached, later ticks cannot simply retry
the same victim after it settles into KDLoop. The supplied T2+ zero-acceptance
pattern fits this mechanism; the exact registry instance was not dumped by
the diagnostic capture. It should not be removed globally: doing so can repeat
damage and other category effects, not merely retry ignition.

## Impact effect and lasting fire are separate

GroundKill_AoE contains both:

- AppliedState: Wraith_OnFire_OnGround_100Pct_long (field 9), with base chance
  1.0 and the Wraith_OnFire_KnockedDown flag;
- HitFX: Player_Wraith_AOE_Ground_Fire (field 17).

The skipped state helper is not an early return from all hit processing.
Damage, hit notification and presentation paths continue. The separate HitFX
entry and this control flow explain why an impact burst need not establish
that a persistent fire state was added. This analysis did not instrument every
particle submission to identify each visible pixel of that burst.

## Fit to runtime evidence and limits

The ea385559 paired capture watches the same Berserker actor 22FB54730 / stats
0587AE30. First cast: Standing_F, initial and hit-return fireBits=0/readable=1,
no attributed pre-state entry, no observed fire state/flag events. Second cast:
KDLoop, explicit Wraith_OnFire_OnGround_100Pct_long application from the expected
player source, incoming Low root, replacement to OnFire_KnockedDown, fireBits=2,
and blue palette bindings. Both pass the damage/type gates. The user's visible
failure/success report matches these measurements.

This establishes a real failing/successful pair and a shipped-data/control-flow
explanation. It does not directly measure the failing 1402EFD44 return or rule
out every additional runtime override. An earlier report of visible flames
despite scoped zero counters remains unresolved; counters alone must not be
used to relabel that observation as failure. The post-hit watch covers selected
names and two existing native entry points, not every rendering or state path.

The Low/High roots differ in other data, but not in the decisive incoming
property: all three are false. The explanation is therefore about the victim's
reaction at impact, not an intentional one-bar versus two-bar fire rule.

## Recommended next implementation

Use the native incoming `AllowAppliedStateChangeIfCannotInterrupt` route only
for the plugin's tracked player Wraith Burn hits. Initially restrict the trial
to the verified Shadow Strike KD reaction records and the existing accepted
KnockDown target path. Leave CanInterrupt, sync-action decisions, the initial
filter, ordinary damage protection, chance and flag compatibility unchanged.

A scoped property-getter override is preferable to changing a shared database
record for every use. It must identify the actual tracked source, incoming
root and target, isolate unrelated nested hits, and coexist with the audit's
existing detours. It must not depend on diagnostics being enabled. Do not stack
another detour on a function already owned by the optional audit without
explicitly consolidating ownership.

That would exercise the existing state-only branch without forcing native
interruptibility or repeating the entire hit. It remains a proposed change,
not a tested fix. No DLL, source gameplay logic or package was changed during
this static-analysis task.

Evidence extracts and the checked eight-record comparison are retained in
work/wraith-static-20261122 in the analysis workspace.
