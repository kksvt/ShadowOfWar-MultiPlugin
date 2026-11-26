#pragma once
// Elven Light follow-up using the native Combat/Actions/SetBrand true handler.
#include "sow_wraith_burn.hpp"
namespace sow::elven_light_brand {
using BrandFn=void(__fastcall*)(Address,Address);
using PlayerFn=bool(*)(Address);
inline BrandFn nativeBrand=nullptr;
inline PlayerFn player=&ring_might::IsPlayer;
inline bool installed=false,diagnostics=true;
inline Address moduleBase=0;
inline thread_local bool branding=false;
inline std::unique_ptr<PLH::x64Detour> dispatchHook;
inline std::uint64_t dispatchTrampoline=0;
inline void Log(const char* event,Address target,unsigned branded=0) {
    if(!diagnostics)return;
    char text[256]{};std::snprintf(text,sizeof(text),"[ElvenBrand] %s target=%p brandedFlag=%u\n",event,reinterpret_cast<void*>(target),branded);
    OutputDebugStringA(text);if(GetConsoleWindow()){std::fputs(text,stdout);std::fflush(stdout);}
}
inline bool LightTick(const Record& tick) {
    // Only shipped non-elemental and freezing ticks; exclude fire/poison, healing and AI Talion.
    for(const auto* name:{"WraithAoE_Lvl1_HC_Low","WraithAoE_Lvl1_HC_High",
        "WraithAoE_Lvl2_HC_Low","WraithAoE_Lvl2_HC_High","WraithAoE_T1_HC_Low_Wide",
        "WraithAoE_Freeze_Lvl1_HC_Low","WraithAoE_Freeze_Lvl1_HC_High",
        "WraithAoE_Freeze_Lvl2_HC_Low","WraithAoE_Freeze_Lvl2_HC_High"})
        if(tick.Named(name))return true;
    return false;
}
inline Address EligibleActor(Address target) {
    // Reject named/unresolved registration directly, without invoking roster resolution.
    const auto actor=At<Address>(target,0x28),npc=At<Address>(target,0x38);
    const auto health=At<float>(target,0x42C);
    const auto type=ReadRecord(At<Address>(target,0x60).value);
    Entity classification{};classification.type=type;
    const auto marker=At<Address>(target,0x40);
    if(!classification.IsObservedOrcType() || !actor.readable || !actor.value ||
        !npc.readable || !npc.value || !marker.readable || marker.value ||
        !health.readable || !std::isfinite(health.value) || health.value<=0 ||
        At<Address>(actor.value,0x26A8).value!=target ||
        At<Address>(npc.value,0x26A8).value!=target)return 0;
    const auto registration=At<std::int32_t>(actor.value,offset::actor::rosterIndex);
    if(!registration.readable || registration.value!=-1)return 0;
    for(const auto off:{0x2700u,0x23B8u,0x2C04u}) {
        const auto flag=At<std::uint8_t>(actor.value,off);
        if(!flag.readable || flag.value)return 0;
    }
    const auto branded=At<std::uint8_t>(npc.value,0x2C04);
    return branded.readable && !branded.value?npc.value:0;
}
inline bool Hit(Address position,Address source,Address target,Address tick,char fifth,char sixth,wraith_burn::HitFn next) {
    // Snapshot identity before native damage/effects, revalidate before SetBrand.
    const bool ours=installed && !branding && source && source!=target &&
        LightTick(ReadRecord(tick)) && player(source);
    const auto actor=ours?EligibleActor(target):0;
    const auto handle=actor?At<std::uint32_t>(actor,0x2BFC):Field<std::uint32_t>{};
    const bool result=next(position,source,target,tick,fifth,sixth);
    if(ours && result && !actor && diagnostics) {
        char reason[180]{};
        const auto general=At<Address>(target,0x28).value,npc=At<Address>(target,0x38).value;
        std::snprintf(reason,sizeof(reason),"skipped type=%.48s index=%d actor28=%p actor38=%p npcBack=%p",
            ReadRecord(At<Address>(target,0x60).value).name.data(),
            At<std::int32_t>(general,offset::actor::rosterIndex).value,
            reinterpret_cast<void*>(general),reinterpret_cast<void*>(npc),
            reinterpret_cast<void*>(At<Address>(npc,0x26A8).value));
        Log(reason,target);
    }
    if(!result || !actor || !handle.readable || !installed || !nativeBrand ||
        EligibleActor(target)!=actor || At<std::uint32_t>(actor,0x2BFC).value!=handle.value || !player(source))return result;
    struct Restore {bool previous=branding;~Restore(){branding=previous;}} restore;
    branding=true;
    nativeBrand(target,source); // Native SetBrand action performs registration/notifications.
    const auto after=At<std::uint8_t>(actor,0x2C04);
    Log(after.readable && after.value?"native brand flag confirmed":"native brand requested; flag unconfirmed",target,after.value);
    return result; // Native Elven Light dispatch answer is unchanged.
}
inline bool Remove() {
    installed=false;
    if(wraith_burn::gameplayHit==&Hit)wraith_burn::gameplayHit=nullptr;
    if(dispatchHook){if(!dispatchHook->unHook())return false;dispatchHook.reset();wraith_burn::originalHit=nullptr;}
    nativeBrand=nullptr;return true;
}
inline bool Install(bool log=true) {
    if(installed || dispatchHook || wraith_burn::gameplayHit)return false;
    moduleBase=ring_might::Base();diagnostics=log;
    constexpr std::array<unsigned char,12> expected{0x48,0x89,0x74,0x24,0x18,0x57,0x48,0x83,0xec,0x20,0x48,0x8b};
    if(Read<std::array<unsigned char,12>>(moduleBase+0xE8B5C0).value!=expected)return false;
    if(!wraith_burn::hitHook){
        if(wraith_burn::originalHit)return false;
        constexpr std::array<unsigned char,12> hitBytes{0x48,0x89,0x5c,0x24,0x18,0x48,0x89,0x4c,0x24,0x08,0x55,0x56};
        if(Read<std::array<unsigned char,12>>(moduleBase+0x2E6BFC).value!=hitBytes)return false;
        dispatchHook=std::make_unique<PLH::x64Detour>(moduleBase+0x2E6BFC,reinterpret_cast<Address>(&wraith_burn::Hit),&dispatchTrampoline);
        if(!dispatchHook->hook()){dispatchHook.reset();return false;}
        wraith_burn::originalHit=PLH::FnCast(dispatchTrampoline,static_cast<wraith_burn::HitFn>(nullptr));
    }
    nativeBrand=reinterpret_cast<BrandFn>(moduleBase+0xE8B5C0);
    installed=true;wraith_burn::gameplayHit=&Hit;
    Log("prototype v2 installed; non-elemental/freezing Elven Light only; enemy Orc grunts",0);
    return true;
}
} // namespace sow::elven_light_brand
