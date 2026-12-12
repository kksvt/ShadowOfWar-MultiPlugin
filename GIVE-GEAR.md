# Give gear — v10.152

Experimental native gear-grant command. Rebuild x64 C++20 with the new
`sow_give_gear.hpp` and `sow_give_gear_catalog.hpp`, restart, and use the existing
Windows debug console. Commands execute on the game thread after returning to
gameplay. No extra hook, deployment, GameDB edit or external asset is required.

```text
giveGear Humiliator
giveGear NG_1Sword_E_MightUnlimOnEliteKill_4E secondary=1Sword_ChanceApplyFireOnCrit look=RangerSword
giveGear Humiliator - RangerSword
giveGear Humiliator secondary=none
giveGear Humiliator level=90 unlocked=false
giveGear Humiliator - RangerSword 90 true
```

Syntax: `giveGear <Gear|NG_record> [secondary=<affix|random|none>] [look=<record|native>] [level=<1..90|native>] [unlocked=<true|false>]`.
The four optional values can also be positional, in the order shown. To specify only appearance,
use `look=...`, or use `-` for the secondary. Names/options ignore ASCII case.
Exact NG identifiers always resolve; unique compact names such as `Humiliator`
and unique primary-affix identifiers also work. Readable names containing spaces
can be compacted (`SwordName`); use the listed NG identifier for ambiguities.

Omitted secondary, `-`, `native` and `random` choose uniformly among this gear's
compatible native secondary-pool entries. This is a debug choice, not a replay
of a particular captain's weighted loot roll. `none` omits that extra bonus.
Omitted appearance/`native` keeps the standard item-builder model. `RangerSword`
aliases `Player_1HS_RangerSwordT1_Tint1_2Common`. Other appearances use exact
listed records. Weapon/armor and equipment-slot mismatches are rejected.

`level=` accepts a positive whole number; values above 90 are capped at 90.
Omitted level, `native` or `-` uses the current player level. This cap applies
only to the initial grant, not subsequent native gear upgrades. `unlocked=`
defaults to `true`; it also accepts `on/off` and `1/0`. With `false`, the primary
bonus is inactive and an owned native upgrade challenge is retained, allowing
normal in-game unlocking. The secondary remains active. Recipes without an
available locked challenge at the requested level are refused without granting
an item; an inactive bonus without an unlock objective is never fabricated.

## Lists

```text
listGear
listGear sword
listGear humiliator
listGearBonuses Humiliator
listGearBonuses fire
listGearLooks Humiliator
listGearLooks RangerSword
listGear - 1
```

Twenty entries per page, starting at page 0. `-` means no filter. Gear-name
filters constrain explicit bonuses to the gear's equipment slot and appearances
to its equipment slot. Generic filters match record, label, description or
slot name. Current catalog: 227 named gear recipes, 69 secondary-bonus entries
and 404 player appearance records. See [all supported values](GEAR-CATALOG.md).
The catalog covers standard main-campaign dropped gear; specialized story/
preorder/mask builders with embedded Nemesis challenges, NPC/test items and
the separate Eltariel/Baranor equipment pools are excluded.

## Behavior and safety

- Loaded main-campaign player inventory required; native helper signatures are
  checked when the command executes. Merely listing values does not grant gear.
- Grants one item at the requested level (at most 90), or current player level
  by default, using native level-indexed affix values and its NG name. Primary
  bonus is ready to use by default; `unlocked=false` retains the native challenge.
  No fictional originating captain is attached.
- Builds a temporary through the native item builder and native affix/origin
  allocation. The native inventory-add path clones it into owned storage. The
  matching native destructor then releases the temporary. No existing item is
  edited, equipped or removed by the command. Native automatic equip of an
  otherwise empty slot and unique-item restrictions remain possible.
- Refuses a destination slot already holding 250 items, or any other slot
  exceeding 250. Native inventory cleanup can otherwise sell gear down toward
  220 per slot during saving/loading. This command does not disable that cleanup.
- Unknown records, ambiguous aliases, incompatible options, missing bindings
  and failed native construction are reported without adding a fallback item.

## Static evidence and validation

RVA `0x1C7CCC` constructs a temporary item; `0x11565A4` -> `0x649790` builds
its native baseline from its primary item/builder and level. `0xFB98A0` appends
an affix with native value computation. `0x7B2BAC` allocates/clones the 0x20-byte
Nemesis-origin block used for its NG name. `0x1C1224` with a prebuilt item calls
the owned weapon/armor creation paths (`0x6F6658` / `0x3FFE2C`), which deep-copy
through `0x4017B0`; `0x1C7DB4` destroys the temporary afterward. The existing
owned grunt-aggression add-hook trampoline is shared, without another detour.

For locked grants, `0x645D5C` -> `0x645F08` constructs the owned challenge
at item `+0xB8`, selecting a native upgrade tier and objective. Its loot-query
context is cloned from an empty native vector. The primary is omitted from the
active affix list; the native unlock routine `0x1BF2280` later adds it. Inventory
copying clones the challenge and rebinds its owner to the new item. Invalid or
already-unlocked challenge selections are refused before inventory addition.

Host fixtures cover level saturation, locked challenge ownership/refusal,
alias/catalog lookup, native-call arguments, temporary
cleanup on success/failure, specific affixes/look, capacity and compatibility
refusals, case-insensitive registry/list commands, pagination and offline
refusal. Full normal/optional-rage hooks syntax passes MSVC C++20 /W4 /WX.
Live naming, model, bonus behavior, locked objective completion and save/reload need testing.

Explicit secondary choices may use any supported bonus from the same equipment
slot, including bonuses excluded from the item's initial drop pool. Random
selection continues to use that native drop pool. For example:

```text
giveGear Amaranthine secondary=1Sword_MightRecovOnAttack level=90 unlocked=true
```

This pairs the epic Might-on-hit primary with the normal Might-on-hit secondary.
The latter's inspected native value table reaches 3 Might at high levels.

New grants set the origin's source-name hash to the game's localized `Rewards`
label (`0x35548B6C`), rather than leaving a missing captain-name ID. This is
intended to replace `Collected from [INVALID STRING ID]` with `Collected from
Rewards`. It does not claim that a captain dropped the item or a challenge was
completed. Existing grants are not rewritten. In-game rendering still needs
confirmation; the full daily/weekly challenge reward path was not reproduced.

The source label is stored in origin `+0x18` (`NameHash`). Origin `+0x1C` is
`RarityHash` and remains zero for this synthetic origin. These field names and
offsets are explicit in native save reader `0x1C019F8`; binary reader
`0x1C0198C` confirms the same order. v10.151 incorrectly wrote the label into
the rarity field; v10.152 corrects that. Rebuild/restart and grant a fresh item
to test; existing gear is untouched.
