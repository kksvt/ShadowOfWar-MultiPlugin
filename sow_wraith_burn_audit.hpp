#pragma once
// Passive observations only: no acceptance changes, synthetic hits or retries.
#include "sow_wraith_burn.hpp"
#include <intrin.h>

namespace sow::wraith_burn_audit {
using CandidateFn = void(__fastcall*)(Address, Address);
using MemberFn = bool(__fastcall*)(Address, Address);
// Native AOE hit dispatch, preserving both byte-sized stack arguments.
using HitFn = bool(__fastcall*)(Address, Address, Address, Address, char, char);
using CombatGateFn = bool(__fastcall*)(Address, Address, Address);
using TypeGateFn = bool(__fastcall*)(Address, Address);
using ChanceFn = bool(__fastcall*)(Address, Address, Address);
using FlagGateFn = bool(__fastcall*)(Address, Address);
inline std::unique_ptr<PLH::x64Detour> candidateHook, memberHook;
inline std::unique_ptr<PLH::x64Detour> combatGateHook, typeGateHook;
inline std::uint64_t candidateTrampoline = 0, memberTrampoline = 0;
inline std::uint64_t combatGateTrampoline = 0, typeGateTrampoline = 0;
inline CandidateFn originalCandidate = nullptr;
inline MemberFn originalMember = nullptr;
inline CombatGateFn originalCombatGate = nullptr;
inline TypeGateFn originalTypeGate = nullptr;
inline std::unique_ptr<PLH::x64Detour> chanceHook, flagGateHook;
inline std::uint64_t chanceTrampoline = 0, flagGateTrampoline = 0;
inline ChanceFn originalChance = nullptr;
inline FlagGateFn originalFlagGate = nullptr;
using PreStateFn = Address(__fastcall*)(Address, Address);
using ReactionFn = Address(__fastcall*)(Address);
using StateListFn = void(__fastcall*)(Address, Address, Address, Address);
inline std::unique_ptr<PLH::x64Detour> preStateHook, reactionHook, stateListHook;
inline std::uint64_t preStateTrampoline = 0, reactionTrampoline = 0, stateListTrampoline = 0;
inline PreStateFn originalPreState = nullptr;
inline ReactionFn originalReaction = nullptr;
inline StateListFn originalStateList = nullptr;
inline Address moduleBase = 0;
struct Point { float x = 0, y = 0, z = 0; };
struct Sample {
    Address object = 0, type = 0, state = 0, included = 0, excluded = 0;
    Point point{};
    bool pointValid = false;
};
struct Frame {
    Address aoe = 0, tick = 0, active = 0, cachedAttack = 0;
    Point origin{}; bool originValid = false;
    unsigned examined = 0, accepted = 0, stateRejected = 0, otherRejected = 0, unreadable = 0;
    unsigned hitAttempts = 0, hitReportedTrue = 0, combatChecks = 0, combatDenied = 0, typeChecks = 0, typeDenied = 0;
    unsigned chanceChecks = 0, chanceDenied = 0, flagChecks = 0, flagDenied = 0;
    Address chanceState = 0, flagState = 0;
    unsigned preStateCalls = 0, reactionChecks = 0, reactionBlocked = 0, listCalls = 0, listSuppressed = 0;
    Field<std::uint8_t> manager69{}, context88{};
    Address preState = 0;
    Address targetStats = 0, targetAttack = 0, incomingAttack = 0, characterType = 0;
    Field<std::uint8_t> damageFlag445{};
    Sample acceptedSample{}, stateSample{}, otherSample{};
};
inline thread_local std::array<Frame, 8> frames{};
inline thread_local unsigned depth = 0;
struct CandidateScope { Frame* frame = nullptr; Address included = 0, excluded = 0; bool stateRejected = false; Address checkedState = 0; };
inline thread_local CandidateScope* candidateScope = nullptr;
inline thread_local Frame* hitScope = nullptr;
struct PreScope { Frame* frame = nullptr; Address stats = 0; };
inline thread_local PreScope preScope{};
inline bool AnyHook() { return candidateHook || memberHook || combatGateHook || typeGateHook || chanceHook || flagGateHook || preStateHook || reactionHook || stateListHook; }
inline Frame* Current() { return depth && depth <= frames.size() ? &frames[depth - 1] : nullptr; }
inline bool BurnAttack(Address attack) {
    const auto record = ReadRecord(attack);
    return record.Named("GroundKillAoE_Tick_HC_Low") || record.Named("GroundKillAoE_Tick_HC_Medium") ||
        record.Named("GroundKillAoE_Tick_HC_High");
}
// Correlation window only: observing a fire flag here does not prove this cast
// caused it. Identity and expiry are checked on every application callback.
struct Watch {
    Address stats = 0, actor = 0, manager = 0, source = 0, tick = 0;
    std::uint32_t handle = 0;
    ULONGLONG until = 0;
};
inline std::array<Watch, 32> watches{};
inline std::mutex watchMutex;
inline ULONGLONG (*watchClock)() = &GetTickCount64;
inline bool LiveWatch(const Watch& watch) {
    const auto handle = At<std::uint32_t>(watch.actor, 0x2BFC);
    return watch.stats && watch.actor && watch.manager &&
        At<Address>(watch.stats, 0x28).value == watch.actor &&
        At<Address>(watch.actor, 0x26A8).value == watch.stats &&
        At<Address>(watch.stats, 0x2F0).value == watch.manager &&
        At<Address>(watch.manager, 0x18).value == watch.stats &&
        handle.readable && handle.value == watch.handle;
}
struct FireSnapshot { bool readable = false; unsigned bits = 0; };
inline FireSnapshot FireFlags(Address manager) {
    const auto begin = At<Address>(manager, 0), end = At<Address>(manager, 8);
    if (!begin.readable || !end.readable || end.value < begin.value ||
        (end.value - begin.value) % 0x20 || (end.value - begin.value) / 0x20 > 256) return {};
    unsigned bits = 0;
    for (auto entry = begin.value; entry < end.value; entry += 0x20) {
        const auto flag = At<Address>(entry, 0);
        if (!flag.readable) return {};
        const auto record = ReadRecord(flag.value);
        if (!record.nameComplete) return {};
        if (record.Named("OnFire")) bits |= 1;
        if (record.Named("OnFire_KnockedDown")) bits |= 2;
        if (record.Named("Wraith_OnFire_KnockedDown") || record.Named("Wraith_OnFire")) bits |= 4;
    }
    return {true, bits};
}
inline Watch FindWatch(Address manager) {
    const auto now = watchClock();
    std::lock_guard<std::mutex> lock(watchMutex);
    for (auto& watch : watches) {
        if (!watch.manager) continue;
        if (now >= watch.until) { watch = {}; continue; }
        if (watch.manager != manager) continue;
        if (!LiveWatch(watch)) { watch = {}; continue; }
        return watch;
    }
    return {};
}
inline void WatchTarget(Address source, Address target, Address tick) {
    if (!wraith_burn::diagnostics) return;
    Watch watch{};
    watch.stats = target; watch.source = source; watch.tick = tick;
    watch.actor = At<Address>(target, 0x28).value;
    watch.manager = At<Address>(target, 0x2F0).value;
    watch.handle = At<std::uint32_t>(watch.actor, 0x2BFC).value;
    if (!LiveWatch(watch)) return;
    const auto now = watchClock(); watch.until = now + 8000;
    bool retained = false;
    {
        std::lock_guard<std::mutex> lock(watchMutex);
        for (auto& slot : watches) {
            if (slot.manager && now < slot.until && slot.stats != target && LiveWatch(slot)) continue;
            slot = watch; retained = true; break;
        }
    }
    const auto fire = FireFlags(watch.manager);
    wraith_burn::Log("lifetime-audit watch actor=%p stats=%p tick=%s retained=%u fireBits=%u readable=%u windowMs=8000; correlation only",
        reinterpret_cast<void*>(watch.actor), reinterpret_cast<void*>(target), ReadRecord(tick).name.data(),
        retained ? 1u : 0u, fire.bits, fire.readable ? 1u : 0u);
}
inline bool FireName(const Record& record) {
    return record.nameComplete && (std::strstr(record.name.data(), "Fire") ||
        std::strstr(record.name.data(), "Burn") || std::strstr(record.name.data(), "Flame"));
}
inline void DiagnosticState(Address manager, Address applied, Address source, Address attack, bool entering) {
    const auto watch = FindWatch(manager);
    if (!watch.manager) return;
    const auto record = ReadRecord(applied);
    if (!FireName(record)) return;
    const auto fire = FireFlags(manager);
    wraith_burn::Log("lifetime-audit state phase=%s actor=%p applied=%s source=%p sourceMatches=%u attack=%s inTick=%u inHit=%u fireBits=%u readable=%u; correlation only",
        entering ? "enter" : "exit", reinterpret_cast<void*>(watch.actor), record.name.data(),
        reinterpret_cast<void*>(source), source == watch.source ? 1u : 0u, ReadRecord(attack).name.data(),
        wraith_burn::effectSource ? 1u : 0u, hitScope ? 1u : 0u, fire.bits, fire.readable ? 1u : 0u);
}
inline void DiagnosticFlag(Address manager, Address requested, Address forwarded) {
    const auto watch = FindWatch(manager);
    if (!watch.manager) return;
    const auto record = ReadRecord(requested), actual = ReadRecord(forwarded);
    if (!FireName(record) && !FireName(actual)) return;
    const auto fire = FireFlags(manager);
    wraith_burn::Log("lifetime-audit flag actor=%p requested=%s forwarded=%s inTick=%u inHit=%u fireBits=%u readable=%u; correlation only",
        reinterpret_cast<void*>(watch.actor), record.name.data(), actual.name.data(),
        wraith_burn::effectSource ? 1u : 0u, hitScope ? 1u : 0u, fire.bits, fire.readable ? 1u : 0u);
}
inline void CombatResult(Address caller, Address targetAttack, Address incomingAttack, bool result) {
    if (auto* frame = hitScope; frame && caller == moduleBase + 0x2EE5DD && BurnAttack(incomingAttack)) {
        ++frame->combatChecks; if (!result) ++frame->combatDenied;
        frame->targetAttack = targetAttack; frame->incomingAttack = incomingAttack;
    }
}
inline void TypeResult(Address caller, Address incomingAttack, Address characterType, bool result) {
    if (auto* frame = hitScope; frame && caller == moduleBase + 0x2EE644 && BurnAttack(incomingAttack)) {
        ++frame->typeChecks; if (!result) ++frame->typeDenied;
        frame->incomingAttack = incomingAttack; frame->characterType = characterType;
    }
}
inline bool __fastcall CombatGate(Address targetAttack, Address incomingAttack, Address actionPair) {
    const auto caller = reinterpret_cast<Address>(_ReturnAddress());
    const bool result = originalCombatGate(targetAttack, incomingAttack, actionPair);
    CombatResult(caller, targetAttack, incomingAttack, result);
    return result;
}
inline bool __fastcall TypeGate(Address incomingAttack, Address characterType) {
    const auto caller = reinterpret_cast<Address>(_ReturnAddress());
    const bool result = originalTypeGate(incomingAttack, characterType);
    TypeResult(caller, incomingAttack, characterType, result);
    return result;
}
inline bool Hit(Address position, Address source, Address target, Address tick, char fifth, char sixth, HitFn next) {
    auto* frame = Current();
    const bool ours = frame && frame->tick == tick && tick == wraith_burn::radiusTick &&
        source && source == wraith_burn::effectSource;
    struct Restore { Frame* previous = hitScope; ~Restore() { hitScope = previous; } } restore;
    hitScope = ours ? frame : nullptr;
    if (ours) {
        WatchTarget(source, target, tick);
        ++frame->hitAttempts; frame->targetStats = target;
        frame->targetAttack = At<Address>(target, 0xE0).value;
        frame->incomingAttack = 0; frame->characterType = At<Address>(target, 0x60).value;
        frame->damageFlag445 = At<std::uint8_t>(target, 0x445);
    }
    const bool result = next(position, source, target, tick, fifth, sixth);
    if (ours && result) ++frame->hitReportedTrue;
    if (ours && wraith_burn::diagnostics) {
        const auto manager = At<Address>(target, 0x2F0).value;
        if (const auto watch = FindWatch(manager); watch.manager) {
            const auto fire = FireFlags(manager);
            wraith_burn::Log("lifetime-audit hit-return actor=%p fireBits=%u readable=%u; native flags snapshot",
                reinterpret_cast<void*>(watch.actor), fire.bits, fire.readable ? 1u : 0u);
        }
    }
    return result; // Native true reports dispatch, not confirmed damage or fire.
}
inline Frame* ContextFrame(Address context) {
    auto* frame = hitScope;
    return frame && At<Address>(context, 0x18).value == wraith_burn::effectSource &&
        At<Address>(context, 0x20).value == frame->targetStats &&
        BurnAttack(At<Address>(context, 0x48).value) ? frame : nullptr;
}
inline Address __fastcall PreState(Address stats, Address context) {
    auto* frame = ContextFrame(context);
    if (!frame || stats != frame->targetStats) frame = nullptr;
    struct Restore { PreScope previous = preScope; ~Restore() { preScope = previous; } } restore;
    preScope = {frame, stats}; // Clear attribution during an unrelated nested call.
    if (frame) {
        ++frame->preStateCalls;
        const auto manager = At<Address>(stats, 0x2F0).value;
        frame->manager69 = At<std::uint8_t>(manager, 0x69);
        frame->preState = At<Address>(manager, 0x58).value;
    }
    return originalPreState(stats, context);
}
inline void ReactionResult(Address caller, Address stats, Address result) {
    if (auto* frame = preScope.frame; frame && hitScope == frame &&
        caller == moduleBase + 0x2E3AC9 && stats == preScope.stats) {
        ++frame->reactionChecks;
        if (static_cast<std::uint8_t>(result)) ++frame->reactionBlocked;
    }
}
inline Address __fastcall Reaction(Address stats) {
    const auto caller = reinterpret_cast<Address>(_ReturnAddress());
    const auto result = originalReaction(stats);
    ReactionResult(caller, stats, result);
    return result; // Preserve the entire native integer result, not only AL.
}
inline void __fastcall StateList(Address first, Address second, Address context, Address manager) {
    if (auto* frame = ContextFrame(context); frame && manager &&
        manager == At<Address>(frame->targetStats, 0x2F0).value) {
        ++frame->listCalls;
        frame->context88 = At<std::uint8_t>(context, 0x88);
        if (frame->context88.readable && frame->context88.value) ++frame->listSuppressed;
    }
    originalStateList(first, second, context, manager);
}
// The native chance routine includes prerequisite/immunity/modifier checks as
// well as its final probability comparison. A denial is not proof of an RNG roll.
inline void ChanceResult(Address caller, Address context, Address applied, bool result) {
    auto* frame = hitScope;
    if (!frame || caller != moduleBase + 0x2DDCBD ||
        !ReadRecord(applied).Named("Wraith_OnFire_OnGround_100Pct_long") ||
        At<Address>(context, 0x18).value != wraith_burn::effectSource ||
        At<Address>(context, 0x20).value != frame->targetStats ||
        !BurnAttack(At<Address>(context, 0x48).value)) return;
    ++frame->chanceChecks; if (!result) ++frame->chanceDenied;
    frame->chanceState = At<Address>(context, 0x60).value;
}
inline bool __fastcall Chance(Address context, Address unused, Address applied) {
    const auto caller = reinterpret_cast<Address>(_ReturnAddress());
    const bool result = originalChance(context, unused, applied);
    ChanceResult(caller, context, applied, result);
    return result;
}
inline void FlagResult(Address caller, Address manager, Address flag, bool result) {
    auto* frame = hitScope;
    if (!frame || caller != moduleBase + 0x105772 || !manager ||
        manager != wraith_burn::fireStateManager ||
        !ReadRecord(flag).Named("Wraith_OnFire_KnockedDown")) return;
    ++frame->flagChecks; if (!result) ++frame->flagDenied;
    frame->flagState = At<Address>(manager, 0x58).value;
}
inline bool __fastcall FlagGate(Address manager, Address flag) {
    const auto caller = reinterpret_cast<Address>(_ReturnAddress());
    const bool result = originalFlagGate(manager, flag);
    FlagResult(caller, manager, flag, result);
    return result;
}
inline void Membership(Address caller, Address list, bool result, Address state = 0) {
    auto* scope = candidateScope;
    if (!scope) return;
    // Exact return addresses of the native candidate's included/excluded gates.
    if ((caller == moduleBase + 0x2E5AF2 && list && list == scope->included && !result) ||
        (caller == moduleBase + 0x2E5B3B && list && list == scope->excluded && result))
        { scope->stateRejected = true; scope->checkedState = state; }
}
inline bool __fastcall Member(Address list, Address state) {
    const auto caller = reinterpret_cast<Address>(_ReturnAddress());
    const bool result = originalMember(list, state);
    Membership(caller, list, result, state);
    return result;
}
inline void __fastcall Candidate(Address context, Address object) {
    auto* frame = Current();
    if (!frame || !wraith_burn::effectSource || frame->tick != wraith_burn::radiusTick ||
        At<Address>(context, 0x28).value != frame->tick) {
        // Prevent nested unrelated candidates from inheriting membership scope.
        auto* previous = candidateScope; candidateScope = nullptr;
        originalCandidate(context, object); candidateScope = previous; return;
    }
    Sample sample; sample.object = object;
    const auto stats = At<Address>(object, 0x26A8);
    if (stats.readable && stats.value && At<Address>(stats.value, 0x28).value == object) {
        sample.type = At<Address>(stats.value, 0x60).value;
        const auto manager = At<Address>(stats.value, 0x2F0);
        sample.state = At<Address>(manager.value, 0x58).value;
    }
    sample.included = At<Address>(context, 0x30).value;
    sample.excluded = At<Address>(context, 0x38).value;
    const auto point = At<Point>(object, 0xAC);
    sample.point = point.value; sample.pointValid = point.readable;
    const auto before = At<unsigned>(context, 0x10C);
    CandidateScope scope{frame, sample.included, sample.excluded, false};
    auto* previous = candidateScope; candidateScope = &scope;
    originalCandidate(context, object);
    candidateScope = previous;
    if (scope.stateRejected && scope.checkedState) sample.state = scope.checkedState;
    ++frame->examined;
    const auto after = At<unsigned>(context, 0x10C);
    if (!before.readable || !after.readable || after.value < before.value) { ++frame->unreadable; return; }
    if (after.value > before.value) { frame->accepted += after.value - before.value; frame->acceptedSample = sample; }
    else if (scope.stateRejected) { ++frame->stateRejected; frame->stateSample = sample; }
    else { ++frame->otherRejected; frame->otherSample = sample; }
}
inline void LogSample(const char* outcome, const Sample& sample) {
    if (!sample.object) return;
    const auto type = ReadRecord(sample.type), state = ReadRecord(sample.state);
    const auto included = ReadRecord(sample.included), excluded = ReadRecord(sample.excluded);
    wraith_burn::Log("mask-audit sample=%s object=%p type=%s state=%s included=%s excluded=%s point=(%.1f,%.1f,%.1f) pointValid=%u",
        outcome, reinterpret_cast<void*>(sample.object), type.nameComplete ? type.name.data() : "<unavailable>",
        state.nameComplete ? state.name.data() : "<unavailable>",
        included.nameComplete ? included.name.data() : "<none/unavailable>",
        excluded.nameComplete ? excluded.name.data() : "<none/unavailable>",
        sample.point.x, sample.point.y, sample.point.z, sample.pointValid ? 1u : 0u);
}
inline void Observe(bool entering, Address aoe, Address tick, Address position) {
    if (entering) {
        ++depth;
        if (auto* frame = Current()) {
            *frame = {}; frame->aoe = aoe; frame->tick = tick;
            const auto stats = At<Address>(aoe, 0x38);
            frame->active = At<Address>(stats.value, 0xE0).value;
            frame->cachedAttack = At<Address>(aoe, 0xC8).value;
            const auto origin = Read<Point>(position);
            frame->origin = origin.value; frame->originValid = origin.readable;
        }
        return;
    }
    if (!depth) return;
    auto* frame = Current();
    if (frame && frame->aoe == aoe && frame->tick == tick) {
        wraith_burn::Log("mask-audit tick=%s active=%s examined=%u accepted=%u stateRejected=%u otherRejected=%u unreadable=%u",
            ReadRecord(tick).name.data(), ReadRecord(frame->active).name.data(), frame->examined,
            frame->accepted, frame->stateRejected, frame->otherRejected, frame->unreadable);
        if (frame->hitAttempts || frame->accepted)
            wraith_burn::Log("hit-audit tick=%s dispatches=%u reportedTrue=%u combatChecks=%u combatDenied=%u typeChecks=%u typeDenied=%u",
                ReadRecord(tick).name.data(), frame->hitAttempts, frame->hitReportedTrue,
                frame->combatChecks, frame->combatDenied, frame->typeChecks, frame->typeDenied);
        if (frame->hitAttempts)
            wraith_burn::Log("fire-audit tick=%s chanceChecks=%u chanceDenied=%u flagChecks=%u flagDenied=%u cachedState=%s flagState=%s",
                ReadRecord(tick).name.data(), frame->chanceChecks, frame->chanceDenied,
                frame->flagChecks, frame->flagDenied, ReadRecord(frame->chanceState).name.data(),
                ReadRecord(frame->flagState).name.data());
        if (frame->hitAttempts)
            wraith_burn::Log("pre-fire-audit tick=%s entry=%u reactionChecks=%u reactionBlocked=%u manager69=%u managerReadable=%u state=%s listCalls=%u listSuppressed=%u context88=%u contextReadable=%u",
                ReadRecord(tick).name.data(), frame->preStateCalls, frame->reactionChecks, frame->reactionBlocked,
                unsigned(frame->manager69.value), frame->manager69.readable ? 1u : 0u,
                ReadRecord(frame->preState).name.data(), frame->listCalls, frame->listSuppressed,
                unsigned(frame->context88.value), frame->context88.readable ? 1u : 0u);
        // Detailed samples only on T1, avoiding per-target console output.
        const auto name = ReadRecord(tick);
        if (name.nameComplete && std::strstr(name.name.data(), "_T1")) {
            wraith_burn::Log("mask-audit inputPosition=(%.1f,%.1f,%.1f) positionValid=%u cachedAttack=%s",
                frame->origin.x, frame->origin.y, frame->origin.z, frame->originValid ? 1u : 0u,
                ReadRecord(frame->cachedAttack).name.data());
            LogSample("accepted", frame->acceptedSample); LogSample("state-rejected", frame->stateSample);
            LogSample("other-rejected", frame->otherSample);
            if (frame->hitAttempts)
                wraith_burn::Log("hit-audit sample targetStats=%p targetAttack=%s incoming=%s type=%s flag445=%u flagReadable=%u",
                    reinterpret_cast<void*>(frame->targetStats), ReadRecord(frame->targetAttack).name.data(),
                    ReadRecord(frame->incomingAttack).name.data(), ReadRecord(frame->characterType).name.data(),
                    unsigned(frame->damageFlag445.value), frame->damageFlag445.readable ? 1u : 0u);
        }
    }
    --depth;
}
inline bool Remove();
inline bool Install() {
    if (AnyHook() || !wraith_burn::installed || !wraith_burn::diagnostics || !wraith_burn::hitHook || wraith_burn::onHitDispatch || wraith_burn::onTickObservation || wraith_burn::onDiagnosticState || wraith_burn::onDiagnosticFlag) return false;
    moduleBase = ring_might::Base();
    constexpr std::array<unsigned char,12> candidateExpected{0x48,0x8b,0xc4,0x48,0x89,0x58,0x10,0x55,0x56,0x57,0x41,0x54};
    constexpr std::array<unsigned char,12> memberExpected{0x48,0x89,0x5c,0x24,0x08,0x57,0x48,0x83,0xec,0x50,0x48,0x8b};
    const auto candidate = Read<std::array<unsigned char,12>>(moduleBase + 0x2E5718);
    const auto member = Read<std::array<unsigned char,12>>(moduleBase + 0x275B94);
    if (!candidate.readable || candidate.value != candidateExpected || !member.readable || member.value != memberExpected) return false;
    struct Signature { Address rva; std::array<unsigned char,12> bytes; };
    constexpr Signature extra[] = {
        {0x2EF180,{0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x6c,0x24,0x10,0x56,0x57}},
        {0x2EF328,{0x48,0x89,0x5c,0x24,0x08,0x57,0x48,0x83,0xec,0x20,0x48,0x8b}},
        {0x2DE498,{0x48,0x8b,0xc4,0x48,0x89,0x58,0x08,0x48,0x89,0x70,0x18,0x48}},
        {0x106AD8,{0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10,0x57,0x48}},
        {0x2E3AAC,{0x48,0x89,0x5c,0x24,0x08,0x57,0x48,0x83,0xec,0x20,0x48,0x8b}},
        {0x2E24D0,{0x48,0x83,0xec,0x28,0xe8,0xa7,0xe9,0xea,0xff,0x48,0x85,0xc0}},
        {0x2DDC10,{0x48,0x8b,0xc4,0x48,0x89,0x58,0x08,0x48,0x89,0x70,0x18,0x48}}
    };
    for (const auto& signature : extra) {
        const auto bytes = Read<std::array<unsigned char,12>>(moduleBase + signature.rva);
        if (!bytes.readable || bytes.value != signature.bytes) return false;
    }
    memberHook = std::make_unique<PLH::x64Detour>(moduleBase + 0x275B94, reinterpret_cast<Address>(&Member), &memberTrampoline);
    if (!memberHook->hook()) { memberHook.reset(); return false; }
    originalMember = PLH::FnCast(memberTrampoline, static_cast<MemberFn>(nullptr));
    candidateHook = std::make_unique<PLH::x64Detour>(moduleBase + 0x2E5718, reinterpret_cast<Address>(&Candidate), &candidateTrampoline);
    if (!candidateHook->hook()) { candidateHook.reset(); Remove(); return false; }
    originalCandidate = PLH::FnCast(candidateTrampoline, static_cast<CandidateFn>(nullptr));
    combatGateHook = std::make_unique<PLH::x64Detour>(moduleBase + 0x2EF180, reinterpret_cast<Address>(&CombatGate), &combatGateTrampoline);
    if (!combatGateHook->hook()) { combatGateHook.reset(); Remove(); return false; }
    originalCombatGate = PLH::FnCast(combatGateTrampoline, static_cast<CombatGateFn>(nullptr));
    typeGateHook = std::make_unique<PLH::x64Detour>(moduleBase + 0x2EF328, reinterpret_cast<Address>(&TypeGate), &typeGateTrampoline);
    if (!typeGateHook->hook()) { typeGateHook.reset(); Remove(); return false; }
    originalTypeGate = PLH::FnCast(typeGateTrampoline, static_cast<TypeGateFn>(nullptr));
    chanceHook = std::make_unique<PLH::x64Detour>(moduleBase + 0x2DE498, reinterpret_cast<Address>(&Chance), &chanceTrampoline);
    if (!chanceHook->hook()) { chanceHook.reset(); Remove(); return false; }
    originalChance = PLH::FnCast(chanceTrampoline, static_cast<ChanceFn>(nullptr));
    flagGateHook = std::make_unique<PLH::x64Detour>(moduleBase + 0x106AD8, reinterpret_cast<Address>(&FlagGate), &flagGateTrampoline);
    if (!flagGateHook->hook()) { flagGateHook.reset(); Remove(); return false; }
    originalFlagGate = PLH::FnCast(flagGateTrampoline, static_cast<FlagGateFn>(nullptr));
    reactionHook = std::make_unique<PLH::x64Detour>(moduleBase + 0x2E24D0, reinterpret_cast<Address>(&Reaction), &reactionTrampoline);
    if (!reactionHook->hook()) { reactionHook.reset(); Remove(); return false; }
    originalReaction = PLH::FnCast(reactionTrampoline, static_cast<ReactionFn>(nullptr));
    stateListHook = std::make_unique<PLH::x64Detour>(moduleBase + 0x2DDC10, reinterpret_cast<Address>(&StateList), &stateListTrampoline);
    if (!stateListHook->hook()) { stateListHook.reset(); Remove(); return false; }
    originalStateList = PLH::FnCast(stateListTrampoline, static_cast<StateListFn>(nullptr));
    preStateHook = std::make_unique<PLH::x64Detour>(moduleBase + 0x2E3AAC, reinterpret_cast<Address>(&PreState), &preStateTrampoline);
    if (!preStateHook->hook()) { preStateHook.reset(); Remove(); return false; }
    originalPreState = PLH::FnCast(preStateTrampoline, static_cast<PreStateFn>(nullptr));
    { std::lock_guard<std::mutex> lock(watchMutex); watches = {}; }
    wraith_burn::onHitDispatch = &Hit;
    wraith_burn::onDiagnosticState = &DiagnosticState;
    wraith_burn::onDiagnosticFlag = &DiagnosticFlag;
    wraith_burn::onTickObservation = &Observe;
    wraith_burn::Log("mask-audit v6 installed; shared dispatch continuation; eight-second victim fire correlation beyond tick scope; passive observations");
    return true;
}
inline bool Remove() {
    if (wraith_burn::onHitDispatch == &Hit) wraith_burn::onHitDispatch = nullptr;
    if (wraith_burn::onDiagnosticState == &DiagnosticState) wraith_burn::onDiagnosticState = nullptr;
    if (wraith_burn::onDiagnosticFlag == &DiagnosticFlag) wraith_burn::onDiagnosticFlag = nullptr;
    { std::lock_guard<std::mutex> lock(watchMutex); watches = {}; }
    if (wraith_burn::onTickObservation == &Observe) wraith_burn::onTickObservation = nullptr;
    bool ok = true;
    for (auto* hook : {&preStateHook, &stateListHook, &reactionHook, &flagGateHook, &chanceHook, &typeGateHook, &combatGateHook, &candidateHook, &memberHook}) {
        if (*hook && !(*hook)->unHook()) { ok = false; continue; }
        hook->reset();
    }
    if (ok) {
        originalCandidate = nullptr; originalMember = nullptr;
        originalPreState = nullptr; originalReaction = nullptr; originalStateList = nullptr;
        originalChance = nullptr; originalFlagGate = nullptr;
        originalCombatGate = nullptr; originalTypeGate = nullptr;
    }
    return ok;
}
} // namespace sow::wraith_burn_audit
