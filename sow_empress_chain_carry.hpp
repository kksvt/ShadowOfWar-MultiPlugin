#pragma once
#include "sow_mask_attack_rewards.hpp"
#include "sow_empress_damage_fx.hpp"
#include "sow_empress_sword_fx.hpp"

namespace sow::empress_chain_carry {
namespace masks=mask_buffs;namespace attacks=mask_attack_rewards;
struct Config {bool enabled=true;float secondsPerKill=5,maxSeconds=30,damagePercent=-1;bool glow=false;float glowFill=0.85f;bool swordGlow=false;float maxDamageBonusPercent=-1;};
inline Config config{};inline bool installed=false,diagnostics=false,shared=false;
inline std::atomic<float> damagePercent{-1};
inline std::atomic<float> maxDamageBonusPercent{-1};
inline float LimitBonus(float fraction){const float cap=maxDamageBonusPercent.load();return cap<0?fraction:(std::min)(fraction,cap/100);}
using FloatFn=wraith_burn_vulnerability::FloatFn;
inline FloatFn readFloat=nullptr;inline ring_might::AddVariableFn addVariable=nullptr;
using PredicateFn=bool(__fastcall*)(Address,Address,Address);
inline PredicateFn originalPredicate=nullptr;
inline bool(*additionalPredicate)(Address,Address,Address)=nullptr;
inline std::unique_ptr<PLH::x64Detour> predicateHook;inline QueryGateway predicateGateway;inline std::uint64_t predicateTrampoline=0;
inline std::atomic<Address> enabledVariables{0},gateRecord{0};
using FormulaPolicy=wraith_burn_vulnerability::FormulaOverride;
inline FormulaPolicy previousFormula=nullptr;
enum class FormulaOwner {None,Wraith,Mask};inline FormulaOwner formulaOwner=FormulaOwner::None;
inline masks::IteratorFn categories=nullptr;inline masks::OneRecord categoryValue=nullptr;inline masks::DoneFn done=nullptr;
inline masks::EventFn originalEvent=nullptr;inline void(*previousEvent)(Address)=nullptr;
inline ring_might::ApplyFn previousBefore=nullptr,previousAfter=nullptr;
inline void(*previousUpdate)(Address)=nullptr;
inline std::unique_ptr<PLH::x64Detour> hook;inline QueryGateway gateway;inline std::uint64_t trampoline=0;
inline ULONGLONG(*clock)()=&GetTickCount64;
inline std::recursive_mutex stateMutex;inline thread_local bool changing=false;
enum class Family {None,Execution,ShadowStrike,Stealth};
struct CalculationTrace {Address variables=0;unsigned raiderGates=0,shadowAdapters=0,executionQueries=0,otherExecutionQueries=0;};
inline thread_local CalculationTrace* calculation=nullptr;
struct CalculationScope {
    CalculationTrace trace{};CalculationTrace* previous=calculation;
    explicit CalculationScope(Address stats){if(installed && diagnostics && ring_might::IsPlayer(stats)){trace.variables=At<Address>(stats,0x318).value;calculation=&trace;}}
    ~CalculationScope(){calculation=previous;}
};
inline Family Classify(Address attack){
    if(!attack || !categories || !categoryValue || !done)return Family::None;
    alignas(16) std::array<unsigned char,0x30> iterator{};const auto it=reinterpret_cast<Address>(iterator.data());
    categories(it,attack);bool execution=false,shadow=false,stealth=false,countered=false;
    for(unsigned n=0;n<128;++n){
        if(done(it))return countered?Family::None:execution?Family::Execution:shadow?Family::ShadowStrike:stealth?Family::Stealth:Family::None;
        const auto name=ReadRecord(categoryValue(it));if(!name.nameComplete)return Family::None;
        execution|=name.Named("PC_AutoCat_Executions") || name.Named("GC_Execution") || name.Named("PC_InstaKill_CBChain");
        shadow|=name.Named("Wraith_Dash_Generic");
        stealth|=name.Named("PC_StealthAttack") || name.Named("PC_InstaKill_Sneak") || name.Named("PC_SneakAttack_Generic") || name.Named("Tick_Generic_Stealth_Kills");
        countered|=name.Named("PC_StealthKill_Countered");
        auto index=At<unsigned>(it,0x28).value;if(index==UINT32_MAX)return Family::None;++index;std::memcpy(iterator.data()+0x28,&index,4);
    }
    return Family::None;
}
inline void Log(const char* text,bool force=false){if(!force&&!diagnostics)return;
    char line[512]{};std::snprintf(line,sizeof(line),"[EmpressDamage] %s\n",text);sow::console::Write(line);OutputDebugStringA(line);}
inline void GlowLog(const char* text){Log(text);}
inline masks::Grant Wearer(Address stats){
    if(!masks::installed || !masks::empressActive.load())return {};
    const auto copy=masks::registry.load();for(const auto& g:*copy)if(g.mask==masks::Mask::Empress && g.stats==stats && masks::Live(g) &&
        ReadRecord(g.definition).Named("5Cape_5Lgnd_SetProp_Ringwraith_Nazgul_Sisters"))return g;return {};
}
struct Bindings {Address counter=0,perLink=0,allDamage=0,shadowScale=0;};
inline Bindings Resolve(const masks::Grant& g){const auto owner=At<Address>(g.variables,0x70).value;
    return {masks::LookupOwner(owner,"Float_WraithChain_Counter"),masks::LookupOwner(owner,"Float_DmgPct_PerWraithChain"),masks::LookupOwner(owner,"Float_DmgPCT_DmgAll_MirianBoost"),
        masks::LookupOwner(At<Address>(g.variables,0x58).value,"WraithChain_Shadowstrike_DmgScale")};}
inline Bindings(*resolve)(const masks::Grant&)=&Resolve;
struct Victim {Address actor=0,stats=0;unsigned handle=0;};
struct State {
    masks::Grant wearer{};Bindings records{};unsigned handle=0,counter=0,kills=0,creditedKills=0,bonusKills=0;Family family=Family::None;
    ULONGLONG lastKill=0,until=0;float nativeRate=0,suppressed=0,applied=0;
    std::array<Victim,256> victims{};
};inline State state{};
inline bool Same(const masks::Grant& a,const masks::Grant& b,unsigned handle){const auto h=At<unsigned>(b.actor,0x2BFC);
    return a.instance==b.instance && a.definition==b.definition && a.stats==b.stats && a.actor==b.actor &&
        a.variables==b.variables && a.manager==b.manager && h.readable && h.value==handle;}
// Game-thread callers hold stateMutex. Native updates invalidate dependent
// formula caches; a getter override cannot refresh an already clean formula.
inline bool LiveState(){return state.wearer.instance && masks::Live(state.wearer) && Same(state.wearer,state.wearer,state.handle);}
inline void Add(Address record,float delta){if(!delta)return;const bool prior=changing;changing=true;
    addVariable(state.wearer.variables,record,delta);changing=prior;}
inline void SetContribution(float amount){if(!std::isfinite(amount))return;amount=LimitBonus(amount);const float delta=amount-state.applied;
    state.applied=amount;enabledVariables=amount>0?state.wearer.variables:0;Add(state.records.allDamage,delta);
    empress_damage_fx::Sync(state.wearer.stats,state.wearer.actor,amount>0);
    empress_sword_fx::SyncBonus(state.wearer.stats,state.wearer.actor,config.swordGlow?amount*100:0);}
inline void ClearBonus(const char* reason){const bool had=state.until!=0 || state.applied!=0;
    if(LiveState())SetContribution(0);else {state.applied=0;enabledVariables=0;empress_damage_fx::Clear();empress_sword_fx::ClearOwned(empress_sword_fx::Style::Empress);}
    state.until=0;state.kills=0;state.creditedKills=0;state.bonusKills=0;state.counter=0;state.family=Family::None;state.lastKill=0;state.victims={};
    if(had)Log(reason);}
inline void Release(const char* reason){
    if(LiveState()){SetContribution(0);const float restore=state.suppressed;state.suppressed=0;Add(state.records.perLink,restore);}
    empress_damage_fx::Clear();empress_sword_fx::ClearOwned(empress_sword_fx::Style::Empress);if(state.wearer.instance)Log(reason);state={};enabledVariables=0;gateRecord=0;}
inline float Rate(){const float value=damagePercent.load();return value<0?state.nativeRate:value/100;}
inline bool Bind(const masks::Grant& wearer){
    if(Same(state.wearer,wearer,state.handle))return true;
    Release("wearer changed; released owned contributions where still valid");
    const auto handle=At<unsigned>(wearer.actor,0x2BFC);if(!handle.readable)return false;
    const auto records=resolve(wearer);if(!records.counter || !records.perLink || !records.allDamage || !records.shadowScale)return false;
    const float rate=readFloat(wearer.variables,records.perLink),all=readFloat(wearer.variables,records.allDamage);
    if(!std::isfinite(rate) || rate<0 || rate>100 || !std::isfinite(all))return false;
    state.wearer=wearer;state.handle=handle.value;state.records=records;state.nativeRate=rate;state.suppressed=rate;
    Add(records.perLink,-rate);
    char line[180]{};std::snprintf(line,sizeof(line),"equipped; native chain stat suppressed (%.2f%%); one native Raider damage contribution",rate*100);Log(line);return true;
}
inline void Service(Address stats){
    if(!installed || !config.enabled || changing || !ring_might::IsPlayer(stats))return;
    std::lock_guard<std::recursive_mutex> lock(stateMutex);const auto wearer=Wearer(stats);
    if(!wearer.instance){Release("unequipped; native chain stat restored where still valid");return;}
    if(!Bind(wearer))return;
    const auto health=At<float>(stats,0x42C);
    if(!health.readable || !std::isfinite(health.value) || health.value<=0){ClearBonus("player inactive; bonus removed");return;}
    if(state.until && clock()>=state.until)ClearBonus("expired; bonus removed");
    empress_damage_fx::Sync(state.wearer.stats,state.wearer.actor,state.applied>0);
    empress_sword_fx::SyncBonus(state.wearer.stats,state.wearer.actor,config.swordGlow?state.applied*100:0);
}
inline void Update(Address stats){if(previousUpdate)previousUpdate(stats);Service(stats);}
inline bool SetDamagePercent(float percent){
    if(!installed || !config.enabled || !std::isfinite(percent) || (percent!=-1 && (percent<0 || percent>10000)))return false;
    std::lock_guard<std::recursive_mutex> lock(stateMutex);damagePercent=percent;
    if(state.until && LiveState()){if(clock()>=state.until)ClearBonus("expired; bonus removed");else SetContribution(Rate()*state.bonusKills);}
    return true;
}
inline bool SetDamageCap(float percent){
    if(!installed || !config.enabled || !std::isfinite(percent) || (percent!=-1 && (percent<0 || percent>10000)))return false;
    std::lock_guard<std::recursive_mutex> lock(stateMutex);maxDamageBonusPercent=percent;
    if(state.until && LiveState()){if(clock()>=state.until)ClearBonus("expired; bonus removed");else SetContribution(Rate()*state.bonusKills);}
    return true;
}
inline void Status(){std::lock_guard<std::recursive_mutex> lock(stateMutex);
    char line[320]{};const auto now=clock();std::snprintf(line,sizeof(line),"installed=%d equipped=%d kills=%u rate=%.2f%% (%s) ownedBonus=+%.2f%% remaining=%.2fs; original chain formula disabled while equipped",
        installed,state.wearer.instance!=0,state.bonusKills,Rate()*100,damagePercent.load()<0?"native rate":"configured",state.applied*100,state.until>now?static_cast<double>(state.until-now)/1000:0);Log(line,true);}
inline void Before(Address instance,bool enable,Address stats,int level,Address modifiers){
    if(installed && ring_might::IsPlayer(stats) && ReadRecord(Read<Address>(instance).value).Named("5Cape_5Lgnd_SetProp_Ringwraith_Nazgul_Sisters")){
        std::lock_guard<std::recursive_mutex> lock(stateMutex);Release("gear update; owned contributions removed before native affix update");}
    if(previousBefore)previousBefore(instance,enable,stats,level,modifiers);
}
inline void After(Address instance,bool enable,Address stats,int level,Address modifiers){
    if(previousAfter)previousAfter(instance,enable,stats,level,modifiers);if(ring_might::IsPlayer(stats))Service(stats);
}
inline void OnEvent(Address event){
    if(previousEvent)previousEvent(event);if(!installed || !config.enabled || changing)return;
    const auto type=At<unsigned>(event,0x1D4);if(!type.readable || type.value!=0)return;
    const auto source=At<Address>(event,0x128).value,target=At<Address>(event,0x158).value,attack=At<Address>(event,0x68).value;
    if(!source || !target || source==target || !masks::EnemyForMight(target))return;
    const auto wearer=Wearer(source);if(!wearer.instance)return;
    Service(source);std::lock_guard<std::recursive_mutex> lock(stateMutex);
    if(!Same(state.wearer,wearer,state.handle))return;
    const auto health=At<float>(source,0x42C);if(!health.readable || health.value<=0 || !std::isfinite(health.value))return;
    const auto family=Classify(attack);if(family==Family::None)return;
    const float counter=readFloat(wearer.variables,state.records.counter);
    if(!std::isfinite(counter) || counter<0 || counter>256 || std::fabs(counter-std::round(counter))>0.01f)return;
    const auto ordinal=static_cast<unsigned>(std::round(counter));
    const auto actor=At<Address>(target,0x28).value;const auto victimHandle=At<unsigned>(actor,0x2BFC);if(!victimHandle.readable)return;
    const auto now=clock();const auto maxMs=static_cast<ULONGLONG>(config.maxSeconds*1000);
    const bool continued=state.kills && state.family==family && ordinal>0 && ordinal>=state.counter && now>=state.lastKill && now-state.lastKill<=maxMs;
    if(continued || (state.family==family && ordinal==state.counter))
        for(unsigned i=0;i<state.kills;++i)if(state.victims[i].actor==actor && state.victims[i].stats==target && state.victims[i].handle==victimHandle.value)return;
    // An independent opener cannot refresh an existing buff. Keep its identity
    // for a possible following link. A new qualifying chain adds its previously
    // uncredited kills to bonusKills while the existing grant is still active.
    if(!continued){state.kills=0;state.creditedKills=0;state.victims={};}
    if(state.kills>=state.victims.size())return;
    state.victims[state.kills++]={actor,target,victimHandle.value};state.counter=ordinal;state.family=family;state.lastKill=now;
    if(!ordinal)return;
    const unsigned gained=state.kills-state.creditedKills;
    if(gained>UINT32_MAX-state.bonusKills)return;
    state.bonusKills+=gained;state.creditedKills=state.kills;
    const auto duration=(std::min)(config.maxSeconds,config.secondsPerKill*state.bonusKills);
    state.until=now+static_cast<ULONGLONG>(duration*1000);SetContribution(Rate()*state.bonusKills);
    char line[220]{};std::snprintf(line,sizeof(line),"chain kills=%u added=%u accumulated=%u counter=%u rate=%.2f%% ownedBonus=+%.2f%% duration=%.1fs",state.kills,gained,state.bonusKills,state.counter,Rate()*100,state.applied*100,duration);Log(line);
}
// Observation only: original native damage has already consumed the stat.
inline void ObserveDamage(Address source,Address attack,float damage,char a3,const CalculationTrace& trace={}){
    if(!installed || !diagnostics || changing || !ring_might::IsPlayer(source))return;
    std::lock_guard<std::recursive_mutex> lock(stateMutex);
    if(state.wearer.stats!=source || !std::isfinite(damage))return;
    const auto family=Classify(attack);if(state.applied<=0 && family==Family::None)return;
    const auto name=ReadRecord(attack);char line[450]{};std::snprintf(line,sizeof(line),"native calculation attack=%s family=%u a3=%u result=%.3f kills=%u ownedStat=+%.2f%% raiderGates=%u shadowAdapters=%u execQueries=%u otherExecQueries=%u; calculation only, not health loss",name.nameComplete?name.name.data():"<unavailable>",static_cast<unsigned>(family),static_cast<unsigned>(static_cast<unsigned char>(a3)),damage,state.bonusKills,state.applied*100,trace.raiderGates,trace.shadowAdapters,trace.executionQueries,trace.otherExecutionQueries);Log(line);
}
// Shadow Strike lacks the Raider scalar in its normal base-damage formula.
// Its final native damage node already consumes this separate scalar directly.
// Supply the SAME Raider stat there, replacing the now-suppressed counter*rate
// formula. Executions already consume Raider natively and must not be adapted.
inline bool ShadowFormula(Address variables,Address record,Address other,float& result){
    if(calculation && record && ReadRecord(record).Named("Plyr_A_Execution_PrevDmg_X_DiffScalePCT")){
        if(variables==calculation->variables)++calculation->executionQueries;else ++calculation->otherExecutionQueries;
    }
    if(variables && variables==enabledVariables.load() && record && !changing){
        std::lock_guard<std::recursive_mutex> lock(stateMutex);
        if(variables==state.wearer.variables && record==state.records.shadowScale && LiveState()){
            const float bonus=readFloat(variables,state.records.allDamage);
            if(std::isfinite(bonus)){result=bonus;if(calculation)++calculation->shadowAdapters;return true;}
        }
    }
    return previousFormula?previousFormula(variables,record,other,result):false;
}
// This exact predicate has sixteen consumers, all damage-scalar formula nodes.
// Override its result, never the underlying Mirian perk bool: pickup procs and
// native Raider gear ownership therefore retain their original behavior.
inline bool __fastcall Predicate(Address predicate,Address sourceVariables,Address targetVariables){
    if(additionalPredicate && additionalPredicate(predicate,sourceVariables,targetVariables))return true;
    const auto enabled=enabledVariables.load();
    if(enabled && sourceVariables==enabled && predicate){
        const auto known=gateRecord.load();
        if(known==predicate){if(calculation && sourceVariables==calculation->variables)++calculation->raiderGates;return true;}
        if(!known && ReadRecord(predicate).Named("Equip_Has_5Lgnd_Mrdr_DmgBoost_OnMirianPickup")){gateRecord=predicate;if(calculation && sourceVariables==calculation->variables)++calculation->raiderGates;return true;}
    }
    return originalPredicate(predicate,sourceVariables,targetVariables);
}
inline Address __fastcall Event(Address first,Address event){const auto result=originalEvent(first,event);OnEvent(event);return result;}
inline bool ownsSwordService=false;
inline bool Remove(){
    if(predicateHook){if(!predicateHook->unHook())return false;predicateHook.reset();}if(!predicateGateway.Remove())return false;
    if(hook){if(!hook->unHook())return false;hook.reset();}if(!gateway.Remove())return false;
    if(shared && masks::eventObserverAfter==&OnEvent)masks::eventObserverAfter=previousEvent;
    if(ring_might::beforeApplyObserver==&Before)ring_might::beforeApplyObserver=previousBefore;
    if(ring_might::afterApplyObserver==&After)ring_might::afterApplyObserver=previousAfter;
    if(grunt_command::onPlayerStatsUpdate==&Update)grunt_command::onPlayerStatsUpdate=previousUpdate;
    if(formulaOwner==FormulaOwner::Wraith && wraith_burn_vulnerability::formulaOverride==&ShadowFormula)wraith_burn_vulnerability::formulaOverride=previousFormula;
    if(formulaOwner==FormulaOwner::Mask && masks::additionalFormula==&ShadowFormula)masks::additionalFormula=previousFormula;
    {std::lock_guard<std::recursive_mutex> lock(stateMutex);Release("removed; original chain stat restored where still valid");}
    empress_damage_fx::Remove();
    if(ownsSwordService){if(!empress_sword_fx::Remove())return false;ownsSwordService=false;}
    installed=false;shared=false;previousBefore=nullptr;previousAfter=nullptr;previousUpdate=nullptr;previousEvent=nullptr;originalEvent=nullptr;
    readFloat=nullptr;addVariable=nullptr;categories=nullptr;categoryValue=nullptr;done=nullptr;originalPredicate=nullptr;previousFormula=nullptr;formulaOwner=FormulaOwner::None;damagePercent=-1;maxDamageBonusPercent=-1;return true;
}
inline bool Install(Address base,Config requested={},bool log=false){
    if(installed || hook || predicateHook)return false;
    if(!std::isfinite(requested.secondsPerKill) || requested.secondsPerKill<=0 || requested.secondsPerKill>60 ||
        !std::isfinite(requested.maxSeconds) || requested.maxSeconds<=0 || requested.maxSeconds>600 ||
        !std::isfinite(requested.damagePercent) || (requested.damagePercent!=-1 && (requested.damagePercent<0 || requested.damagePercent>10000)))return false;
    if(!std::isfinite(requested.maxDamageBonusPercent) || (requested.maxDamageBonusPercent!=-1 && (requested.maxDamageBonusPercent<0 || requested.maxDamageBonusPercent>10000)))return false;
    config=requested;maxDamageBonusPercent=config.maxDamageBonusPercent;diagnostics=log;if(!config.enabled)return true;
    if(!grunt_command::updateHook || !ring_might::applyHook)return false;
    constexpr std::array<unsigned char,12> floats{0x48,0x83,0xec,0x28,0x4c,0x8b,0xc2,0x4c,0x8b,0xc9,0x48,0x85};
    constexpr std::array<unsigned char,12> adds{0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10,0x57,0x48};
    namespace vulnerability=wraith_burn_vulnerability;
    readFloat=vulnerability::floatHook?vulnerability::originalFloat:nullptr;
    if(!readFloat && Read<std::array<unsigned char,12>>(base+0x362144).value==floats)readFloat=reinterpret_cast<FloatFn>(base+0x362144);
    if(Read<std::array<unsigned char,12>>(base+0x1A105D8).value==adds)addVariable=reinterpret_cast<ring_might::AddVariableFn>(base+0x1A105D8);
    if(!readFloat || !addVariable){Remove();return false;}
    if(vulnerability::formulaHook){formulaOwner=FormulaOwner::Wraith;previousFormula=vulnerability::formulaOverride;vulnerability::formulaOverride=&ShadowFormula;}
    else if(masks::formulaHook){formulaOwner=FormulaOwner::Mask;previousFormula=masks::additionalFormula;masks::additionalFormula=&ShadowFormula;}
    else {Remove();return false;}
    damagePercent=config.damagePercent;
    constexpr std::array<unsigned char,12> predicateBytes{0x48,0x8b,0xc4,0x48,0x89,0x58,0x10,0x48,0x89,0x70,0x18,0x48};
    if(Read<std::array<unsigned char,12>>(base+0x276AEC).value!=predicateBytes || !predicateGateway.Create(reinterpret_cast<Address>(&Predicate))){Remove();return false;}
    predicateHook=std::make_unique<PLH::x64Detour>(base+0x276AEC,predicateGateway.entry,&predicateTrampoline);
    if(!predicateHook->hook()){predicateHook.reset();Remove();return false;}originalPredicate=PLH::FnCast(predicateTrampoline,static_cast<PredicateFn>(nullptr));
    if((masks::eventHook && masks::originalEvent) || (fell_rider_rewards::hooks[2] && fell_rider_rewards::originalEvent) || (attacks::hook && attacks::originalEvent)){
        shared=true;previousEvent=masks::eventObserverAfter;masks::eventObserverAfter=&OnEvent;
    }else{
        constexpr std::array<unsigned char,12> event{0x48,0x89,0x5c,0x24,0x18,0x48,0x89,0x74,0x24,0x20,0x48,0x89};
        if(Read<std::array<unsigned char,12>>(base+0x2DB5DC).value!=event || !gateway.Create(reinterpret_cast<Address>(&Event))){Remove();return false;}
        hook=std::make_unique<PLH::x64Detour>(base+0x2DB5DC,gateway.entry,&trampoline);
        if(!hook->hook()){hook.reset();Remove();return false;}originalEvent=PLH::FnCast(trampoline,static_cast<masks::EventFn>(nullptr));
    }
    categories=reinterpret_cast<masks::IteratorFn>(base+0x2774E0);categoryValue=reinterpret_cast<masks::OneRecord>(base+0x2774B4);done=reinterpret_cast<masks::DoneFn>(base+0x2774A8);
    previousBefore=ring_might::beforeApplyObserver;ring_might::beforeApplyObserver=&Before;
    previousAfter=ring_might::afterApplyObserver;ring_might::afterApplyObserver=&After;
    previousUpdate=grunt_command::onPlayerStatsUpdate;grunt_command::onPlayerStatsUpdate=&Update;installed=true;
    if(!empress_damage_fx::Install(base,config.glow,config.glowFill))Log("material indicator configuration/signature check failed; damage bonus retained",true);
    empress_damage_fx::report=&GlowLog;
    const bool swordWasEnabled=empress_sword_fx::enabled;
    // Own an independent attempt too: a failed install may retain partial
    // resources whose cleanup must be retried before the plugin can unload.
    if(!swordWasEnabled && config.swordGlow)ownsSwordService=true;
    if(!empress_sword_fx::Install(base,config.swordGlow,diagnostics))Log("CurseSword visual controller install failed; damage bonus retained",true);
    empress_sword_fx::report=&GlowLog;
    Log("v24 installed; native Raider damage retained; player Might FX follow active red sword indicator");return true;
}
} // namespace sow::empress_chain_carry
