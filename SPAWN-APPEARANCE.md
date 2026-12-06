# Captain armor, tribe and tint palettes

Inspected the shipped GameDB and matching executable with IDA. The v10.141
command supports 60 native palettes via `tint=<name>` and `listTints` (v10.147),
including `Gold` and `AllGold`, through native appearance grants.
The reported missing chest remains unverified; tinting does not add armor.
v10.142 adds inventory-to-saved-appearance composition. v10.146 also synchronizes
validated explicit tint channels into instantiated models during their native
material rebuild. Existing saved Gold/AllGold captains are discovered automatically.
The user reports that Grom now appears gold, with reflections making it uncertain.
Other palettes and save/reload behavior still need live testing.

## Separate controls

An actual tribe definition includes an armor-set preference, tribe items and
tribe attacks. `TribeDef_Marauder` names `Regal_Base_Outfit`; `TribeDef_Dark`
names `Black_Base_Outfit`. Selecting Marauder therefore does not mean keeping
Dark armor and painting it gold. The existing command supplies the tribe to
initial generation; it does not explicitly equip a full Dark outfit or override
all of its material colors.

Role-granted equipment is separate. `Role_ManHunter` grants
`Black_Helmet_DoNotReplace`, replacement value 10, built from `IB_Black_Helmet`
and `AD_Black_Helmet`. `NemesisForge_Role_Destroyer` grants `Hangman_Helmet`
and locked Tank chest/shoulder items. Its helmet is a real role item, not an
accidental replacement inferred from the tribe. Both role records have no
`ArmorSetOverride` of their own; individual role items still constrain the result.

The armor setup also has level/rank-dependent piece counts: ordinary entries
give 1/2/3/4/5/6 pieces at the recorded level thresholds 2/5/10/16/22/30, with a
six-piece Overlord entry. These are stored database thresholds, not a proven
explanation of the reported missing chest. The Captain builder starts at minimum
level 5 and calculates its final XP level on row assignment. Whether the reported
captain's equipment was selected before that final level, or a slot was otherwise
excluded/replaced, still requires a matching member inventory/native trace.

## Why the mask/helmet can remain brown

The Marauder tint parent selects allegiance-specific tint items. The ordinary
enemy `IT_Marauder_Tribe_Tint` supplies `Orc_Trim_Gold` in color channel 9,
but its metal channel 5 is `Orc_Metal_Enemy`. It does not make all metal gold.
The friendly variant similarly uses ordinary friendly metal alongside gold trim.

The inspected Buff Dark helmet and chest both use
`Metal_Leather_FactionCloth`: their metal material is wired to channel 5,
leather to 6 and faction cloth to 12. The Buff Hangman helmet uses
`Metal_Leather_Cloth_Warpaint`, also with metal in channel 5. Neither of these
tint mappings has a trim-9 input. Other body variants must be checked separately.

Consequently, a Marauder gold-trim item alone is insufficient to turn these
pieces gold. This is a concrete match for the reported visual symptom, but it
does not identify the actual sampled shader/color value on that spawned actor.
The enemy-metal color setup is a low-saturation, darker hue; the gold setup has
its own more saturated/brighter values. No claim is made that the observed brown
color uniquely identifies the Machine tribe.

## Existing native gold controls

`Inventory/Flair/Color:Orc_Metal_Gold` targets channel 5, distinct from
`Orc_Trim_Gold` targeting channel 9. Both reference `Orc_Metal_Gold` color setup.
Native `IT_Gold_Tint` supplies both, plus ordinary enemy cloth/leather.
`IT_AllGold_Tint` supplies gold metal/trim and gold cloth/faction-cloth/leather.
Both pair with `TintOverride`. Thus a native appearance route already exists;
a global shader edit or renderer hook should not be the first approach.

