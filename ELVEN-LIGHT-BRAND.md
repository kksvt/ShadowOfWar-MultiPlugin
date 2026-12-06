# Elven Light branding — complete / non-elemental and freezing only

## Behavior and configuration

With enableElvenLightBrand=true, successful native Elven Light AOE dispatches
can brand surviving enemy Orc grunts afterward. Only non-elemental and freezing
variants at both Might levels are eligible, recognized by exact shipped tick
names. Fire and Poison casts perform their original hit processing without
requesting branding, including Fire knockdown ticks. The
existing cast animation, cost, native radius, targeting, damage and elemental
effects are retained. No extra area cast, per-frame scan or secondary damage
attack is added. Targets killed by the native hit are excluded. Freezing effects remain; the
filter follows the actual native tick, not which upgrades are merely purchased
or equipped. A Fire/Poison variant selected with multi-equip does not brand.

Captains/other registered or unresolved members, Ologs, allies/already-branded
actors, the player, other creature types, healing ticks, AI Talion's AOE, Wraith
Burn and Raise Dead are excluded. The first version supports the five observed
Orc grunt types from IsObservedOrcType. It requires registration index exactly
-1, consistent actor/stats bindings, readable hostile allegiance flags, finite
positive health, the player as source, and an accepted original hit dispatch.
Identity is revalidated after the native hit, including the actor handle.

These are existing observed type/registration/allegiance guards, not a complete
proof of story-mission eligibility. The native SetBrand action retains its own
source-component check and native registration/notification paths. The module
does not clear branding immunities or rewrite faction/roster records itself.
This is a new integration, not a proven restoration of the original SoM skill.

Settings in sow_settings.hpp:

```cpp
constexpr bool enableElvenLightBrand = true;
constexpr bool elvenLightBrandDiagnostics = false; // Complete and user-confirmed.
constexpr bool wraithBurnDiagnostics = false;    // Completed feature, quiet.
```

Elven Light uses its existing input; Y remains Wraith Burn's Raise Dead modifier.
Branding does not depend on Y. No newly purchased skill is required by this
integration. Turn enableElvenLightBrand off to retain ordinary Elven Light.

## Static evidence and implementation

The retained SBrnd_AoE_Brand tick targets living unnamed Orcs and references
Atk_SBrnd_AoE_Brand, whose AttackData has BrandTargetOnHit=true. It is orphaned
from a complete cast chain. Static lookup traced the BrandTargetOnHit schema
constructor at 141696214, field registration at 1408774A8, slow descriptor getter
1419D3F0C and boolean getter 1407D1088. Its one direct code consumer is an animation
model-string branch (BRANDNOFX and related events) in 1404CDE54, around 1404D0060.
Overriding that property alone would not reliably cover Elven Light's AOE hits.
No such getter override was installed.

Instead, source uses native Combat/Actions/SetBrand's true handler 140E8B5C0,
registered via 141A6F080. Table initialization at 141B13DAB identifies SetBrand
and stores the table at 142700CD0; the adjacent table 142700CD8 is
SetPlayerFollower and has a different handler. Native SetBrand receives target
stats then source stats, checks the source's branding component when present,
updates the target's native branded state and calls 1407892B8 for source-side
registration/notifications. The prototype signature-checks its first 12 bytes.
Target's NPC binding at stats+38 must have a consistent stats backlink before
this action is called. Invalid/unavailable bindings are skipped, not guessed.

sow_wraith_burn.hpp now exposes a gameplay hit continuation independently of
optional diagnostic observers. It forwards the six native AOE-hit slots and
preserves the original dispatch return. Diagnostic observers can wrap this
continuation without suppressing gameplay when logging is off. Elven branding
runs after that dispatch only. A scoped recursion guard prevents branding
notifications from recursively branding another hit. Already-branded targets
are naturally excluded on subsequent ticks.

With Wraith Burn enabled this shares its existing AOE-hit hook. With Wraith Burn
disabled the new module can install the same dispatcher itself, with a signature
check; no second hook is installed when the core owns it. Remove Elven branding
before the Wraith core. Hooks require quiescent game threads for install/remove.
No DLL was deployed while preparing this package.

## Current verification

The user confirmed both native branding and the non-elemental/freezing restriction
in game through v10.59. The feature is complete. v10.60 disables its diagnostics
in sow_settings.hpp; gameplay code and Y's Wraith Burn binding are unchanged. Set
elvenLightBrandDiagnostics=true only when investigating a regression.

The fixture checks all 27 shipped WraithAoE tick cases, including every
Fire/Poison/KD exclusion, native hit forwarding, identity/death/eligibility and
recursion checks. It is included in the v10.60 regression suite with full MSVC
x64 C++20 /W4 /WX checks, with and without optional command rage recovery.

To revisit gameplay, compare surviving healthy enemy Orc grunts hit by
non-elemental/freezing casts against Fire/Poison; only the former should brand.
Captains, Ologs and existing allies must retain allegiance. Y+Raise Dead remains
Wraith Burn and does not brand targets. Routine ElvenBrand/Wraith Burn logging
is disabled; native gameplay and blue-FX ownership remain enabled.
