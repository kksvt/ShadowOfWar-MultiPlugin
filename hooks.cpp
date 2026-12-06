#define _CRT_SECURE_NO_WARNINGS
#include "sow_close_command_attack.hpp"
#include "sow_entities.hpp"
#include "sow_gear_resurrection.hpp"
#include "sow_grunt_aggression.hpp"
#include "sow_grunt_command.hpp"
#include "sow_hook_lifecycle.hpp"
#include "sow_raise_dead_bridge.hpp"
#include "sow_resurrection_weapons.hpp"
#include "sow_ring_boost.hpp"
#include "sow_ring_might.hpp"
#include "sow_settings.hpp"
#include "sow_summon_probe.hpp"
#ifdef SOW_ENABLE_COMMAND_RAGE_RECOVERY
#include "sow_command_stall.hpp"
#endif
#include "sow_army_orders.hpp"
#include "sow_ally_loyalty.hpp"
#include "sow_cheat_death.hpp"
#include "sow_cheat_death_recovery.hpp"
#include "sow_command_target_cooldown.hpp"
#include "sow_command_target_priority.hpp"
#include "sow_debug_commands.hpp"
#include "sow_defender_flee_trace.hpp"
#include "sow_defender_morale.hpp"
#include "sow_defender_repair.hpp"
#include "sow_defender_spawn_audit.hpp"
#include "sow_elven_light_brand.hpp"
#include "sow_empress_chain_carry.hpp"
#include "sow_damage_hud.hpp"
#include "sow_empress_chains.hpp"
#include "sow_fell_rider.hpp"
#include "sow_fell_rider_domination.hpp"
#include "sow_fell_rider_rewards.hpp"
#include "sow_fell_rider_kill_prediction.hpp"
#include "sow_mask_attack_rewards.hpp"
#include "sow_mask_buffs.hpp"
#include "sow_multi_skills.hpp"
#include "sow_nemesis_generation.hpp"
#include "sow_nemesis_mission_audit.hpp"
#include "sow_plague_hood.hpp"
#include "sow_recruit_levels.hpp"
#include "sow_stormbringer_necromancy.hpp"
#include "sow_trait_growth.hpp"
#include "sow_uruk_export.hpp"
#include "sow_wraith_burn.hpp"
#include "sow_wraith_burn_audit.hpp"
#include "sow_wraith_burn_blue.hpp"
#include "sow_wraith_burn_finishers.hpp"
#include "sow_wraith_burn_fx_probe.hpp"
#include "sow_wraith_burn_vulnerability.hpp"
#include <memory>
#include <polyhook2/Detour/x64Detour.hpp>
#include <polyhook2/Misc.hpp>

