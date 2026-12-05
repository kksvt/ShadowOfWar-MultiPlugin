#define _CRT_SECURE_NO_WARNINGS
#include "sow_entities.hpp"
#include "sow_summon_probe.hpp"
#include "sow_raise_dead_bridge.hpp"
#include "sow_ring_boost.hpp"
#include "sow_ring_might.hpp"
#include "sow_resurrection_weapons.hpp"
#include "sow_grunt_aggression.hpp"
#include "sow_gear_resurrection.hpp"
#include "sow_grunt_command.hpp"
#include "sow_close_command_attack.hpp"
#ifdef SOW_ENABLE_COMMAND_RAGE_RECOVERY
#include "sow_command_stall.hpp"
#endif
#include "sow_command_target_cooldown.hpp"
#include "sow_command_target_priority.hpp"
#include "sow_multi_skills.hpp"
#include "sow_defender_repair.hpp"
#include "sow_defender_flee_trace.hpp"
#include "sow_defender_morale.hpp"
#include "sow_defender_spawn_audit.hpp"
#include "sow_uruk_export.hpp"
#include "sow_wraith_burn.hpp"
#include "sow_wraith_burn_vulnerability.hpp"
#include "sow_wraith_burn_finishers.hpp"
#include "sow_wraith_burn_audit.hpp"
#include "sow_wraith_burn_fx_probe.hpp"
#include "sow_wraith_burn_blue.hpp"
#include "sow_elven_light_brand.hpp"
#include "sow_cheat_death.hpp"
#include "sow_plague_hood.hpp"
#include "sow_stormbringer_necromancy.hpp"
#include "sow_cheat_death_recovery.hpp"
#include "sow_mask_buffs.hpp"
#include "sow_empress_chains.hpp"
#include "sow_fell_rider.hpp"
#include "sow_fell_rider_rewards.hpp"
#include "sow_mask_attack_rewards.hpp"
#include "sow_empress_chain_carry.hpp"
#include "sow_army_orders.hpp"
#include "sow_nemesis_mission_audit.hpp"
#include "sow_nemesis_generation.hpp"
#include "sow_debug_commands.hpp"
#include "sow_recruit_levels.hpp"
#include "sow_trait_growth.hpp"
#include <polyhook2/Detour/x64Detour.hpp>
#include <polyhook2/Misc.hpp>
#include <memory>

