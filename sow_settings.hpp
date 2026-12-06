#pragma once
#include <Windows.h>

// Startup defaults. Console commands change runtime state, not these values.
// Rebuild and restart after editing; optional rage recovery remains compile-time gated.
namespace sow::settings
{

namespace damage
{
inline constexpr float gruntDamageMultiplier = 16.0f;
inline constexpr float wightDamageMultiplier = 16.0f;
inline constexpr bool debugPlayerInvincibility = false; // User disabled debug protection after testing.
inline constexpr bool includeOlogs = true;
} // namespace damage

namespace hud
{
inline constexpr bool enableNativeDamageHud = true;
inline constexpr float damageHudOffsetY = -60.0f; // Relative to native counter; calibrated above the level label.
inline constexpr float damageHudTextSize = 20.0f; // Same $HydraHUD font, smaller than the hitstreak.
inline constexpr float damageHudOffsetX = -220.0f; // Centered over level/minimap; scales with the native HUD.
} // namespace hud

namespace undead
{
inline constexpr bool doubleWights = true;
inline constexpr bool restoreRaiseDead = true;
inline constexpr bool cleanupOldGhosts = true;
inline constexpr bool elementalResurrectedGrunts = true;
inline constexpr bool resurrectionWeaponDiagnostics = false; // Preserve current project setting.
inline constexpr bool guaranteedArmorResurrection = true;
inline constexpr bool guaranteedUrfaelResurrection = true;
inline constexpr bool gearResurrectionDiagnostics = false; // Preserve current project setting.
} // namespace undead

namespace gear::isildur
{
inline constexpr int ringResurrectionMultiplier = 4;
inline constexpr bool ringBoostWithMask = true;
inline constexpr float ringMightPerAllyHit = 4.0f;
inline constexpr bool ringMightDiagnostics = false; // Preserve current project setting.
} // namespace gear::isildur

namespace grunts
{
inline constexpr bool aggressiveGrunts = true;
inline constexpr float gruntPostPlayDelayScale = 0.4f; // 60% shorter cooldown, all factions.
inline constexpr bool allowRevenantRunning = true;
inline constexpr bool gruntAggressionDiagnostics = false; // Preserve current project setting.
} // namespace grunts

namespace commands
{
inline constexpr bool enableGruntCommand = true;
inline constexpr int gruntCommandKey = 'X';
inline constexpr int gruntRallyKey = 'Z'; // Approach player, no stealth modifier required.
inline constexpr bool gruntCommandRequireHeldStealthKey = true;
inline constexpr int gruntCommandStealthKey = VK_LSHIFT; // Match your own stealth binding.
inline constexpr bool gruntCommandDiagnostics = false;
inline constexpr bool forceCloseCommandAttack = true;
inline constexpr bool bypassCommandTargetCooldown = true;
inline constexpr bool prioritizeCommandTarget =
    true; // Experimental: consider the owned enemy first in native AI selection.
#ifdef SOW_ENABLE_COMMAND_RAGE_RECOVERY
inline constexpr bool releaseStalledCommandedGrunts =
    true; // Experimental; releases target priority before applying rage.
#endif
#ifdef SOW_ENABLE_COMMAND_RAGE_RECOVERY
inline constexpr unsigned gruntCommandStallMs =
    3000; // Milliseconds of observed idle time before release/enrage.
#endif
#ifdef SOW_ENABLE_COMMAND_RAGE_RECOVERY
inline constexpr bool enrageReleasedCommandedGrunts = true;
#endif
inline constexpr bool gruntCommandConsole = false;
} // namespace commands

namespace skills
{
inline constexpr bool multiEquipSkillUpgrades = true;
inline constexpr bool multiSkillDiagnostics = false;
inline constexpr bool enableElvenLightBrand = false; // User temporarily disabled branding.
inline constexpr bool elvenLightBrandDiagnostics =
    false; // Completed and user-confirmed; diagnostics available when needed.
} // namespace skills

namespace wraith_burn
{
inline constexpr bool enableWraithBurn =
    true; // Replace modified Raise Dead's resurrection with retained Wraith Burn.
inline constexpr int wraithBurnModifierKey = 'Y'; // Hold through your normal Raise Dead input/cast.
inline constexpr bool wraithBurnDiagnostics =
    false; // Wraith Burn completed; retain gameplay/FX ownership without audit spam.
inline constexpr bool wraithBurnNativePoisonAndVulnerability =
    true; // Temporary fire/poison vulnerability to all sources.
inline constexpr float wraithBurnOneBarRangeMeters = 6.5f; // Radius, not diameter.
inline constexpr float wraithBurnTwoBarRangeMeters = 9.0f;
inline constexpr bool wraithBurnBlueFire = true; // Completed private blue palette for owned fire FX.
} // namespace wraith_burn

namespace cheat_death
{
inline constexpr bool enableCheatDeathTuning = true; // Use -1 for native delay/chance below.
inline constexpr float cheatDeathDelayMinutes = 2.0f;
inline constexpr float cheatDeathChancePercent = -1.0f; // Native probability; delay/scar tuning stays enabled.
inline constexpr bool repeatSpecialDeathScars = true;
inline constexpr bool cheatDeathDiagnostics = true;
inline constexpr bool fixPlagueBringerHood =
    true; // Preserve native role hood against the poison scar's empty helmet.
inline constexpr bool buffStormbringerNecromancy =
    true; // Future Stormbringer transformations: cursed skin + full necromancy.
} // namespace cheat_death

namespace console
{
inline constexpr bool enableDebugCommands =
    true; // Independent of automatic Cheating Death tuning; requires debug console.
inline constexpr bool enableDebugConsole = true; // Preserve the current project's console option.
} // namespace console

namespace masks
{
inline constexpr bool buffMaskOfTheGeneral = true; // Curse explosions on glaive hits and plain Elven Light.
inline constexpr bool maskBuffDiagnostics = false;
} // namespace masks

namespace masks::empress
{
inline constexpr bool buffMaskOfTheEmpress =
    true; // Free Chain of Shadows, Wraith Execution and Wraith Chain Focus costs.
inline constexpr bool restoreEmpressChainTraps = false; // Disabled after the unreliable chain-trap trial.
inline constexpr bool empressChainDiagnostics =
    false; // Mask buffs complete; optional chain-trap diagnostics disabled.
inline constexpr bool empressBrutalizeSlowMo =
    true; // Native slowdown after a Brutalize kill; no extra invisibility.
inline constexpr unsigned empressExecutionElfshot = 3; // Per successful execution hit; 0 disables this bonus.
inline constexpr bool empressChainCarry = true;
inline constexpr bool empressDamageGlow =
    false; // Owned green outline marker; no spectral-model visibility changes.
inline constexpr float empressDamageGlowFill =
    0.85f; // Native 1.1; lower reduces interior opacity/rim coverage. Range 0.05..2.
inline constexpr bool empressSwordGlow =
    true; // Cosmetic CurseSword weapon FX during the Empress damage bonus.
inline constexpr bool empressDamageDiagnostics = false; // Console chain state and native damage observations.
inline constexpr float empressChainSecondsPerKill = 5.0f;
inline constexpr float empressChainMaxSeconds = 30.0f;
inline constexpr float empressChainDamagePercent =
    -1.0f; // Per confirmed chain kill; -1 native rate (~33%), 0 disables bonus.
inline constexpr float empressMaxDamageBonusPercent = 300.0f; // Added damage cap; -1 unlimited, 0 disables bonus.
} // namespace masks::empress

namespace masks::fell_rider
{
inline constexpr bool fellRiderBeastDomination =
    true; // Elven Light converts standard beasts instead of damaging them.
inline constexpr bool fellRiderBeastBonuses = true;
inline constexpr float fellRiderNearbyDamagePercent =
    100.0f; // Overall scale of the species weights; 100 = configured values.
inline constexpr float fellRiderMaxDamageBonusPercent = 300.0f; // Added damage cap after stacking/scale; -1 unlimited.
inline constexpr float fellRiderBeastRangeMetres =
    100.0f; // Living-beast damage aura and nearby death rewards.
inline constexpr float fellRiderSmallBeastDamagePercent = 5.0f; // Per ghul/spider.
inline constexpr float fellRiderCaragorDamagePercent = 15.0f;
inline constexpr float fellRiderGraugDamagePercent = 50.0f;
inline constexpr float fellRiderDrakeDamagePercent = 100.0f;
inline constexpr bool fellRiderSwordGlow = true; // Red sword/trail during the Fell Rider beast damage bonus.
inline constexpr float fellRiderSmallBeastWrath = 20.0f; // Graug/drake deaths fill the native meter.
inline constexpr bool fellRiderStackDamage = true;       // Add species weights for every nearby living beast.
inline constexpr bool fellRiderWrathFeedback = true;     // Native Wrath-meter pulse after an actual gain.
inline constexpr bool fellRiderAttackSummons = true;     // Spiders on stealth hits, ghuls on execution hits.
inline constexpr bool fellRiderDiagnostics =
    false; // Mask buffs complete; beast conversion/reward diagnostics disabled.
inline constexpr bool fellRiderDamageDiagnostics =
    true; // Aura composition/contributions and player damage before/after scaling.
} // namespace masks::fell_rider

namespace army
{
inline constexpr bool enableNemesisForgeTitles = true; // Offer all shipped Forge roles to new ordinary enemy Orcs.
inline constexpr float nemesisForgeChancePercent = 5.0f; // Total offer chance; console: forgeChance.
inline constexpr bool preventAllyBetrayal = true; // Ordinary main-campaign followers; explicit shunning remains available.
inline constexpr bool enableArmyLeaderCommands =
    true;                                      // Owned main-campaign Warchiefs/Overlords; ranks are retained.
inline constexpr int missionAmbusherLimit = 6; // Ambush/Backup/Backup2 reinforcement slots, 2..20; -1 native.
inline constexpr bool armyOrderDiagnostics =
    true; // Temporary v2 test: group expansion and owned-leader gates.
inline constexpr bool allowRecruitHigherLevelCaptains = true;
inline constexpr int followerMaxLevel =
    85; // Displayed follower level; -1 native character maximum; never exceeds that maximum.
inline constexpr bool recruitLevelDiagnostics = true; // Temporary verification; transition-only messages.
inline constexpr bool extendCaptainTraitGrowth = true;
inline constexpr unsigned captainTraitGrowthMaxLevel =
    85; // Displayed level; native chances and trait eligibility retained.
inline constexpr bool restoreGarrisonTraitGrowth =
    true; // Existing living followers with missing progression; next level change.
inline constexpr bool traitGrowthDiagnostics = false; // One summary per native progression pass.
} // namespace army

namespace nemesis
{
inline constexpr bool nemesisMissionDiagnostics =
    true; // Observation only; detailed background log in %TEMP%.
inline constexpr bool enableAutomaticNemesisMissions = true;
inline constexpr unsigned nemesisMissionTargetPerCategory = 5; // Power Struggle and Hunting, each; 1..12.
inline constexpr unsigned nemesisMissionMaxNewPerUpdate =
    2; // Accepted ordinary additions per native pass; 1..4.
} // namespace nemesis

namespace defenders
{
inline constexpr bool enableDefenderRepair =
    false; // Local command trial; re-enable for imported defender repair.
inline constexpr bool forceTerrorPlayerOnFlaggedDefenders =
    true; // Also converts/removes immunities on flagged defenders.
inline constexpr bool defenderRepairDiagnostics = true;
} // namespace defenders

namespace exports
{
inline constexpr bool enableUrukDump = true; // Independent read-only support export.
inline constexpr int urukDumpKey = VK_F8;
} // namespace exports
} // namespace sow::settings