namespace
{
namespace cfg = sow::settings;

using DamageFn = float(__fastcall *)(__int64, __int64, char, bool *);
std::unique_ptr<PLH::x64Detour> damageHook;
std::uint64_t damageTrampoline = 0;
thread_local bool handlingDamage = false;

void LogFlaggedFleeState(sow::Address actor, sow::Address base, const char *event)
{
    if (!cfg::defenders::defenderRepairDiagnostics)
        return;
    const auto inventory = sow::At<sow::Address>(actor, 0x2348);
    static constexpr unsigned char hasSignature[] = {0x48, 0x83, 0xec, 0x28, 0x48, 0x8b,
                                                     0xc1, 0x48, 0x85, 0xd2, 0x74, 0x28};
    static constexpr unsigned char hashSignature[] = {0x0f, 0xb6, 0x01, 0x84, 0xc0, 0x74, 0x27};
    static constexpr unsigned char findSignature[] = {0x45, 0x33, 0xc9, 0x4c, 0x8b,
                                                      0xd9, 0x41, 0x83, 0xe8, 0x01};
    if (!inventory.readable || !inventory.value ||
        (!sow::wraith_burn::hasHook && !sow::defender_repair::Signature(base + 0x24DF7C, hasSignature)) ||
        !sow::defender_repair::Signature(base + 0x423E70, hashSignature) ||
        !sow::defender_repair::Signature(base + 0x278540, findSignature))
        return;
    using HasFn = bool(__fastcall *)(sow::Address, sow::Address);
    const auto has = reinterpret_cast<HasFn>(base + 0x24DF7C);
    const auto state = [&](const char *name) {
        const auto item = sow::ring_might::Lookup(0x2700530, name);
        return item ? int(has(inventory.value, item)) : -1;
    };
    const std::array<int, 6> values = {state("Item_Terror_General"),       state("Fear_Terrified"),
                                       state("Script_Item_NoFleeRemoval"), state("Item_Inspired_Morale_Buff"),
                                       state("Item_Aura_ExtraMorale"),     state("Item_Quirk_Fearless")};
    if (sow::defender_flee_trace::enabled)
    {
        sow::defender_flee_trace::StateChanged(actor, event, values);
        return;
    }
    char message[384]{};
    std::snprintf(message, sizeof(message),
                  "[DefenderFlee] event=%s actor=%p terrorGeneral=%d terrified=%d noFleeRemoval=%d "
                  "inspiredMorale=%d moraleAura=%d fearlessItem=%d\n",
                  event, reinterpret_cast<void *>(actor), values[0], values[1], values[2], values[3],
                  values[4], values[5]);
    OutputDebugStringA(message);
    if (GetConsoleWindow())
    {
        sow::console::Write(message);
    }
}

float __fastcall DamageDetour(__int64 context, __int64 a2, char a3, bool *a4)
{
    const auto original = PLH::FnCast(damageTrampoline, static_cast<DamageFn>(nullptr));
    if (handlingDamage)
        return original(context, a2, a3, a4);
    handlingDamage = true;
    const auto base = reinterpret_cast<sow::Address>(GetModuleHandleW(nullptr));
    const auto hit = sow::ReadDamageContext(static_cast<sow::Address>(context), base);
    sow::empress_chain_carry::Service(hit.source.stats);
    sow::empress_chain_carry::CalculationScope empressTrace(hit.source.stats);
    float damage = original(context, a2, a3, a4);
    sow::empress_chain_carry::ObserveDamage(hit.source.stats, hit.definitionPointer.value, damage, a3,
                                            empressTrace.trace);
    const bool positiveNativeDamage = std::isfinite(damage) && damage > 0.0f;
    [[maybe_unused]] const bool playerTarget =
        hit.targetPointer.readable && hit.targetPointer.value &&
        (hit.target.type.Named("Player_Character") ||
         (hit.target.actor.readable && hit.target.actor.value && hit.target.playerMarker.readable &&
          hit.target.playerMarker.value == hit.target.actor.value));
    // Keep the native calculation and its side effects, preserving negative
    // damage (healing). Apply before logging the final damage to command tracing.
    const bool blockedDefender =
        cfg::defenders::enableDefenderRepair && sow::defender_repair::DamageBlocked(hit.source);
    bool suppressDamage = blockedDefender;
    if constexpr (cfg::damage::debugPlayerInvincibility)
        suppressDamage = suppressDamage || playerTarget;
    if (suppressDamage && std::isfinite(damage) && damage > 0.0f)
    {
        damage = 0.0f;
        if (blockedDefender)
        {
            sow::defender_repair::Log("positive damage blocked from flagged actor", hit.source.member, "",
                                      true);
            LogFlaggedFleeState(hit.source.actor.value, base, "source-attack");
        }
    }
    else if (hit.ShouldBoostWight(damage))
        damage *= cfg::damage::wightDamageMultiplier;
    else if (hit.ShouldBoost(damage, cfg::damage::includeOlogs))
        damage *= cfg::damage::gruntDamageMultiplier;
    if (!suppressDamage)
        damage = sow::fell_rider_rewards::Damage(hit.source.stats, damage, hit.definitionPointer.value,
                                                 hit.target.stats);
    // A non-attacking Overlord never appears as a source. Observe registered
    // targets too, without changing their incoming damage or AI behavior.
    if (cfg::defenders::defenderRepairDiagnostics && positiveNativeDamage &&
        sow::defender_repair::DamageBlocked(hit.target) && hit.target.actor.value != hit.source.actor.value)
        LogFlaggedFleeState(hit.target.actor.value, base, "target-hit");
    sow::grunt_command::OnDamageCalculation(hit.source.actor.value, hit.target.actor.value, damage,
                                            hit.definitionPointer.value, a3);
    handlingDamage = false;
    return damage;
}

bool RemoveDamageHook()
{
    if (!damageHook)
        return true;
    if (!damageHook->unHook())
        return false;
    damageHook.reset();
    return true;
}

struct HookContext
{
    sow::Address base = 0;
    bool wraith = false, vulnerability = false, wraithFx = false, commands = false, death = false,
         recovery = false;
};
bool ownsConsole = false;
bool InstallConsole()
{
    if (!GetConsoleWindow())
    {
        if (!AllocConsole())
            return false;
        ownsConsole = true;
    }
    if (!sow::console::Install())
        return false;
    sow::console::Puts(
        "Debug Console initialized; asynchronous output; text selection does not block game-thread logging");
    return true;
}
bool RemoveConsole()
{
    if (!sow::console::Remove())
        return false;
    if (ownsConsole)
    {
        if (!FreeConsole())
            return false;
        ownsConsole = false;
    }
    return true;
}
bool RemoveMultiSkills()
{
    if (!sow::multi_skills::Remove())
        return false;
    sow::resurrection_weapons::multiSelection = false;
    if (sow::multi_skills::onActivated == &sow::resurrection_weapons::OnSkillActivated)
        sow::multi_skills::onActivated = nullptr;
    return true;
}
bool RemoveDefenderStructure()
{
    if (!sow::defender_spawn_audit::Remove())
        return false;
    return sow::defender_normalize::Remove();
}
bool RemoveExport()
{
    if (sow::grunt_command::onPlayerUpdate == &sow::uruk_export::Poll)
        sow::grunt_command::onPlayerUpdate = nullptr;
    sow::uruk_export::Remove();
    return true;
}
#ifdef SOW_ENABLE_COMMAND_RAGE_RECOVERY
bool RemoveCommandStall()
{
    sow::command_stall::Shutdown();
    if (sow::grunt_command::stallObserver == &sow::command_stall::Observe)
        sow::grunt_command::stallObserver = nullptr;
    if (sow::grunt_command::stallTick == &sow::command_stall::Tick)
        sow::grunt_command::stallTick = nullptr;
    if (sow::grunt_command::stallShutdown == &sow::command_stall::Shutdown)
        sow::grunt_command::stallShutdown = nullptr;
    return true;
}
#endif
void LifecycleReport(const char *name, const char *event) noexcept
{
    char text[320]{};
    std::snprintf(text, sizeof(text), "[Hooks] %s: %s\n", name, event);
    OutputDebugStringA(text);
    try
    {
        sow::console::Write(text);
    }
    catch (...)
    {
    }
}

// Installation order is also the dependency order. Required baseline failures
// roll back; optional failures retain baseline gameplay after local cleanup.
// Shutdown walks this same table backwards, stopping at an unsafe removal.
using HookStep = sow::lifecycle::Step<HookContext>;
const std::array hookSteps{
    HookStep{"Console",
             [](HookContext &) {
                 return InstallConsole();
             },
             &RemoveConsole, false,
             [](const HookContext &) {
                 return cfg::console::enableDebugConsole;
             }},
    HookStep{"Damage",
             [](HookContext &c) {
                 damageHook = std::make_unique<PLH::x64Detour>(c.base + sow::offset::calculateDamageRva,
                                                               reinterpret_cast<std::uint64_t>(&DamageDetour),
                                                               &damageTrampoline);
                 if (!damageHook->hook())
                 {
                     damageHook.reset();
                     return false;
                 }
                 if (cfg::damage::debugPlayerInvincibility)
                     sow::console::Puts("[DebugPlayer] calculated damage protection enabled");
                 return true;
             },
             &RemoveDamageHook, true, nullptr},
    HookStep{"Summons",
             [](HookContext &) {
                 return sow::summon_probe::Install(cfg::undead::doubleWights);
             },
             &sow::summon_probe::Remove, true, nullptr},
    HookStep{"Raise Dead bridge",
             [](HookContext &) {
                 return sow::raise_dead_bridge::Install(cfg::undead::restoreRaiseDead,
                                                        cfg::undead::cleanupOldGhosts);
             },
             &sow::raise_dead_bridge::Remove, true, nullptr},
    HookStep{"Ring resurrection",
             [](HookContext &) {
                 return sow::ring_boost::Install(cfg::gear::isildur::ringResurrectionMultiplier,
                                                 cfg::gear::isildur::ringBoostWithMask);
             },
             &sow::ring_boost::Remove, true, nullptr},
    HookStep{"Ring Might",
             [](HookContext &) {
                 return sow::ring_might::Install(cfg::gear::isildur::ringMightPerAllyHit,
                                                 cfg::gear::isildur::ringMightDiagnostics);
             },
             &sow::ring_might::Remove, true, nullptr},
    HookStep{"Resurrection weapons",
             [](HookContext &) {
                 return sow::resurrection_weapons::Install(cfg::undead::resurrectionWeaponDiagnostics);
             },
             &sow::resurrection_weapons::Remove, true,
             [](const HookContext &) {
                 return cfg::undead::elementalResurrectedGrunts;
             }},
    HookStep{"Grunt aggression",
             [](HookContext &) {
                 return sow::grunt_aggression::Install(cfg::grunts::gruntPostPlayDelayScale,
                                                       cfg::grunts::allowRevenantRunning,
                                                       cfg::grunts::gruntAggressionDiagnostics);
             },
             &sow::grunt_aggression::Remove, true,
             [](const HookContext &) {
                 return cfg::grunts::aggressiveGrunts;
             }},
    HookStep{"Gear resurrection",
             [](HookContext &) {
                 return sow::gear_resurrection::Install(cfg::undead::guaranteedArmorResurrection,
                                                        cfg::undead::guaranteedUrfaelResurrection,
                                                        cfg::undead::gearResurrectionDiagnostics);
             },
             &sow::gear_resurrection::Remove, true, nullptr},
    HookStep{"Multi-skills",
             [](HookContext &) {
                 sow::multi_skills::onActivated = &sow::resurrection_weapons::OnSkillActivated;
                 const bool ok = sow::multi_skills::Install(cfg::skills::multiSkillDiagnostics);
                 sow::resurrection_weapons::multiSelection = ok;
                 return ok;
             },
             &RemoveMultiSkills, false,
             [](const HookContext &) {
                 return cfg::skills::multiEquipSkillUpgrades;
             }},
    HookStep{"Grunt command",
             [](HookContext &) {
                 return sow::grunt_command::Install(
                     cfg::commands::gruntCommandKey, cfg::commands::gruntCommandDiagnostics,
                     cfg::commands::gruntCommandRequireHeldStealthKey, cfg::commands::gruntCommandStealthKey,
                     cfg::commands::gruntCommandConsole, cfg::commands::gruntRallyKey);
             },
             &sow::grunt_command::Remove, false,
             [](const HookContext &) {
                 return cfg::commands::enableGruntCommand;
             }},
    HookStep{"Target priority",
             [](HookContext &) {
                 const bool ok = sow::command_target_priority::Install();
                 sow::command_target_cooldown::Report(
                     ok ? "target priority trial v1 installed; transient native selection promotion"
                        : "target priority trial unavailable; native selection retained");
                 return ok;
             },
             &sow::command_target_priority::Remove, false,
             [](const HookContext &) {
                 return cfg::commands::enableGruntCommand && cfg::commands::prioritizeCommandTarget;
             }},
    HookStep{"Target cooldown",
             [](HookContext &) {
                 return sow::command_target_cooldown::Install();
             },
             &sow::command_target_cooldown::Remove, false,
             [](const HookContext &) {
                 return cfg::commands::enableGruntCommand && cfg::commands::bypassCommandTargetCooldown;
             }},
#ifdef SOW_ENABLE_COMMAND_RAGE_RECOVERY
    HookStep{"Command rage recovery",
             [](HookContext &) {
                 return sow::command_stall::Install(true, cfg::commands::enrageReleasedCommandedGrunts,
                                                    cfg::commands::gruntCommandStallMs);
             },
             &RemoveCommandStall, false,
             [](const HookContext &) {
                 return cfg::commands::enableGruntCommand && cfg::commands::releaseStalledCommandedGrunts;
             }},
#endif
    HookStep{"Close command attack",
             [](HookContext &) {
                 return sow::close_command_attack::Install(false);
             },
             &sow::close_command_attack::Remove, false,
             [](const HookContext &) {
                 return cfg::commands::enableGruntCommand && cfg::commands::forceCloseCommandAttack;
             }},
    HookStep{"Defender repair",
             [](HookContext &) {
                 return sow::defender_repair::Install({cfg::defenders::enableDefenderRepair,
                                                       cfg::defenders::defenderRepairDiagnostics,
                                                       cfg::defenders::forceTerrorPlayerOnFlaggedDefenders});
             },
             &sow::defender_repair::Remove, false, nullptr},
    HookStep{"Defender structure",
             [](HookContext &) {
                 const bool normalization = sow::defender_normalize::Install();
                 if (!normalization)
                     sow::console::Puts(
                         "[DefenderNormalize] initialization failed; structural fields unchanged");
                 return sow::defender_spawn_audit::Install();
             },
             &RemoveDefenderStructure, false,
             [](const HookContext &) {
                 return cfg::defenders::enableDefenderRepair && bool(sow::defender_repair::hook);
             }},
    HookStep{"Defender flee trace",
             [](HookContext &) {
                 return sow::defender_flee_trace::Install();
             },
             &sow::defender_flee_trace::Remove, false,
             [](const HookContext &) {
                 return cfg::defenders::enableDefenderRepair && cfg::defenders::defenderRepairDiagnostics;
             }},
    HookStep{"Defender morale",
             [](HookContext &) {
                 return sow::defender_morale::Install(cfg::defenders::forceTerrorPlayerOnFlaggedDefenders,
                                                      true);
             },
             &sow::defender_morale::Remove, false,
             [](const HookContext &) {
                 return cfg::defenders::enableDefenderRepair;
             }},
    HookStep{"Uruk export",
             [](HookContext &) {
                 if (!(sow::defender_repair::hook || sow::grunt_command::updateHook))
                     return false;
                 if (!sow::uruk_export::Install(true, cfg::exports::urukDumpKey))
                     return false;
                 sow::grunt_command::onPlayerUpdate = &sow::uruk_export::Poll;
                 return true;
             },
             &RemoveExport, false,
             [](const HookContext &) {
                 return cfg::exports::enableUrukDump;
             }},
    HookStep{"Wraith Burn",
             [](HookContext &c) {
                 c.wraith = sow::wraith_burn::Install(cfg::wraith_burn::wraithBurnModifierKey,
                                                      cfg::wraith_burn::wraithBurnDiagnostics,
                                                      cfg::wraith_burn::wraithBurnOneBarRangeMeters,
                                                      cfg::wraith_burn::wraithBurnTwoBarRangeMeters);
                 return c.wraith;
             },
             &sow::wraith_burn::Remove, false,
             [](const HookContext &) {
                 return cfg::wraith_burn::enableWraithBurn;
             }},
    HookStep{"Wraith vulnerability",
             [](HookContext &c) {
                 c.vulnerability = sow::wraith_burn_vulnerability::Install();
                 return c.vulnerability;
             },
             &sow::wraith_burn_vulnerability::Remove, false,
             [](const HookContext &c) {
                 return c.wraith && cfg::wraith_burn::wraithBurnNativePoisonAndVulnerability;
             }},
    HookStep{"Wraith finishers",
             [](HookContext &) {
                 return sow::wraith_burn_finishers::Install();
             },
             &sow::wraith_burn_finishers::Remove, false,
             [](const HookContext &c) {
                 return c.vulnerability;
             }},
    HookStep{"Wraith audit",
             [](HookContext &) {
                 return sow::wraith_burn_audit::Install();
             },
             &sow::wraith_burn_audit::Remove, false,
             [](const HookContext &c) {
                 return c.wraith && cfg::wraith_burn::wraithBurnDiagnostics;
             }},
    HookStep{"Wraith FX ownership",
             [](HookContext &c) {
                 c.wraithFx = sow::wraith_burn_fx_probe::Install(!cfg::wraith_burn::wraithBurnBlueFire);
                 return c.wraithFx;
             },
             &sow::wraith_burn_fx_probe::Remove, false,
             [](const HookContext &c) {
                 return c.wraith &&
                        (cfg::wraith_burn::wraithBurnBlueFire || cfg::wraith_burn::wraithBurnDiagnostics);
             }},
    HookStep{"Wraith blue palette",
             [](HookContext &) {
                 return sow::wraith_burn_blue::Install();
             },
             &sow::wraith_burn_blue::Remove, false,
             [](const HookContext &c) {
                 return c.wraithFx && cfg::wraith_burn::wraithBurnBlueFire;
             }},
    HookStep{"Cheating Death",
             [](HookContext &c) {
                 c.commands = cfg::console::enableDebugCommands && cfg::console::enableDebugConsole &&
                              sow::console::accepting.load();
                 const auto settings = sow::cheat_death::RuntimeConfig(
                     cfg::cheat_death::enableCheatDeathTuning, c.commands,
                     {true, cfg::cheat_death::cheatDeathDelayMinutes,
                      cfg::cheat_death::cheatDeathChancePercent, cfg::cheat_death::repeatSpecialDeathScars,
                      cfg::cheat_death::cheatDeathDiagnostics});
                 c.death = sow::cheat_death::Install(settings);
                 c.recovery = c.death && settings.enabled;
                 return c.death;
             },
             &sow::cheat_death::Remove, false, nullptr},
    HookStep{"Cheating Death recovery",
             [](HookContext &) {
                 const bool ok = sow::cheat_death_recovery::Install(cfg::cheat_death::enableCheatDeathTuning);
                 if (ok && !cfg::cheat_death::enableCheatDeathTuning)
                     sow::console::Puts("[SoWDebug] command hooks ready; ordinary Cheating Death remains "
                                        "native; automatic recovery/F10 disabled");
                 return ok;
             },
             &sow::cheat_death_recovery::Remove, false,
             [](const HookContext &c) {
                 return c.recovery;
             }},
    HookStep{"Plague hood",
             [](HookContext &c) {
                 return sow::plague_hood::Install(c.base, cfg::cheat_death::fixPlagueBringerHood);
             },
             &sow::plague_hood::Remove, false, nullptr},
    HookStep{"Stormbringer",
             [](HookContext &c) {
                 return sow::stormbringer_necromancy::Install(c.base,
                                                              cfg::cheat_death::buffStormbringerNecromancy);
             },
             &sow::stormbringer_necromancy::Remove, false, nullptr},
    HookStep{"Elven Light Brand",
             [](HookContext &) {
                 return sow::elven_light_brand::Install(cfg::skills::elvenLightBrandDiagnostics);
             },
             &sow::elven_light_brand::Remove, false,
             [](const HookContext &) {
                 return cfg::skills::enableElvenLightBrand;
             }},
    HookStep{"Mask buffs",
             [](HookContext &) {
                 return sow::mask_buffs::Install(cfg::masks::empress::buffMaskOfTheEmpress,
                                                 cfg::masks::buffMaskOfTheGeneral,
                                                 cfg::masks::maskBuffDiagnostics);
             },
             &sow::mask_buffs::Remove, false, nullptr},
    HookStep{"Fell Rider conversion",
             [](HookContext &c) {
                 return sow::fell_rider::Install(c.base,
                                                 cfg::masks::fell_rider::fellRiderBeastDomination ||
                                                     cfg::masks::fell_rider::fellRiderBeastBonuses ||
                                                     cfg::masks::fell_rider::fellRiderAttackSummons,
                                                 cfg::masks::fell_rider::fellRiderDiagnostics,
                                                 cfg::masks::fell_rider::fellRiderBeastDomination);
             },
             &sow::fell_rider::Remove, false, nullptr},
    HookStep{"Shared mask sword FX",
             [](HookContext &c) {
                 return sow::empress_sword_fx::Install(
                     c.base,
                     (cfg::masks::empress::empressSwordGlow && cfg::masks::empress::buffMaskOfTheEmpress) ||
                         (cfg::masks::fell_rider::fellRiderSwordGlow &&
                          cfg::masks::fell_rider::fellRiderBeastBonuses),
                     cfg::masks::empress::empressDamageDiagnostics ||
                         cfg::masks::fell_rider::fellRiderDiagnostics);
             },
             &sow::empress_sword_fx::Remove, false, nullptr},
    HookStep{"Fell Rider rewards",
             [](HookContext &c) {
                 return sow::fell_rider_rewards::Install(
                     c.base,
                     {cfg::masks::fell_rider::fellRiderBeastBonuses,
                      cfg::masks::fell_rider::fellRiderNearbyDamagePercent,
                      cfg::masks::fell_rider::fellRiderBeastRangeMetres,
                      cfg::masks::fell_rider::fellRiderSmallBeastWrath,
                      cfg::masks::fell_rider::fellRiderStackDamage,
                      cfg::masks::fell_rider::fellRiderWrathFeedback, true,
                      cfg::masks::fell_rider::fellRiderSmallBeastDamagePercent,
                      cfg::masks::fell_rider::fellRiderCaragorDamagePercent,
                      cfg::masks::fell_rider::fellRiderGraugDamagePercent,
                      cfg::masks::fell_rider::fellRiderDrakeDamagePercent,
                      cfg::masks::fell_rider::fellRiderSwordGlow,
                      cfg::masks::fell_rider::fellRiderBeastDomination,
                      cfg::masks::fell_rider::fellRiderMaxDamageBonusPercent},
                     cfg::masks::fell_rider::fellRiderDiagnostics,
                     cfg::masks::fell_rider::fellRiderDamageDiagnostics);
             },
             &sow::fell_rider_rewards::Remove, false, nullptr},
    HookStep{"Fell Rider kill prediction",
             [](HookContext &c) {
                 return sow::fell_rider_kill_prediction::Install(c.base);
             },
             &sow::fell_rider_kill_prediction::Remove, false,
             [](const HookContext &) {
                 return cfg::masks::fell_rider::fellRiderBeastBonuses && sow::fell_rider_rewards::installed;
             }},
    HookStep{"Mask attack rewards",
             [](HookContext &c) {
                 return sow::mask_attack_rewards::Install(c.base,
                                                          {cfg::masks::fell_rider::fellRiderAttackSummons,
                                                           cfg::masks::empress::empressBrutalizeSlowMo &&
                                                               cfg::masks::empress::buffMaskOfTheEmpress,
                                                           cfg::masks::empress::buffMaskOfTheEmpress
                                                               ? cfg::masks::empress::empressExecutionElfshot
                                                               : 0},
                                                          cfg::masks::maskBuffDiagnostics);
             },
             &sow::mask_attack_rewards::Remove, false, nullptr},
    HookStep{"Empress chain carry",
             [](HookContext &c) {
                 return sow::empress_chain_carry::Install(
                     c.base,
                     {cfg::masks::empress::empressChainCarry && cfg::masks::empress::buffMaskOfTheEmpress,
                      cfg::masks::empress::empressChainSecondsPerKill,
                      cfg::masks::empress::empressChainMaxSeconds,
                      cfg::masks::empress::empressChainDamagePercent, cfg::masks::empress::empressDamageGlow,
                      cfg::masks::empress::empressDamageGlowFill, cfg::masks::empress::empressSwordGlow,
                      cfg::masks::empress::empressMaxDamageBonusPercent},
                     cfg::masks::empress::empressDamageDiagnostics);
             },
             &sow::empress_chain_carry::Remove, false, nullptr},
    HookStep{"Fell Rider domination",
             [](HookContext &c) {
                 return sow::fell_rider_domination::Install(c.base,
                                                            cfg::masks::fell_rider::fellRiderBeastDomination);
             },
             &sow::fell_rider_domination::Remove, false, nullptr},
    HookStep{"Empress chain traps",
             [](HookContext &c) {
                 return sow::empress_chains::Install(c.base,
                                                     cfg::masks::empress::restoreEmpressChainTraps &&
                                                         cfg::masks::empress::buffMaskOfTheEmpress,
                                                     cfg::masks::empress::empressChainDiagnostics);
             },
             &sow::empress_chains::Remove, false, nullptr},
    HookStep{"Ally loyalty",
             [](HookContext &c) { return sow::ally_loyalty::Install(c.base, cfg::army::preventAllyBetrayal); },
             &sow::ally_loyalty::Remove, false},
    HookStep{"Army orders",
             [](HookContext &) {
                 return sow::army_orders::Install({cfg::army::enableArmyLeaderCommands,
                                                   cfg::army::missionAmbusherLimit,
                                                   cfg::army::armyOrderDiagnostics});
             },
             &sow::army_orders::Remove, false, nullptr},
    HookStep{"Recruit levels",
             [](HookContext &) {
                 return sow::recruit_levels::Install(cfg::army::allowRecruitHigherLevelCaptains,
                                                     cfg::army::recruitLevelDiagnostics,
                                                     cfg::army::followerMaxLevel);
             },
             &sow::recruit_levels::Remove, false, nullptr},
    HookStep{"Trait growth",
             [](HookContext &) {
                 return sow::trait_growth::Install(
                     cfg::army::extendCaptainTraitGrowth, cfg::army::captainTraitGrowthMaxLevel,
                     cfg::army::traitGrowthDiagnostics, cfg::army::restoreGarrisonTraitGrowth);
             },
             &sow::trait_growth::Remove, false, nullptr},
    HookStep{"Nemesis audit",
             [](HookContext &) {
                 return sow::mission_audit::Install(cfg::nemesis::nemesisMissionDiagnostics);
             },
             &sow::mission_audit::Remove, false, nullptr},
    HookStep{"Nemesis generation",
             [](HookContext &) {
                 return sow::nemesis_generation::Install({cfg::nemesis::enableAutomaticNemesisMissions,
                                                          cfg::nemesis::nemesisMissionTargetPerCategory,
                                                          cfg::nemesis::nemesisMissionMaxNewPerUpdate});
             },
             &sow::nemesis_generation::Remove, false, nullptr},
    HookStep{"Native damage HUD",
             [](HookContext &c) {
                 return sow::damage_hud::Install(c.base,{cfg::hud::enableNativeDamageHud,
                     cfg::hud::damageHudOffsetY,cfg::hud::damageHudTextSize,cfg::hud::damageHudOffsetX});
             },
             &sow::damage_hud::Remove, false, nullptr},
    HookStep{"Debug commands",
             [](HookContext &) {
                 return sow::debug_commands::Install();
             },
             &sow::debug_commands::Remove, false,
             [](const HookContext &c) {
                 return c.commands;
             }},
};
sow::lifecycle::Registry hookRegistry(hookSteps, &LifecycleReport);
} // namespace

bool g_pluginHooksInstalled = false;
bool g_pluginHooksRemoved = true;

// Call outside DllMain with game threads quiescent; public ABI unchanged.
void InitHooks()
{
    HookContext context{reinterpret_cast<sow::Address>(GetModuleHandleW(nullptr))};
    g_pluginHooksInstalled = hookRegistry.Install(context);
    g_pluginHooksRemoved = !hookRegistry.AnyActive();
}
void RemoveHooks()
{
    g_pluginHooksRemoved = hookRegistry.Remove();
    g_pluginHooksInstalled = false;
}

// ExitProcess has already stopped the other threads. Close the std::thread
// handles without joining under DllMain's loader lock or invoking game cleanup.
// Explicit unload must instead call ShutdownSoWPlugin before FreeLibrary.
void AbandonWorkersOnProcessExit() noexcept
{
    const auto abandon = [](std::thread &worker) noexcept {
        if (worker.joinable())
        {
            try
            {
                worker.detach();
            }
            catch (...)
            {
            }
        }
    };
    abandon(sow::console::worker);
    abandon(sow::debug_commands::reader);
    abandon(sow::mission_audit::writer);
}
