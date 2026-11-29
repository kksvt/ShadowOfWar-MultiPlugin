#pragma once
#include "sow_mask_buffs.hpp"

// Trial restoration of the shipped Sisters chain-trap affix. No shared debug
// boolean or GameDB record is changed; only an exact native temporary trap
// filter loses its otherwise-disabled predicate while Empress is equipped.
namespace sow::empress_chains {
using PredicateFn=bool(__fastcall*)(Address,Address,Address);
using ParamsFn=Address(__fastcall*)(Address,bool,Address,Address);
using IncludedFn=Address(__fastcall*)(Address,unsigned);
using EraseFn=void(__fastcall*)(Address,const Address*);
using Observer=ring_might::ApplyFn;
struct Grant {mask_buffs::Grant mask{};Address trap=0,enable=0,blocked=0;};
using Registry=std::array<Grant,8>;
inline Registry grants{};inline std::mutex mutex;
inline std::atomic<std::shared_ptr<const Registry>> registry{std::make_shared<const Registry>()};
inline std::atomic<bool> active{false};inline std::atomic<unsigned> logged{0};
inline bool installed=false,diagnostics=true;
inline Address image=0;inline Observer previousBefore=nullptr,previousAfter=nullptr;
inline PredicateFn originalPredicate=nullptr;inline ParamsFn originalParams=nullptr;
inline IncludedFn included=nullptr;inline EraseFn erase=nullptr;
inline std::array<std::unique_ptr<PLH::x64Detour>,2> hooks;
inline std::array<QueryGateway,2> gateways;inline std::array<std::uint64_t,2> trampolines{};
inline thread_local bool changing=false;
inline void Log(const char* text,bool force=false){
    if(!force && !diagnostics)return;
    char line[360]{};std::snprintf(line,sizeof(line),"[EmpressChains] %s\n",text);
    sow::console::Write(line);OutputDebugStringA(line);
}
inline bool Live(const Grant& g){
    return g.mask.mask==mask_buffs::Mask::Empress && mask_buffs::Live(g.mask) &&
        g.trap && g.enable && g.blocked;
}
inline void Publish(){
    registry.store(std::make_shared<const Registry>(grants));
    active.store(std::any_of(grants.begin(),grants.end(),[](const Grant& g){return g.mask.instance!=0;}));
}
inline Grant Resolve(const mask_buffs::Grant& mask){
    Grant g;g.mask=mask;
    if(mask.mask!=mask_buffs::Mask::Empress || !mask_buffs::Live(mask) || !included)return {};
    g.trap=ring_might::Lookup(0x2700AE8,"Ringwraith_5Lgnd_5Cape_NazgulTwins_Chain");
    if(!g.trap)return {};
    g.blocked=included(g.trap,0);
    if(!ReadRecord(g.blocked).Named("DoNotGiveThisToAnyone"))return {};
    g.enable=mask_buffs::LookupOwner(At<Address>(g.blocked,0x18).value,"Equip_Has_Ringwraith_ChainTrap");
    return Live(g)?g:Grant{};
}
using ResolveFn=Grant(*)(const mask_buffs::Grant&);inline ResolveFn resolve=&Resolve;
inline void __fastcall Before(Address instance,bool enable,Address stats,int level,Address mods){
    if(!enable && !changing){
        std::lock_guard<std::mutex> lock(mutex);
        for(auto& g:grants)if(g.mask.instance==instance && g.mask.stats==stats)g={};
        Publish();
    }
    if(previousBefore)previousBefore(instance,enable,stats,level,mods);
}
inline void __fastcall After(Address instance,bool enable,Address stats,int level,Address mods){
    if(previousAfter)previousAfter(instance,enable,stats,level,mods);
    if(!installed || !enable || changing)return;
    struct Guard{bool old=changing;~Guard(){changing=old;}} guard;changing=true;
    const auto masks=mask_buffs::registry.load();
    mask_buffs::Grant mask{};
    for(const auto& g:*masks)if(g.instance==instance && g.stats==stats && g.mask==mask_buffs::Mask::Empress && mask_buffs::Live(g)){mask=g;break;}
    if(!mask.instance)return;
    {
        std::lock_guard<std::mutex> lock(mutex);
        for(const auto& g:grants)if(g.mask.instance==instance && g.mask.stats==stats && Live(g))return;
    }
    const auto added=resolve(mask);
    if(!Live(added)){Log("Empress found; chain bindings unavailable; existing mask bonuses retained",true);return;}
    bool saved=false;
    {
        std::lock_guard<std::mutex> lock(mutex);
        for(auto& g:grants)if(!g.mask.instance || !Live(g)){g=added;saved=true;break;}
        if(saved)Publish();
    }
    if(saved){logged.store(0);Log("Empress equipped; native Wraith Stun chain attacks enabled alongside existing bonuses");}
    else Log("chain tracking full; existing mask bonuses retained",true);
}
inline bool __fastcall Predicate(Address predicate,Address variables,Address other){
    if(installed && active.load() && predicate && variables){
        const auto snapshot=registry.load();
        for(const auto& g:*snapshot)if(g.enable==predicate && g.mask.variables==variables && Live(g)){
            if(!(logged.fetch_or(1u)&1u))Log("native chain-trap equipment predicate accepted");
            return true;
        }
    }
    return originalPredicate(predicate,variables,other);
}
struct List {Address begin=0,end=0;unsigned count=0;bool valid=false;};
inline List Included(Address params){
    const auto b=At<Address>(params,0x60),e=At<Address>(params,0x68);
    const auto cap=At<unsigned>(params,0x70);
    if(!b.readable || !e.readable || !cap.readable || e.value<b.value || (e.value-b.value)%8 ||
       (e.value-b.value)/8>64 || (e.value-b.value)/8>cap.value || cap.value>4096 || (!b.value && e.value))return {};
    return {b.value,e.value,static_cast<unsigned>((e.value-b.value)/8),true};
}
inline unsigned RemoveDisabledGate(Address params,Address blocked){
    if(!erase || !blocked)return 0;
    unsigned removed=0;
    for(unsigned attempt=0;attempt<64;++attempt){
        const auto list=Included(params);if(!list.valid)return removed;
        unsigned matches=0;
        for(Address p=list.begin;p<list.end;p+=8){const auto r=Read<Address>(p);if(!r.readable)return removed;matches+=r.value==blocked;}
        if(!matches)return removed;
        // Native erase-by-value operates on this stack object's owned pointer
        // vector. Do not edit its data/end/capacity or the original trap record.
        erase(params+0x60,&blocked);
        const auto after=Included(params);
        if(!after.valid || after.count+1!=list.count)return removed;
        ++removed;
    }
    return removed;
}
inline Address __fastcall Params(Address output,bool follower,Address trap,Address alignment){
    const auto result=originalParams(output,follower,trap,alignment);
    if(!installed || !active.load() || !output || result!=output)return result;
    const auto snapshot=registry.load();
    for(const auto& g:*snapshot)if(g.trap==trap && Live(g)){
        if(RemoveDisabledGate(output,g.blocked) && !(logged.fetch_or(2u)&2u))
            Log("unused chain trap's disabled gate removed from native temporary filter; other trap rules retained");
        break;
    }
    return result;
}
inline bool Remove(){
    for(auto& h:hooks)if(h){if(!h->unHook())return false;h.reset();}
    for(auto& g:gateways)if(!g.Remove())return false;
    installed=false;
    if(ring_might::beforeApplyObserver==&Before)ring_might::beforeApplyObserver=previousBefore;
    if(ring_might::afterApplyObserver==&After)ring_might::afterApplyObserver=previousAfter;
    {std::lock_guard<std::mutex> lock(mutex);grants={};Publish();}
    previousBefore=previousAfter=nullptr;originalPredicate=nullptr;originalParams=nullptr;included=nullptr;erase=nullptr;return true;
}
inline bool Install(Address base,bool enabled=true,bool log=true){
    if(installed || hooks[0] || hooks[1])return false;
    diagnostics=log;if(!enabled)return true;
    if(!mask_buffs::installed || !mask_buffs::empressEnabled)return false;
    image=base;
    struct Signature{Address rva;std::array<unsigned char,12> bytes;};
    constexpr Signature sites[]{
        {0x276AEC,{0x48,0x8b,0xc4,0x48,0x89,0x58,0x10,0x48,0x89,0x70,0x18,0x48}},
        {0x1A7ACAC,{0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x6c,0x24,0x18,0x48,0x89}}};
    for(const auto& site:sites){const auto b=Read<std::array<unsigned char,12>>(base+site.rva);if(!b.readable || b.value!=site.bytes)return false;}
    const Address handlers[]{reinterpret_cast<Address>(&Predicate),reinterpret_cast<Address>(&Params)};
    for(unsigned i=0;i<2;++i){
        if(!gateways[i].Create(handlers[i])){Remove();return false;}
        hooks[i]=std::make_unique<PLH::x64Detour>(base+sites[i].rva,gateways[i].entry,&trampolines[i]);
        if(!hooks[i]->hook()){hooks[i].reset();Remove();return false;}
    }
    originalPredicate=PLH::FnCast(trampolines[0],static_cast<PredicateFn>(nullptr));
    originalParams=PLH::FnCast(trampolines[1],static_cast<ParamsFn>(nullptr));
    included=reinterpret_cast<IncludedFn>(base+0x1A7BF8C);erase=reinterpret_cast<EraseFn>(base+0x79A1D4);
    previousBefore=ring_might::beforeApplyObserver;previousAfter=ring_might::afterApplyObserver;
    ring_might::beforeApplyObserver=&Before;ring_might::afterApplyObserver=&After;installed=true;
    Log("v1 trial installed; Empress gains unused Wraith Stun chain trap; re-equip mask after startup",true);return true;
}
} // namespace sow::empress_chains
