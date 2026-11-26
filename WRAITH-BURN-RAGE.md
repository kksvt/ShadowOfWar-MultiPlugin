# Wraith Burn: grab-release and fire-enrage handling (v10.51)

Source-only patch over v10.50. Fourteen fixtures and MSVC x64 C++20 /W4 /WX
checks cover this implementation. The user subsequently confirmed successful grab-release ignition and initial
blue fire retained on a fire-enraged captain. The later short lifetime remains
unresolved; [v10.52 secondary handling and diagnostics](WRAITH-BURN-LIFETIME.md)
address that follow-up.
The user's v10.50 test confirmed blue flames and reported no crash during that run.

## What the capture establishes

The exported actor identities match Role_LiceHead (Orc_Berserker, Hate_Fire)
and Role_Unclean (Orc_Archer_FacA, fire/poison/ranged immune). LiceHead received
Wraith_OnFire_KnockedDown, then lost every recorded fire flag before the same
ApplyState returned. Unclean's failed immediate grab-release cast reached native
hit dispatch, passed damage/type checks, but made no applied-state/chance calls.
Its current state was KnockDown and its reaction was AI_Bip_Grabbed_Release_F.
The following cast could work after that protected reaction ended. Poison marks
alone do not establish that the Wraith fire state or combined DoT remained active.

## Why fire-enraged captains lose the Wraith state

Combat/States/Setup:AI_Bip_Shared has StateBuffReplacements entries for
Wraith_OnFire, Wraith_OnFire_EnemyPropogation and Wraith_OnFire_KnockedDown.
When PredicateStatsSelf:Trait_Hate_Fire succeeds, they substitute
OnFire_DOT_Enraged_DoT_Only_Orc. Olog setups have corresponding OlogHai entries.
The predicate accepts Hate_Fire or Trait_Hate_Fire. This is a trait-driven
conversion; it does not require the Rage animation to have finished.

IDA confirms the implementation at 140106D04:

- 140107DE4 iterates StateBuffReplacements from the manager's setup at +0x28.
- 1401075D4 reads the replacement's State; 140107588 reads its Buff.
- 14010708C tests the state's required flag combinations.
- 140718E8C reads its stat predicate, evaluated through 140276AEC.
- On a match, 140106DD3 calls 1400F3BFC to clear the flags, then applies the
  replacement buff through 14036A35C. Ordinary state selection follows.

The substituted buff uses ordinary OnFire DoT and IsOnFire, rather than the
combined WraithOnFire_DOT with IsOnFire and IsPoisoned. This gives a concrete
static explanation consistent with LiceHead's synchronous flag loss. The
capture itself did not instrument the replacement branch directly.

## Scoped changes

The vulnerability module owns a six-slot state-resolution continuation and a
register-preserving replacement-Buff query. Only an identity-validated actor
with owned Wraith_OnFire or Wraith_OnFire_KnockedDown flags can qualify. Initial
application uses the existing provisional hit identity; later resolutions use
the immutable registry and actual flags. The query returns no replacement Buff
only for the exact Wraith state, Trait_Hate_Fire predicate and native Orc/Olog
fire-enrage replacement buff. The native loop skips that entry and continues
selecting the actual Wraith state. It still handles every unrelated replacement.
Nested resolutions clear and restore the actor scope. No replacement record is
edited, flag re-insertion performed, timer restarted or hit replayed.

AI_Rage remains native: its stats, morale, frenzy plays, catalyst and duration
are not disabled. Rage does have DisablesCharacterStateFX=true. Native buff
apply/remove toggles actor+0x2C0E via 14078B48C; the only two code consumers of
query 14114B308 are native character-FX selectors 14016AC90 and 1406C93B0.
That query is answered false while an owned Wraith burn actually remains.
The suppression byte is untouched. This visual exception also overrides other
buff-based suppression of character-state FX on that burning actor; it is not
an attack, immunity or AI override. Other FX-selection predicates remain.
The 12-byte getter requires PolyHook's VALLOC2 near-allocation scheme, with no
larger in-place fallback. A real machine-code fixture verifies installation,
forwarding, unchanged adjacent bytes and exact restoration.

The Wraith applied-state record also has a one-second duration override for
EventItem_I_Am_Enraged on DifficultyIs_4Brutal+. During the exact owned initial
player burn's native duration calculation (140104EA8), only that item's query
is masked. The native 10–15 second sampling and other duration modifiers still
run. Nested unrelated calculations clear and restore the inventory scope.
The inventory item itself is retained and visible to all other queries.

The existing native state-only exception now also recognizes the exact
AI_Bip_Grabbed_Release_F reaction, still requiring a live Orc in KnockDown and
the tracked player burn's incoming root/core at the verified read site.
It permits applied-state dispatch without making the grab-release animation
interruptible. Other reactions, standing/recovered targets and ordinary hits
keep their native gates.

## Validation and remaining limits

Fixtures cover initial/published ownership; exact state/buff/predicate matching;
ordinary fire and unowned balefire; death/handle reuse; nested actors/duration
queries; all six continuation slots; unchanged native duration sampling;
FX-only scope; and the real small-query detour's install/unhook behavior.
Existing cast/mask/radius, private formula-cache, blue-FX, register/unwind and
command/rally fixtures also pass. Full hooks.cpp passes in both rage-macro modes.
No DLL is included or deployed. No live game memory was edited for this patch.

Test grab-release followed immediately by one cast, then a fire-enraged captain
with both an initial and a later Rage trigger. Look for lasting blue body flames
and continued health loss while Rage stays active. On Brutal/Gravewalker, check
that Rage alone does not reduce the burn to one second. Let the native burn
expire and confirm ordinary fire remains native on an untouched enemy.

This does not force every enemy to become eligible for the initial burn. The
native accepted stun/knockdown filter and other downstream guards remain.
Death, despawn, other native cleanses, state transitions and effect expiry are
not universally bypassed. The observed low-health extinguishing and the lethal
Burned versus Death by Balefire label have no captured per-tick cause; this
patch does not claim to explain every such event or alter death attribution.