IDA confirms that appearance stores equipment and flair colors separately:
`141C11810` serializes `fmi_equipment_list`, `smc_flaircolor_list` and
`smc_nonequipment_record_list`; `141C112F8` restores them independently.
`141C10AB0` assembles equipment from personality, role, tribe and default items.
`140355474` handles both equipment and item-provided flair-color entries, and
`141C11A74` applies color replacement arbitration through `14061C238`.
The command calls the item grant directly; these are not new detours.

## Implemented tint extension — v10.141

See [console syntax](DEBUG-CONSOLE.md#forced-spawn-tint--v10141).
`sow_spawn_tint.hpp` resolves exact palette/override records from the same item
category, verifies native signatures, then calls `140355474` with source 9,
the new member inventory and its current appearance context. The grant's paired
item processing also supplies `TintOverride`. Replacement source 9 participates
in native arbitration; it is not assumed to win every possible special source.

The command observes optional nonequipment records at inventory+E0/E8 and color
entries at inventory+C8/D0. Each color entry has source byte 0, channel u32+4
and packed color u32+8. Metal 5 and trim 9 must both have source 9 and matching
packed colors. AllGold also checks source 9 for leather 6, cloth 7 and faction
cloth 12. These checks do not inspect rendered pixels.

`14061BAD4(inventory, appearance)` copies inventory colors to the model-facing
appearance array at +178, indexed by channel*4, while composing existing equipment
and look data. The command now calls this before `14061B744`, which notifies the
preview/live model but does not itself copy inventory colors. Composition does
not reroll the title, traits or armor selection.
The grant is limited to the explicit spawn, revalidated by roster identity and
current faction, after placement and at generation completion. Later complete
appearance clearing (`1401C7BF4`) can discard both colors and override records.
Native save serialization carries them, but live save/reload is not verified.

Actual tribe, cosmetic outfit and tint remain separate controls. An explicit
outfit option is not implemented. Adding one would require body/slot and locked
role-item compatibility checks, rather than assuming a tint supplies armor.

## Live failure capture and correction — v10.142

Read-only MCP inspection of PID 400 on 2026-12-06 found the reported two new
Marauder captains: index 487, member 0x21A7A6890 (`Role_ManHunter`), and index 59,
member 0x233FE25A0 (`Role_Lucky`). Both were `Orc_Archer`, `Orc_Clever1`.
The user's command logs confirmed native rejection/fallback for the second
requested Manhunter, and `channels=1` for Gold and AllGold.

Both inventory lists already had source-9 gold metal/trim (packed 0xFFDCB97D);
the AllGold list also had gold cloth/leather/faction-cloth. The corresponding
appearance channels were zero. This demonstrates that the item grant reached
inventory but had not propagated to the appearance used by profile cards.
The previous refresh-only implementation was incomplete.

IDA confirms the missing composition call in native builder `141BBF928`, row
appearance update `14061BA74`, and other native item/update paths. The correction
signature-checks and calls `14061BAD4` after the grant, confirms appearance colors
match inventory, then requests refresh. A zero item return and absent optional
nonequipment entries are logged separately rather than treated as palette failure.

Native role selection `141BD8144` rejects exact titles found in context+10/+18.
Context builder `141BD6A48` populates that list and derives group exclusions.
An explicit spawn may now retry with only its exact title removed from a private
copy of that list. Group and compatibility predicates remain native; a different
rejection can still produce a logged fallback. No live game memory was changed
by the inspection, and the source corrections still require rebuild/restart.

## Remaining AllGold rendering failure — 2026-12-06

The user reports that Grom's Dark armor remains black/gray after AllGold, rather
than merely retaining the Dark armor design. A subsequent read-only capture
(PID 25688) found a Dark Manhunter at roster index 59 with AllGold's packed
0xFFDCB97D in both inventory and composed appearance channels 5, 6, 7, 9 and 12.
The stored outfit includes `Orc_Slim_Black_Helmet_Head01`, Black chest and Black
shoulders. This time the inventory-to-appearance copy is present. The available
UI selection reference was empty, so identifying this member as the open card
was inferred from its role, tribe and appearance rather than directly resolved.

The three Dark pieces declare `Metal_Leather_FactionCloth` tint support, including
metal channel 5, leather 6 and faction cloth 12. Keeping the Dark design while
recoloring it gold is therefore consistent with their declared tint schema.
No armor replacement is justified by this capture.

IDA traces appearance colors through `14036B430`, `1404C3634` and `1402EAD20`.
The material cache can reuse a binding by tint-record identity without comparing
colors. Native queued rebuilds exist (`1404C6D8C` / `140755474`), but the actual
open-card SimpleModel and its material cache were not resolved. A stale card
binding remains a hypothesis, not a confirmed cause. The member's activity-preview
reference must not be mistaken for the open army-card renderer.

Visible AllGold on this Dark outfit remains unresolved. v10.145 adds no speculative
appearance writes or cache invalidation; its source change concerns sword FX
priority only. Stored color confirmation does not establish rendered appearance.

## Live-model divergence confirmed — 2026-12-06, later capture

The user confirmed gray armor in the world as well as on the card. In PID 21912,
the UI reference now resolves to index 59, `Role_ManHunter`, `TribeDef_Dark`.
Member `0x10A787528` references actor `0x1912C8250`; that actor's roster key/index
match the member. Its SimpleModel is reached through actor+0x2340, not actor+0x110.
SimpleModel+0x38 also points back to the actor. Saved appearance and rendered
appearance are different objects, with identical 23 part-record pointers:

- member+0x2D8 -> `0x10A787A58` (saved appearance);
- actor+0x2340 -> `0x1083AED58` (SimpleModel);
- SimpleModel+0xB8 -> `0x2339223B0` (render appearance).

| Channel | Saved/inventory value | Live render value |
| --- | --- | --- |
| 5 metal | `0xFFDCB97D` gold | `0xFFA09590` gray/brown |
| 6 leather | `0xFFDCB97D` gold | `0xFF787878` gray |
| 7 cloth | `0xFFDCB97D` gold | `0xFF626363` gray |
| 9 trim | `0xFFDCB97D` gold | `0xFFA09590` gray/brown |
| 12 faction cloth | `0xFFDCB97D` gold | `0xFFB4583C` |

Inventory sources for these entries are byte value 9; the following padding bytes
are not part of the source field. Bone channel 8 matches in both copies. Re-reads
confirmed member identity and both appearance pointers unchanged. Snapshots are
not atomic, but the actor/member identity and matching parts support this comparison.

This establishes an appearance synchronization failure before material binding,
rather than merely an unsupported Dark helmet shader or a stale card-only cache.
Both LOD0 and LOD1 Dark helmet materials expose `k_cRTintColor` and the other
RGBA tint parameters, and use a tint-mask texture. No model replacement is needed
to explain the observed missing color.

The earlier `14061B744` "refresh" interpretation was too broad: it requests
activity UI/presentation updates and calls actor presentation updater `14010AFB0`.
It does not copy saved colors into actor+0x2340's appearance or enqueue a
material-tint refresh. Composing inventory into member+0x2D8 alone cannot update
an already instantiated model.

IDA confirms native whole-appearance copy `140578EEC` (clears setup, then
`1402EBA60`), used by actor binding `14040ED18` and preview paths. Rebuilding the
entire appearance would be unnecessarily broad for recoloring. A narrower repair
can synchronize only validated explicit tint channels in the instantiated
appearance, then enqueue `1404C6D8C` (model in RDX; RCX is not consumed). The native
queue deduplicates models and holds a tracked reference. Its consumer `1404C6690`
calls `140755474`, which rebuilds/binds tint parameters through `14036B430`, using
the renderer's own material-cache release/rebuild path.

Further implementation must handle both already instantiated actors and subsequent
model creation, plus preview models that may copy the live actor. It should
validate member identity, source-9 tint entries and model ownership; preserve
parts, traits and tribe; and avoid releasing material handles directly. The exact
earlier event that created the divergent copy was not observed. No process writes,
native calls or plugin-code changes were made during this analysis.

## Saved-to-rendered synchronization — v10.146

`sow_spawn_tint_models.hpp` is installed and removed with the console/spawn
service. It signature-checks native material build `14036B430` and tracked queue
`1404C6D8C`. A bounded current-region scan every two seconds publishes immutable
snapshots only for living main-campaign members whose metal/trim entries are
source byte 9 and exactly the inspected native gold value. Other requested
channels (5/6/7/8/9/12) must also be source 9, opaque, and match saved appearance.
No inventory, role, tribe, traits, or armor records are changed by this service.

Before a native material build, the policy requires the snapshot's world/faction,
member identity, model seed and all 23 part-record pointers to match. Duplicate
seed candidates are rejected. Only the explicit packed color words are copied
into that model's appearance, followed by the original native material build.
It owns material allocation/release/binding; the plugin retains no handles.
The immutable snapshot is shared through C++20 `atomic<shared_ptr<...>>`.

For existing actors, the maintenance scan validates actor roster key/index,
model back-pointer, seed, parts and initialized flag before requesting the native
tracked material queue. Equal colors do not trigger another request. Models
created afterward (including matching preview copies) use the same material-build
policy. The scan does not issue whole-model rebuilds or reroll armor. A preview
with an unexpected seed or different pieces is left unchanged, rather than
guessed at. Hook-removal failure retains the provider and refuses cleanup.

After rebuilding/restarting, load Grom's region and resume play for a few seconds.
Reopen his card and check him in the world. He does not need to be replaced or
spawned again: the already saved tint entries are the discovery signal. Look for
`[SoWDebug] v19 installed; saved/live captain tint synchronization` and ensure
there is no tint synchronization failure message. Console/spawn service must be
enabled. Also test a fresh `spawnCaptain Role_ManHunter tint=AllGold`, changing
region and saving/reloading. Actual rendered gold remains a live verification.

## Native palette catalog — v10.147

`sow_spawn_tint_catalog.hpp` supplies one table for 60 pure-color native item
records plus the Native/default choice. Static GameDB inspection checked that
these items have no gear builders, stat/buff/skill grants, combat actions, model
replacement or additional item prerequisites. Their only paired item, where
present, is the existing `TintOverride`. Each entry records its alias, item name,
requested color-channel mask and color description. The parser, confirmation
logic and paginated console list all use this table.

Examples include `AllRed`, `AllBlack`, `AllGray`, `AllDarkGreen`, `PurpleGold`,
`GoldAndSilver`, `Silver_GreenCloth`, `Black_With_Gold_Trim`, tribe palettes,
`Hair_White` and `MerchantSkin`. The names describe the native combinations:
AllRed retains ordinary metal, and PurpleGold supplies gold trim rather than
forcing gold on all metal. Hair/skin/paint/banner-only palettes may leave armor
unchanged. Actual tribe and equipment remain separate controls.

Model synchronization now accepts opaque explicit source-9 colors on the union
of supported catalog channels, rather than requiring gold metal and trim. This
also supports palettes affecting only hair, skin or warpaint. Other source
priorities and unsupported channels are retained. Empty ColorRecord/clear
entries are omitted from requested masks because the inspected member grant
does not store a color for them; the service does not synthesize clear behavior.
Identity, seed, piece, world/faction and native cache ownership guards are unchanged.

Use `listTints` for page 0, `listTints - 1` for the next page, or
`listTints purple` to filter by alias, item or color description. Both
`tint=AllRed` and `tint=IT_AllRed_Tint` are accepted case-insensitively.
There are 61 list entries including Native, over four pages (0 through 3).
