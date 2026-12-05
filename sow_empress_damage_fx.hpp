#pragma once
#include "sow_wraith_burn_blue.hpp"

// Owned HUD marker + green palette on its FX model clone. No spectral state,
// combat buff, original-player material bind, or shared material mutation.
namespace sow::empress_damage_fx {
using CreateMarkerFn=Address(__fastcall*)(Address*);
using DeleteMarkerFn=void(__fastcall*)(Address*);
using MarkerFn=void(__fastcall*)(Address,Address);
using EnableFn=void(__fastcall*)(Address,bool);
using VectorFn=void(__fastcall*)(Address,unsigned,const float*);
using ModelFn=wraith_burn_blue::ModelFn;
inline CreateMarkerFn createMarker=nullptr;inline DeleteMarkerFn deleteMarker=nullptr;
inline MarkerFn markerType=nullptr,markerBind=nullptr;inline EnableFn markerEnable=nullptr;
inline wraith_burn_blue::CreateFn createPalette=nullptr;
inline wraith_burn_blue::ReleaseFn releasePalette=nullptr;
inline wraith_burn_blue::BindFn bindPalette=nullptr;inline VectorFn setVector=nullptr;
inline wraith_burn_blue::FloatFn setFloat=nullptr;
inline Address(*lookup)(Address,const char*)=&ring_might::Lookup;
inline void(*report)(const char*)=nullptr;
inline void(*previousModelObserver)(Address,Address)=nullptr;
inline ModelFn originalModel=nullptr;
inline std::unique_ptr<PLH::x64Detour> modelHook;inline std::uint64_t modelTrampoline=0;
inline bool enabled=false,shared=false,attempted=false;
inline Address baseAddress=0,marker=0;inline unsigned colorHash=0;
inline unsigned falloffHash=0;inline float fillAmount=0.85f;
struct Identity {Address stats=0,actor=0,object=0,marker=0;unsigned handle=0;};
inline Identity owned{};
inline std::atomic<std::shared_ptr<const Identity>> published{nullptr};
inline std::atomic<bool> paletteReported{false};
inline void Log(const char* text){if(report)report(text);}
inline bool Live(const Identity& id){const auto h=At<unsigned>(id.actor,0x2BFC);
    return id.actor && id.object && h.readable && h.value==id.handle && ring_might::IsPlayer(id.stats) &&
        At<Address>(id.stats,0x28).value==id.actor && At<Address>(id.actor,0x26A8).value==id.stats &&
        At<Address>(id.stats,0x48).value==id.object;
}
// Native 1CD1A4 -> 1BB950 registers the FX group at marker+D8 via 4EE144.
// The back-link is exact instance ownership, not merely a matching actor.
inline bool OwnedGroup(Address group,const Identity& id){
    return Live(id) && At<Address>(group,0).value==baseAddress+0x1DAB360 &&
        At<Address>(group,8).value==baseAddress+0x1DAB350 &&
        At<Address>(group,0x10).value==id.marker+0xD8 && At<Address>(id.marker,0xD8).value==group;
}
inline void ObserveModel(Address key,Address context){
    if(previousModelObserver)previousModelObserver(key,context);
    const auto id=published.load();if(!id || !id->marker)return;
    const auto frame=At<Address>(key,0x30).value;
    if(frame<0xB8 || !OwnedGroup(frame-0xB8,*id))return;
    const auto wrapper=At<Address>(key,0x48).value,source=At<Address>(key,0x40).value;
    if(At<Address>(wrapper,0).value!=baseAddress+0x1DB48C0 ||
        At<Address>(source,0).value!=baseAddress+0x1DB4888 ||
        At<Address>(wrapper,0x30).value!=key+0x20 || At<Address>(context,0).value!=baseAddress+0x22F32A8)return;
    const auto clone=At<Address>(wrapper,0x28).value;
    if(!clone || clone==At<Address>(source,0x28).value || At<Address>(clone,0x238).value)return;
    const auto queue=At<Address>(context,0x18);if(!queue.readable)return;
    Address palette=0;createPalette(0,&palette,queue.value);if(!palette)return;
    if(At<Address>(palette,0).value==baseAddress+0x1DC47B8){
        // k_cObjColor is RGB. Native override keys include the parameter type:
        // Vector (0x2...) and Vector4 (0x3...) are distinct even for one hash.
        constexpr float green[]{0.12f,1.0f,0.38f};
        setVector(palette,colorHash,green);
        // Shader alpha remaps the rim with k_fFalloffAmt; lower values reduce
        // interior fill without changing RGB. Native red material uses 1.1.
        setFloat(palette,falloffHash,fillAmount);bindPalette(clone,0,&palette);
        if(At<Address>(clone,0x238).value==palette && !paletteReported.exchange(true))
            Log("RGB green outline palette bound to owned marker clone; original armour untouched");
    }
    releasePalette(palette); // Native bind retains the queued parameter block.
}
inline bool __fastcall Model(Address key,Address context){const bool result=originalModel(key,context);
    // 3E97E8's normal path ends with xor al,al. Validate objects, not this bit.
    ObserveModel(key,context);return result;}
inline void Clear() noexcept {
    published.store(nullptr);const auto old=marker;marker=0;owned={};attempted=false;paletteReported=false;
    if(old && deleteMarker){auto temporary=old;deleteMarker(&temporary);Log("green outline marker removed");}
}
inline void Sync(Address stats,Address actor,bool active) noexcept {
    if(!enabled)return;if(!active){Clear();return;}
    const auto h=At<unsigned>(actor,0x2BFC);Identity next{stats,actor,At<Address>(stats,0x48).value,0,h.value};
    if(!h.readable || !Live(next)){Clear();return;}
    if(attempted && owned.stats==stats && owned.actor==actor && owned.handle==h.value && owned.object==next.object)return;
    Clear();owned=next;attempted=true;
    const auto type=lookup(0x2701688,"Combat_Marked");
    if(!type){Log("green marker unavailable: Combat_Marked lookup failed");return;}
    createMarker(&marker);if(!marker){Log("green marker allocation failed");return;}
    markerType(marker,type);markerBind(marker,next.object);owned.marker=marker;
    published.store(std::make_shared<const Identity>(owned));markerEnable(marker,true);
    Log("green outline marker enabled; model-colour confirmation follows when FX is created");
}
inline void Remove() noexcept {
    Clear();enabled=false;
    if(shared && wraith_burn_blue::modelObserver==&ObserveModel)wraith_burn_blue::modelObserver=previousModelObserver;
    if(modelHook){if(!modelHook->unHook())return;modelHook.reset();}
    shared=false;previousModelObserver=nullptr;originalModel=nullptr;report=nullptr;
}
inline Address RGBSetter(Address base) noexcept {
    constexpr unsigned char vectorBytes[]{0x89,0x54,0x24,0x10,0x53,0x48,0x83,0xEC,0x40};
    constexpr unsigned char rgbCopyBytes[]{0x41,0x8B,0x40,0x08};
    const auto candidate=At<Address>(base+0x1DC47B8,0x38);
    return base && candidate.readable && At<Address>(base+0x1DC47B8,0x48).value==base+0x3E2518 &&
        wraith_burn_visuals::Signature(candidate.value,vectorBytes) &&
        wraith_burn_visuals::Signature(candidate.value+0x1F,rgbCopyBytes)?candidate.value:0;
}
inline bool Install(Address base,bool requested,float fill=0.85f) noexcept {
    Remove();if(!requested)return true;if(modelHook)return false;
    if(!std::isfinite(fill) || fill<0.05f || fill>2.0f)return false;
    constexpr unsigned char markerCreateBytes[]{0x40,0x53,0x48,0x83,0xEC,0x20,0x48,0x8B,0xD9};
    constexpr unsigned char markerDeleteBytes[]{0x48,0x8B,0x09,0x48,0x85,0xC9};
    constexpr unsigned char markerTypeBytes[]{0x48,0x83,0xEC,0x28,0x48,0x3B,0x51,0x38};
    constexpr unsigned char markerBindBytes[]{0x48,0x89,0x5C,0x24,0x08,0x48,0x89,0x74,0x24,0x10};
    constexpr unsigned char hashBytes[]{0x0F,0xB6,0x01,0x84,0xC0,0x74,0x27};
    constexpr unsigned char vectorBytes[]{0x89,0x54,0x24,0x10,0x53,0x48,0x83,0xEC,0x40};
    constexpr unsigned char floatBytes[]{0x89,0x54,0x24,0x10,0x53,0x48,0x83,0xEC,0x30};
    constexpr unsigned char createBytes[]{0x48,0x89,0x5C,0x24,0x08,0x57,0x48,0x83,0xEC,0x20};
    constexpr unsigned char releaseBytes[]{0x40,0x53,0x48,0x83,0xEC,0x20};
    constexpr unsigned char bindBytes[]{0x48,0x89,0x5C,0x24,0x08,0x48,0x89,0x74,0x24,0x18};
    constexpr unsigned char modelBytes[]{0x48,0x89,0x5C,0x24,0x08,0x55,0x56,0x57,0x41,0x56,0x41,0x57};
    if(!base || !wraith_burn_visuals::Signature(base+0x60CE2C,markerCreateBytes) ||
        !wraith_burn_visuals::Signature(base+0x4EE4C8,markerDeleteBytes) ||
        !wraith_burn_visuals::Signature(base+0x3576A4,markerTypeBytes) ||
        !wraith_burn_visuals::Signature(base+0x357C2C,markerBindBytes) ||
        !wraith_burn_visuals::Signature(base+0x2F47B0,createBytes) ||
        !wraith_burn_visuals::Signature(base+0x423E70,hashBytes) ||
        !wraith_burn_visuals::Signature(base+0x3E2518,vectorBytes) ||
        !wraith_burn_visuals::Signature(base+0x3094FC,floatBytes) ||
        !wraith_burn_visuals::Signature(base+0x4C37C4,createBytes) ||
        !wraith_burn_visuals::Signature(base+0x1BF718,releaseBytes) ||
        !wraith_burn_visuals::Signature(base+0x304D74,bindBytes))return false;
    // SetParamVector is unpacked native code. Resolve the verified virtual slot
    // rather than bake its runtime allocation address into the plugin. +48 is
    // SetParamVector4, the wrong typed override used by the previous build.
    const auto rgbSetter=RGBSetter(base);if(!rgbSetter)return false;
    baseAddress=base;createMarker=reinterpret_cast<CreateMarkerFn>(base+0x60CE2C);
    deleteMarker=reinterpret_cast<DeleteMarkerFn>(base+0x4EE4C8);markerType=reinterpret_cast<MarkerFn>(base+0x3576A4);
    markerBind=reinterpret_cast<MarkerFn>(base+0x357C2C);markerEnable=reinterpret_cast<EnableFn>(base+0x2F47B0);
    createPalette=reinterpret_cast<wraith_burn_blue::CreateFn>(base+0x4C37C4);
    releasePalette=reinterpret_cast<wraith_burn_blue::ReleaseFn>(base+0x1BF718);
    bindPalette=reinterpret_cast<wraith_burn_blue::BindFn>(base+0x304D74);setVector=reinterpret_cast<VectorFn>(rgbSetter);
    using HashFn=unsigned(__fastcall*)(const char*,Address,unsigned);
    colorHash=reinterpret_cast<HashFn>(base+0x423E70)("k_cObjColor",0,0);
    falloffHash=reinterpret_cast<HashFn>(base+0x423E70)("k_fFalloffAmt",0,0);fillAmount=fill;
    setFloat=reinterpret_cast<wraith_burn_blue::FloatFn>(base+0x3094FC);
    if(wraith_burn_blue::installed){shared=true;previousModelObserver=wraith_burn_blue::modelObserver;wraith_burn_blue::modelObserver=&ObserveModel;}
    else {
        if(!wraith_burn_visuals::Signature(base+0x3E97E8,modelBytes))return false;
        modelHook=std::make_unique<PLH::x64Detour>(base+0x3E97E8,reinterpret_cast<Address>(&Model),&modelTrampoline);
        if(!modelHook->hook()){modelHook.reset();return false;}
        originalModel=PLH::FnCast(modelTrampoline,static_cast<ModelFn>(nullptr));
    }
    enabled=true;return true;
}
} // namespace sow::empress_damage_fx
