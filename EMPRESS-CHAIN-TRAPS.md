# Empress spectral chain traps — v10.93 trial

The regular Mask of an Empress retains its chain-damage bonus and the plugin's
free-chain effects. This trial additionally enables the shipped alternate
Sisters chain-trap path on native Wraith Stun attacks. It does not change the
mask item into its alternate version or replace its existing affix.

## Build and test

Add `sow_empress_chains.hpp` beside the other headers, use the updated hooks.cpp,
rebuild x64 C++20 and restart. Configuration:

```cpp
constexpr bool restoreEmpressChainTraps = true;
constexpr bool empressChainDiagnostics = true;
```

The trial also requires `buffMaskOfTheEmpress = true`. Disabling only
restoreEmpressChainTraps keeps the existing Empress buffs. Install/removal is
wired into hooks.cpp; chain observers are removed before the mask module.

Expected startup: `[EmpressChains] v1 trial installed`. Switch to another cloak
and back to Empress after loading for the first test. Try ordinary Wraith Stun
melee hits against an ordinary enemy Orc, initially away from a crowded battle.
This path belongs to Wraith Stun, not chained Shadow Strike, execution or stealth
kills. Do not rely on the old F7/Y Wraith Burn modifier; there is no new input.

With diagnostics, an equipment-binding message is followed, when reached, by:

- `native chain-trap equipment predicate accepted`
- `unused chain trap's disabled gate removed from native temporary filter`

The two path messages print once per equipment binding, without per-frame spam.
They establish that the two patched paths ran, not that an enemy visibly became
chained. If binding fails, the module reports it while retaining the regular
mask effects. The native attack variants exclude Ologs/monsters and enemies
with the matching stun-adaptation item. Other skill upgrades may select a
different native attack; this first build does not override all stun variants.

## Native evidence and scope

The unused `5Cape_5Lgnd_SetProp_Ringwraith_Nazgul_Sist_Alt` affix points to
`5Lgnd_Ringwraith_ChainTrap`, whose boolean enables
`Equip_Has_Ringwraith_ChainTrap`. Native player stun variants gated by that
predicate run `PC_CreateNazgulTwinsTrap` on hit. This CreateTrapAtSource action
uses `Ringwraith_5Lgnd_5Cape_NazgulTwins_Chain`, with a five-second TimeOutValue,
the shared Mine-Trap limit group, follower filtering and synchronization
exclusion. Its prop is `DLC5_RingwraithCape_NazgulTwinsChainMine`, using the
Nazgul Twins chain-anchor tree. A separate included predicate,
`DoNotGiveThisToAnyone`, requires the otherwise-disabled DoNotGiveToAnyone
boolean. The alternate equipment flag alone does not enable that second gate.

Native GameDB initialization at `1B12EE1..1B12F1F` binds the Combat/Trap record
table at module+2700AE8. Native getter `1A7BF8C` reads the included predicate;
the exact equipment-enable predicate is resolved through its current category
owner. No record address from an earlier launch is reused.

The predicate hook at `276AEC` returns true only for that resolved equipment
predicate queried with a currently equipped Empress wearer's exact variable
context. It never enables the shared DoNotGiveToAnyone boolean or generally
accepts DoNotGiveThisToAnyone queries.

Each native trap update (`1A7DA28`) constructs an eligibility object through
`1A7ACAC`, copying included predicates into its owned vector at +60/+68/+70.
After construction, the hook removes only the resolved disabled predicate from
this temporary vector for the exact unused trap while a live Empress grant is
present. Native erase-by-value `79A1D4` maintains its container bookkeeping.
The shipped trap record and all other copied rules remain unchanged. Subsequent
target evaluation is still native (`1A7B4B0`), including allegiance, death,
sync-action, item and other predicate checks. Neither the trap population limit,
radius nor lifetime is enlarged. Existing trap processing remains engine-owned.

## Validation and open questions

Fixtures cover the existing Empress observer/cost chain, exact predicate and
wearer matching, General exclusion, stale binding/unequip, repeated equipment
application, failed native construction, preservation of other required filters,
unchanged source records, and restoration of equipment observers. Executable
native-shaped stubs exercise both actual PolyHook/query-gateway paths, active
overrides, four-argument construction forwarding, removal and signature refusal.
General reward and Stormbringer regressions pass; full hooks C++20 /W4 /WX
checks pass with normal settings and optional command rage recovery.

The feature remains a gameplay trial. Asset presence and traced code do not
prove that its abandoned chain animation, placement, collision and cleanup are
fully functional in the current game. In particular, diagnostics do not prove
a visible binding or which skills win native attack selection. Report what the
stun actually does, whether chains appear, and whether enemies are released.
