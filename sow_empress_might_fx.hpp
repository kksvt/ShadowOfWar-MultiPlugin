#pragma once
#include "sow_query_gateway.hpp"
#include <polyhook2/Detour/x64Detour.hpp>
#include <polyhook2/Misc.hpp>

// Observe eligible native charge-weapon sequences within their updater scope.
// The mask policy may select a private visual; eligibility/slots stay native.
namespace sow::empress_might_fx {
using UpdateFn=void(__fastcall*)(Address);
using Getter=Address(__fastcall*)(Address);
using RedirectFn=Address(*)(Address,Address);
inline UpdateFn originalUpdate=nullptr;
inline Getter originalDrawn=nullptr,originalSheathed=nullptr;
inline RedirectFn redirect=nullptr;
inline void(*completed)(Address,bool)=nullptr;
inline std::unique_ptr<PLH::x64Detour> updateHook,drawnHook,sheathedHook;
inline std::uint64_t updateTrampoline=0,drawnTrampoline=0,sheathedTrampoline=0;
inline QueryGateway drawnGateway,sheathedGateway;
inline std::atomic<bool> enabled{false},diagnostics{false};
inline thread_local Address currentStats=0;
inline thread_local bool nativeCurseSeen=false;
inline std::atomic<unsigned> redirected{0};
struct Scope {Address previous=currentStats;explicit Scope(Address stats){currentStats=stats;}~Scope(){currentStats=previous;}};
inline void __fastcall Update(Address component){Scope scope(At<Address>(component,0x20).value);
    const bool previous=nativeCurseSeen;nativeCurseSeen=false;originalUpdate(component);
    if(completed)completed(currentStats,nativeCurseSeen);nativeCurseSeen=previous;}
inline Address Select(Address sequence){
    if(!enabled.load(std::memory_order_relaxed) || !currentStats || !redirect || !sequence)return sequence;
    const auto selected=redirect(currentStats,sequence);if(selected!=sequence && diagnostics.load(std::memory_order_relaxed))++redirected;return selected;
}
inline Address __fastcall Drawn(Address entry){return Select(originalDrawn(entry));}
inline Address __fastcall Sheathed(Address entry){return Select(originalSheathed(entry));}
inline bool Remove(){
    enabled=false;
    for(auto* h:{&updateHook,&sheathedHook,&drawnHook}){if(*h){if(!(*h)->unHook())return false;h->reset();}}
    if(!sheathedGateway.Remove() || !drawnGateway.Remove())return false;
    originalUpdate=nullptr;originalDrawn=nullptr;originalSheathed=nullptr;redirect=nullptr;completed=nullptr;return true;
}
inline bool Install(Address base,RedirectFn policy,bool log=false){
    if(enabled || updateHook || drawnHook || sheathedHook || !base || !policy)return false;
    diagnostics=log;
    constexpr std::array<unsigned char,16> updateBytes{0x48,0x89,0x5C,0x24,0x18,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57};
    constexpr std::array<unsigned char,12> getterBytes{0x48,0x83,0xEC,0x28,0x4C,0x8B,0xD1,0xE8,0x40,0,0,0};
    if(Read<std::array<unsigned char,16>>(base+0x44F5A8).value!=updateBytes ||
        Read<std::array<unsigned char,12>>(base+0x44FAC8).value!=getterBytes ||
        Read<std::array<unsigned char,12>>(base+0x6F9038).value!=getterBytes ||
        !drawnGateway.Create(reinterpret_cast<Address>(&Drawn)))return false;
    if(!sheathedGateway.Create(reinterpret_cast<Address>(&Sheathed))){Remove();return false;}
    drawnHook=std::make_unique<PLH::x64Detour>(base+0x44FAC8,drawnGateway.entry,&drawnTrampoline);
    if(!drawnHook->hook()){drawnHook.reset();Remove();return false;}
    originalDrawn=PLH::FnCast(drawnTrampoline,static_cast<Getter>(nullptr));
    sheathedHook=std::make_unique<PLH::x64Detour>(base+0x6F9038,sheathedGateway.entry,&sheathedTrampoline);
    if(!sheathedHook->hook()){sheathedHook.reset();Remove();return false;}
    originalSheathed=PLH::FnCast(sheathedTrampoline,static_cast<Getter>(nullptr));
    updateHook=std::make_unique<PLH::x64Detour>(base+0x44F5A8,reinterpret_cast<Address>(&Update),&updateTrampoline);
    if(!updateHook->hook()){updateHook.reset();Remove();return false;}
    originalUpdate=PLH::FnCast(updateTrampoline,static_cast<UpdateFn>(nullptr));redirect=policy;enabled=true;return true;
}
} // namespace sow::empress_might_fx
