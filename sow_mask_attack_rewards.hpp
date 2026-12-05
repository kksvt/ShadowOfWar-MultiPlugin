#pragma once
#include "sow_fell_rider_rewards.hpp"

namespace sow::mask_attack_rewards {
namespace masks=mask_buffs;namespace rider=fell_rider;
struct Config {bool fellRiderSummons=true,empressBrutalizeSlowMo=true;unsigned empressExecutionElfshot=3;};
inline Config config{};inline bool installed=false,diagnostics=false,shared=false;
inline Address image=0;
using ApplyFn=void(__fastcall*)(Address,Address,Address,Address);
inline ApplyFn apply=nullptr;
inline masks::ResourceFn gainElfshot=nullptr;inline Address elfshotResource=0;
inline Address ResolveElfshot(){
    using Link=Address(__fastcall*)(Address,Address,unsigned,const Address*);
    const auto donor=ring_might::Lookup(0x2700488,"5Armor_5Lgnd_Might_OnFollowerHitEnemy");
    const auto schema=At<Address>(image,0x264CF60).value,procSchema=At<Address>(image,0x2652E20).value;
    if(!donor || !schema || !procSchema)return 0;
    const Address zero=0;const auto link=reinterpret_cast<Link>(image+0x115AE24);
    const auto seed=link(donor,schema+0x650,0,&zero);
    if(!ReadRecord(seed).Named("ProcDef_Might_OnFollowerHitEnemy"))return 0;
    const auto proc=masks::LookupOwner(At<Address>(seed,0x18).value,"ProcDef_AmmoRecover_Execute");
    if(!ReadRecord(proc).Named("ProcDef_AmmoRecover_Execute"))return 0;
    const auto execution=link(proc,procSchema+0xB0,0,&zero);
    if(!ReadRecord(execution).Named("AmmoGain_Execution"))return 0;
    // Same resource type as the sword, with a shipped +1 additive grant. The
    // native count parameter supplies our amount without modifying its formula
    // or the sword's equipment variable/proc registration.
    return masks::LookupOwner(At<Address>(execution,0x18).value,"AmmoGain_MoreShadowStrikes");
}
inline Address(*resolveElfshot)()=&ResolveElfshot;
inline masks::IteratorFn categories=nullptr;inline masks::OneRecord categoryValue=nullptr;inline masks::DoneFn done=nullptr;
inline masks::EventFn originalEvent=nullptr;
inline void(*previousEvent)(Address)=nullptr;
inline std::unique_ptr<PLH::x64Detour> hook;inline QueryGateway gateway;inline std::uint64_t trampoline=0;
inline thread_local bool granting=false;
struct Buffs {Address spiders=0,ghuls=0,slowMo=0;};inline Buffs buffs{};
enum class Hit {None,Stealth,Execution,Brutalize};
inline void Log(const char* text,bool force=false){if(!force&&!diagnostics)return;
    char line[360]{};std::snprintf(line,sizeof(line),"[MaskAttackRewards] %s\n",text);sow::console::Write(line);OutputDebugStringA(line);}
inline Buffs Resolve(){
    using Link=Address(__fastcall*)(Address,Address,unsigned,const Address*);
    const auto donor=ring_might::Lookup(0x2700488,"5Cape_Base_Chameleon");
    const auto schema=At<Address>(image,0x264CF60).value;
    if(!donor || At<unsigned>(schema,0x2A8).value!=0x5D94FA03 || At<unsigned>(schema,0x2AC).value!=10)return {};
    const Address zero=0;const auto seed=reinterpret_cast<Link>(image+0x115AE24)(donor,schema+0x2A8,0,&zero);
    if(!ReadRecord(seed).Named("Equip_5Cape_Chameleon"))return {};
    const auto owner=At<Address>(seed,0x18).value;
    return {masks::LookupOwner(owner,"DLC4_SummonSpider_OnStealthKill"),
        masks::LookupOwner(owner,"DLC4_SummonGhul_OnStealthKill"),masks::LookupOwner(owner,"DLC4_SlowMo_OnBrutalStealth")};
}
using ResolveFn=Buffs(*)();inline ResolveFn resolve=&Resolve;
inline Hit Classify(Address attack){
    if(!attack || !categories || !categoryValue || !done)return Hit::None;
    alignas(16) std::array<unsigned char,0x30> iterator{};const auto it=reinterpret_cast<Address>(iterator.data());
    categories(it,attack);bool stealth=false,execution=false,brutalize=false,countered=false;
    for(unsigned count=0;count<128;++count){
        if(done(it))return countered?Hit::None:execution?Hit::Execution:brutalize?Hit::Brutalize:stealth?Hit::Stealth:Hit::None;
        const auto name=ReadRecord(categoryValue(it));if(!name.nameComplete)return Hit::None;
        countered|=name.Named("PC_StealthKill_Countered");
        execution|=name.Named("PC_AutoCat_Executions") || name.Named("GC_Execution");
        brutalize|=name.Named("PC_AutoCat_FromAboveBrutalize") || name.Named("PC_AutoCat_LedgeBrutalize") || name.Named("PC_AutoCat_StandingBrutalize");
        for(const auto* key:{"PC_StealthAttack","PC_InstaKill_Sneak","Tick_Generic_Stealth_Kills","PC_SneakAttack_Generic",
            "PC_AutoCat_AllSilentKills","PC_AutoCat_AllStealthKills","PC_AutoCat_FromAboveSilentKill","PC_AutoCat_FromAboveBrutalize",
            "PC_AutoCat_LedgeBrutalize","PC_AutoCat_LedgeSilentKill","PC_AutoCat_StandingBrutalize","PC_AutoCat_StandingSilentKill",
            "PC_AutoCat_MountedStealthKill"})stealth|=name.Named(key);
        unsigned index=0;std::memcpy(&index,iterator.data()+0x28,4);if(index==UINT32_MAX)return Hit::None;++index;
        std::memcpy(iterator.data()+0x28,&index,4);
    }
    return Hit::None; // A malformed/unbounded iterator cannot grant rewards.
}
inline bool Empress(Address stats){
    if(!masks::installed || !masks::empressActive.load())return false;const auto copy=masks::registry.load();
    for(const auto& grant:*copy)if(grant.mask==masks::Mask::Empress && grant.stats==stats && masks::Live(grant) &&
        ReadRecord(grant.definition).Named("5Cape_5Lgnd_SetProp_Ringwraith_Nazgul_Sisters"))return true;
    return false;
}
inline void OnEvent(Address event){
    if(previousEvent)previousEvent(event);
    if(!installed || granting || !apply)return;
    const auto type=At<unsigned>(event,0x1D4);const auto hit=At<unsigned char>(event,0x1D9);
    if(!type.readable || (type.value!=0 && type.value!=16) || (type.value==16 && (!hit.readable || !hit.value)))return;
    const auto source=At<Address>(event,0x128),target=At<Address>(event,0x158),attack=At<Address>(event,0x68);
    if(!source.readable || !source.value || !target.readable || !target.value || source.value==target.value ||
        !attack.readable || !attack.value || !masks::EnemyForMight(target.value))return;
    const bool fell=type.value==16 && config.fellRiderSummons && rider::Equipped(source.value);
    const bool empress=((type.value==0 && config.empressBrutalizeSlowMo) ||
        (type.value==16 && config.empressExecutionElfshot)) && Empress(source.value);
    if(!fell&&!empress)return;
    const auto health=At<float>(source.value,0x42C);if(!health.readable || !std::isfinite(health.value) || health.value<=0)return;
    const auto kind=Classify(attack.value);if(kind==Hit::None)return;
    if(empress && ((type.value==0 && kind!=Hit::Brutalize) || (type.value==16 && kind!=Hit::Execution)))return;
    struct Guard{bool old=granting;Guard(){granting=true;}~Guard(){granting=old;}} guard;
    if(empress && type.value==16){
        if(!gainElfshot)return;
        if(!ReadRecord(elfshotResource).Named("AmmoGain_MoreShadowStrikes"))elfshotResource=resolveElfshot();
        if(!ReadRecord(elfshotResource).Named("AmmoGain_MoreShadowStrikes")){Log("Elf-shot resource unavailable; execution unchanged");return;}
        gainElfshot(source.value,elfshotResource,config.empressExecutionElfshot);
        Log("Empress: execution Elf-shot recovery requested; native capacity retained");return;
    }
    if(!ReadRecord(buffs.spiders).Named("DLC4_SummonSpider_OnStealthKill") ||
        !ReadRecord(buffs.ghuls).Named("DLC4_SummonGhul_OnStealthKill") || !ReadRecord(buffs.slowMo).Named("DLC4_SlowMo_OnBrutalStealth"))buffs=resolve();
    const bool execution=kind==Hit::Execution;
    const auto buff=empress?buffs.slowMo:execution?buffs.ghuls:buffs.spiders;
    const auto expected=empress?"DLC4_SlowMo_OnBrutalStealth":execution?"DLC4_SummonGhul_OnStealthKill":"DLC4_SummonSpider_OnStealthKill";
    if(!ReadRecord(buff).Named(expected)){Log("native reward record unavailable; attack unchanged");return;}
    // The native add-buff path owns duration, group refresh, ActionsOnApply and cleanup.
    // Its summon actions use shipped friendly beast definitions; no actor/AI writes.
    apply(source.value,buff,0,0);
    Log(empress?"Empress: native slow motion requested after Brutalize kill":execution?
        "Fell Rider: native ghul summon requested on execution hit":"Fell Rider: native spider summon requested on stealth hit");
}
inline Address __fastcall Event(Address first,Address event){const auto result=originalEvent(first,event);OnEvent(event);
    if(masks::eventObserverAfter)masks::eventObserverAfter(event);return result;}
inline bool Remove(){
    if(hook){if(!hook->unHook())return false;hook.reset();}if(!gateway.Remove())return false;
    if(shared && masks::eventObserverAfter==&OnEvent)masks::eventObserverAfter=previousEvent;
    installed=false;shared=false;previousEvent=nullptr;originalEvent=nullptr;apply=nullptr;gainElfshot=nullptr;elfshotResource=0;categories=nullptr;categoryValue=nullptr;done=nullptr;buffs={};return true;
}
inline bool Install(Address base,Config requested={},bool log=false){
    if(installed || hook)return false;config=requested;image=base;diagnostics=log;
    if(config.empressExecutionElfshot>1000)return false;
    if(!config.fellRiderSummons&&!config.empressBrutalizeSlowMo&&!config.empressExecutionElfshot)return true;
    constexpr std::array<unsigned char,9> signature{0x48,0x85,0xD2,0x0F,0x84,0x23,0x0A,0,0};
    if(Read<std::array<unsigned char,9>>(base+0x36A35C).value!=signature)return false;
    if(config.empressExecutionElfshot){
        constexpr std::array<unsigned char,12> resource{0x48,0x85,0xd2,0x0f,0x84,0x2d,0x0f,0,0,0x55,0x41,0x54};
        if(Read<std::array<unsigned char,12>>(base+0xE93AB0).value!=resource)return false;}
    if((masks::eventHook && masks::originalEvent) || (fell_rider_rewards::hooks[2] && fell_rider_rewards::originalEvent)){
        shared=true;previousEvent=masks::eventObserverAfter;masks::eventObserverAfter=&OnEvent;
    }else{
        constexpr std::array<unsigned char,12> event{0x48,0x89,0x5c,0x24,0x18,0x48,0x89,0x74,0x24,0x20,0x48,0x89};
        if(Read<std::array<unsigned char,12>>(base+0x2DB5DC).value!=event || !gateway.Create(reinterpret_cast<Address>(&Event)))return false;
        hook=std::make_unique<PLH::x64Detour>(base+0x2DB5DC,gateway.entry,&trampoline);
        if(!hook->hook()){hook.reset();gateway.Remove();return false;}originalEvent=PLH::FnCast(trampoline,static_cast<masks::EventFn>(nullptr));
    }
    apply=reinterpret_cast<ApplyFn>(base+0x36A35C);categories=reinterpret_cast<masks::IteratorFn>(base+0x2774E0);
    gainElfshot=config.empressExecutionElfshot?reinterpret_cast<masks::ResourceFn>(base+0xE93AB0):nullptr;
    categoryValue=reinterpret_cast<masks::OneRecord>(base+0x2774B4);done=reinterpret_cast<masks::DoneFn>(base+0x2774A8);installed=true;
    char line[260]{};std::snprintf(line,sizeof(line),"v4 installed; Fell Rider summons=%u; Empress Brutalize-kill slow motion=%u; execution Elf-shot=%u; no Empress Vanish grants",
        unsigned(config.fellRiderSummons),unsigned(config.empressBrutalizeSlowMo),config.empressExecutionElfshot);Log(line);return true;
}
} // namespace sow::mask_attack_rewards
