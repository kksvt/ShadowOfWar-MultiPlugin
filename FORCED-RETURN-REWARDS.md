# Forced Cheating Death transformation rewards — v10.90

Explicit special-title requests now queue the shipped transformation reward for
the return spawn. This replaces the late title setter for the 31 reviewed title
variants below. Ordinary scars and titles without a mapped return reward keep
their existing debug behavior.

The user confirmed the forced Flame of War return works after v10.90.
The other mapped families still need their own gameplay checks.

## Usage

Rebuild with the new `sow_forced_return_rewards.hpp` beside the other headers,
restart, then enter, for example:

```text
forceCheatDeath Role_FlameOfWar
```

Kill an eligible ordinary main-campaign captain and wait for the normal return
request. Look for `[ForcedReturn] queued` after marking, then `consumed` with
requested/actual role and personality when the native spawn consumes the reward.
A scheduling message alone does not prove the final weapon, appearance or voice.
Use a fresh death: this does not retrofit the already-returned Nazu.

`forceCheatDeath off` stops future overrides. Already queued native rewards remain.
A plain `forceCheatDeath Burns` does not imply Flame of War, nor does Poison imply
Plague-Bringer. Machine/Claw/Stormbringer scar bookmarks and HeadRemoved_Olog are
unambiguous and imply their mapped title unless an explicit title is supplied.

## Reviewed families

Identifiers below are exact, including native capitalization/spelling. Each row
uses its full reward plus its native delay reward where available. Defaults are
chosen by the command; they are not assertions that every original death cause
naturally produces that title.

| Requested title(s) | Native full reward | Default scar | Body policy |
| --- | --- | --- | --- |
| `Role_Forsaken`, `Role_NamelessOne` | `ResReward_TransformRole_Forsaken` | `Shamed` | Orc |
| `Role_Beast` | `ResReward_TransformRole_Beast` | `Burns` | Olog |
| `Role_Specter`, `Role_WraithTouched` | `ResReward_PinnicleScar_Specter` | `Curse` | Orc |
| `Role_Stitch` | `ResReward_TransformRole_Stitch` | `HeadRemoved_Olog` | Olog |
| `Role_Unkillable` | `ResReward_PinnicleScar_Unkillable` | `CutsHead` | Orc |
| `Role_PlagueBringer`, `Role_Poisoned`, `Role_Blight` | `ResReward_TransformRole_Blight` | `Poison` | Orc |
| `Role_Infested`, `Role_OfTheFlies` | `ResReward_TransformRole_Infested` | `Mauled` | Orc |
| `Role_BagHead`, `Role_Faceless` | `ResReward_PinnicleScar_BagHead` | `Sack_Head` | Orc |
| `Role_RazorJaw`, `Role_Jaws`, `Role_LockJaw` | `ResReward_PinnicleScar_RazorJaw` | `MetalJaw_Helmet` | Orc |
| `Role_Unashamed` | `Reward_TransformRole_UnashamedAmbush` | `Shamed` | Orc |
| `Role_Defaced` | `ResReward_PinnicleScar_Defaced` | `Facepeele` | Orc |
| `Role_BrokenShield` | `ResReward_ChangeRole_BrokenShield` | `CutsHead` | Orc |
| `Role_FlameOfWar` | `ResReward_TransformRole_FlameOfWar` | `Burns` | Orc |
| `Role_Hook` | `ResReward_ChangeRole_Hook` | `LeftArm_ClawProsthetic` | Orc |
| `Role_IronSkull` | `ResReward_PinnicleScar_IronSkull` | `ExposedBrain` | Orc |
| `Role_Machine` | `ResReward_TransformRole_Machine` | `ScarBookmark_Role_Machine` | Orc |
| `Role_Claw` | `ResReward_ChangeRole_Claw` | `ScarBookmark_Role_Claw` | Orc |
| `Role_Survivor` | `ResReward_ChangeRole_Survivor` | `CutsHead` | Orc or Olog |
| `Role_SlashFace`, `Role_Immortal` | `ResReward_PinnicleScar_Slashface` | `CutsHead` | Olog |
| `Role_Burned`, `Role_Inflamed` | `ResReward_PinnicleScar_Burned` | `Burns` | Orc |
| `Role_StormBringer` | `ResReward_ChangeRole_Stormbringer` | `ScarBookmark_Role_Stormbringer` | Orc |

