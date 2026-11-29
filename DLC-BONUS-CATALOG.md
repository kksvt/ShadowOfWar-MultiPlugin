# DLC bonus catalogue — inspected game data, 2026-11-29

This catalogue was assembled from the locally shipped GameDB, its gear links,
and the English localization table. Descriptions below are paraphrases. Record
names identify the source, rather than promising that an effect works unchanged
on Talion. The extraction considered 46 BoG-linked and 102 DoM-linked affixes.

**Scope:** distinctive DLC gear effects and trigger variants absent from normal
Talion gear in that same form. This is not a claim that every underlying mechanic
is absent from the main campaign. Shared effects such as poison immunity,
ordinary ranged defense, extra Might on hits, curse healing and Urfael-style
resurrection are deliberately not advertised as new. Exact effect links and
descriptions were compared; a full native-consumer audit of every row was not
performed. Generic stat increases are mostly omitted.

The Light/Light Shield/Radiance/Light Trap effects rely on Eltariel's systems.
Gliding, bombs, Healing Elixirs, mercenary abilities and Command refer to Baranor's
systems. Moving one to Talion may require an adapted trigger or implementation.

## Blade of Galadriel

| Bonus / trigger | Native affix record(s) | Qualification |
| --- | --- | --- |
| Add Light with critical melee hits, stealth attacks or headshots. | `1Sword_Base_Light_On_M_Crit`; `2Dagger_Base_Light_On_Stealth`; `3Bow_Base_Light_OnHeadshot` | Eltariel Light system; three separate bonuses. |
| Add more Light against frozen, burning or poisoned targets. | `6Light_FrostCurse_ExtraLight_FrozenEnemy`; `6Light_Fire_ExtraLight_OnFireEnemy`; `6Light_Poison_ExtraLight_PoisonedEnemy` | Three separate conditional bonuses. |
| Extend Radiance duration. | `5Cape_Light_LightHeal_LongerDuration` | Eltariel ability, not a Talion buff by itself. |
| Activate Radiance when using Elven Light. | `6Light_Light_LightHeal_On_LightAoE` | DLC effect; Talion integration not tested. |
| Gain Might when an enemy becomes blinded. | `LegendarySet_Light_Affix1` | DLC effect; Talion integration not tested. |
| Apply Light through perfect counters. | `LegendarySet_Light_Affix2` | DLC effect; Talion integration not tested. |
| Create Light bursts by striking blinded enemies in melee. | `1Sword_Light_LightAoE_VsBlinded` | DLC effect; Talion integration not tested. |
| Emit a Light burst when the Light Shield is attacked. | `4Armor_Light_LightShield_Blind` | Requires the Eltariel shield mechanic. |
| Recover Elf-shot for killing blinded enemies. | `3Bow_Light_Ammo_OnKill_Blinded` | DLC effect; Talion integration not tested. |
| Refill Elf-shot when activating Elven Rage. | `6Light_Base_Ammo_OnGameChanger` | DLC activation hook; similar main-game resource effects exist. |
| Vanish after a Brutalize kill. | `2Dagger_Light_Invis_AfterKill_Blinded` | Despite the internal name mentioning blinded targets, localized text and its proc use Brutalize kills. |
| Vanish when cursed. | `5Cape_FrostCurse_Vanish_OnCursed` | DLC effect; Talion integration not tested. |
| Recover Wrath over time while cursed. | `4Armor_FrostCurse_Curse_Refill_Wrath` | DLC effect; Talion integration not tested. |
| Freeze targets through perfect counters. | `1Sword_FrostCurse_Freeze_OnPerfectCounter` | DLC effect; Talion integration not tested. |
| A pinning shot fully freezes its victim. | `3Bow_FrostCurse_Freeze_OnPin` | DLC effect; Talion integration not tested. |
| Bow hits shatter frozen enemies for heavy damage. | `LegendarySet_FrostCurse_Affix1` | DLC effect; Talion integration not tested. |
| Emit a freezing burst when cursed. | `LegendarySet_FrostCurse_Affix2` | DLC effect; Talion integration not tested. |
| Replace Light Bolt with a freezing cone. | `2Dagger_FrostCurse_LightCone_Freeze` | Eltariel-specific attack replacement. |
| Create a fire burst when set alight. | `5Cape_Fire_FireAoE_OnSetOnFire` | A matching DoM version also exists. |
| Blinded-enemy kills produce fire bursts. | `LegendarySet_Fire_Affix2` | DLC effect; Talion integration not tested. |
| Charged bow hits against blinded enemies produce fire bursts. | `3Bow_Fire_FireAoE_OnHeadshot` | DLC effect; Talion integration not tested. |
| Light Traps produce fire bursts. | `2Dagger_Fire_LightTrap_FireAoE` | Requires the Eltariel Light Trap system. |
| The Light Shield produces a fire burst when attacked. | `4Armor_Fire_LightShield_Burn` | DLC effect; Talion integration not tested. |
| Being poisoned triggers a Light burst. | `5Cape_Poison_LightAoE_OnPoisoned` | DLC effect; Talion integration not tested. |
| Melee kills of blinded enemies produce poison bursts. | `1Sword_Poison_PoisonBomb_MeleeVsBlinded` | DLC effect; Talion integration not tested. |
| Elven Star produces a poison burst. | `3Bow_Poison_MightyShot_PoisonAoE` | DLC attack trigger, not proof of a new independent Talion poison system. |
| Poison applied by the player can spread to other nearby enemies. | `LegendarySet_Poison_Affix2` | DLC effect; Talion integration not tested. |
| Attacks can poison while player health is low. | `LegendarySet_Poison_Affix1` | Similar conditions exist in DoM. |
| Recover health while poisoned, with a no-poison-damage modification. | `4Armor_Poison_Heal_OnPoison` | DLC effect; Talion integration not tested. |
| Increase mount damage or reduce damage taken by mounts. | `6Light_Beast_Boost_Dmg_Mount`; `5Cape_Beast_Mount_Def` | Two separate bonuses. |
| Dominate nearby beasts while riding a mount. | `LegendarySet_Beast_Affix2` | DLC effect; Talion integration not tested. |
| Cone of Light damages enemy beasts. | `LegendarySet_Beast_Affix1` | DLC effect; Talion integration not tested. |
| Light Traps kill beasts. | `2Dagger_Beast_LightTrap_KillBeasts` | DLC effect; Talion integration not tested. |
| Separate melee/ranged damage increases against beasts, and reduced incoming beast damage. | `1Sword_Beast_MDamage_VsBeasts`; `3Bow_Beast_Boost_RDamage_VsBeasts`; `4Armor_Beast_Def_VsBeasts` | Ordinary conditional stat bonuses; not necessarily novel mechanics. |

