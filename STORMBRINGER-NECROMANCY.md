# Stormbringer cursed skin and necromancy — v10.92

`buffStormbringerNecromancy = true` in sow_settings.hpp enables additions to future
main-campaign Stormbringer transformations. Add the new
`sow_stormbringer_necromancy.hpp`, rebuild x64 C++20 and restart. Startup prints
`[Stormbringer] v1 installed`. Existing Stormbringers are not retrofitted.

After native `ResReward_ChangeRole_Stormbringer` finishes and the resulting role
is verified as `Role_StormBringer`, the plugin adds the native `orc_Cursed`
skin and `Item_HasACurseTrait`, the curse/necromancer markers, and resolved
`Picker_RaiseDead`/`Raise_Dead` and
`Picker_Necromancer_SelfRes`/`Necromancer_SelfRes` slots. Native trait rebuild
applies their UI, item and catalyst effects. This deliberately forces both
trait selections; it does not wait for normal level/picker rolls. Actual
resurrection actions still run through their native event conditions.

The native Stormbringer reward removes self-resurrection, hence these additions
must run after it. Applying the whole native
`StatusEffect_CurseWeapon_Necromancer` reward would also choose a role and its
picker group only supplies a cursed weapon. The plugin instead uses its native
skin item and the separately verified necromancy pickers without selecting a
new title. It does not replace Stormbringer's arm, weapon or black outfit.
Native body-scar armor slot 10 differs from NazgulArm slot 7 and chest slot 2.
Paired body/material handling remains native; visual interaction with existing
scars still needs gameplay testing.

The hook observes shared reward core `351AF8`, covering its wrapper and direct
native callers, including natural and explicitly forced transformations. The
deferred `_Delay` reward is excluded. It does not enable Cheating Death tuning
or depend on the debug command service. Main-campaign/member identity, exact
role/reward, readable appearance/lists and the trait-change lock are checked.
Records are resolved against current category owners; no heap record addresses
are retained across sessions. Duplicate markers and matching resolved slots
are retained. Native vector append (`115FF60`), slot push (`7CD0CC`), erase
(`7A7378`), rebuild (`3528A0`) and item application (`355474`, reward source 9)
perform the changes. No new role setter or direct appearance writes are used.

Fixtures verify post-reward order, both resolved traits and markers, native
item arguments, duplicates, lock/campaign/title/missing-record failures and
actual PolyHook/gateway install/forwarding/removal/signature refusal. Full
hooks C++20 /W4 /WX checks pass. Visual rendering, resurrection behavior and
save/reload persistence require a new gameplay test; this is not a claim that
the native save serializer preserves every resolved cache field.

Test a fresh eligible Stormbringer transformation. With CD diagnostics enabled,
look for `Stormbringer extras ... necromancy=1 ... cursedSkin=1`; verify the
title, arm, pale skin/black eyes and Raise Dead/self-resurrection traits. The
same transformation can be requested with `forceCheatDeath Role_StormBringer`
while preserving the command's existing structural compatibility rules.

## Rejected test and personality requirement

The 2026-11-29 Man-Hunter test (member 2212C4C00) scheduled an ordinary return
but failed full Stormbringer reward prerequisites before role selection. Its F8
snapshot has Orc_Twisted1 / PersonalityMarker_Twisted1. The required marker list
TransformGroup_ToProfessional1 contains Professional1 and Twisted2, so that
candidate fails an explicit native requirement. The snapshot is Infantry and
has no mount/self-resurrection or Deranged/SpecialButterfly blockers. This did
not reach or test the new post-transformation extras. Console v11 can create a
test candidate with an explicit compatible personality; it does not remove
the native reward's personality restriction.
