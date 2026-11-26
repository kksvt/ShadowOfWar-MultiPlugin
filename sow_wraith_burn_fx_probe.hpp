#pragma once
// Native state-FX/GPU ownership capture and scoped body-path redirection.
// No shared material/asset or gameplay-record writes.
#include "sow_wraith_burn_visuals.hpp"

namespace sow::wraith_burn_fx_probe {
using Identity = wraith_burn_visuals::Identity;
using StartFn = void(__fastcall*)(Address, Address);
using PacketFn = Address(__fastcall*)(Address, Address, Address, Address, bool);
using Getter = Address(__fastcall*)(Address);
inline StartFn originalStart = nullptr;
inline PacketFn originalPacket = nullptr;
inline Getter getState = nullptr, getPath = nullptr;
inline Getter originalPath = nullptr;
inline std::unique_ptr<PLH::x64Detour> pathHook;
inline std::uint64_t pathTrampoline = 0;
inline QueryGateway pathGateway;
inline bool redirectWraithBodyFx = false;
inline thread_local Address pathRecord = 0;
inline thread_local const char* replacementPath = nullptr;
inline const char* MappedBodyPath(Address address) {
    char path[192]{};
    for (std::size_t i=0;i+1<sizeof(path);++i) {
        const auto c=Read<char>(address+i);if(!c.readable)return nullptr;
        if(!c.value)break;path[i]=c.value;
    }
    if (!std::strcmp(path,"fx\\characters\\shared\\onfire\\bale\\orc_onbalefire_loop.fxp"))
        return "fx\\characters\\shared\\onfire\\orc_onfire_loop.fxp";
    if (!std::strcmp(path,"fx\\characters\\shared\\onfire\\bale\\orc_onbalefire_in.fxp"))
        return "fx\\characters\\shared\\onfire\\orc_onfire_in.fxp";
    if (!std::strcmp(path,"fx\\characters\\shared\\onfire\\bale\\ologhai_onbalefire_loop.fxp"))
        return "fx\\characters\\shared\\onfire\\ologhai_onfire_loop.fxp";
    if (!std::strcmp(path,"fx\\characters\\shared\\onfire\\bale\\ologhai_onbalefire_in.fxp"))
        return "fx\\characters\\shared\\onfire\\ologhai_onfire_in.fxp";
    return nullptr;
}
inline std::unique_ptr<PLH::x64Detour> startHook, packetHook;
inline std::uint64_t startTrampoline = 0, packetTrampoline = 0;
inline Address gpuType = 0;
inline Address actorSourceVtable = 0;
inline Address groupVtable = 0, groupInterfaceVtable = 0;
inline Address parentedModelVtable = 0, parentedModelType = 0;
inline Address gpuWrapperVtable = 0;
inline bool installed = false;
inline Address __fastcall BodyPath(Address record) {
    const auto result=originalPath(record);
    return installed && record==pathRecord && replacementPath ? reinterpret_cast<Address>(replacementPath) : result;
}
inline bool packetObservation = true;
inline std::atomic<ULONGLONG> captureUntil{0};
inline std::atomic<unsigned> packets{0}, gpuPackets{0}, actorSources{0}, targetPackets{0}, instances{0};
inline std::atomic<unsigned> originSources{0}, nodeSources{0}, missingSources{0}, otherSources{0}, badReferences{0};
inline std::atomic<unsigned> groupViews{0}, rootPackets{0};
inline std::atomic<unsigned> renderSources{0}, modelOwners{0};
inline std::atomic<unsigned> commandSamples{0};
inline std::array<std::atomic<std::uint64_t>, 8> sourceSamples{};
inline std::mutex mutex;
inline std::array<Identity, 64> targets{};
inline std::array<ULONGLONG, 64> targetUntil{};
inline thread_local std::array<Identity, 16> pending{};
inline thread_local unsigned depth = 0;
struct Seen { Address key = 0, source = 0, props = 0; Identity id{}; };
inline std::array<Seen, 256> seen{};
inline std::array<Seen, 256> packetSeen{};
struct FireRoot { Address group = 0, link = 0; Identity id{}; };
inline std::array<FireRoot, 64> roots{};
struct GroupInfo { bool valid = false; Address actor = 0, link = 0, parent = 0, source = 0; };
inline GroupInfo InspectGroup(Address group) {
    if (!group || !groupVtable || !groupInterfaceVtable) return {};
    // One guarded read rather than many per-field queries on this hot path.
    const auto fields = Read<std::array<Address, 0x220 / sizeof(Address)>>(group);
    if (!fields.readable || fields.value[0] != groupVtable || fields.value[1] != groupInterfaceVtable ||
        fields.value[0x178 / 8] != group || fields.value[0x1D0 / 8] != group) return {};
    return {true, fields.value[0x170 / 8], fields.value[0x10 / 8], fields.value[0x218 / 8], fields.value[0x190 / 8]};
}
inline Address ModelGroup(Address source) {
    if (!source || !parentedModelVtable || !parentedModelType ||
        At<std::uint16_t>(source, 4).value != 0x0204) return 0;
    const auto owner = At<Address>(source, 0x38).value;
    if (!owner || At<Address>(owner, 0).value != parentedModelVtable) return 0;
    const auto props = At<Address>(owner, 0x38).value;
    if (!props || At<Address>(props, 0x78).value != parentedModelType) return 0;
    // Native 412308 inserts source+28; 3EA674 detaches it and clears +38.
    const auto next = At<Address>(source, 0x28).value;
    const auto previous = At<Address>(source, 0x30).value;
    if (!next || !previous || next == source+0x28 || previous == source+0x28 ||
        At<Address>(next, 8).value != source+0x28 ||
        At<Address>(previous, 0).value != source+0x28) return 0;
    const auto frame = At<Address>(owner, 0x30).value;
    if (frame < 0xB8 || !InspectGroup(frame-0xB8).valid ||
        At<Address>(source, 0x38).value != owner ||
        At<Address>(owner, 0x30).value != frame) return 0;
    return frame-0xB8;
}
inline bool LiveRoot(const FireRoot& root) {
    const auto info = InspectGroup(root.group);
    return info.valid && root.link && info.link == root.link && info.actor == root.id.actor &&
        At<Address>(root.link, 0).value == root.group && wraith_burn_visuals::Live(root.id);
}
inline FireRoot RootForGroup(Address group) {
    std::array<Address, 16> visited{}, queue{};
    std::size_t head = 0, tail = 1, count = 0;
    queue[0] = group;
    while (head < tail && count < visited.size()) {
        group = queue[head++];
        bool repeated = false;
        for (std::size_t i = 0; i < count; ++i) if (visited[i] == group) repeated = true;
        if (repeated) continue;
        visited[count++] = group;
        const auto info = InspectGroup(group);
        if (!info.valid) continue;
        {
            std::lock_guard<std::mutex> lock(mutex);
            for (const auto& root : roots)
                if (root.group == group && LiveRoot(root)) return root;
        }
        // Native request+ B8 is a pointer to the parent's embedded block,
        // copied to child+218 by 1AA5EC; 1BD0D0 recovers parent via -B8.
        if (info.parent >= 0xB8 && tail < queue.size()) queue[tail++] = info.parent-0xB8;
        // Attachments and native parent groups are independent ownership edges.
        const auto modelGroup = ModelGroup(info.source);
        if (modelGroup && tail < queue.size()) queue[tail++] = modelGroup;
    }
    return {};
}
inline void SampleSource(Address key, Address source, unsigned kind, Address modelGroup = 0) {
    const auto refType = At<Address>(source, 0x28).value;
    // User-mode pointers fit in 48 bits; reserve the low 16 for the source tag.
    const auto packed = ((std::uint64_t(refType) & 0xFFFFFFFFFFFFull) << 16) | (kind & 0xFFFFu);
    const auto token = packed ? packed : 1ull;
    for (auto& slot : sourceSamples) {
        auto previous = slot.load(std::memory_order_relaxed);
        if (previous == token) return;
        if (previous) continue;
        if (!slot.compare_exchange_strong(previous, token)) { if (previous == token) return; continue; }
        if (kind == 0x0204) {
            const auto owner = At<Address>(source, 0x38).value;
            wraith_burn::Log("fx-probe model-source source=%p owner=%p ownerVtable=%p frame=%p validatedGroup=%p parent=%p attachment=%p key=%p; no target attribution",
                reinterpret_cast<void*>(source), reinterpret_cast<void*>(owner),
                reinterpret_cast<void*>(At<Address>(owner, 0).value), reinterpret_cast<void*>(At<Address>(owner, 0x30).value),
                reinterpret_cast<void*>(modelGroup), reinterpret_cast<void*>(modelGroup ? At<Address>(modelGroup, 0x218).value : 0),
                reinterpret_cast<void*>(modelGroup ? At<Address>(modelGroup, 0x190).value : 0), reinterpret_cast<void*>(key));
            return;
        }
        wraith_burn::Log("fx-probe unassigned sourceKind=0x%04X source=%p refType=%p key=%p data=%p renderer=%p; no target attribution",
            kind, reinterpret_cast<void*>(source), reinterpret_cast<void*>(refType), reinterpret_cast<void*>(key),
            reinterpret_cast<void*>(At<Address>(key, 0x10).value),
            reinterpret_cast<void*>(At<Address>(key, 0x18).value));
        return;
    }
}
inline void FinishCapture(ULONGLONG now) {
    auto deadline = captureUntil.load(std::memory_order_relaxed);
    if (!deadline || now <= deadline || !captureUntil.compare_exchange_strong(deadline, 0)) return;
    wraith_burn::Log("fx-probe summary packets=%u gpu=%u groupViews=%u fireRootPackets=%u actorSources=%u origins=%u nodes=%u missingSource=%u otherKind=%u badRef=%u targetPackets=%u instances=%u renderSources=%u modelOwners=%u commandSamples=%u; observation only",
        packets.load(), gpuPackets.load(), groupViews.load(), rootPackets.load(), actorSources.load(), originSources.load(), nodeSources.load(),
        missingSources.load(), otherSources.load(), badReferences.load(), targetPackets.load(), instances.load(), renderSources.load(), modelOwners.load(), commandSamples.load());
}

inline Identity Resolve(Address manager) {
    Identity id{}; id.manager = manager;
    id.stats = At<Address>(manager, 0x18).value;
    id.actor = At<Address>(id.stats, 0x28).value;
    id.handle = At<std::uint32_t>(id.actor, 0x2BFC).value;
    return wraith_burn_visuals::Live(id) ? id : Identity{};
}
inline bool IsTarget(Address actor) {
    if (!actor) return false;
    const auto deadline = captureUntil.load(std::memory_order_relaxed);
    if (packetObservation && (!deadline || GetTickCount64() > deadline)) return false;
    for (unsigned i = 0; i < (std::min)(depth, unsigned(pending.size())); ++i)
        if (pending[i].actor == actor && wraith_burn_visuals::Live(pending[i])) return true;
    std::lock_guard<std::mutex> lock(mutex);
    for (std::size_t i = 0; i < targets.size(); ++i) {
        auto& id = targets[i];
        if (id.actor != actor) continue;
        // A dying victim may leave the combat fire state while native flames
        // still render on its corpse. Keep observational attribution for this
        // short capture window, subject to the full actor identity checks.
        if (!wraith_burn_visuals::Live(id) || (!packetObservation &&
            (GetTickCount64() > targetUntil[i] || !wraith_burn_visuals::Burning(id.manager)))) { id = {}; return false; }
        return true;
    }
    return false;
}
inline void Observe(Address manager, bool entering, bool changed) {
    if (entering) {
        if (!packetObservation) {
            std::lock_guard<std::mutex> lock(mutex);
            for (std::size_t i = 0; i < targets.size(); ++i) {
                auto& id = targets[i];
                if (id.actor && (GetTickCount64() > targetUntil[i] || !wraith_burn_visuals::Live(id) ||
                    !wraith_burn_visuals::Burning(id.manager))) id = {};
            }
            for (auto& root : roots) if (root.group && !LiveRoot(root)) root = {};
            if (depth < pending.size()) pending[depth] = Resolve(manager);
            ++depth; return;
        }
        const auto now = GetTickCount64(); FinishCapture(now);
        if (!captureUntil.load(std::memory_order_relaxed)) {
            packets=0; gpuPackets=0; actorSources=0; targetPackets=0; instances=0;
            originSources=0; nodeSources=0; missingSources=0; otherSources=0; badReferences=0;
            groupViews=0; rootPackets=0;
            renderSources=0; modelOwners=0;
            commandSamples=0;
            for (auto& slot : sourceSamples) slot.store(0, std::memory_order_relaxed);
            std::lock_guard<std::mutex> lock(mutex);
            targets = {}; seen = {}; packetSeen = {}; roots = {};
        }
        captureUntil.store(now+3000, std::memory_order_relaxed);
        if (depth < pending.size()) pending[depth] = Resolve(manager);
        ++depth; return;
    }
    if (!depth) return;
    --depth;
    if (depth >= pending.size()) return;
    const auto id = pending[depth]; pending[depth] = {};
    if (!changed || id.manager != manager || !wraith_burn_visuals::Live(id) ||
        !wraith_burn_visuals::Burning(manager)) return;
    std::lock_guard<std::mutex> lock(mutex);
    for (std::size_t i = 0; i < targets.size(); ++i) {
        auto& entry = targets[i];
        if (entry.actor && !wraith_burn_visuals::Live(entry)) entry = {};
        if (entry.actor == id.actor) { entry = id; targetUntil[i] = GetTickCount64()+3000; return; }
    }
    for (std::size_t i = 0; i < targets.size(); ++i)
        if (!targets[i].actor) { targets[i] = id; targetUntil[i] = GetTickCount64()+3000; return; }
}
inline void __fastcall Start(Address entry, Address context) {
    const auto actor = At<Address>(context, 0x48).value;
    const bool trace = installed && IsTarget(actor);
    const auto record = At<Address>(entry, 0x50).value;
    const auto state = trace && getState ? ReadRecord(getState(record)) : Record{};
    struct RestorePath {
        Address record=pathRecord; const char* path=replacementPath;
        ~RestorePath(){pathRecord=record;replacementPath=path;}
    } restore;
    pathRecord=0;replacementPath=nullptr; // Clear an unrelated nested start.
    if (trace && redirectWraithBodyFx && getPath &&
        (state.Named("Wraith_OnFire") || state.Named("Wraith_OnFire_KnockedDown"))) {
        replacementPath=MappedBodyPath(getPath(record));
        if(replacementPath)pathRecord=record;
    }
    originalStart(entry, context);
    if (!trace || !IsTarget(actor)) return;
    // Only owned body-fire states, including the restored native Wraith DoT.
    if (!state.Named("OnFire") && !state.Named("OnFire_KnockedDown") &&
        !state.Named("Wraith_OnFire") && !state.Named("Wraith_OnFire_KnockedDown")) return;
    char path[192]{};
    const auto name = getPath ? getPath(record) : 0;
    for (std::size_t i = 0; i + 1 < sizeof(path); ++i) {
        const auto c = Read<char>(name + i);
        if (!c.readable || !c.value) break;
        path[i] = c.value;
    }
    const auto link = At<Address>(entry, 0x18).value;
    const auto group = At<Address>(link, 0).value;
    bool registered = false;
    if (replacementPath || std::strcmp(path, "fx\\characters\\shared\\onfire\\orc_onfire_loop.fxp") == 0 ||
        std::strcmp(path, "fx\\characters\\shared\\onfire\\bale\\orc_onbalefire_loop.fxp") == 0) {
        const auto stats = At<Address>(actor, 0x26A8).value;
        const auto id = Resolve(At<Address>(stats, 0x2F0).value);
        const FireRoot root{group, link, id};
        if (id.actor == actor && LiveRoot(root)) {
            std::lock_guard<std::mutex> lock(mutex);
            for (auto& slot : roots) {
                if (slot.group && slot.group != group && LiveRoot(slot)) continue;
                slot = root; registered = true; break;
            }
        }
    }
    if (packetObservation) wraith_burn::Log("fx-probe state=%s path=%s actor=%p entry=%p link=%p group=%p groupActor=%p parent=%p source=%p fireRoot=%u",
        state.name.data(), path, reinterpret_cast<void*>(actor), reinterpret_cast<void*>(entry),
        reinterpret_cast<void*>(link), reinterpret_cast<void*>(group),
        reinterpret_cast<void*>(At<Address>(group, 0x170).value),
        reinterpret_cast<void*>(At<Address>(group, 0x218).value),
        reinterpret_cast<void*>(At<Address>(group, 0x190).value), unsigned(registered));
}
inline bool First(Address key, Address source, Address props, const Identity& id, bool command = false) {
    std::lock_guard<std::mutex> lock(mutex);
    auto& cache = command ? packetSeen : seen;
    for (const auto& entry : cache) {
        if (entry.key == key && entry.source == source && entry.props == props &&
            entry.id.actor == id.actor && entry.id.handle == id.handle) return false;
    }
    for (auto& entry : cache) if (entry.key && !wraith_burn_visuals::Live(entry.id)) entry = {};
    for (auto& entry : cache) if (!entry.key) { entry = {key, source, props, id}; return true; }
    return false; // Bound observation storage; never evict live instances.
}
struct RendererInfo {
    Address data = 0, object = 0, vtable = 0, shared = 0, props = 0;
    bool valid = false;
};
inline RendererInfo Renderer(Address key, Address expectedProps) {
    RendererInfo info{};
    // Native 24AF31 / 24AF49: render interface is [key+10]+8.
    // key+18 is a different object and does not have this wrapper's fields.
    info.data = At<Address>(key, 0x10).value;
    if (!info.data) return info;
    info.object = At<Address>(info.data, 8).value;
    if (!info.object) return info;
    info.vtable = At<Address>(info.object, 0).value;
    if (!gpuWrapperVtable || info.vtable != gpuWrapperVtable) return info;
    info.props = At<Address>(info.object, 0xE8).value;
    if (!expectedProps || info.props != expectedProps) return info;
    info.shared = At<Address>(info.object, 0x48).value;
    info.valid = true;
    return info;
}
inline bool PacketFields(Address output, Address key = 0, Address source = 0, Address props = 0, const Identity& id = {}) {
    const auto packet = At<Address>(output, 0);
    const auto count = At<unsigned>(output, 8);
    if (!packet.readable || !count.readable || !packet.value || count.value != 1) return false;
    // 24AF14 creates a C8-byte command. 30C61C passes command+4 to
    // 30C850, which copies BC bytes into this instance's GPU parameter slot.
    // Log numeric offsets; shader/palette semantics are not yet established.
    const auto fields = Read<std::array<float, 0xC8 / sizeof(float)>>(packet.value);
    if (!fields.readable) return false;
    // Failed/empty commands must not consume the per-instance sample slot.
    if (key && !First(key, source, props, id, true)) return false;
    if (key) ++commandSamples;
    for (const unsigned offset : {0x64u, 0x74u, 0x84u, 0x94u, 0xA4u}) {
        const auto i = offset / sizeof(float);
        wraith_burn::Log("fx-probe packet fields offset=0x%X values=(%.6g,%.6g,%.6g) packet=%p; observation only",
            offset, double(fields.value[i]), double(fields.value[i+1]), double(fields.value[i+2]),
            reinterpret_cast<void*>(packet.value));
    }
    return true;
}
inline Address __fastcall Packet(Address key, Address output, Address time, Address context, bool flag) {
    const auto result = originalPacket(key, output, time, context, flag);
    if (!installed) return result;
    const auto now = GetTickCount64();
    const auto deadline = captureUntil.load(std::memory_order_relaxed);
    if (!deadline || now > deadline) { if (deadline) FinishCapture(now); return result; }
    ++packets;
    const auto props = At<Address>(key, 8).value;
    if (!props || At<Address>(props, 0x78).value != gpuType) return result;
    ++gpuPackets;
    // Most keys reference the group's embedded update block at +F4.
    // Validate native headers/backlinks and follow parents to the exact fire root.
    const auto source = At<Address>(key, 0x20).value;
    auto group = source >= 0xF4 ? source - 0xF4 : 0;
    Identity id{}; Address ownerRoot = 0;
    const char* route = "actor-source";
    if (InspectGroup(group).valid) {
        ++groupViews;
        const auto root = RootForGroup(group);
        if (!root.group) return result;
        id = root.id; ownerRoot = root.group; route = "fire-root";
        ++rootPackets;
    } else {
    // Context+8 is frame-update data, not an FX group. Actor-backed spatial
    // sources carry kind 0x0201 (origin) or 0x0202 (attachment node), with the
    // same actor weak ref at +28. Native 5DB694 / 4307EC build these layouts.
    const auto kind = At<std::uint16_t>(source, 4);
    if (!source || !kind.readable) { ++missingSources; SampleSource(key, source, 0xFFFF); return result; }
    if (kind.value == 0x0204) {
        ++renderSources;
        group = ModelGroup(source);
        if (!group) { ++badReferences; SampleSource(key, source, kind.value); return result; }
        ++modelOwners;
        const auto root = RootForGroup(group);
        if (!root.group) { SampleSource(key, source, kind.value, group); return result; }
        id = root.id; ownerRoot = root.group; route = "fire-root-model";
        ++rootPackets;
    } else {
    if (kind.value == 0x0201) ++originSources;
    else if (kind.value == 0x0202) ++nodeSources;
    else { ++otherSources; SampleSource(key, source, kind.value); return result; }
    if (At<Address>(source, 0x28).value != actorSourceVtable) {
        ++badReferences; SampleSource(key, source, kind.value); return result;
    }
    ++actorSources;
    const auto actor = At<Address>(source, 0x48).value;
    if (!IsTarget(actor)) return result;
    const auto stats = At<Address>(actor, 0x26A8).value;
    id = Resolve(At<Address>(stats, 0x2F0).value);
    if (id.actor != actor) return result;
    }
    }
    ++targetPackets;
    const auto render = Renderer(key, props);
    if (render.valid) PacketFields(output, key, source, props, id);
    if (!First(key, source, props, id)) return result;
    ++instances;
    const auto renderer = render.object;
    const auto vtable = render.vtable;
    const auto command = At<Address>(output, 0);
    const auto commandCount = At<unsigned>(output, 8);
    wraith_burn::Log("fx-probe GPU route=%s group=%p fireRoot=%p actor=%p source=%p key=%p props=%p data=%p renderer=%p vtable=%p rendererValid=%u shared=%p rendererProps=%p result=%p spanReadable=%u command=%p commandCount=%u",
        route, reinterpret_cast<void*>(ownerRoot ? group : 0), reinterpret_cast<void*>(ownerRoot),
        reinterpret_cast<void*>(id.actor), reinterpret_cast<void*>(source), reinterpret_cast<void*>(key),
        reinterpret_cast<void*>(props), reinterpret_cast<void*>(render.data), reinterpret_cast<void*>(renderer), reinterpret_cast<void*>(vtable), unsigned(render.valid),
        reinterpret_cast<void*>(render.shared), reinterpret_cast<void*>(render.props), reinterpret_cast<void*>(result),
        unsigned(command.readable && commandCount.readable), reinterpret_cast<void*>(command.value), commandCount.value);
    if (!render.valid) return result;
    // Record interface slots without invoking unknown virtual methods.
    const auto slots = Read<std::array<Address, 12>>(vtable);
    if (slots.readable) {
        char line[320]{}; std::size_t used = 0;
        for (const auto address : slots.value) {
            const int length = std::snprintf(line + used, sizeof(line) - used, " %p", reinterpret_cast<void*>(address));
            if (length <= 0 || std::size_t(length) >= sizeof(line) - used) break;
            used += std::size_t(length);
        }
        wraith_burn::Log("fx-probe GPU interface:%s", line);
    }
    return result;
}
inline bool AnyHook() { return startHook || packetHook || pathHook; }
inline Address State(Address record) {
    const auto base = ring_might::Base();
    const auto metadata = At<Address>(base+0x2653960, 0);
    if (!record || !metadata.readable || !metadata.value) return 0;
    // Same generic record getter and CombatState field descriptor used by
    // native 2C2C9C; no game function is called to apply or change a state.
    using ReadField = Address(__fastcall*)(Address, Address, unsigned, const Address*);
    const Address empty = 0;
    return reinterpret_cast<ReadField>(base+0x115AE24)(record, metadata.value+0x20, 0, &empty);
}
inline bool Remove() {
    if (wraith_burn::onStateApplication == &Observe) wraith_burn::onStateApplication = nullptr;
    installed = false;
    redirectWraithBodyFx = false;
    captureUntil.store(0, std::memory_order_relaxed);
    bool ok = true;
    for (auto* hook : {&pathHook, &packetHook, &startHook}) {
        if (*hook && !(*hook)->unHook()) { ok = false; continue; }
        hook->reset();
    }
    if (ok) ok=pathGateway.Remove();
    if (ok) { originalPath=nullptr;originalStart = nullptr; originalPacket = nullptr; targets = {}; targetUntil = {}; seen = {}; packetSeen = {}; roots = {}; }
    return ok;
}
inline bool Install(bool capturePackets = true) {
    if (AnyHook() || !wraith_burn::installed || wraith_burn::onStateApplication) return false;
    const auto base = ring_might::Base();
    constexpr unsigned char startBytes[]{0x40,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x56,0x41,0x57};
    constexpr unsigned char packetBytes[]{0x48,0x8b,0xc4,0x48,0x89,0x58,0x08,0x48,0x89,0x68,0x10};
    if (!wraith_burn_visuals::Signature(base+0x2C2FC4, startBytes) ||
        (capturePackets && !wraith_burn_visuals::Signature(base+0x24AF14, packetBytes))) return false;
    startHook = std::make_unique<PLH::x64Detour>(base+0x2C2FC4, reinterpret_cast<Address>(&Start), &startTrampoline);
    if (!startHook->hook()) { startHook.reset(); return false; }
    originalStart = PLH::FnCast(startTrampoline, static_cast<StartFn>(nullptr));
    if (capturePackets) {
        packetHook = std::make_unique<PLH::x64Detour>(base+0x24AF14, reinterpret_cast<Address>(&Packet), &packetTrampoline);
        if (!packetHook->hook()) { packetHook.reset(); Remove(); return false; }
        originalPacket = PLH::FnCast(packetTrampoline, static_cast<PacketFn>(nullptr));
    }
    if (!capturePackets) {
        constexpr unsigned char pathBytes[]{0x48,0x83,0xec,0x28,0x4c,0x8b,0xd1};
        if (!wraith_burn_visuals::Signature(base+0x1CB650,pathBytes) || !pathGateway.Create(reinterpret_cast<Address>(&BodyPath))) {Remove();return false;}
        pathHook=std::make_unique<PLH::x64Detour>(base+0x1CB650,pathGateway.entry,&pathTrampoline);
        if(!pathHook->hook()){pathHook.reset();Remove();return false;}
        originalPath=PLH::FnCast(pathTrampoline,static_cast<Getter>(nullptr));
    }
    getState = &State;
    getPath = originalPath ? originalPath : reinterpret_cast<Getter>(base+0x1CB650);
    gpuType = base+0x26822D0;
    actorSourceVtable = base+0x1DAA9D0;
    groupVtable = base+0x1DAB360; groupInterfaceVtable = base+0x1DAB350;
    parentedModelVtable = base+0x1DB47A8; parentedModelType = base+0x26826D0;
    gpuWrapperVtable = base+0x1DBC6B8;
    targets = {}; targetUntil = {}; seen = {}; packetSeen = {}; roots = {}; packetObservation = capturePackets; installed = true;
    wraith_burn::onStateApplication = &Observe;
    if (capturePackets) wraith_burn::Log("FX ownership probe v7 installed; retry until valid instance command; observation only; blue recolouring is not enabled");
    else wraith_burn::Log("fire-root ownership tracking v3 installed; owned Orc/Olog body-fire paths; packet observation disabled");
    return true;
}
} // namespace sow::wraith_burn_fx_probe