## Desolation of Mordor

| Bonus / trigger | Native affix record(s) | Qualification |
| --- | --- | --- |
| Gain Might when an ally hits an enemy. | `5Armor_5Lgnd_Might_OnFollowerHitEnemy` | Already reused by the plugin on Isildur's Ring. |
| Gain Might when an ally is damaged. | `5Armor_4Epic_Might_OnFollowerTakeDmg` | DLC effect; Talion integration not tested. |
| Gain Command from personal kills, follower kills or follower deaths. | `5Armor_4Epic_Command_OnKill`; `5Armor_4Epic_Command_OnFollowerKill`; `5Armor_4Epic_Command_OnFollowerDie` | Three bonuses. The native follower-death resource path is Wrath/type 10 in the inspected executable; the plugin already uses that donor. |
| Heal followers when the player kills an enemy. | `5Armor_4Epic_FollowerHeal_OnPlyrKill` | DLC effect; Talion integration not tested. |
| Accelerate followers' health regeneration. | `5Armor_4Epic_FollowerFasterRegen` | DLC effect; Talion integration not tested. |
| Reduce follower ability recharge time. | `5Armor_4Epic_FollowerAbilityCooldown` | Baranor follower ability system. |
| Refresh follower combat/stealth abilities after killing a captain. | `5Armor_4Epic_ResetFlwrCooldown_OnCptnKill` | Different from Call Followers summon cooldown. |
| Enrage allies when the player is hurt. | `5Armor_5Lgnd_FlwrEnrage_OnPlayerTakeDmg` | DLC effect; Talion integration not tested. |
| Increase nearby allies' damage and defense at the cost of half the player's maximum health. | `5Armor_5Lgnd_FlwrBoost_MinusOwnHP` | DLC effect; Talion integration not tested. |
| A nearby mercenary bodyguard sacrifices himself to prevent a lethal hit. | `5Armor_5Lgnd_MortalDmgRedirect` | Mercenary-specific; ordinary Orc-follower compatibility needs investigation. |
| Summon friendly spiders or ghuls after stealth kills. | `2Dagger_5Lgnd_StealthKill_SpawnSpiders`; `2Dagger_5Lgnd_StealthKill_SpawnGhoul` | Already adapted by this plugin for Fell Rider stealth/execution hits. |
| Slow time after a Brutalize kill. | `2Dagger_5Lgnd_SlowMo_OnBrutalStealth` | DLC effect; Talion integration not tested. |
| Restore all health on a stealth hit. | `2Dagger_4Epic_HPRefill_OnStealthAttack` | Hit trigger, not limited to kills. |
| Increase stealth damage but halve maximum health. | `2Dagger_5Legendary_SDmgUp_HPDown` | DLC effect; Talion integration not tested. |
| Increase damage for stealth attacks launched while gliding. | `2Dagger_4Epic_StealthFromGlide_DmgUp` | Baranor traversal trigger. |
| Brutalize victims produce a poison burst. | `2Dagger_4Epic_PoisonExplode_OnBrutalStealthKill` | DLC effect; Talion integration not tested. |
| Guarantee currency drops from stealth kills. | `2Dagger_4Epic_CoinDrop_OnStealthKill` | Distinct trigger, but main-game Marauder gear already has currency-drop mechanics. |
| Emit a stunning burst at low health. | `2Dagger_5Lgnd_StunAoE_OnLowHealth` | DLC effect; Talion integration not tested. |
| Vanish after using a Healing Elixir. | `2Dagger_5Lgnd_Invis_OnHealthPackUse` | Requires a replacement trigger for Talion. |
| Restore a Healing Elixir or poison ammunition on stealth attacks. | `2Dagger_4Epic_HPackRefill_OnStealthAtk`; `2Dagger_4Epic_PsnAmmoRefill_OnStealthAtk` | Two Baranor-resource bonuses. |
| Regenerate Might continuously, or only while health is low. | `1Sword_4Epic_MightRecover_OverTime`; `1Sword_5Lgnd_HPLow_MightRegen` | Two separate bonuses. |
| Increase Might earned per hit while at full health. | `1Sword_4Epic_MightGain_HPFull` | DLC effect; Talion integration not tested. |
| Increase Might earned per hit, but lose the whole meter on taking damage. | `1Sword_5Legendary_RiskyMight` | DLC effect; Talion integration not tested. |
| Increase melee damage when no allies are close. | `1Sword_5Legendary_DmgBoost_IfAlone` | DLC effect; Talion integration not tested. |
| Increase critical chance with Hitstreak, or while health is low. | `1Sword_4Epic_CritChance_HitstreakHigh`; `1Sword_4Epic_CritChance_HealthLow` | Two conditional bonuses; generic critical bonuses already exist in the main campaign. |
| Critical melee hits ignite or poison victims. | `1Sword_4Epic_Fire_On_M_Crit`; `1Sword_4Epic_Poison_On_M_Crit` | Different precise trigger; Talion already has other elemental weapon bonuses. |
| Cyclone produces a fire burst. | `1Sword_4Epic_ChainAoE_Ignite` | Baranor-specific attack. |
| Perfect counters produce a curse burst. | `4Shield_5Lgnd_Curse_OnPerfectCounter` | DLC effect; Talion integration not tested. |
| Shield bash freezes its victim. | `4Shield_4Epic_StunPunch_Freeze` | Would need a Talion trigger. |
| Gain an additional Last Chance. | `4Shield_5Lgnd_ExtraLastChance` | Main-game abilities already modify Last Chance, so this is a gear-form difference. |
| Regenerate health while gliding. | `4Shield_4Epic_HPRegen_WhileGliding` | DLC effect; Talion integration not tested. |
| Automatically consume a Healing Elixir to avert a lethal hit. | `4Shield_5Lgnd_AutoHPackUse` | Baranor resource system. |
| A Healing Elixir restores Might or heals nearby allies. | `1Sword_4Epic_MightGain_OnHPack`; `5Armor_4Epic_HealthPack_NearbyAllies` | Two bonuses requiring an adapted trigger on Talion. |
| Currency pickup heals the player or temporarily increases damage. | `5Armor_5Lgnd_Heal_PerCoin`; `5Armor_5Lgnd_DmgBoost_PerCoin` | The damage variant specifies 20 seconds. Similar pickup mechanics exist on main-game Marauder gear. |
| Steel bolts penetrate enemies. | `3Crossbow_4Epic_PiercingShot` | Baranor ammunition; bow adaptation needs investigation. |
| Steel bolts deal no immediate damage and explode after a delay. | `3Crossbow_5Legendary_DelayedExplosive` | DLC effect; Talion integration not tested. |
| Headshot kills cause delayed corpse explosions. | `3Crossbow_5Lgnd_HeadshotKill_Explode` | DLC effect; Talion integration not tested. |
| Headshots produce freezing bursts. | `3Crossbow_5Lgnd_Headshot_FreezeAoE` | DLC effect; Talion integration not tested. |
| Chained ranged kills explode heads and generate terror. | `3Crossbow_4Epic_HeadExplode_OnChainKill` | DLC effect; Talion integration not tested. |
| Pins also affect Ologs and beasts. | `3Crossbow_4Epic_PinOlogs` | DLC effect; Talion integration not tested. |
| Concussion bombs create a freezing blast or confuse/enrage victims into fighting each other. | `3Crossbow_4Epic_FreezeBombs`; `3Crossbow_5Lgnd_ConcBomb_InfightEnrage` | Two separate bomb upgrades. |
| Bombs also leave a mine. | `3Crossbow_5Lgnd_BombTraps` | DLC effect; Talion integration not tested. |
| Reduce Focus consumption during airborne shooting or chained kills. | `3Crossbow_4Epic_SlowFocus_AerialRanged`; `3Crossbow_4Epic_MoreChainShots` | Two bonuses; Talion skills already have some similar Focus mechanics. |
| Recover Focus on ranged hits or steel bolts on headshot kills. | `3Crossbow_4Epic_Focus_OnRangedHit`; `3Crossbow_4Epic_Ammo_OnHeadshotKill` | Resource/trigger variants, not wholly new mechanics. |

