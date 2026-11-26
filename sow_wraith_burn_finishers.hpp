#pragma once
#include "sow_wraith_burn_vulnerability.hpp"

namespace sow::wraith_burn_finishers {
namespace v = wraith_burn_vulnerability;
using EndFn = void(__fastcall*)(Address, Address, Address, Address, Address);
using StartFn = char(__fastcall*)(Address, Address, Address, Address, Address);
using ClearFn = void(__fastcall*)(Address, char);
inline EndFn originalEnd=nullptr;
inline StartFn originalStart=nullptr;
inline ClearFn originalClear=nullptr;
inline std::unique_ptr<PLH::x64Detour> startHook,endHook,clearHook;
inline std::uint64_t startTrampoline=0,endTrampoline=0,clearTrampoline=0;
inline QueryGateway clearGateway;
inline bool installed=false;
inline Address base=0;
struct Scope {v::Identity id{};Address attack=0,caller=0;};
inline thread_local Scope scope{};
inline bool GroundAction(const Record& attack) {
    if(!attack.nameComplete)return false;
    const auto* n=attack.name.data();
    for(const auto* prefix:{"PC_Bip_GroundTakedown_","PC_GTD_Flurry_",
        "AI_Bip_PC_GTD_Flurry_","AI_Bip_PC_GroundTakedown_",
        "PC_Bip_GroundHOG_","Bip_PC_GroundHOG_","PC_Bip_ShadowDrain_OnGround_",
        "PC_Bip_ShadowDrain_Combo_OnGround_"})
        if(!std::strncmp(n,prefix,std::strlen(prefix)))return true;
    return false;
}
inline bool PlayerManager(Address manager, Address caster) {
    const auto stats=At<Address>(manager,0x18).value;
    return caster && stats==caster && At<Address>(stats,0x2F0).value==manager &&
        ReadRecord(At<Address>(stats,0x60).value).Named("Player_Character");
}
inline Scope MakeScope(Address self,Address attack,Address target,bool start) {
    if(!installed || !v::installed || v::suspended)return {};
    // Reject unrelated actors before record-name reads on this common attack path.
    const auto snapshot=v::Snapshot();
    if(!snapshot->managers.contains(self) && !snapshot->managers.contains(target))return {};
    if(!GroundAction(ReadRecord(attack)))return {};
    auto id=v::OwnedIdentity(target);
    if(id.manager && PlayerManager(self,id.caster))
        return {id,attack,base+(start?0x2DDF6C:0x2DDE43)};
    id=v::OwnedIdentity(self);
    if(id.manager && PlayerManager(target,id.caster))
        return {id,attack,base+(start?0x2DDF2F:0x2DDE11)};
    return {};
}
inline void TraceClear(const Scope& active) {
    if(!v::TraceEnabled())return;
    v::LifetimeEvent event{};bool emit=false;
    {std::lock_guard<std::mutex> lock(v::lifetimeMutex);
     const auto it=v::lifetimes.find(active.id.manager);
     if(it!=v::lifetimes.end()){
        auto& t=it->second;emit=++t.finisherClears==1;
        event={"finisher-clear-deferred",t.id,At<Address>(t.id.manager,0x58).value,0,
            active.attack,v::lifetimeClock()-t.started,0,t.secondary,t.replacements};
        event.caller=active.caller;event.source=t.id.caster;
        event.transitionsDeferred=t.transitionsDeferred;event.finisherClears=t.finisherClears;
     }}
    if(emit)v::reportLifetime(event);
}
inline void ClearAt(Address manager,char notify,Address caller) {
    if(installed && !v::suspended && manager==scope.id.manager && caller==scope.caller &&
        v::Live(scope.id) && v::OwnedManager(manager)) {
        const auto state=ReadRecord(At<Address>(manager,0x58).value);
        if(state.Named("Wraith_OnFire") || state.Named("Wraith_OnFire_KnockedDown")) {
            TraceClear(scope);return;
        }
    }
    originalClear(manager,notify);
}
inline void __fastcall Clear(Address manager,char notify,Address caller) {
    ClearAt(manager,notify,caller);
}
struct Restore {Scope saved=scope;~Restore(){scope=saved;}};
inline char __fastcall Start(Address self,Address second,Address attack,Address targetStats,Address target) {
    Restore restore;scope=MakeScope(self,attack,target,true);
    return originalStart(self,second,attack,targetStats,target);
}
inline void __fastcall End(Address self,Address second,Address attack,Address targetStats,Address target) {
    Restore restore;scope=MakeScope(self,attack,target,false);
    originalEnd(self,second,attack,targetStats,target);
}
inline bool Remove() {
    installed=false;bool ok=true;
    for(auto* h:{&startHook,&endHook,&clearHook}){
        if(*h && !(*h)->unHook()){ok=false;continue;}h->reset();
    }
    if(ok)ok=clearGateway.Remove();
    if(ok){originalStart=nullptr;originalEnd=nullptr;originalClear=nullptr;}
    return ok;
}
inline bool Install() {
    if(installed || startHook || endHook || clearHook || !v::installed)return false;
    base=ring_might::Base();
    constexpr std::array<unsigned char,12> startBytes{0x48,0x8b,0xc4,0x48,0x89,0x58,0x08,0x48,0x89,0x68,0x10,0x48};
    constexpr std::array<unsigned char,12> endBytes{0x48,0x8b,0xc4,0x48,0x89,0x58,0x08,0x4c,0x89,0x48,0x20,0x4c};
    constexpr std::array<unsigned char,12> clearBytes{0x48,0x83,0xec,0x38,0x45,0x33,0xc0,0x44,0x8a,0xca,0x4c,0x89};
    if(Read<std::array<unsigned char,12>>(base+0x2DDE70).value!=startBytes ||
        Read<std::array<unsigned char,12>>(base+0x2DDD20).value!=endBytes ||
        Read<std::array<unsigned char,12>>(base+0xF3BCC).value!=clearBytes)return false;
    if(!clearGateway.Create(reinterpret_cast<Address>(&Clear),false,true))return false;
    clearHook=std::make_unique<PLH::x64Detour>(base+0xF3BCC,clearGateway.entry,&clearTrampoline);
    if(!clearHook->hook()){clearHook.reset();Remove();return false;}
    originalClear=PLH::FnCast(clearTrampoline,static_cast<ClearFn>(nullptr));
    startHook=std::make_unique<PLH::x64Detour>(base+0x2DDE70,reinterpret_cast<Address>(&Start),&startTrampoline);
    if(!startHook->hook()){startHook.reset();Remove();return false;}
    originalStart=PLH::FnCast(startTrampoline,static_cast<StartFn>(nullptr));
    endHook=std::make_unique<PLH::x64Detour>(base+0x2DDD20,reinterpret_cast<Address>(&End),&endTrampoline);
    if(!endHook->hook()){endHook.reset();Remove();return false;}
    originalEnd=PLH::FnCast(endTrampoline,static_cast<EndFn>(nullptr));
    installed=true;
    wraith_burn::Log("ground-finisher retention v1 installed; owned burn survives scoped Ground Takedown/Fury/Ground Drain category clears; native timer retained");
    return true;
}
} // namespace sow::wraith_burn_finishers
