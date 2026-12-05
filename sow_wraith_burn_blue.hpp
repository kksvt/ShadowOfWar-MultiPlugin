#pragma once
// Experimental scoped stock Wraith palette. Native handles/queues own all data.
#include "sow_wraith_burn_fx_probe.hpp"

namespace sow::wraith_burn_blue {
namespace ownership = wraith_burn_fx_probe;
using GpuFn = void(__fastcall*)(Address);
using ModelFn = bool(__fastcall*)(Address, Address);
using CreateFn = Address(__fastcall*)(Address, Address*, Address);
using FloatFn = void(__fastcall*)(Address, std::uint32_t, float);
using ReleaseFn = void(__fastcall*)(Address);
using BindFn = void(__fastcall*)(Address, unsigned, const Address*);
inline GpuFn originalGpu = nullptr;
inline ModelFn originalModel = nullptr;
// Optional model-creation observer. Share this native entry rather than stack
// a second detour when another feature owns a different FX model clone.
inline void(*modelObserver)(Address,Address)=nullptr;
inline CreateFn create = nullptr;
inline FloatFn setFloat = nullptr;
inline ReleaseFn release = nullptr;
inline BindFn bindActor = nullptr;
inline Address handleVtable = 0, gpuDrawVtable = 0, modelDrawVtable = 0;
inline Address actorWrapperVtable = 0, sourceActorWrapperVtable = 0, modelWrapperVtable = 0;
inline Address modelContextVtable = 0, gpuSetter = 0, modelSetter = 0;
inline std::uint32_t fireLut = 0, balefire = 0;
inline bool installed = false;
inline std::unique_ptr<PLH::x64Detour> gpuHook, modelHook;
inline std::uint64_t gpuTrampoline = 0, modelTrampoline = 0;

inline ownership::FireRoot GpuRoot(Address key) {
    const auto props = At<Address>(key, 8).value;
    if (!props || At<Address>(props, 0x78).value != ownership::gpuType) return {};
    const auto source = At<Address>(key, 0x20).value;
    if (!source) return {};
    if (source >= 0xF4 && ownership::InspectGroup(source-0xF4).valid)
        return ownership::RootForGroup(source-0xF4);
    const auto group = ownership::ModelGroup(source);
    return group ? ownership::RootForGroup(group) : ownership::FireRoot{};
}
inline ownership::FireRoot ModelRoot(Address key) {
    const auto props = At<Address>(key, 0x38).value;
    if (!props || At<Address>(props, 0x78).value != ownership::parentedModelType) return {};
    const auto frame = At<Address>(key, 0x30).value;
    return frame >= 0xB8 ? ownership::RootForGroup(frame-0xB8) : ownership::FireRoot{};
}
struct Handle {
    Address value = 0;
    Handle() = default;
    Handle(const Handle&) = delete;
    Handle& operator=(const Handle&) = delete;
    ~Handle() { if (value && release) release(value); }
};
inline bool Palette(Handle& handle, Address commandOwner) {
    if (!create || !setFloat || !release || handle.value || !fireLut || !balefire) return false;
    // 4C37C4: fresh handle + separate parameter block. Third argument selects
    // its native queue owner; use the same owner as the receiving render object.
    create(0, &handle.value, commandOwner);
    if (!handle.value) return false;
    if (At<Address>(handle.value, 0).value != handleVtable) return false;
    setFloat(handle.value, balefire, 0.0f);
    setFloat(handle.value, fireLut, 1.0f);
    return true;
}
inline void Log(const char* component, const ownership::FireRoot& root, Address key, Address target, Address handle) {
    wraith_burn::Log("blue palette queued component=%s root=%p actor=%p key=%p target=%p handle=%p; LUT=1 balefire=0",
        component, reinterpret_cast<void*>(root.group), reinterpret_cast<void*>(root.id.actor),
        reinterpret_cast<void*>(key), reinterpret_cast<void*>(target), reinterpret_cast<void*>(handle));
}
inline bool BindDraw(Address draw, Address expectedVtable, Address expectedSetter,
                     std::size_t ownerOffset, unsigned channel, const ownership::FireRoot& root,
                     Address key, const char* component) {
    const auto vtable = At<Address>(draw, 0);
    if (!draw || !vtable.readable || vtable.value != expectedVtable ||
        At<Address>(vtable.value, 0xC8).value != expectedSetter) return false;
    const auto owner = At<Address>(draw, ownerOffset);
    if (!owner.readable || !ownership::LiveRoot(root)) return false;
    Handle handle;
    if (!Palette(handle, owner.value)) return false;
    // 1B4564/1B46DC retain block+1C for the queued bind. 1B4894 retains it
    // again in the receiver's override list. Releasing our handle is native-safe.
    reinterpret_cast<BindFn>(expectedSetter)(draw, channel, &handle.value);
    Log(component, root, key, draw, handle.value);
    return true;
}
inline void __fastcall Gpu(Address key) {
    originalGpu(key); // Keep the cached particle parameters and their binding.
    if (!installed) return;
    const auto root = GpuRoot(key);
    if (!root.group) return;
    const auto props = At<Address>(key, 8).value;
    const auto channel = At<unsigned>(props, 0xB0);
    if (!channel.readable) return;
    // Called during fresh render-object creation by 1B8138. C8 appends our
    // block; it does not replace the native cached particle-parameter block.
    BindDraw(At<Address>(key, 0x18).value, gpuDrawVtable, gpuSetter, 0x140,
             channel.value, root, key, "GPU");
}
inline bool __fastcall Model(Address key, Address context) {
    const auto before = At<Address>(key, 0x48).value;
    const bool result = originalModel(key, context);
    // Native 3E97E8 returns false even after creating a valid wrapper. Observe
    // the resulting objects; its return is not a creation-success predicate.
    if(modelObserver)modelObserver(key,context);
    if (!installed) return result;
    const auto root = ModelRoot(key);
    if (!root.group) return result;
    const auto wrapper = At<Address>(key, 0x48).value;
    const auto vtable = At<Address>(wrapper, 0).value;
    if (!wrapper) return result;
    if (vtable == actorWrapperVtable) {
        // The owned clone and source wrapper have different native vtables.
        // Never bind to the victim's original rendering actor.
        const auto source = At<Address>(key, 0x40).value;
        const auto actor = At<Address>(wrapper, 0x28).value;
        if (!source || At<Address>(source, 0).value != sourceActorWrapperVtable ||
            !actor || actor == At<Address>(source, 0x28).value ||
            At<Address>(wrapper, 0x30).value != key+0x20 ||
            At<Address>(context, 0).value != modelContextVtable) return result;
        const auto slot = At<Address>(actor, 0x238);
        // This is the loading context (32A8), not the larger rendering
        // context (3190). 77D9CC copies its +18 queue owner into model creation.
        const auto owner = At<Address>(context, 0x18);
        if (!slot.readable || slot.value || !owner.readable || !ownership::LiveRoot(root)) return result;
        Handle handle;
        if (!Palette(handle, owner.value)) return result;
        // 304D74 -> 1BF228 retains at clone+238 and propagates C8 overlays.
        // Native inherited draw parameters (1D0) remain independent.
        bindActor(actor, 0, &handle.value);
        if (At<Address>(actor, 0x238).value == handle.value)
            Log("model-actor-clone", root, key, actor, handle.value);
    } else if (vtable == modelWrapperVtable && !before) {
        // Standalone model: add once on wrapper creation, preserving the
        // inherited 1D0/1C8 description references and material-slot resources.
        BindDraw(At<Address>(wrapper, 0x20).value, modelDrawVtable, modelSetter,
                 0x680, 0, root, key, "model");
    }
    return result;
}
inline bool AnyHook() { return gpuHook || modelHook; }
inline bool Remove() {
    installed = false;
    ownership::redirectWraithBodyFx=false;
    bool ok = true;
    for (auto* hook : {&modelHook, &gpuHook}) {
        if (*hook && !(*hook)->unHook()) { ok = false; continue; }
        hook->reset();
    }
    if (ok) { originalGpu = nullptr; originalModel = nullptr; }
    // Native render objects/cloned actors own the queued blocks; no module
    // callbacks, private caches, or borrowed asset pointers survive removal.
    return ok;
}
inline bool Install() {
    if (AnyHook() || !ownership::installed || ownership::packetObservation) return false;
    const auto base = ring_might::Base();
    constexpr unsigned char gpuBytes[]{0x48,0x8B,0x41,0x10,0x4C,0x8B,0x49,0x18};
    constexpr unsigned char modelBytes[]{0x48,0x89,0x5C,0x24,0x08,0x55,0x56,0x57,0x41,0x56,0x41,0x57};
    constexpr unsigned char createBytes[]{0x48,0x89,0x5C,0x24,0x08,0x57,0x48,0x83,0xEC,0x20};
    constexpr unsigned char floatBytes[]{0x89,0x54,0x24,0x10,0x53,0x48,0x83,0xEC,0x30};
    constexpr unsigned char releaseBytes[]{0x40,0x53,0x48,0x83,0xEC,0x20};
    constexpr unsigned char bindBytes[]{0x48,0x89,0x5C,0x24,0x08,0x48,0x89,0x74,0x24,0x18};
    constexpr unsigned char hashBytes[]{0x0F,0xB6,0x01,0x84,0xC0,0x74,0x27};
    if (!wraith_burn_visuals::Signature(base+0x1B9538, gpuBytes) ||
        !wraith_burn_visuals::Signature(base+0x3E97E8, modelBytes) ||
        !wraith_burn_visuals::Signature(base+0x4C37C4, createBytes) ||
        !wraith_burn_visuals::Signature(base+0x3094FC, floatBytes) ||
        !wraith_burn_visuals::Signature(base+0x1BF718, releaseBytes) ||
        !wraith_burn_visuals::Signature(base+0x304D74, bindBytes) ||
        !wraith_burn_visuals::Signature(base+0x423E70, hashBytes)) return false;
    handleVtable=base+0x1DC47B8; gpuDrawVtable=base+0x1DAAFF0; modelDrawVtable=base+0x1FFE3E8;
    actorWrapperVtable=base+0x1DB48C0; sourceActorWrapperVtable=base+0x1DB4888;
    modelWrapperVtable=base+0x1DCA400; modelContextVtable=base+0x22F32A8;
    gpuSetter=base+0x1B4564; modelSetter=base+0x1B46DC;
    if (At<Address>(gpuDrawVtable,0xC8).value != gpuSetter ||
        At<Address>(modelDrawVtable,0xC8).value != modelSetter ||
        At<Address>(actorWrapperVtable,0x40).value != base+0x3EA70C ||
        At<Address>(modelContextVtable,0x78).value != base+0x77D9CC) return false;
    using HashFn = std::uint32_t(__fastcall*)(const char*, Address, std::uint32_t);
    const auto hash=reinterpret_cast<HashFn>(base+0x423E70);
    if (hash("k_nSpriteAlignment",0,0) != 0xE565CCD3u) return false;
    balefire=hash("k_fBalefire",0,0); fireLut=hash("k_fFireLUT",0,0);
    create=reinterpret_cast<CreateFn>(base+0x4C37C4);
    setFloat=reinterpret_cast<FloatFn>(base+0x3094FC);
    release=reinterpret_cast<ReleaseFn>(base+0x1BF718);
    bindActor=reinterpret_cast<BindFn>(base+0x304D74);
    gpuHook=std::make_unique<PLH::x64Detour>(base+0x1B9538,reinterpret_cast<Address>(&Gpu),&gpuTrampoline);
    if (!gpuHook->hook()) { gpuHook.reset(); return false; }
    originalGpu=PLH::FnCast(gpuTrampoline,static_cast<GpuFn>(nullptr));
    modelHook=std::make_unique<PLH::x64Detour>(base+0x3E97E8,reinterpret_cast<Address>(&Model),&modelTrampoline);
    if (!modelHook->hook()) { modelHook.reset(); Remove(); return false; }
    originalModel=PLH::FnCast(modelTrampoline,static_cast<ModelFn>(nullptr));
    installed=true;
    ownership::redirectWraithBodyFx=ownership::pathHook!=nullptr;
    wraith_burn::Log("blue palette v2 installed; owned Wraith body FX use normal-fire assets + private blue palette; native poison gameplay retained");
    return true;
}
} // namespace sow::wraith_burn_blue