namespace {
constexpr float gruntDamageMultiplier = 16.0f;
constexpr float wightDamageMultiplier = 16.0f;
constexpr bool debugPlayerInvincibility = false; // User disabled debug protection after testing.
constexpr bool includeOlogs = true;
constexpr bool doubleWights = true;
constexpr bool restoreRaiseDead = true;
constexpr bool cleanupOldGhosts = true;
constexpr int ringResurrectionMultiplier = 4;
constexpr bool ringBoostWithMask = true;
constexpr float ringMightPerAllyHit = 4.0f;
constexpr bool ringMightDiagnostics = false; // Preserve current project setting.
constexpr bool elementalResurrectedGrunts = true;
constexpr bool resurrectionWeaponDiagnostics = false; // Preserve current project setting.
constexpr bool aggressiveGrunts = true;
constexpr float gruntPostPlayDelayScale = 0.4f; // 60% shorter cooldown, all factions.
constexpr bool allowRevenantRunning = true;
constexpr bool gruntAggressionDiagnostics = false; // Preserve current project setting.
constexpr bool guaranteedArmorResurrection = true;
constexpr bool guaranteedUrfaelResurrection = true;
constexpr bool gearResurrectionDiagnostics = false; // Preserve current project setting.
constexpr bool enableGruntCommand = true;
constexpr bool multiEquipSkillUpgrades = true;
constexpr bool multiSkillDiagnostics = false;
constexpr bool enableWraithBurn = true; // Replace modified Raise Dead's resurrection with retained Wraith Burn.
constexpr int wraithBurnModifierKey = 'Y'; // Hold through your normal Raise Dead input/cast.
constexpr bool wraithBurnDiagnostics = false; // Wraith Burn completed; retain gameplay/FX ownership without audit spam.
constexpr bool enableElvenLightBrand = false; // User temporarily disabled branding.
// Cheating Death test preset; use -1 for native delay/chance.
constexpr bool enableCheatDeathTuning = true; // User temporarily disabled tuning to clean up the region.
constexpr bool enableDebugCommands = true; // Independent of automatic Cheating Death tuning; requires debug console.
constexpr float cheatDeathDelayMinutes = 2.0f;
constexpr float cheatDeathChancePercent = 100.0f;
constexpr bool repeatSpecialDeathScars = true;
constexpr bool cheatDeathDiagnostics = true;
constexpr bool fixPlagueBringerHood = true; // Preserve native role hood against the poison scar's empty helmet.
constexpr bool buffStormbringerNecromancy = true; // Future Stormbringer transformations: cursed skin + full necromancy.
constexpr bool restoreEmpressChainTraps = false; // Disabled after the unreliable chain-trap trial.
constexpr bool empressChainDiagnostics = false; // Mask buffs complete; optional chain-trap diagnostics disabled.
constexpr bool fellRiderBeastDomination = true; // Elven Light converts standard beasts instead of damaging them.
constexpr bool fellRiderBeastBonuses = true;
constexpr float fellRiderNearbyDamagePercent = 50.0f;
constexpr float fellRiderBeastRangeMetres = 20.0f; // Death rewards and living-beast damage aura.
constexpr float fellRiderSmallBeastWrath = 20.0f; // Graug/drake deaths fill the native meter.
constexpr bool fellRiderStackDamage = false; // Add the configured percentage per nearby living beast.
constexpr bool fellRiderWrathFeedback = true; // Native Wrath-meter pulse after an actual gain.
constexpr bool fellRiderAttackSummons = true; // Spiders on stealth hits, ghuls on execution hits.
constexpr bool empressBrutalizeSlowMo = true; // Native slowdown after a Brutalize kill; no extra invisibility.
constexpr unsigned empressExecutionElfshot = 3; // Per successful execution hit; 0 disables this bonus.
constexpr bool empressChainCarry = true;
constexpr bool empressDamageGlow = false; // Owned green outline marker; no spectral-model visibility changes.
constexpr float empressDamageGlowFill = 0.85f; // Native 1.1; lower reduces interior opacity/rim coverage. Range 0.05..2.
constexpr bool empressSwordGlow = true; // Cosmetic CurseSword weapon FX during the Empress damage bonus.
constexpr bool empressDamageDiagnostics = false; // Console chain state and native damage observations.
constexpr float empressChainSecondsPerKill = 5.0f;
constexpr float empressChainMaxSeconds = 30.0f;
constexpr float empressChainDamagePercent = -1.0f; // Per confirmed chain kill; -1 native rate (~33%), 0 disables bonus.
constexpr bool fellRiderDiagnostics = false; // Mask buffs complete; beast conversion/reward diagnostics disabled.
constexpr bool elvenLightBrandDiagnostics = false; // Completed and user-confirmed; diagnostics available when needed.
constexpr bool buffMaskOfTheEmpress = true; // Free Chain of Shadows, Wraith Execution and Wraith Chain Focus costs.
constexpr bool buffMaskOfTheGeneral = true; // Curse explosions on glaive hits and plain Elven Light.
constexpr bool maskBuffDiagnostics = false;
constexpr bool enableArmyLeaderCommands = true; // Owned main-campaign Warchiefs/Overlords; ranks are retained.
constexpr int missionAmbusherLimit = 6; // Ambush/Backup/Backup2 reinforcement slots, 2..20; -1 native.
constexpr bool armyOrderDiagnostics = true; // Temporary v2 test: group expansion and owned-leader gates.
constexpr bool allowRecruitHigherLevelCaptains = true;
constexpr int followerMaxLevel = 85; // Displayed follower level; -1 native character maximum; never exceeds that maximum.
constexpr bool recruitLevelDiagnostics = true; // Temporary verification; transition-only messages.
constexpr bool extendCaptainTraitGrowth = true;
constexpr unsigned captainTraitGrowthMaxLevel = 85; // Displayed level; native chances and trait eligibility retained.
constexpr bool restoreGarrisonTraitGrowth = true; // Existing living followers with missing progression; next level change.
constexpr bool traitGrowthDiagnostics = false; // One summary per native progression pass.
constexpr bool nemesisMissionDiagnostics = true; // Observation only; detailed background log in %TEMP%.
constexpr bool enableAutomaticNemesisMissions = true;
constexpr unsigned nemesisMissionTargetPerCategory = 5; // Power Struggle and Hunting, each; 1..12.
constexpr unsigned nemesisMissionMaxNewPerUpdate = 2; // Accepted ordinary additions per native pass; 1..4.
constexpr bool wraithBurnNativePoisonAndVulnerability = true; // Temporary fire/poison vulnerability to all sources.
constexpr float wraithBurnOneBarRangeMeters = 6.5f; // Radius, not diameter.
constexpr float wraithBurnTwoBarRangeMeters = 9.0f;
constexpr bool wraithBurnBlueFire = true; // Completed private blue palette for owned fire FX.
// Defender repair: only these three feature options are configurable.
constexpr bool enableDefenderRepair = false; // Local command trial; re-enable for imported defender repair.
constexpr bool forceTerrorPlayerOnFlaggedDefenders = true; // Also converts/removes immunities on flagged defenders.
constexpr bool defenderRepairDiagnostics = true;
constexpr bool enableUrukDump = true; // Independent read-only support export.
constexpr int urukDumpKey = VK_F8;
constexpr int gruntCommandKey = 'X';
constexpr int gruntRallyKey = 'Z'; // Approach player, no stealth modifier required.
constexpr bool gruntCommandRequireHeldStealthKey = true;
constexpr int gruntCommandStealthKey = VK_LSHIFT; // Match your own stealth binding.
constexpr bool gruntCommandDiagnostics = false;
constexpr bool forceCloseCommandAttack = true;
constexpr bool bypassCommandTargetCooldown = true;
constexpr bool prioritizeCommandTarget = true; // Experimental: consider the owned enemy first in native AI selection.
#ifdef SOW_ENABLE_COMMAND_RAGE_RECOVERY
constexpr bool releaseStalledCommandedGrunts = true; // Experimental; releases target priority before applying rage.
constexpr unsigned gruntCommandStallMs = 3000; // Milliseconds of observed idle time before release/enrage.
constexpr bool enrageReleasedCommandedGrunts = true;
#endif
constexpr bool gruntCommandConsole = false;
bool enableDebugConsole = true; // Preserve the current project's console option.

using DamageFn = float(__fastcall*)(__int64, __int64, char, bool*);
std::unique_ptr<PLH::x64Detour> damageHook;
std::uint64_t damageTrampoline = 0;
thread_local bool handlingDamage = false;

void LogFlaggedFleeState(sow::Address actor,sow::Address base,const char* event) {
    if(!defenderRepairDiagnostics)return;
    const auto inventory=sow::At<sow::Address>(actor,0x2348);
    static constexpr unsigned char hasSignature[]={0x48,0x83,0xec,0x28,0x48,0x8b,0xc1,0x48,0x85,0xd2,0x74,0x28};
    static constexpr unsigned char hashSignature[]={0x0f,0xb6,0x01,0x84,0xc0,0x74,0x27};
    static constexpr unsigned char findSignature[]={0x45,0x33,0xc9,0x4c,0x8b,0xd9,0x41,0x83,0xe8,0x01};
    if(!inventory.readable || !inventory.value ||
       (!sow::wraith_burn::hasHook && !sow::defender_repair::Signature(base+0x24DF7C,hasSignature)) ||
       !sow::defender_repair::Signature(base+0x423E70,hashSignature) ||
       !sow::defender_repair::Signature(base+0x278540,findSignature))return;
    using HasFn=bool(__fastcall*)(sow::Address,sow::Address);
    const auto has=reinterpret_cast<HasFn>(base+0x24DF7C);
    const auto state=[&](const char* name){
        const auto item=sow::ring_might::Lookup(0x2700530,name);
        return item?int(has(inventory.value,item)):-1;
    };
    const std::array<int,6> values={state("Item_Terror_General"),state("Fear_Terrified"),state("Script_Item_NoFleeRemoval"),
        state("Item_Inspired_Morale_Buff"),state("Item_Aura_ExtraMorale"),state("Item_Quirk_Fearless")};
    if(sow::defender_flee_trace::enabled){sow::defender_flee_trace::StateChanged(actor,event,values);return;}
    char message[384]{};
    std::snprintf(message,sizeof(message),"[DefenderFlee] event=%s actor=%p terrorGeneral=%d terrified=%d noFleeRemoval=%d inspiredMorale=%d moraleAura=%d fearlessItem=%d\n",
        event,reinterpret_cast<void*>(actor),values[0],values[1],values[2],values[3],values[4],values[5]);
    OutputDebugStringA(message);if(GetConsoleWindow()){sow::console::Write(message);}
}

float __fastcall DamageDetour(__int64 context, __int64 a2, char a3, bool* a4) {
    const auto original = PLH::FnCast(damageTrampoline, static_cast<DamageFn>(nullptr));
    if (handlingDamage) return original(context, a2, a3, a4);
    handlingDamage = true;
    const auto base = reinterpret_cast<sow::Address>(GetModuleHandleW(nullptr));
    const auto hit = sow::ReadDamageContext(static_cast<sow::Address>(context), base);
    sow::empress_chain_carry::Service(hit.source.stats);
    sow::empress_chain_carry::CalculationScope empressTrace(hit.source.stats);
    float damage = original(context, a2, a3, a4);
    sow::empress_chain_carry::ObserveDamage(hit.source.stats,hit.definitionPointer.value,damage,a3,empressTrace.trace);
    const bool positiveNativeDamage=std::isfinite(damage) && damage>0.0f;
    [[maybe_unused]] const bool playerTarget = hit.targetPointer.readable && hit.targetPointer.value &&
        (hit.target.type.Named("Player_Character") ||
         (hit.target.actor.readable && hit.target.actor.value &&
          hit.target.playerMarker.readable && hit.target.playerMarker.value == hit.target.actor.value));
    // Keep the native calculation and its side effects, preserving negative
    // damage (healing). Apply before logging the final damage to command tracing.
    const bool blockedDefender = enableDefenderRepair && sow::defender_repair::DamageBlocked(hit.source);
    bool suppressDamage=blockedDefender;
    if constexpr(debugPlayerInvincibility)suppressDamage=suppressDamage || playerTarget;
    if (suppressDamage && std::isfinite(damage) && damage > 0.0f) {
        damage = 0.0f;
        if(blockedDefender) {
            sow::defender_repair::Log("positive damage blocked from flagged actor",hit.source.member,"",true);
            LogFlaggedFleeState(hit.source.actor.value,base,"source-attack");
        }
    }
    else if (hit.ShouldBoostWight(damage)) damage *= wightDamageMultiplier;
    else if (hit.ShouldBoost(damage, includeOlogs)) damage *= gruntDamageMultiplier;
    if (!suppressDamage) damage = sow::fell_rider_rewards::Damage(hit.source.stats,damage);
    // A non-attacking Overlord never appears as a source. Observe registered
    // targets too, without changing their incoming damage or AI behavior.
    if(defenderRepairDiagnostics && positiveNativeDamage &&
       sow::defender_repair::DamageBlocked(hit.target) && hit.target.actor.value!=hit.source.actor.value)
        LogFlaggedFleeState(hit.target.actor.value,base,"target-hit");
    sow::grunt_command::OnDamageCalculation(hit.source.actor.value, hit.target.actor.value,
        damage, hit.definitionPointer.value, a3);
    handlingDamage = false;
    return damage;
}

bool RemoveDamageHook() {
    if (!damageHook) return true;
    if (!damageHook->unHook()) return false;
    damageHook.reset();
    return true;
}
}

