#pragma once
// Retained GroundKillAoE effect selected during native Raise Dead. The mask's
// mask cleanup AOE is replaced on modified casts; mask wight requests are suppressed.
// No animation hooks, inventory grants, record writes or early native calls.
#include "sow_raise_dead_bridge.hpp"
#include "sow_summon_probe.hpp"
#include "sow_ring_boost.hpp"
#include "sow_ring_might.hpp"
#include "sow_query_gateway.hpp"
#include <cstdio>
#include <cstdarg>
#include <mutex>
#include <intrin.h>

namespace sow::wraith_burn {
using HasFn = bool(__fastcall*)(Address, Address);
using LookupFn = Address(*)(Address, const char*);
using PlayerFn = Address(*)(Address);
using HeldFn = bool(*)();
// Native 105704 consumes seven integer/pointer argument slots; 10527C takes
// its duration in XMM2. Preserve the full signatures, including stack arguments.
using ApplyStateFn = void(__fastcall*)(Address, Address, Address, Address, Address, Address, Address);
using AddFlagFn = void(__fastcall*)(Address, Address, float);
using SiblingFn = Address(*)(Address, const char*);
using ManagerFn = bool(*)(Address);
using HitFn = bool(__fastcall*)(Address, Address, Address, Address, char, char);
using RecordGetterFn = Address(__fastcall*)(Address);
using StateOnlyFn = bool(__fastcall*)(Address);
using HitObserverFn = bool(*)(Address, Address, Address, Address, char, char, HitFn);
inline HitObserverFn onHitDispatch = nullptr;
// Gameplay continuation is independent of optional diagnostic observers.
inline HitObserverFn gameplayHit = nullptr;
inline void (*onHitScope)(Address, Address, Address, bool) = nullptr;
inline void (*onNativeFireApplied)(Address) = nullptr;
inline bool (*suppressImmunityItem)(Address, Address) = nullptr;
// Optional continuation shares this detour; it must forward all seven slots
// except an explicitly recognized secondary state request.
using StateContinuationFn = void(*)(Address, Address, Address, Address, Address, Address, Address, ApplyStateFn);
inline StateContinuationFn stateContinuation = nullptr;
inline bool nativeWraithFire = false;
inline std::unique_ptr<PLH::x64Detour> hitHook, stateOnlyHook;
inline std::uint64_t hitTrampoline = 0, stateOnlyTrampoline = 0;
inline HitFn originalHit = nullptr;
inline StateOnlyFn originalStateOnly = nullptr;
inline RecordGetterFn tickAttack = nullptr, attackCore = nullptr;
inline Address stateOnlyBase = 0;
// Optional state-only client. It shares the existing dispatch/property detours;
// it must retain native true results and scope any exception to its own hits.
using ExternalStatePolicy=bool(*)(Address,Address,Address,Address,Address,bool);
inline ExternalStatePolicy externalStatePolicy=nullptr;
inline bool externalOwnsStateHooks=false;
struct ExternalHitScope {Address source=0,target=0,tick=0;};
inline thread_local ExternalHitScope externalHit{};
inline std::unique_ptr<PLH::x64Detour> hasHook, stateHook, flagHook;
inline std::uint64_t hasTrampoline = 0, stateTrampoline = 0, flagTrampoline = 0;
inline HasFn originalHas = nullptr;
inline QueryGateway hasGateway;
inline ApplyStateFn originalState = nullptr;
inline AddFlagFn originalFlag = nullptr;
inline int modifierKey = VK_F7;
inline bool diagnostics = true, installed = false;
inline float oneBarRadiusUnits = 650.0f, twoBarRadiusUnits = 900.0f;
// Configure while inactive. Public settings use metres; native units are cm.
inline bool ConfigureRanges(float oneBarMetres, float twoBarMetres) {
    const float one = oneBarMetres * 100.0f, two = twoBarMetres * 100.0f;
    if (!std::isfinite(oneBarMetres) || !std::isfinite(twoBarMetres) ||
        !std::isfinite(one) || !std::isfinite(two) || one <= 0 || two <= 0) return false;
    oneBarRadiusUnits = one; twoBarRadiusUnits = two;
    return true;
}
inline std::mutex logMutex, castMutex;
inline thread_local bool creating = false;
inline thread_local Address allowedInventory = 0, allowedItem = 0;
inline thread_local unsigned* gateCounter = nullptr;
inline thread_local Address effectSource = 0, fireStateManager = 0;
inline thread_local unsigned* fireCounter = nullptr;
inline thread_local bool* applicationFire = nullptr;
inline thread_local Address radiusTick = 0;
inline thread_local float fullRadius = 0;
// Optional visual continuation, called only after this application's native
// flag insertion returned. Visual installation/removal requires quiescence.
inline void (*onFireApplied)(Address manager) = nullptr;
// Observation around an exact tracked legacy application; entering precedes
// native processing so synchronous state-FX creation can be correlated too.
inline void (*onStateApplication)(Address manager, bool entering, bool changed) = nullptr;
// Optional passive observer around a validated tracked tick. No return value
// participates in gameplay. Runs inside the existing native tick scope.
inline void (*onTickObservation)(bool entering, Address aoe, Address tick, Address position) = nullptr;

// Passive diagnostics independent of the tick TLS scope. These do not take
// part in substitution, ownership or gameplay decisions.
inline void (*onDiagnosticState)(Address, Address, Address, Address, bool) = nullptr;
inline void (*onDiagnosticFlag)(Address, Address, Address) = nullptr;

inline void Log(const char* format, ...) {
    if (!diagnostics) return;
    char body[512]{}, line[560]{};
    va_list args; va_start(args, format);
    vsnprintf(body, sizeof(body), format, args); va_end(args);
    std::snprintf(line, sizeof(line), "[WraithBurn] %s\n", body);
    std::lock_guard<std::mutex> lock(logMutex);
    OutputDebugStringA(line);
    if (GetConsoleWindow()) { sow::console::Write(line);  }
    char path[MAX_PATH]{};
    const DWORD size = GetTempPathA(MAX_PATH, path);
    constexpr char suffix[] = "SoW-WraithBurn.log";
    if (!size || size + sizeof(suffix) > MAX_PATH) return;
    std::memcpy(path + size, suffix, sizeof(suffix));
    FILE* file = nullptr;
    if (fopen_s(&file, path, "a") == 0 && file) { std::fputs(line, file); std::fclose(file); }
}

inline Address PlayerInventory(Address stats) {
    if (!ring_might::IsPlayer(stats)) return 0;
    const auto actor = At<Address>(stats, 0x28);
    const auto back = At<Address>(actor.value, 0x26A8);
    const auto inventory = At<Address>(actor.value, 0x2348);
    return back.readable && back.value == stats && inventory.readable ? inventory.value : 0;
}
inline bool Held() {
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    return pid == GetCurrentProcessId() && (GetAsyncKeyState(modifierKey) & 0x8000) != 0;
}
inline LookupFn lookup = &ring_might::Lookup;
inline PlayerFn playerInventory = &PlayerInventory;
inline HeldFn held = &Held;

inline Address LookupSibling(Address record, const char* name) {
    // Both state flags must belong to the same native record table. Resolving
    // through that owner avoids retaining a heap pointer across world reloads.
    const auto owner = At<Address>(record, 0x18);
    const auto count = At<unsigned>(owner.value, 0x28);
    const auto entries = At<Address>(owner.value, 0x38);
    if (!owner.readable || !owner.value || !count.readable || !count.value ||
        count.value > 1000000 || !entries.readable || !entries.value) return 0;
    const auto base = ring_might::Base();
    using Hash = std::uint32_t(__fastcall*)(const char*, Address, unsigned);
    using Find = Address(__fastcall*)(Address, const std::uint32_t*, unsigned);
    const auto hash = reinterpret_cast<Hash>(base + 0x423E70)(name, 0, 0);
    const auto result = reinterpret_cast<Find>(base + 0x278540)(entries.value, &hash, count.value);
    return At<Address>(result, 0x18).value == owner.value && ReadRecord(result).Named(name) ? result : 0;
}
inline bool LiveStateManager(Address manager) {
    const auto stats = At<Address>(manager, 0x18);
    const auto actor = At<Address>(stats.value, 0x28);
    const auto back = At<Address>(actor.value, 0x26A8);
    const auto state = At<Address>(stats.value, 0x2F0);
    return manager && stats.readable && stats.value && actor.readable && actor.value &&
        back.readable && back.value == stats.value && state.readable && state.value == manager;
}
inline SiblingFn sibling = &LookupSibling;
inline ManagerFn liveStateManager = &LiveStateManager;
inline bool AnyHook() { return hasHook || stateHook || flagHook || hitHook || stateOnlyHook; }

inline void __fastcall ApplyState(Address manager, Address applied, Address source,
    Address attack, Address fifth, Address sixth, Address seventh) {
    const auto diagnosticObserver = diagnostics ? onDiagnosticState : nullptr;
    if (diagnosticObserver) diagnosticObserver(manager, applied, source, attack, true);
    const auto previous = fireStateManager;
    // Clear even a nested unrelated application, including other balefire procs.
    const bool ours = effectSource && source == effectSource &&
        ReadRecord(applied).Named("Wraith_OnFire_OnGround_100Pct_long") && liveStateManager(manager);
    fireStateManager = ours ? manager : 0;
    bool changed = false;
    const auto previousApplication = applicationFire;
    applicationFire = ours ? &changed : nullptr;
    struct Restore {
        Address previous; bool* application;
        ~Restore() { fireStateManager = previous; applicationFire = application; }
    } restore{previous, previousApplication};
    const auto observer = onStateApplication;
    if (ours && observer) observer(manager, true, false);
    if (stateContinuation) stateContinuation(manager, applied, source, attack, fifth, sixth, seventh, originalState);
    else originalState(manager, applied, source, attack, fifth, sixth, seventh);
    if (ours && observer) observer(manager, false, changed);
    if (ours && changed && nativeWraithFire && onNativeFireApplied) onNativeFireApplied(manager);
    if (ours && changed && onFireApplied) onFireApplied(manager);
    if (diagnosticObserver) diagnosticObserver(manager, applied, source, attack, false);
}
inline void __fastcall AddFlag(Address manager, Address flag, float duration) {
    const auto requestedFlag = flag;
    if (effectSource && fireStateManager && manager == fireStateManager &&
        ReadRecord(flag).Named("Wraith_OnFire_KnockedDown")) {
        const auto stats=At<Address>(manager,0x18).value;
        const bool olog=nativeWraithFire && ReadRecord(At<Address>(stats,0x60).value).Named("OlogHai_Infantry");
        // OlogHai setup allows standing Wraith fire, but not its KD variant.
        // Resolve within the same flag table; never force an unsupported state.
        const char* wanted=nativeWraithFire?(olog?"Wraith_OnFire":"Wraith_OnFire_KnockedDown"):"OnFire_KnockedDown";
        const auto normal=(nativeWraithFire && !olog)?flag:sibling(flag,wanted);
        if (normal && ReadRecord(normal).Named(wanted)) {
            flag = normal;
            if (applicationFire) *applicationFire = true;
            if (fireCounter) ++*fireCounter;
            if(olog)Log("Olog ignition routed to Wraith_OnFire; native duration=%.3f",duration);
        }
    }
    // Retain the native duration calculated from the original applied record,
    // including overrides, rather than copying a shorter unrelated fire record.
    originalFlag(manager, flag, duration);
    if (diagnostics && onDiagnosticFlag) onDiagnosticFlag(manager, requestedFlag, flag);
}

inline unsigned Level(const Record& active, const Record& aoe) {
    constexpr const char* suffixes[] = {"", "_Fear", "_Bigger", "_Bigger_Fear", "_Ghosts", "_Ghosts_Fear"};
    for (unsigned level = 1; level <= 2; ++level) {
        for (unsigned variant = 0; variant < std::size(suffixes); ++variant) {
            char root[80]{};
            std::snprintf(root, sizeof(root), "NecroAoE_Attack_Lvl%u%s", level, suffixes[variant]);
            if (!active.Named(root)) continue;
            // Common direct AOE, also used by the bridge's added resurrection.
            if (aoe.Named("PC_NecroAoE_Lvl1")) return level == 1 ? 1u : 3u;
            // A modified mask cast becomes one burn request, bypassing cleanup
            // and the bridge's additional resurrection request entirely.
            if (variant >= 4) return aoe.Named("PC_Kill_OldSummonedGhosts") ? (level == 1 ? 1u : 3u) : 0u;
            if (aoe.Named("PC_NecroAoE_Named") || aoe.Named("PC_NecroAoE_Named_Fear"))
                return level == 1 ? 1u : 3u;
            // Exact outputs from the four shipped resurrection AOE pickers.
            for (const auto* target : {"MoreUruk", "RaiseOlogs", "RaiseMonsters"}) {
                for (const auto* fear : {"", "_Fear"}) {
                    char name[96]{};
                    std::snprintf(name, sizeof(name), "PC_NecroAoE_%s_Lvl%u%s%s",
                        target, level, variant == 2 || variant == 3 ? "_Bigger" : "", fear);
                    if (aoe.Named(name)) return level == 1 ? 1u : 3u;
                }
            }
            return 0;
        }
    }
    return 0;
}
inline bool SuppressMaskWight(Address action, Address summon, Address stats, Address actor) {
    if (!held() || !summon_probe::IsWightRequest(action, summon, stats, actor) || !playerInventory(stats)) return false;
    const auto active = ReadRecord(At<Address>(stats, 0xE0).value);
    const auto actionName = ReadRecord(action);
    for (unsigned level = 0; level < 2; ++level) {
        if (!raise_dead_bridge::IsGhost(active, level) ||
            !actionName.Named(level == 0 ? "PC_Summon_Gondorians_Undead_NecroAoE_Lvl1" :
                "PC_Summon_Gondorians_Undead_NecroAoE_Lvl2")) continue;
        // Preflight the same prerequisites as Create. Missing burn records
        // leave native summons available rather than suppressing them blindly.
        return lookup(0x2700530, "PS_GroundKillAoE") &&
            lookup(0x27008F0, level == 0 ? "GroundKillAoE_Lvl1" : "GroundKillAoE_Lvl3");
    }
    return false;
}
inline bool GroundTick(const Record& tick) {
    if (!tick.nameComplete) return false;
    constexpr const char* prefixes[] = {
        "GroundKillAoE_HC_Low_T", "GroundKillAoE_HC_Medium_T", "GroundKillAoE_HC_High_T"
    };
    for (const auto* prefix : prefixes) {
        const auto length = std::strlen(prefix);
        if (std::strncmp(tick.name.data(), prefix, length) == 0 &&
            tick.name[length] >= '1' && tick.name[length] <= '9' && tick.name[length + 1] == '\0') return true;
    }
    return false;
}
struct Scope {
    Address inventory = allowedInventory, item = allowedItem;
    unsigned* counter = gateCounter;
    Address source = effectSource;
    unsigned* changes = fireCounter;
    Address previousRadiusTick = radiusTick;
    float previousRadius = fullRadius;
    Scope(Address inv, Address record, unsigned* count, Address caster = 0, unsigned* redirected = nullptr,
        Address tick = 0, float radius = 0) {
        allowedInventory = inv; allowedItem = record; gateCounter = count;
        effectSource = caster; fireCounter = redirected;
        radiusTick = tick; fullRadius = radius;
    }
    ~Scope() {
        allowedInventory = inventory; allowedItem = item; gateCounter = counter;
        effectSource = source; fireCounter = changes;
        radiusTick = previousRadiusTick; fullRadius = previousRadius;
    }
};
inline float Radius(Address tick, float /*time*/, float nativeRadius) {
    return radiusTick && radiusTick == tick && std::isfinite(fullRadius) && fullRadius > 0 ?
        fullRadius : nativeRadius;
}
inline bool __fastcall Has(Address inventory, Address item) {
    if (suppressImmunityItem && suppressImmunityItem(inventory, item)) return false;
    if (inventory && inventory == allowedInventory && item && item == allowedItem) {
        if (gateCounter) ++*gateCounter;
        return true;
    }
    return originalHas(inventory, item);
}
struct Cast {
    Address aoe = 0, stats = 0, inventory = 0, item = 0, record = 0;
    ULONGLONG expires = 0;
    unsigned ticks = 0, gates = 0, fireStates = 0;
    float radius = 0;
};
inline std::array<Cast, 16> casts{};
inline thread_local std::size_t creatingSlot = 16;

inline Address Create(Address context, Address stats, Address aoe, bool flag,
    raise_dead_bridge::CreateAOE next) {
    if (creating || !held()) return next(context, stats, aoe, flag);
    const auto inventory = playerInventory(stats);
    if (!inventory) return next(context, stats, aoe, flag);
    const auto active = At<Address>(stats, 0xE0);
    const unsigned level = active.readable ? Level(ReadRecord(active.value), ReadRecord(aoe)) : 0;
    if (!level) return next(context, stats, aoe, flag);
    const auto item = lookup(0x2700530, "PS_GroundKillAoE");
    const char* name = level == 1 ? "GroundKillAoE_Lvl1" : "GroundKillAoE_Lvl3";
    const auto replacement = lookup(0x27008F0, name);
    if (!item || !replacement) {
        Log("records unavailable; original resurrection retained");
        return next(context, stats, aoe, flag);
    }
    const auto now = GetTickCount64();
    std::size_t slot = casts.size();
    { std::lock_guard<std::mutex> lock(castMutex);
      for (std::size_t i = 0; i < casts.size(); ++i)
          if (!casts[i].expires || casts[i].expires <= now) { slot = i; break; }
      if (slot < casts.size()) {
          casts[slot] = {0, stats, inventory, item, replacement, now + 10000, 0, 0};
          // Snapshot the configured radius per cast. All native ticks use it
          // from T1 rather than the legacy effect's original growth curve.
          casts[slot].radius = level == 1 ? oneBarRadiusUnits : twoBarRadiusUnits;
      } }
    if (slot == casts.size()) return next(context, stats, aoe, flag);
    struct Creating {
        bool previous = creating;
        std::size_t previousSlot = creatingSlot;
        explicit Creating(std::size_t index) { creating = true; creatingSlot = index; }
        ~Creating() { creating = previous; creatingSlot = previousSlot; }
    } creatingScope(slot);
    unsigned gates = 0;
    Scope skill(inventory, item, &gates);
    const auto result = next(context, stats, replacement, flag);
    { std::lock_guard<std::mutex> lock(castMutex);
      if (result) { casts[slot].aoe = result; casts[slot].gates += gates; }
      else casts[slot] = {}; }
    Log("cast active=%s effect=%s created=%p creationSkillChecks=%u; native cast cost retained",
        ReadRecord(active.value).name.data(), name, reinterpret_cast<void*>(result), gates);
    return result;
}

inline void Tick(Address aoe, Address tick, Address position, Address context,
    ring_boost::TickFn next) {
    Cast cast;
    std::size_t slot = casts.size();
    const auto now = GetTickCount64();
    { std::lock_guard<std::mutex> lock(castMutex);
      for (std::size_t i = 0; i < casts.size(); ++i)
          if (casts[i].aoe == aoe && aoe && casts[i].expires > now) { cast = casts[i]; slot = i; break; }
      // Also handle a tick executed synchronously during native construction.
      if (slot == casts.size() && creating && creatingSlot < casts.size()) {
          const auto& pending = casts[creatingSlot];
          if (!pending.aoe && pending.expires > now &&
              At<Address>(aoe, 0x38).value == pending.stats &&
              At<Address>(aoe, 0xD0).value == pending.record) {
              casts[creatingSlot].aoe = aoe; cast = casts[creatingSlot]; slot = creatingSlot;
          }
      } }
    if (slot == casts.size() || !GroundTick(ReadRecord(tick)) ||
        At<Address>(aoe, 0x38).value != cast.stats || At<Address>(aoe, 0xD0).value != cast.record ||
        playerInventory(cast.stats) != cast.inventory) {
        // A nested unrelated tick must not inherit the outer inventory exemption.
        Scope clear(0, 0, nullptr);
        next(aoe, tick, position, context); return;
    }
    unsigned gates = 0, fireStates = 0;
    { Scope skill(cast.inventory, cast.item, &gates, cast.stats, &fireStates, tick, cast.radius);
      const auto observer = diagnostics ? onTickObservation : nullptr;
      if (observer) observer(true, aoe, tick, position);
      next(aoe, tick, position, context);
      if (observer) observer(false, aoe, tick, position); }
    unsigned ticks = 0, total = 0;
    { std::lock_guard<std::mutex> lock(castMutex);
      if (casts[slot].aoe == aoe && casts[slot].record == cast.record && casts[slot].stats == cast.stats) {
          ticks = ++casts[slot].ticks; total = casts[slot].gates += gates;
          casts[slot].fireStates += fireStates;
      } }
    Log("tick=%s passes=%u skillChecks=%u totalSkillChecks=%u burnStates=%u radius=%.1f",
        ReadRecord(tick).name.data(), ticks, gates, total, fireStates, cast.radius);
}

// Own the native dispatch detour here, independently of optional diagnostics.
// The audit wraps this continuation rather than installing a second detour.
struct StateOnlyScope {
    Address source = 0, target = 0, tick = 0, root = 0, core = 0;
    unsigned overrides = 0;
};
inline thread_local StateOnlyScope stateOnlyScope{};
inline bool SupportedKDReaction(const Record& reaction) {
    return reaction.Named("AI_Bip_PC_Sync_WraithDash_KD_Standing_B") ||
        reaction.Named("AI_Bip_PC_Sync_WraithDash_KD_Standing_F") ||
        reaction.Named("AI_Bip_PC_Sync_WraithDash_KD_OnGround_L") ||
        reaction.Named("AI_Bip_PC_Sync_WraithDash_KD_OnGround_R") ||
        reaction.Named("AI_Bip_Grabbed_Release_F");
}
inline bool BurnRoot(const Record& root) {
    return root.Named("GroundKillAoE_Tick_HC_Low") || root.Named("GroundKillAoE_Tick_HC_Medium") ||
        root.Named("GroundKillAoE_Tick_HC_High");
}
inline bool StateOnlyTarget(Address stats) {
    const auto manager = At<Address>(stats, 0x2F0);
    if (!stats || !manager.readable || !manager.value || !LiveStateManager(manager.value) ||
        At<Address>(manager.value, 0x18).value != stats ||
        !ReadRecord(At<Address>(manager.value, 0x58).value).Named("KnockDown")) return false;
    const auto type = ReadRecord(At<Address>(stats, 0x60).value);
    return type.nameComplete && std::strncmp(type.name.data(), "Orc_", 4) == 0 &&
        SupportedKDReaction(ReadRecord(At<Address>(stats, 0xE0).value));
}
inline bool StateOnlyResult(Address caller, Address core, bool nativeResult) {
    auto& scope = stateOnlyScope;
    // Only the ordinary actor-hit site's incoming-property read. This does not
    // change CanInterrupt, damage/type gates, chance or flag compatibility.
    if (!nativeResult && caller == stateOnlyBase + 0x2EE757 && scope.source &&
        scope.source == effectSource && scope.tick && scope.tick == radiusTick &&
        core && core == scope.core && BurnRoot(ReadRecord(scope.root)) && StateOnlyTarget(scope.target)) {
        ++scope.overrides;
        return true;
    }
    return nativeResult;
}
inline bool __fastcall StateOnly(Address core) {
    const auto caller = reinterpret_cast<Address>(_ReturnAddress());
    const bool result = originalStateOnly(core);
    const bool answer=StateOnlyResult(caller, core, result);
    return externalStatePolicy?externalStatePolicy(externalHit.source,externalHit.target,externalHit.tick,caller,core,answer):answer;
}
inline bool GameplayHit(Address position,Address source,Address target,Address tick,char fifth,char sixth) {
    return gameplayHit?gameplayHit(position,source,target,tick,fifth,sixth,originalHit):
        originalHit(position,source,target,tick,fifth,sixth);
}
inline bool __fastcall Hit(Address position, Address source, Address target, Address tick, char fifth, char sixth) {
    struct RestoreExternal {ExternalHitScope saved=externalHit;~RestoreExternal(){externalHit=saved;}} restoreExternal;
    externalHit={source,target,tick};
    const auto scopeObserver = onHitScope;
    if (scopeObserver) scopeObserver(source, target, tick, true);
    struct EndScope {
        decltype(onHitScope) observer; Address source, target, tick;
        ~EndScope() { if (observer) observer(source, target, tick, false); }
    } endScope{scopeObserver, source, target, tick};
    struct Restore {
        StateOnlyScope previous = stateOnlyScope;
        ~Restore() { stateOnlyScope = previous; }
    } restore;
    stateOnlyScope = {}; // Nested unrelated hits must never inherit permission.
    if (source && source == effectSource && tick && tick == radiusTick &&
        GroundTick(ReadRecord(tick)) && tickAttack && attackCore && StateOnlyTarget(target)) {
        const auto root = tickAttack(tick);
        if (BurnRoot(ReadRecord(root))) {
            const auto core = attackCore(root);
            if (core) stateOnlyScope = {source, target, tick, root, core, 0};
        }
    }
    const auto observer = diagnostics ? onHitDispatch : nullptr;
    const bool result = observer ? observer(position, source, target, tick, fifth, sixth, &GameplayHit) :
        GameplayHit(position, source, target, tick, fifth, sixth);
    if (stateOnlyScope.overrides)
        Log("state-only exception target=%p incoming=%s overrides=%u; native downstream guards retained",
            reinterpret_cast<void*>(target), ReadRecord(stateOnlyScope.root).name.data(), stateOnlyScope.overrides);
    return result;
}

inline bool Remove();
inline bool Install(int key = VK_F7, bool log = true, float oneBarMetres = 6.5f, float twoBarMetres = 9.0f) {
    if (AnyHook() || installed || externalOwnsStateHooks || key < 1 || key > 255 ||
        !raise_dead_bridge::creationHook || !ring_boost::tickHook || !ring_boost::radiusHook ||
        !summon_probe::requestHook || summon_probe::suppressRequest ||
        raise_dead_bridge::creationOverride || raise_dead_bridge::extraCreationOverride ||
        ring_boost::tickOverride || ring_boost::radiusOverride || !ConfigureRanges(oneBarMetres, twoBarMetres)) return false;
    const auto base = ring_might::Base();
    constexpr std::array<unsigned char, 12> expected{
        0x48,0x83,0xec,0x28,0x48,0x8b,0xc1,0x48,0x85,0xd2,0x74,0x28};
    const auto bytes = Read<std::array<unsigned char, 12>>(base + 0x24DF7C);
    if (!bytes.readable || bytes.value != expected) return false;
    constexpr std::array<unsigned char, 12> stateExpected{
        0x48,0x8b,0xc4,0x48,0x89,0x58,0x08,0x48,0x89,0x68,0x10,0x48};
    constexpr std::array<unsigned char, 12> flagExpected{
        0x48,0x85,0xd2,0x0f,0x84,0x5c,0x01,0x00,0x00,0x48,0x8b,0xc4};
    const auto stateBytes = Read<std::array<unsigned char, 12>>(base + 0x105704);
    const auto flagBytes = Read<std::array<unsigned char, 12>>(base + 0x10527C);
    if (!stateBytes.readable || stateBytes.value != stateExpected ||
        !flagBytes.readable || flagBytes.value != flagExpected) return false;
    constexpr std::array<unsigned char, 12> hitExpected{
        0x48,0x89,0x5c,0x24,0x18,0x48,0x89,0x4c,0x24,0x08,0x55,0x56};
    constexpr std::array<unsigned char, 12> stateOnlyExpected{
        0x48,0x83,0xec,0x28,0x4c,0x8b,0xc1,0xe8,0x3c,0x00,0x00,0x00};
    const auto hitBytes = Read<std::array<unsigned char, 12>>(base + 0x2E6BFC);
    const auto stateOnlyBytes = Read<std::array<unsigned char, 12>>(base + 0x2EFA34);
    if (!hitBytes.readable || hitBytes.value != hitExpected ||
        !stateOnlyBytes.readable || stateOnlyBytes.value != stateOnlyExpected) return false;
    stateOnlyBase = base;
    tickAttack = reinterpret_cast<RecordGetterFn>(base + 0x2E6E40);
    attackCore = reinterpret_cast<RecordGetterFn>(base + 0x30E758);
    modifierKey = key; diagnostics = log;
    stateHook = std::make_unique<PLH::x64Detour>(base + 0x105704, reinterpret_cast<Address>(&ApplyState), &stateTrampoline);
    if (!stateHook->hook()) { stateHook.reset(); return false; }
    originalState = PLH::FnCast(stateTrampoline, static_cast<ApplyStateFn>(nullptr));
    flagHook = std::make_unique<PLH::x64Detour>(base + 0x10527C, reinterpret_cast<Address>(&AddFlag), &flagTrampoline);
    if (!flagHook->hook()) { flagHook.reset(); Remove(); return false; }
    originalFlag = PLH::FnCast(flagTrampoline, static_cast<AddFlagFn>(nullptr));
    if (!hasGateway.Create(reinterpret_cast<Address>(&Has))) { Remove(); return false; }
    hasHook = std::make_unique<PLH::x64Detour>(base + 0x24DF7C, hasGateway.entry, &hasTrampoline);
    if (!hasHook->hook()) { hasHook.reset(); Remove(); return false; }
    originalHas = PLH::FnCast(hasTrampoline, static_cast<HasFn>(nullptr));
    stateOnlyHook = std::make_unique<PLH::x64Detour>(base + 0x2EFA34, reinterpret_cast<Address>(&StateOnly), &stateOnlyTrampoline);
    if (!stateOnlyHook->hook()) { stateOnlyHook.reset(); Remove(); return false; }
    originalStateOnly = PLH::FnCast(stateOnlyTrampoline, static_cast<StateOnlyFn>(nullptr));
    hitHook = std::make_unique<PLH::x64Detour>(base + 0x2E6BFC, reinterpret_cast<Address>(&Hit), &hitTrampoline);
    if (!hitHook->hook()) { hitHook.reset(); Remove(); return false; }
    originalHit = PLH::FnCast(hitTrampoline, static_cast<HitFn>(nullptr));
    casts = {}; installed = true;
    summon_probe::suppressRequest = &SuppressMaskWight;
    raise_dead_bridge::creationOverride = &Create;
    raise_dead_bridge::extraCreationOverride = &Create;
    ring_boost::tickOverride = &Tick;
    ring_boost::radiusOverride = &Radius;
    Log("v8 installed; hold modifier VK=0x%X through Raise Dead; native timing; modified mask casts omit summons/cleanup; radius %.2f/%.2f m; Shadow Strike/grab-release KD state-only exceptions enabled; Olog standing-fire routing enabled", key, oneBarMetres, twoBarMetres);
    return true;
}
inline bool Remove() {
    // The external client must release its shared policy first (RemoveHooks
    // already removes mask buffs before Wraith Burn).
    if(externalStatePolicy && !externalOwnsStateHooks)return false;
    if (summon_probe::suppressRequest == &SuppressMaskWight) summon_probe::suppressRequest = nullptr;
    if (raise_dead_bridge::creationOverride == &Create) raise_dead_bridge::creationOverride = nullptr;
    if (raise_dead_bridge::extraCreationOverride == &Create) raise_dead_bridge::extraCreationOverride = nullptr;
    if (ring_boost::tickOverride == &Tick) ring_boost::tickOverride = nullptr;
    if (ring_boost::radiusOverride == &Radius) ring_boost::radiusOverride = nullptr;
    bool ok = true;
    for (auto* hook : {&hitHook, &stateOnlyHook, &hasHook, &flagHook, &stateHook}) {
        if (*hook && !(*hook)->unHook()) { ok = false; continue; }
        hook->reset();
    }
    if (ok) ok = hasGateway.Remove();
    if (ok) { originalHas = nullptr; originalFlag = nullptr; originalState = nullptr; originalHit = nullptr; originalStateOnly = nullptr;
        tickAttack = nullptr; attackCore = nullptr; installed = false; casts = {}; }
    return ok;
}
} // namespace sow::wraith_burn