## Dormant or uncertain records

- `1Sword_5Lgnd_Invisible_OnExecute` has a real `ProcDef_Invis_OnExecute` →
  `Vanish` path. The plugin's Empress trial used that native effect; execution
  invisibility has now been removed at the user's request. Stealth-hit Vanish
  remains enabled pending a replacement choice.
- `2Dagger_5Lgnd_Invis_OnStealthKill` has a name/UI record but no Buff, Proc or
  variable-effect link in the inspected affix. Do not assume that merely
  registering this affix enables a working stealth-invisibility bonus.
- `5Armor_4Epic_FollowerLvlGain` advertises extra mission-completion levels, but
  has no obvious effect link in that affix. It needs a native consumer trace.
- Several Mithril/Gold/Bronze reward-named records advertise explosions,
  unlimited ammunition, currency-for-ammo or a follower sacrifice. Their names
  alone do not establish usable implementations; some have missing localized
  descriptions or only generic affix modifiers. They are not included as ready
  candidates above.
- `6Light_Beast_MightRegen_Mount` is the previously traced mount-stamina
  regeneration candidate. It is not a nearby-beast Might aura, and this catalogue
  does not establish that it was obtainable on shipped DLC gear.
- `5Cape_Light_StealthDamage_WhileInvis` is a data candidate for increased
  stealth damage during invisibility; ordinary gear-pool availability has not
  been established. It is not newly applied by this update.

## Candidates for a less extreme Empress bonus

The Brutalize-triggered time slowdown is the most distinctive modest alternative
to repeatable Vanish. A conditional critical bonus or increased damage while no
allies are nearby could also work without resetting enemy awareness. Values,
duration and cooldown should be chosen separately before implementing anything.
The Brutalize-kill slowdown is now implemented for Empress. Other catalogue
effects remain research candidates. See [mask attack rewards](MASK-ATTACK-REWARDS.md).