// Inspect in a debugger if initialization fails; no console/logging hooks.
bool g_pluginHooksInstalled = false;
bool g_pluginHooksRemoved = true;

// Existing void entry points retained for the project's dllmain.cpp.
// Install/remove only with game threads quiescent. Initialization should be
// arranged by a loader outside DllMain's loader lock; see README.md.
void InitHooks() {
    if (sow::army_orders::installed || sow::army_orders::AnyHook()) return;
    if (sow::mask_buffs::installed || sow::mask_buffs::positionHook || sow::mask_buffs::formulaHook) return;
    if (sow::wraith_burn_audit::AnyHook()) return;
    if (sow::wraith_burn_blue::AnyHook()) return;
    if (sow::wraith_burn_fx_probe::AnyHook()) return;
    if (sow::wraith_burn::AnyHook()) return;
    if (sow::command_target_priority::hook || sow::command_target_cooldown::hook || damageHook || sow::defender_spawn_audit::hook || sow::defender_flee_trace::removeHook || sow::defender_repair::hook || sow::defender_repair::spawnHook || sow::summon_probe::actionHook ||
        sow::summon_probe::requestHook || sow::summon_probe::countHook ||
        sow::raise_dead_bridge::coreHook || sow::raise_dead_bridge::creationHook ||
        sow::ring_boost::limitHook || sow::ring_boost::radiusHook ||
        sow::ring_boost::tickHook || sow::ring_boost::processHook ||
        sow::ring_might::applyHook || sow::resurrection_weapons::constructorHook ||
        sow::resurrection_weapons::workerHook || sow::grunt_aggression::addHook ||
        sow::grunt_aggression::updateHook || sow::grunt_aggression::timerHook ||
        sow::gear_resurrection::installed || sow::grunt_command::buffHook ||
        sow::grunt_command::outlineHook || sow::grunt_command::updateHook ||
        sow::grunt_command::cleanupHook)
        return;
    if (enableDebugConsole) {
        if (!GetConsoleWindow() && !AllocConsole()) enableDebugConsole = false;
        else {
            if(!sow::console::Install())OutputDebugStringA("[Console] asynchronous writer unavailable; console output disabled\n");
            sow::console::Puts("Debug Console initialized; asynchronous output; text selection does not block game-thread logging");
        }
    }
    const auto base = reinterpret_cast<sow::Address>(GetModuleHandleW(nullptr));
    damageHook = std::make_unique<PLH::x64Detour>(base + sow::offset::calculateDamageRva,
        reinterpret_cast<std::uint64_t>(&DamageDetour), &damageTrampoline);
    if (!damageHook->hook()) { damageHook.reset();const bool stopped=sow::console::Remove();if(enableDebugConsole && stopped)FreeConsole();return; }
    if (debugPlayerInvincibility)
        sow::console::Puts("[DebugPlayer] calculated damage protection enabled");
    if (!sow::summon_probe::Install(doubleWights)) {
        RemoveDamageHook(); return;
    }
    if (!sow::raise_dead_bridge::Install(restoreRaiseDead, cleanupOldGhosts)) {
        sow::summon_probe::Remove(); RemoveDamageHook(); return;
    }
    if (!sow::ring_boost::Install(ringResurrectionMultiplier, ringBoostWithMask)) {
        sow::raise_dead_bridge::Remove(); sow::summon_probe::Remove();
        RemoveDamageHook(); return;
    }
    if (!sow::ring_might::Install(ringMightPerAllyHit, ringMightDiagnostics)) {
        sow::ring_boost::Remove(); sow::raise_dead_bridge::Remove();
        sow::summon_probe::Remove(); RemoveDamageHook(); return;
    }
    if (elementalResurrectedGrunts &&
        !sow::resurrection_weapons::Install(resurrectionWeaponDiagnostics)) {
        sow::ring_might::Remove(); sow::ring_boost::Remove();
        sow::raise_dead_bridge::Remove(); sow::summon_probe::Remove();
        RemoveDamageHook(); return;
    }
    if (aggressiveGrunts && !sow::grunt_aggression::Install(gruntPostPlayDelayScale,
        allowRevenantRunning, gruntAggressionDiagnostics)) {
        sow::resurrection_weapons::Remove(); sow::ring_might::Remove();
        sow::ring_boost::Remove(); sow::raise_dead_bridge::Remove();
        sow::summon_probe::Remove(); RemoveDamageHook(); return;
    }
    if (!sow::gear_resurrection::Install(guaranteedArmorResurrection,
        guaranteedUrfaelResurrection, gearResurrectionDiagnostics)) {
        sow::grunt_aggression::Remove(); sow::resurrection_weapons::Remove();
        sow::ring_might::Remove(); sow::ring_boost::Remove();
        sow::raise_dead_bridge::Remove(); sow::summon_probe::Remove();
        RemoveDamageHook(); return;
    }
    if (multiEquipSkillUpgrades) {
        sow::multi_skills::onActivated=&sow::resurrection_weapons::OnSkillActivated;
        const bool skills=sow::multi_skills::Install(multiSkillDiagnostics);
        sow::resurrection_weapons::multiSelection=skills;
        if(!skills) sow::console::Puts("[MultiSkills] installation failed; native selection retained");
    }
    // Optional command helpers retain independent failure handling.
    if (enableGruntCommand) sow::grunt_command::Install(gruntCommandKey, gruntCommandDiagnostics,
        gruntCommandRequireHeldStealthKey, gruntCommandStealthKey, gruntCommandConsole, gruntRallyKey);
    if constexpr(enableGruntCommand && prioritizeCommandTarget){
        sow::command_target_cooldown::Report(sow::command_target_priority::Install()?
            "target priority trial v1 installed; transient native selection promotion":
            "target priority trial unavailable; native selection retained");
    }
    if constexpr(enableGruntCommand && bypassCommandTargetCooldown) {
        sow::command_target_cooldown::Install();
    }
#ifdef SOW_ENABLE_COMMAND_RAGE_RECOVERY
    if constexpr(enableGruntCommand && releaseStalledCommandedGrunts)
        sow::command_stall::Install(true,enrageReleasedCommandedGrunts,gruntCommandStallMs);
#endif
    if constexpr(enableGruntCommand && forceCloseCommandAttack) {
        if(!sow::close_command_attack::Install(false))
            sow::console::Puts("[GruntCommand] close availability install failed; native behavior retained");
    }
    if (!sow::defender_repair::Install({enableDefenderRepair, defenderRepairDiagnostics, forceTerrorPlayerOnFlaggedDefenders}))
        sow::console::Puts("[DefenderRepair] installation failed; repair inactive");
    if constexpr(enableDefenderRepair) {
        if(sow::defender_repair::hook){
            const bool normalization=sow::defender_normalize::Install();
            if(!normalization)sow::console::Puts("[DefenderNormalize] initialization failed; structural fields unchanged");
            if(!sow::defender_spawn_audit::Install()){
                sow::defender_normalize::Remove();
                sow::console::Puts("[DefenderSpawnAudit] installation failed; normalization disabled; existing trait repair retained");
            }
        }
        if constexpr(defenderRepairDiagnostics) {
            if(!sow::defender_flee_trace::Install())
                sow::console::Puts("[DefenderTrace] inventory trace installation failed; basic flee observations retained");
        }
        if(!sow::defender_morale::Install(forceTerrorPlayerOnFlaggedDefenders, true))
            sow::console::Puts("[DefenderMorale] native cleanup initialization failed; inventory unchanged");
    }
    if(enableUrukDump){
        if((sow::defender_repair::hook || sow::grunt_command::updateHook) && sow::uruk_export::Install(true,urukDumpKey))
            sow::grunt_command::onPlayerUpdate=&sow::uruk_export::Poll;
        else sow::console::Puts("[UrukExport] unavailable; requires an active formatter or player-update hook");
    }
    if constexpr(enableWraithBurn) {
        if(!sow::wraith_burn::Install(wraithBurnModifierKey, wraithBurnDiagnostics,
            wraithBurnOneBarRangeMeters, wraithBurnTwoBarRangeMeters))
            sow::console::Puts("[WraithBurn] install failed; native resurrection retained");
        else {
            if constexpr(wraithBurnNativePoisonAndVulnerability) {
                if(!sow::wraith_burn_vulnerability::Install())
                    sow::console::Puts("[WraithBurn] native poison/vulnerability install failed; previous fire-only behavior retained");
                else if(!sow::wraith_burn_finishers::Install())
                    sow::console::Puts("[WraithBurn] ground-finisher retention unavailable; prior behavior retained");
            }
            if constexpr(wraithBurnDiagnostics) {
                if(!sow::wraith_burn_audit::Install())
                    sow::console::Puts("[WraithBurn] mask audit unavailable; gameplay retained");
            }
            if constexpr(wraithBurnBlueFire || wraithBurnDiagnostics) {
                if(!sow::wraith_burn_fx_probe::Install(!wraithBurnBlueFire))
                    sow::console::Puts("[WraithBurn] FX ownership tracking install failed; gameplay retained");
                else if constexpr(wraithBurnBlueFire) {
                    if(!sow::wraith_burn_blue::Install())
                        sow::console::Puts("[WraithBurn] blue palette install failed; fire-only gameplay retained");
                }
            }

        }
    }
    bool commandsRequested=enableDebugCommands && enableDebugConsole && sow::console::accepting.load();
    const auto deathSettings=sow::cheat_death::RuntimeConfig(enableCheatDeathTuning,commandsRequested,
        {true,cheatDeathDelayMinutes,cheatDeathChancePercent,repeatSpecialDeathScars,cheatDeathDiagnostics});
    if(!sow::cheat_death::Install(deathSettings))
        sow::console::Puts("[CheatDeath] install failed; native behavior retained");
    else if(deathSettings.enabled) {
        if(!sow::cheat_death_recovery::Install(enableCheatDeathTuning))
            sow::console::Puts("[CheatDeath] game-thread command/recovery service unavailable");
        else if constexpr(!enableCheatDeathTuning)
            sow::console::Puts("[SoWDebug] command hooks ready; ordinary Cheating Death remains native; automatic recovery/F10 disabled");
    }
    if(!sow::plague_hood::Install(base,fixPlagueBringerHood))
        sow::console::Puts("[PlagueHood] install failed; native item conflicts retained");
    if(!sow::stormbringer_necromancy::Install(base,buffStormbringerNecromancy))
        sow::console::Puts("[Stormbringer] install failed; native transformation retained");
    g_pluginHooksInstalled = true;
    g_pluginHooksRemoved = false;
    if constexpr(enableElvenLightBrand) {
        if(!sow::elven_light_brand::Install(elvenLightBrandDiagnostics))
            sow::console::Puts("[ElvenBrand] install failed; native Elven Light retained");
    }
    if(!sow::mask_buffs::Install(buffMaskOfTheEmpress,buffMaskOfTheGeneral,maskBuffDiagnostics))
        sow::console::Puts("[MaskBuffs] install failed; native mask behavior retained");
    if(!sow::fell_rider::Install(base,fellRiderBeastDomination || fellRiderBeastBonuses || fellRiderAttackSummons,fellRiderDiagnostics,fellRiderBeastDomination))
        sow::console::Puts("[FellRider] install failed; native Elven Light retained");
    if(!sow::fell_rider_rewards::Install(base,{fellRiderBeastBonuses,fellRiderNearbyDamagePercent,fellRiderBeastRangeMetres,fellRiderSmallBeastWrath,fellRiderStackDamage,fellRiderWrathFeedback},fellRiderDiagnostics))
        sow::console::Puts("[FellRiderRewards] install failed; beast bonuses unavailable");
    if(!sow::mask_attack_rewards::Install(base,{fellRiderAttackSummons,empressBrutalizeSlowMo && buffMaskOfTheEmpress,buffMaskOfTheEmpress?empressExecutionElfshot:0},maskBuffDiagnostics))
        sow::console::Puts("[MaskAttackRewards] install failed; existing mask bonuses retained");
    if(!sow::empress_chain_carry::Install(base,{empressChainCarry && buffMaskOfTheEmpress,empressChainSecondsPerKill,empressChainMaxSeconds,empressChainDamagePercent,empressDamageGlow,empressDamageGlowFill,empressSwordGlow},empressDamageDiagnostics))
        sow::console::Puts("[EmpressCarry] install failed; native chain damage retained");
    if(!sow::empress_chains::Install(base,restoreEmpressChainTraps && buffMaskOfTheEmpress,empressChainDiagnostics))
        sow::console::Puts("[EmpressChains] trial install failed; existing mask bonuses retained");
    if(!sow::army_orders::Install({enableArmyLeaderCommands,missionAmbusherLimit,armyOrderDiagnostics}))
        sow::console::Puts("[ArmyOrders] install failed; native army orders retained");
    if(!sow::recruit_levels::Install(allowRecruitHigherLevelCaptains,recruitLevelDiagnostics,followerMaxLevel))
        sow::console::Puts("[RecruitLevels] install failed; native level restrictions retained");
    if(!sow::trait_growth::Install(extendCaptainTraitGrowth,captainTraitGrowthMaxLevel,traitGrowthDiagnostics,restoreGarrisonTraitGrowth))
        sow::console::Puts("[TraitGrowth] install failed; native progression retained");
    if(!sow::mission_audit::Install(nemesisMissionDiagnostics))
        sow::console::Puts("[NemesisAudit] install failed; mission diagnostic unavailable");
    if(!sow::nemesis_generation::Install({enableAutomaticNemesisMissions,nemesisMissionTargetPerCategory,nemesisMissionMaxNewPerUpdate}))
        sow::console::Puts("[NemesisGeneration] install failed; native generation retained");
    if constexpr(enableDebugCommands) {
        if(commandsRequested && !sow::debug_commands::Install())
            sow::console::Puts("[SoWDebug] install failed; console commands unavailable");
    }


}