Body checks also recognize OlogHai_Infantry. Native Olog scar lists explicitly
contain Burns and CutsHead; Slashface_CutsFace maps to Olog head-cut items.
The expanded Olog scar allowance is limited to Beast, Slash-Face/Immortal and
Survivor; Stitch keeps HeadRemoved_Olog. Native role/reward predicates still run, with the explicit duplicate-title exception below.

## Native timing and rewards

The original debug setter changed the title after revival. It omitted the full
reward's trait/element cleanup and could run after introduction preparation.
For Flame of War, the full native reward removes conflicting curse/poison markers
and pickers, adds its fire pickers and selects Orc_Brute2. Other families use
their own shipped marker, trait, scar, personality and role operations, rather
than sharing a guessed Flame of War template.

The native delay reward appends the full reward into member +0x1C8/+0x1D0.
The native consumer runs during actor setup, before final model/audio setup,
then consumes the stored scar. Existing pending rewards are retained. A different
already-queued special transformation is preserved and the new request refused;
an identical reward is not appended twice.

Some families have several title variants. A transient one-entry role list
selects the requested variant only inside the matching member's native spawn
reward consumption, retaining native predicates. This exact-choice plan is
session-only. The queued native reward can survive lost plugin tracking, but its
family's native picker then decides the variant. No stack-backed record is saved
into game data.

Unashamed has no delay record and its full reward normally requests a separate
living-captain transformation ambush. Its shipped full reward is appended through
the native vector operation. Only while consuming that pending return reward is
its extra TriggerAmbush omitted; its native RemoveAmbush cleanup runs before
spawn setup continues. Other ambush getters remain native. Keep this plugin
installed until that pending return has completed; disabling/unloading removes
this scoped suppression.

## Restrictions and evidence

Native eligibility is checked before scheduling: body, follower, marker, picker,
scar, available-role and other definition predicates can refuse a transformation.
Explicit requests omit regional exact-title duplication and the old title
replacement-priority threshold in a private query context; details follow below.
The included-scar test checks both current scar +0x370 and pending scar +0x348.
An accepted forced scar does not bypass every reward prerequisite. A mapped
failure logs rejection and does not fall back to a misleading late title setter.
Unmapped ordinary titles explicitly report their title-only debug behavior.

Identity, pending-return bit, trait-change lock, owned record names, delay/full
reward link, bounded vector and native entry signatures are checked. Up to 32
session plans are tracked. Existing death cause, counters, scar and native
request timing/ambush gates are retained. No reward is replayed every tick.

IDA addresses for the inspected build: reward eligibility 0x140105AEC;
ApplyReward 0x1403511F4; pending reward consumer 0x1407A6118, called at
0x1403FADEC; role selector 0x141B5AE88; TriggerAmbush getter 0x1403502B4;
native vector append 0x14115FF60; reward table RVA 0x2701C48.

Static inspection covers 21 native reward families / 31 title variants. MSVC
fixtures model queuing, consumption and guards for every variant; they do not
execute the game reward dispatcher. Full source passes C++20 /W4 /WX syntax
checks. Gameplay confirmation is still required for weapons, full appearance,
voice and save/reload. Earlier silent Flame of War audio is plausibly explained
by late preparation; a specific audio-bank failure was not proven.

First test: force Flame of War on an ordinary cursed Orc, execution-kill him,
then verify queued/consumed lines, fire weapon and voiced introduction. Follow
with a compatible Machine/Claw or Olog Stitch return and a rejected incompatible
request. Keep the full log if requested and actual roles differ.


## Regional title duplication — v10.89

The first live test rejected Tuhorn's Flame of War reward before scheduling.
Read-only process inspection found Nazu still indexed in the current regional
roster as Role_FlameOfWar after decapitation. Native context construction collects
those indexed members' roles, without a dead-state check in that collector.
The role picker rejects an exact match in that list before looking up the usage
penalty; repeat-scar tuning therefore cannot bypass this separate restriction.

