#pragma once
#include "sow_wraith_burn_blue.hpp"

// Private draw overlay for CurseSword PolyTrail. No shared material/texture edits.
namespace sow::empress_sword_trail {
using InitFn=bool(__fastcall*)(Address,Address);
using UpdateFn=void(__fastcall*)(Address);
using CreateFn=wraith_burn_blue::CreateFn;
using FloatFn=wraith_burn_blue::FloatFn;
using ReleaseFn=wraith_burn_blue::ReleaseFn;
using BindFn=wraith_burn_blue::BindFn;
using VectorFn=void(__fastcall*)(Address,unsigned,const float*);
struct API {CreateFn create=nullptr;FloatFn scalar=nullptr;ReleaseFn release=nullptr;BindFn bind=nullptr;};
inline API api{};
inline InitFn originalInit=nullptr;inline UpdateFn originalUpdate=nullptr;
inline std::unique_ptr<PLH::x64Detour> initHook,updateHook;
inline std::uint64_t initTrampoline=0,updateTrampoline=0;
inline std::atomic<bool> enabled{false},diagnostics{false};inline Address image=0;
inline bool(*ownsFrame)(Address)=nullptr;
inline unsigned fireLut=0,balefire=0,diffuseMult=0,tint=0;
struct Appearance {float palette=5;std::array<float,3> colour{1,1,1};bool operator==(const Appearance&)const=default;};
inline Appearance(*appearance)()=nullptr;
struct Binding {Address key=0,frame=0,draw=0;};
inline std::array<Binding,64> bindings{};inline std::mutex mutex;
inline std::atomic<unsigned> attempts{0},bound{0};inline std::atomic<Address> observedDrawType{0},observedSetter{0};
// Clear may run on the game thread after the FX callback/queue owner has gone.
// Cache identities only: never retain or release native handles from here.
inline void Clear() noexcept {std::lock_guard<std::mutex> lock(mutex);bindings={};}
inline bool Owned(Address key,Address& frame){
    if(!enabled.load(std::memory_order_relaxed) || !ownsFrame || At<Address>(key,0).value!=image+0x1DB7EE8)return false;
    const auto props=At<Address>(key,0x10).value;
    if(At<Address>(props,0x78).value!=image+0x2682810)return false;
    frame=At<Address>(key,8).value;return ownsFrame(frame);
}
inline void Apply(Address key){
    Address frame=0;if(!Owned(key,frame))return;
    const auto draw=At<Address>(key,0x90).value;if(!draw)return;
    std::lock_guard<std::mutex> lock(mutex);
    // Recheck after the lock: game-thread expiry clears ownership before cache.
    if(!ownsFrame(frame))return;
    Binding* slot=nullptr;
    const Appearance style=appearance?appearance():Appearance{};
    for(auto& b:bindings){if(b.key==key && b.frame==frame && b.draw==draw)return;if(!b.key && !slot)slot=&b;}
    if(!slot)return;
    const bool tracing=diagnostics.load(std::memory_order_relaxed);if(tracing)++attempts;
    const auto type=Read<Address>(draw).value,setter=At<Address>(type,0xC8).value;
    if(tracing){observedDrawType=type;observedSetter=setter;}
    // 1B4564 is the known render-base C8 implementation; it consumes the queue
    // owner at +140. Reject any other receiver layout instead of guessing it.
    if(setter!=image+0x1B4564 || !api.create || !api.scalar || !api.release || !api.bind)return;
    const auto owner=At<Address>(draw,0x140);if(!owner.readable)return;
    // At most one allocation attempt per live key/draw. Do not retry failed
    // native allocations every render update; a new activation clears this.
    *slot={key,frame,draw};
    Address handle=0;api.create(0,&handle,owner.value);if(!handle)return;
    if(Read<Address>(handle).value==image+0x1DC47B8){
        const auto vector=At<Address>(image+0x1DC47B8,0x38).value;
        if(vector && fireLut && balefire && diffuseMult && tint){
            // Shader: LUT emission + DiffuseMult * vertex colour. Disable the
            // green diffuse contribution while preserving alpha/dark smoke.
            // Neutral Tint avoids multiplying the red lookup by a colour mask.
            api.scalar(handle,fireLut,style.palette);api.scalar(handle,balefire,0.0f);api.scalar(handle,diffuseMult,0.0f);
            reinterpret_cast<VectorFn>(vector)(handle,tint,style.colour.data());
            api.bind(draw,0,&handle);if(tracing)++bound;
        }
    }
    // Bind retains the parameter block. Release our temporary handle on this
    // same callback/queue, not later from Service/Clear or a different thread.
    api.release(handle);
}
inline bool __fastcall Init(Address key,Address context){const bool result=originalInit(key,context);Apply(key);return result;}
inline void __fastcall Update(Address key){originalUpdate(key);Apply(key);}
inline bool Remove(){
    enabled=false;Clear();
    for(auto* h:{&updateHook,&initHook}){if(*h){if(!(*h)->unHook())return false;h->reset();}}
    originalInit=nullptr;originalUpdate=nullptr;ownsFrame=nullptr;appearance=nullptr;api={};image=0;return true;
}
inline bool Install(Address base,bool(*ownership)(Address),bool log=false,Appearance(*style)()=nullptr){
    if(enabled || initHook || updateHook || !base || !ownership)return false;
    diagnostics=log;
    constexpr std::array<unsigned char,12> initBytes{0x48,0x89,0x5C,0x24,0x08,0x48,0x89,0x7C,0x24,0x10,0x55,0x48};
    constexpr std::array<unsigned char,12> updateBytes{0x48,0x8B,0xC4,0x48,0x89,0x58,0x08,0x48,0x89,0x78,0x18,0x48};
    constexpr std::array<unsigned char,12> createBytes{0x48,0x89,0x5C,0x24,0x08,0x57,0x48,0x83,0xEC,0x20,0xB9,0x20};
    constexpr std::array<unsigned char,10> floatBytes{0x89,0x54,0x24,0x10,0x53,0x48,0x83,0xEC,0x30,0x8B};
    constexpr std::array<unsigned char,8> releaseBytes{0x40,0x53,0x48,0x83,0xEC,0x20,0x8B,0x41};
    constexpr std::array<unsigned char,10> bindBytes{0x40,0x53,0x48,0x83,0xEC,0x40,0x49,0x83,0x38,0};
    if(Read<std::array<unsigned char,12>>(base+0x6D9168).value!=initBytes ||
        Read<std::array<unsigned char,12>>(base+0x1ACDBC).value!=updateBytes ||
        Read<std::array<unsigned char,12>>(base+0x4C37C4).value!=createBytes ||
        Read<std::array<unsigned char,10>>(base+0x3094FC).value!=floatBytes ||
        Read<std::array<unsigned char,8>>(base+0x1BF718).value!=releaseBytes ||
        Read<std::array<unsigned char,10>>(base+0x1B4564).value!=bindBytes)return false;
    image=base;ownsFrame=ownership;appearance=style;
    using HashFn=unsigned(__fastcall*)(const char*,Address,unsigned);const auto hash=reinterpret_cast<HashFn>(base+0x423E70);
    fireLut=hash("k_fFireLUT",0,0);balefire=hash("k_fBalefire",0,0);diffuseMult=hash("k_fDiffuseMult",0,0);tint=hash("k_cTint",0,0);
    api={reinterpret_cast<CreateFn>(base+0x4C37C4),reinterpret_cast<FloatFn>(base+0x3094FC),reinterpret_cast<ReleaseFn>(base+0x1BF718),reinterpret_cast<BindFn>(base+0x1B4564)};
    initHook=std::make_unique<PLH::x64Detour>(base+0x6D9168,reinterpret_cast<Address>(&Init),&initTrampoline);
    if(!initHook->hook()){initHook.reset();Remove();return false;}
    originalInit=PLH::FnCast(initTrampoline,static_cast<InitFn>(nullptr));
    updateHook=std::make_unique<PLH::x64Detour>(base+0x1ACDBC,reinterpret_cast<Address>(&Update),&updateTrampoline);
    if(!updateHook->hook()){updateHook.reset();Remove();return false;}
    originalUpdate=PLH::FnCast(updateTrampoline,static_cast<UpdateFn>(nullptr));enabled=true;return true;
}
} // namespace sow::empress_sword_trail
