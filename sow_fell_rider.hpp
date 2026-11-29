#pragma once
#include "sow_elven_light_brand.hpp"
#include "sow_mask_buffs.hpp"

// Replace only player Elven Light hits on standard beasts while Fell Rider is
// equipped. Do not damage first, edit a shared AOE, or enable Orc branding.
namespace sow::fell_rider {
using Observer=ring_might::ApplyFn;
using HitPolicy=wraith_burn::HitObserverFn;
using BrandFn=elven_light_brand::BrandFn;
using Registry=std::array<mask_buffs::Grant,8>;
inline Registry grants{};inline std::mutex mutex;
inline std::atomic<std::shared_ptr<const Registry>> registry{std::make_shared<const Registry>()};
inline std::atomic<bool> active{false};
inline bool installed=false,diagnostics=false,viaGeneral=false;
inline bool dominationEnabled=true;
inline Observer previousBefore=nullptr,previousAfter=nullptr;
inline HitPolicy previousHit=nullptr;
inline BrandFn nativeBrand=nullptr;
inline elven_light_brand::PlayerFn player=&ring_might::IsPlayer;
inline std::unique_ptr<PLH::x64Detour> dispatchHook;
inline std::uint64_t trampoline=0;
inline thread_local bool branding=false;
inline bool Affix(const Record& record){return record.Named("5Cape_5Lgnd_SetProp_Ringwraith_Nazgul_Hmrhand");}
inline void Log(const char* text,bool force=false){
    if(!force && !diagnostics)return;
    char line[512]{};std::snprintf(line,sizeof(line),"[FellRider] %s\n",text);sow::console::Write(line);OutputDebugStringA(line);
}
inline bool LiveRider(const mask_buffs::Grant& g){return mask_buffs::Live(g) && Affix(ReadRecord(g.definition));}
inline void Publish(){registry.store(std::make_shared<const Registry>(grants));
    active.store(std::any_of(grants.begin(),grants.end(),[](const auto& g){return g.instance!=0;}));}
inline bool Equipped(Address source){
    if(!installed || !active.load() || !source || !player(source))return false;
    const auto copy=registry.load();for(const auto& g:*copy)if(g.stats==source && LiveRider(g))return true;return false;
}
inline void __fastcall Before(Address instance,bool enable,Address stats,int level,Address mods){
    if(!enable){std::lock_guard<std::mutex> lock(mutex);for(auto& g:grants)if(g.instance==instance && g.stats==stats)g={};Publish();}
    if(previousBefore)previousBefore(instance,enable,stats,level,mods);
}
inline void __fastcall After(Address instance,bool enable,Address stats,int level,Address mods){
    if(previousAfter)previousAfter(instance,enable,stats,level,mods);
    if(!installed || !enable || !player(stats))return;
    mask_buffs::Grant g;g.instance=instance;g.definition=Read<Address>(instance).value;g.stats=stats;
    if(!Affix(ReadRecord(g.definition)))return;
    g.actor=At<Address>(stats,0x28).value;g.variables=At<Address>(stats,0x318).value;g.manager=At<Address>(stats,0x320).value;
    if(!LiveRider(g))return;
    std::lock_guard<std::mutex> lock(mutex);
    for(const auto& old:grants)if(old.instance==instance && old.stats==stats && LiveRider(old))return;
    for(auto& slot:grants)if(!slot.instance || !LiveRider(slot)){slot=g;Publish();Log(dominationEnabled?
        "equipped; Elven Light replaces beast damage with native domination":"equipped; beast rewards equipment tracking active");return;}
    Log("equipment tracking full; beast conversion unavailable",true);
}
inline bool LightTick(const Record& tick){
    if(!tick.nameComplete)return false;
    // Exact shipped player tick family; excludes healing, Wraith Burn and AI Talion.
    for(const auto* name:{"WraithAoE_Lvl1_HC_Low","WraithAoE_Lvl1_HC_High","WraithAoE_Lvl2_HC_Low","WraithAoE_Lvl2_HC_High","WraithAoE_T1_HC_Low_Wide",
        "WraithAoE_Freeze_Lvl1_HC_Low","WraithAoE_Freeze_Lvl1_HC_High","WraithAoE_Freeze_Lvl2_HC_Low","WraithAoE_Freeze_Lvl2_HC_High",
        "WraithAoE_Poison_Lvl1_HC_Low","WraithAoE_Poison_Lvl1_HC_High","WraithAoE_Poison_Lvl2_HC_Low","WraithAoE_Poison_Lvl2_HC_High",
        "WraithAoE_Fire_Lvl1_HC_Low","WraithAoE_Fire_Lvl1_HC_High","WraithAoE_Fire_Lvl2_HC_Low","WraithAoE_Fire_Lvl2_HC_High",
        "WraithAoE_Fire_Lvl1_HC_Low_KD","WraithAoE_Fire_Lvl1_HC_High_KD","WraithAoE_Fire_Lvl2_HC_Low_KD","WraithAoE_Fire_Lvl2_HC_High_KD"})if(tick.Named(name))return true;
    return false;
}
inline bool Beast(const Record& type){
    if(!type.nameComplete)return false;
    for(const auto* name:{"Warg_Brown","Warg_Rare","Warg_Tame","Warg_Mounted","Warg_Stealth",
        "Troll_Cave","Troll_Rare","Troll_Tame","Troll_Fire","Troll_Poison","Troll_Ice","Troll_Legendary",
        "AI_FellBeast","Goblins","Goblin_Spitter","Goblin_Rare","Spider_AI","Hunting_Spider","Spider_Drone"})if(type.Named(name))return true;
    return false;
}
inline Address Actor(Address target){
    const auto actor=At<Address>(target,0x28),npc=At<Address>(target,0x38);
    const auto health=At<float>(target,0x42C);
    const auto isPlayer=At<Address>(target,0x40);
    if(!Beast(ReadRecord(At<Address>(target,0x60).value)) || !actor.readable || !actor.value || !npc.readable || !npc.value ||
        !isPlayer.readable || isPlayer.value || !health.readable || !std::isfinite(health.value) || health.value<=0 ||
        At<Address>(actor.value,0x26A8).value!=target || At<Address>(npc.value,0x26A8).value!=target)return 0;
    const auto registration=At<std::int32_t>(actor.value,offset::actor::rosterIndex);
    if(!registration.readable || registration.value!=-1)return 0;
    for(const auto off:{0x2700u,0x23B8u}){const auto flag=At<std::uint8_t>(actor.value,off);if(!flag.readable || flag.value)return 0;}
    return npc.value;
}
inline bool Hit(Address position,Address source,Address target,Address tick,char fifth,char sixth,wraith_burn::HitFn next){
    const auto forward=[&](){return previousHit?previousHit(position,source,target,tick,fifth,sixth,next):next(position,source,target,tick,fifth,sixth);};
    if(!installed || !dominationEnabled || !source || source==target || !LightTick(ReadRecord(tick)) || !Equipped(source))return forward();
    if(!Beast(ReadRecord(At<Address>(target,0x60).value)))return forward();
    const auto npc=Actor(target);if(!npc)return false;
    // From this point a validated beast receives no native Elven Light damage,
    // knockdown, freeze, poison or fire, including if branding is refused.
    const auto branded=At<std::uint8_t>(npc,0x2C04);
    const auto handle=At<std::uint32_t>(npc,0x2BFC);
    if(!branded.readable || !handle.readable)return false;
    if(branded.value)return true;
    if(branding || !nativeBrand)return false;
    struct Guard{bool old=branding;~Guard(){branding=old;}} guard;branding=true;
    // A null source is supported by the native SetBrand action and bypasses
    // the player's ordinary target whitelist. Its native brand operation still
    // uses the local player for alignment/AI notifications. No faction writes.
    nativeBrand(target,0);
    const bool same=Actor(target)==npc && At<std::uint32_t>(npc,0x2BFC).value==handle.value;
    const auto after=same?At<std::uint8_t>(npc,0x2C04):Field<std::uint8_t>{};
    const bool confirmed=same && after.readable && after.value;
    if(diagnostics){char line[280]{};std::snprintf(line,sizeof(line),"type=%s target=%p native brand=%s; Elven Light damage/effects skipped",
        ReadRecord(At<Address>(target,0x60).value).name.data(),reinterpret_cast<void*>(target),confirmed?"confirmed":"unconfirmed");Log(line);}
    return confirmed;
}
inline bool Remove(){
    if(dispatchHook){if(!dispatchHook->unHook())return false;dispatchHook.reset();wraith_burn::originalHit=nullptr;}
    if(viaGeneral){if(mask_buffs::curseHitPolicy==&Hit)mask_buffs::curseHitPolicy=previousHit;}
    else if(wraith_burn::gameplayHit==&Hit)wraith_burn::gameplayHit=previousHit;
    if(ring_might::beforeApplyObserver==&Before)ring_might::beforeApplyObserver=previousBefore;
    if(ring_might::afterApplyObserver==&After)ring_might::afterApplyObserver=previousAfter;
    installed=false;{std::lock_guard<std::mutex> lock(mutex);grants={};Publish();}
    previousBefore=previousAfter=nullptr;previousHit=nullptr;nativeBrand=nullptr;viaGeneral=false;return true;
}
inline bool Install(Address base,bool enable=true,bool log=false,bool convert=true){
    if(installed || dispatchHook)return false;diagnostics=log;if(!enable)return true;
    dominationEnabled=convert;
    if(convert){
    constexpr std::array<unsigned char,12> brandBytes{0x48,0x89,0x74,0x24,0x18,0x57,0x48,0x83,0xec,0x20,0x48,0x8b};
    if(Read<std::array<unsigned char,12>>(base+0xE8B5C0).value!=brandBytes)return false;
    viaGeneral=mask_buffs::curseHitHook && mask_buffs::originalCurseHit && !wraith_burn::hitHook && !elven_light_brand::dispatchHook;
    if(!viaGeneral && !wraith_burn::hitHook){
        // The Orc-brand module may already own this same native dispatcher.
        if(!elven_light_brand::dispatchHook){
            if(wraith_burn::originalHit)return false;
            constexpr std::array<unsigned char,12> hitBytes{0x48,0x89,0x5c,0x24,0x18,0x48,0x89,0x4c,0x24,0x08,0x55,0x56};
            if(Read<std::array<unsigned char,12>>(base+0x2E6BFC).value!=hitBytes)return false;
            dispatchHook=std::make_unique<PLH::x64Detour>(base+0x2E6BFC,reinterpret_cast<Address>(&wraith_burn::Hit),&trampoline);
            if(!dispatchHook->hook()){dispatchHook.reset();return false;}
            wraith_burn::originalHit=PLH::FnCast(trampoline,static_cast<wraith_burn::HitFn>(nullptr));
        }
    }
    if(!viaGeneral && !wraith_burn::originalHit){Remove();return false;}
    if(viaGeneral){previousHit=mask_buffs::curseHitPolicy;mask_buffs::curseHitPolicy=&Hit;}
    else{previousHit=wraith_burn::gameplayHit;wraith_burn::gameplayHit=&Hit;}
    }
    previousBefore=ring_might::beforeApplyObserver;previousAfter=ring_might::afterApplyObserver;
    ring_might::beforeApplyObserver=&Before;ring_might::afterApplyObserver=&After;
    nativeBrand=convert?reinterpret_cast<BrandFn>(base+0xE8B5C0):nullptr;installed=true;
    Log(convert?"v2 installed; Fell Rider Elven Light dominates standard beasts without damaging them; re-equip mask":
        "v2 equipment tracking installed; Elven Light beast conversion disabled",true);return true;
}
} // namespace sow::fell_rider