Explicit mapped forced returns now omit only the requested title from a temporary
copy of the role picker's exclusion list. The scope covers full/delay eligibility,
requested-variant preflight and native return reward consumption. Member role,
AI, personality and exact filter must match; malformed/unrelated queries forward
unchanged. Other excluded titles, groups, body/personality/global predicates,
weights and configured use-history policy remain native. The game roster,
source context and saved use counters are not rewritten. This exception does not
allow duplicate titles in ordinary random generation.

The additional guarded hook is native selector 0x141BD8144. Its duplicate-role
loop is 0x141BD81E4..0x141BD81FD; collection is 0x141C1E124 -> 0x140FCE5A0 ->
0x140FD3BA0. The selected output/probability arguments are forwarded unchanged.
Fixtures reproduce a previously blocked duplicate, preserve the original list
and context, retain unrelated-role/native guards and verify scope restoration.
New gameplay confirmation remains necessary.

Full-reward and delay-reward rejection messages are now distinct. With Cheating
Death diagnostics enabled, all ForcedReturn lines also append to
`%TEMP%\SoW-CheatDeath.log`, including consumption. Startup is SoWDebug v9.
The failed v10.88 test never queued a transformation for Tuhorn; upgrading does
not retroactively transform him. Use a new eligible death after rebuilding.


## Explicit title replacement priority — v10.90

Ogg the Wise's v10.89 attempt got past the regional duplicate-title check and
reached the usage lookup, but still rejected the full reward. The next native
selector rule requires candidate RoleReplaceValue to be strictly greater than
the current role's value. Role_Wise and Role_FlameOfWar both have value 20;
20 -> 20 is rejected. Changing regions or removing Nazu's corpse does not remove
this independent restriction.

During an explicit mapped forced-return query, the matching context's old-title
threshold (+0x180) is now replaced with the minimum signed 32-bit value in the
same private copy used for duplicate filtering. The current role pointer remains
intact. No real role record, roster entry, use count or caller-owned context is
changed. Full/delay eligibility, exact variant preflight and reward consumption
share this scope; ordinary queries retain strict native title priority. Other
native class, personality, appearance, group, follower, marker and weight checks
continue to apply.

IDA: context constructor 0x141BD6A48 reads the old role's RoleReplaceValue through
0x141BDAC18 and stores it at +0x180. Selector 0x141BD8144 reads the candidate's
value at 0x141BD82A2, compares at 0x141BD82A7 and rejects <= at 0x141BD82AD,
before its class/personality checks. Read-only inspection of paused PID 29244
confirmed Ogg still has Role_Wise, Orc_Professional1 and Orc_Spearman.

The queued/rejected/consumed diagnostics now include queries, duplicateQueries
and priorityQueries. These count matching picker invocations and applications
of the private policies, not captains or unique titles. This distinguishes a
policy that was actually reached from a scope/filter/context mismatch. Startup
is SoWDebug v10. Existing return timing and session/reload limits are unchanged.

The regression fixture now models the native strict comparison. It reproduces
20 -> 20 rejection and higher-old-priority rejection outside the explicit scope,
then confirms queuing and consumption inside the scope, with unchanged source
context/roster and other native refusals retained. Combined duplication/priority
and scope-restoration cases pass. Full C++20 /W4 /WX syntax and existing console,
spawn, native-policy and recovery fixtures pass. Native gameplay reward, weapon
and intro behavior still need a new test after rebuilding; rejected old attempts
are not automatically repaired. No additional hook or user option was added.


The separate v10.91 [Plague hood fix](PLAGUE-HOOD.md) addresses native poison
scar equipment replacing an already-equipped Blight hood. It works outside
forced returns as well and does not change the title/reward selection policy.

The optional [Stormbringer additions](STORMBRINGER-NECROMANCY.md) run after its
native transformation reward and force cursed skin plus both necromancy
traits. This also covers natural Stormbringer transformations and is separate
from forced title selection and Cheating Death tuning.
