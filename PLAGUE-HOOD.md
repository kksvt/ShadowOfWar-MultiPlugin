# Poison scars and the Blight hood - v10.91

The inspected definitions and native item path confirm a cosmetic replacement
conflict. The first fix protects a Blight hood that the native game has already
equipped when it subsequently applies a poison scar. It covers natural and
explicitly forced returns, independently of the debug console/tuning switches.
It does not add a hood, reroll equipment or retrofit an old missing hood.

The user reported the v10.91 fix working.

## Verified native rules

Role_PlagueBringer, Role_Blight and Role_Poisoned all list Blight_Helmet and
Blight_Head among their role items. Blight_Helmet has replacement value 10,
uses IB_Blight_Helmet / AD_Blight_Helmet and occupies armor slot 0. Its model
picker has explicit nonempty hood models for buff, slim and stocky bodies.
The separate replacement head occupies slot 11.

The Orc Poison scar offers two items: orc_poison_head_01 and
orc_poison_head_02. Both have replacement value 15 and use IB_empty_head /
AD_empty_head, which also occupies armor slot 0. They also carry facial material
overrides and paired cosmetic items. Thus their empty helmet can replace the
role hood: 15 beats 10. The hood is lost through equipment replacement, not
merely hidden by a poison-colored texture.

The native scar-item chooser 0x1407BBABC selects an index through 0x140426840,
which multiplies a 32-bit RNG value by the candidate count and takes the upper
32 bits. With these two entries it splits the RNG range in half. Both choices
have the empty-helmet conflict. No separate 50/50 hood switch was established
from the inspected definitions; a two-way facial-scar roll is not proof of a
two-way hood roll. The fix adds no probability or RNG calls.

Blight head also pairs HeadReplacement_DoNotScarHead, and both poison face items
list that marker under ExcludedItem. This supports investigating the native
item-path inconsistency, but the fix does not depend on that marker being
present or globally change how item exclusions are evaluated.

## Implementation

Set fixPlagueBringerHood=true in sow_settings.hpp (default). A guarded detour at
0x14061B868 intercepts native equipment insertion. It handles only all of:

- a member with one of the three Blight-family roles;
- that member's own inventory and appearance storage;
- incoming scar-source 10 equipment in armor slot 0, named exactly one of the
  two Orc poison head items;
- an existing role-source 5 item in that slot named Blight_Helmet;
- incoming/existing definitions with the same nonzero database owner.

The hook retains the existing hood and reports the conflicting cosmetic item as
handled. This success result is deliberate: scar application 0x1407BB8C4 commits
member +0x370 and calls its native scar-use updater only after a successful item
application. Simply rejecting the empty helmet at the priority comparison would
also skip those native bookkeeping steps. Its caller still owns and releases
the unused incoming item reference normally (0x1403555F9 -> 0x1401C7B6C).

The poison scar/death records, traits, counters and native role changes are not
written by this feature. The conflicting head item's cosmetic payload is
omitted while retaining the hood; this can omit its extra facial material and
paired visual effects. The native Blight replacement head/body remains separate.
Other scars, roles, slots, item sources and absent/unreadable hood cases forward
to native insertion. No inventory scan or periodic repair is added.

The fix does not restore already-lost hoods or override another older head item
that prevented the hood from being equipped in the first place. Native resource
fallbacks in AD_Blight_Helmet remain unchanged. Saving/reloading the new cosmetic
result and actual model appearance still need gameplay confirmation.

## Validation and test

MSVC fixtures cover three roles/two poison heads, unchanged hood and incoming
references, modeled native scar/history completion, wrong roles/owners/slots/
sources, unrelated scars and disabled forwarding. A real PolyHook + QueryGateway
fixture validates native-shaped installation, dispatch, signature refusal and
removal. Existing forced-return/console/removal/spawn/native-policy/recovery
fixtures and full C++20 /W4 /WX source checks pass. Fixtures do not execute the
game's equipment constructor or render the models.

Rebuild all current sources and restart. Expect [PlagueHood] v1 installed.
For a controlled test, use a fresh otherwise eligible Orc without older head
scars, request forceCheatDeath Role_PlagueBringer, kill without decapitation and
wait for the accepted return. The native role/reward gates still apply.
With cheatDeathDiagnostics enabled, an actual protected insertion reports
[CheatDeath] plague-hood retained in the console and SoW-CheatDeath.log.
Verify hood, face/body appearance and later save/reload; an F8 inventory export
is useful if the cosmetic result differs from the message.