// The caller must prevent execution in all detours before removal/unloading.
void RemoveHooks() {
    const bool traitGrowth = sow::trait_growth::Remove();
    const bool recruitLevels = sow::recruit_levels::Remove();
    const bool debugCommands = sow::debug_commands::Remove();
    const bool missionGeneration = sow::nemesis_generation::Remove();
    const bool missionAudit = sow::mission_audit::Remove();
    const bool armyOrders = sow::army_orders::Remove();
    const bool empressChains = sow::empress_chains::Remove();
    const bool empressCarry = sow::empress_chain_carry::Remove();
    const bool maskAttackRewards = sow::mask_attack_rewards::Remove();
    const bool fellRiderRewards = sow::fell_rider_rewards::Remove();
    const bool fellRider = sow::fell_rider::Remove();
    const bool masks = sow::mask_buffs::Remove();
    const bool cheatDeathRecovery = sow::cheat_death_recovery::Remove();
    const bool plagueHood = sow::plague_hood::Remove();
    const bool stormbringer = sow::stormbringer_necromancy::Remove();
    const bool cheatDeath = sow::cheat_death::Remove();
    const bool elvenBrand = sow::elven_light_brand::Remove();
    const bool wraithAudit = sow::wraith_burn_audit::Remove();
    const bool wraithBlue = sow::wraith_burn_blue::Remove();
    const bool wraithFxProbe = sow::wraith_burn_fx_probe::Remove();
    const bool wraithFinishers = sow::wraith_burn_finishers::Remove();
    const bool wraithVulnerability = sow::wraith_burn_vulnerability::Remove();
    const bool wraithBurn = sow::wraith_burn::Remove();
    sow::grunt_command::onPlayerUpdate=nullptr;
    sow::uruk_export::Remove();
    const bool spawnAudit = sow::defender_spawn_audit::Remove();
    const bool normalization = sow::defender_normalize::Remove();
    const bool morale = sow::defender_morale::Remove();
    const bool fleeTrace = sow::defender_flee_trace::Remove();
    const bool defenderRepair = sow::defender_repair::Remove();
    const bool skills=sow::multi_skills::Remove();
    if(skills)sow::resurrection_weapons::multiSelection=false;
    const bool targetPriority=sow::command_target_priority::Remove();
    const bool targetCooldown=sow::command_target_cooldown::Remove();
    const bool closeAttack=sow::close_command_attack::Remove();
    const bool command = sow::grunt_command::Remove();
    const bool gear = sow::gear_resurrection::Remove();
    const bool aggression = sow::grunt_aggression::Remove();
    const bool weapons = sow::resurrection_weapons::Remove();
    const bool might = sow::ring_might::Remove();
    const bool ring = sow::ring_boost::Remove();
    const bool bridge = sow::raise_dead_bridge::Remove();
    const bool summon = sow::summon_probe::Remove();
    const bool damage = RemoveDamageHook();
    g_pluginHooksRemoved = traitGrowth && recruitLevels && debugCommands && missionGeneration && missionAudit && armyOrders && empressChains && empressCarry && maskAttackRewards && masks && fellRiderRewards && fellRider && cheatDeathRecovery && stormbringer && plagueHood && cheatDeath && elvenBrand && wraithAudit && wraithBlue && wraithFxProbe && wraithFinishers && wraithVulnerability && wraithBurn && spawnAudit && normalization && morale && fleeTrace && defenderRepair && skills && targetPriority && targetCooldown && closeAttack && command && gear && aggression && weapons && might && ring && bridge && summon && damage;
    const bool consoleStopped=sow::console::Remove();
    g_pluginHooksRemoved=g_pluginHooksRemoved && consoleStopped;
    if (g_pluginHooksRemoved) g_pluginHooksInstalled = false;
    if (enableDebugConsole && consoleStopped) FreeConsole();
}

// ExitProcess has already stopped the other threads. Close the std::thread
// handles without joining under DllMain's loader lock or invoking game cleanup.
// Explicit unload must instead call ShutdownSoWPlugin before FreeLibrary.
void AbandonWorkersOnProcessExit() noexcept {
    const auto abandon=[](std::thread& worker) noexcept {if(worker.joinable()){try{worker.detach();}catch(...){}}};
    abandon(sow::console::worker);
    abandon(sow::debug_commands::reader);abandon(sow::mission_audit::writer);
}
