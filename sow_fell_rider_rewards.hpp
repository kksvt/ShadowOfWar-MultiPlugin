#pragma once
#include "sow_fell_rider.hpp"
#include "sow_grunt_command.hpp"
#include "sow_empress_sword_fx.hpp"

namespace sow::fell_rider_rewards {
namespace rider=fell_rider;namespace masks=mask_buffs;namespace vulnerability=wraith_burn_vulnerability;
struct Config {bool enabled=true;float damagePercent=50,rangeMetres=20,smallBeastWrath=20;bool stackDamage=false,wrathFeedback=true;
    bool weighted=false;float smallPercent=5,caragorPercent=15,graugPercent=50,drakePercent=100;bool swordGlow=false,observeWhenDisabled=false;float maxDamageBonusPercent=-1;};
inline Config config{};inline bool installed=false,diagnostics=false,damageDiagnostics=false;
inline void(*damageOutput)(const char*)=nullptr;
inline std::atomic<float> damagePercent{50};inline std::atomic<bool> stackDamage{false};
inline std::atomic<float> maxDamageBonusPercent{-1};
inline float LimitBonus(float percent){const float cap=maxDamageBonusPercent.load();return cap<0?percent:(std::min)(percent,cap);}
inline bool SetDamageCap(float percent){if(!installed || !config.enabled || !std::isfinite(percent) || (percent!=-1 && (percent<0 || percent>10000)))return false;
    maxDamageBonusPercent=percent;return true;}
inline bool SetDamagePercent(float value){if(!installed || !config.enabled || !std::isfinite(value)||value<0||value>10000)return false;
    damagePercent.store(value);return true;}
inline bool SetStackDamage(bool value){if(!installed || !config.enabled)return false;stackDamage.store(value);return true;}
inline thread_local bool rewarding=false;
inline Address image=0;
using BuffFn=grunt_command::BuffFn;using CleanupFn=grunt_command::CleanupFn;
using EventFn=masks::EventFn;using FormulaFn=masks::FormulaFn;using Policy=vulnerability::FormulaOverride;
inline BuffFn originalBuff=nullptr;inline CleanupFn originalCleanup=nullptr;
inline EventFn originalEvent=nullptr;inline FormulaFn originalFormula=nullptr;
inline masks::ResourceFn resourceGain=nullptr;inline masks::PredicateFn eventPredicate=nullptr;
using HudFn=void(__fastcall*)(Address,float,float,bool);inline HudFn wrathHUD=nullptr;
inline Address HUDManager(){const auto shell=At<Address>(image,0x26FFB08).value;
    return At<Address>(At<Address>(shell,0x30).value,0x48).value;}
inline Address(*hudManager)()=&HUDManager;
inline void Feedback(Address meter,float before,float maximum){
    if(!config.wrathFeedback || !wrathHUD || !std::isfinite(before))return;
    const auto after=At<float>(meter,0x310);
    if(!after.readable || !std::isfinite(after.value) || after.value<=before+0.0001f)return;
    const auto hud=hudManager();if(hud)wrathHUD(hud,after.value,maximum,true);
}
inline void(*previousObserve)(Address)=nullptr;inline void(*previousCleanup)(Address)=nullptr;inline void(*previousEvent)(Address)=nullptr;
inline void(*previousUpdate)(Address)=nullptr;
inline Policy previousFormula=nullptr;
enum class FormulaOwner {None,Wraith,Mask,Own};inline FormulaOwner formulaOwner=FormulaOwner::None;
inline bool sharedActors=false,sharedEvent=false;
inline std::array<std::unique_ptr<PLH::x64Detour>,4> hooks;
inline std::array<QueryGateway,4> gateways;inline std::array<std::uint64_t,4> trampolines{};
struct Beast {Address actor=0,stats=0;std::uint32_t handle=0;bool paid=false;};
inline std::array<Beast,256> beasts{};inline std::mutex beastMutex;inline unsigned replaceSlot=0;
inline ULONGLONG(*clock)()=&GetTickCount64;inline std::atomic<ULONGLONG> nextScan{0};
inline std::atomic<Address> lastSource{0};inline std::atomic<bool> nearby{false};inline std::atomic<unsigned> nearbyCount{0};inline std::mutex auraMutex;
inline std::atomic<float> nearbyTotal{0},nearbyMaximum{0};
struct Resources {Address variables=0,predicate=0,resource=0,formula=0;};inline thread_local Resources resources{};
inline thread_local Address grantVariables=0,grantFormula=0;inline thread_local float grantAmount=0;
inline void Log(const char* text,bool force=false){if(!force&&!diagnostics)return;
    char line[512]{};std::snprintf(line,sizeof(line),"[FellRiderRewards] %s\n",text);sow::console::Write(line);OutputDebugStringA(line);}
inline void DamageLog(const char* text){if(!damageDiagnostics)return;
    char line[1100]{};std::snprintf(line,sizeof(line),"[FellRiderDamage] %s\n",text);
    if(damageOutput)damageOutput(line);else{sow::console::Write(line);OutputDebugStringA(line);}}
struct AuraTrace {Address stats=0;std::array<unsigned,5> counts{};float scale=0,bonus=0;bool weighted=false,stacking=false;
    bool operator==(const AuraTrace&)const=default;};
inline AuraTrace lastAuraTrace{};inline bool auraTraceValid=false; // Protected by auraMutex.
inline unsigned SpeciesIndex(const Record& type){
    if(type.Named("AI_FellBeast"))return 4;
    if(std::strncmp(type.name.data(),"Troll_",6)==0)return 3;
    if(std::strncmp(type.name.data(),"Warg_",5)==0)return 2;
    return type.Named("Spider_AI") || type.Named("Hunting_Spider") || type.Named("Spider_Drone")?1:0;
}
inline void TraceAura(const masks::Grant& wearer,const std::array<unsigned,5>& counts,float total,float maximum,unsigned count){
    if(!damageDiagnostics)return;
    const float scale=damagePercent.load();const bool stacking=stackDamage.load();
    const float bonus=LimitBonus(config.weighted?(stacking?total:maximum)*scale/100:scale*(stacking?count:unsigned(count!=0)));
    const AuraTrace trace{wearer.stats,counts,scale,bonus,config.weighted,stacking};
    if(auraTraceValid && trace==lastAuraTrace)return;lastAuraTrace=trace;auraTraceValid=true;
    const float smallWeight=config.weighted?config.smallPercent:scale,caragor=config.weighted?config.caragorPercent:scale,
        graug=config.weighted?config.graugPercent:scale,drake=config.weighted?config.drakePercent:scale;
    char line[950]{};std::snprintf(line,sizeof(line),"aura ghuls=%u(+%.2f%%) spiders=%u(+%.2f%%) caragors=%u(+%.2f%%) graugs=%u(+%.2f%%) drakes=%u(+%.2f%%) beasts=%u baseSum=+%.2f%% strongest=+%.2f%% scale=%.2f%% mode=%s activeBonus=+%.2f%% radius=%.1fm; group contributions before overall scale",
        counts[0],counts[0]*smallWeight,counts[1],counts[1]*smallWeight,counts[2],counts[2]*caragor,counts[3],counts[3]*graug,counts[4],counts[4]*drake,count,
        config.weighted?total:scale*count,config.weighted?maximum:(count?scale:0),config.weighted?scale:100.0f,
        stacking?"sum":"strongest/single",bonus,config.rangeMetres);DamageLog(line);
}
inline masks::Grant Wearer(){if(!installed || !rider::active.load())return {};
    const auto copy=rider::registry.load();for(const auto& g:*copy)if(rider::LiveRider(g)&&rider::player(g.stats))return g;return {};}
inline Beast ReadBeast(Address stats){
    if(!stats || !rider::Beast(ReadRecord(At<Address>(stats,0x60).value)))return {};
    const auto actor=At<Address>(stats,0x28),npc=At<Address>(stats,0x38),player=At<Address>(stats,0x40);
    if(!actor.readable || !actor.value || !npc.readable || !npc.value || !player.readable || player.value ||
        At<Address>(actor.value,0x26A8).value!=stats || At<Address>(npc.value,0x26A8).value!=stats)return {};
    const auto handle=At<std::uint32_t>(actor.value,0x2BFC);return handle.readable?Beast{actor.value,stats,handle.value,false}:Beast{};
}
inline bool Same(const Beast& a,const Beast& b){return a.actor && a.actor==b.actor && a.stats==b.stats && a.handle==b.handle;}
inline bool Alive(const Beast& beast){
    if(!Same(beast,ReadBeast(beast.stats)))return false;
    const auto health=At<float>(beast.stats,0x42C);
    const auto dead=At<std::uint8_t>(beast.actor,0x23BD);
    return health.readable&&std::isfinite(health.value)&&health.value>0&&dead.readable&&!dead.value;
}
inline float Distance2(Address a,Address b){
    const auto p=At<std::array<float,3>>(a,0xAC),q=At<std::array<float,3>>(b,0xAC);float sum=0;
    if(!p.readable||!q.readable)return INFINITY;
    for(unsigned i=0;i<3;++i){if(!std::isfinite(p.value[i])||!std::isfinite(q.value[i]))return INFINITY;
        const auto delta=p.value[i]-q.value[i];sum+=delta*delta;}return sum;
}
inline float Range2(){const float units=config.rangeMetres*100;return units*units;}
inline void Observe(Address stats){
    if(previousObserve)previousObserve(stats);if(!installed)return;
    const auto beast=ReadBeast(stats);if(!beast.actor)return;
    std::lock_guard<std::mutex> lock(beastMutex);
    for(auto& old:beasts)if(old.actor==beast.actor){if(!Same(old,beast))old=beast;return;}
    for(auto& old:beasts)if(!old.actor){old=beast;return;}beasts[replaceSlot++%beasts.size()]=beast;
}
inline void Forget(Address actor){if(previousCleanup)previousCleanup(actor);
    std::lock_guard<std::mutex> lock(beastMutex);for(auto& old:beasts)if(old.actor==actor)old={};nextScan=0;}
inline bool ClaimDeath(const Beast& beast){std::lock_guard<std::mutex> lock(beastMutex);
    for(auto& old:beasts)if(Same(old,beast)){if(old.paid)return false;old.paid=true;nextScan=0;return true;}
    auto copy=beast;copy.paid=true;
    for(auto& old:beasts)if(!old.actor){old=copy;nextScan=0;return true;}
    beasts[replaceSlot++%beasts.size()]=copy;nextScan=0;return true;
}
inline float SpeciesBonus(const Record& type){
    if(!rider::Beast(type))return 0;
    if(type.Named("AI_FellBeast"))return config.drakePercent;
    if(std::strncmp(type.name.data(),"Troll_",6)==0)return config.graugPercent;
    if(std::strncmp(type.name.data(),"Warg_",5)==0)return config.caragorPercent;
    return config.smallPercent;
}
inline unsigned NearBeasts(const masks::Grant& wearer){
    std::unique_lock<std::mutex> scan(auraMutex,std::try_to_lock);
    if(!scan.owns_lock())return lastSource.load()==wearer.stats?nearbyCount.load():0;
    const auto now=clock();if(lastSource==wearer.stats && now<nextScan)return nearbyCount.load();
    lastSource=wearer.stats;nextScan=now+250;
    std::array<Beast,256> copy;{std::lock_guard<std::mutex> lock(beastMutex);copy=beasts;}
    unsigned count=0;float total=0,maximum=0;std::array<unsigned,5> counts{};
    for(const auto& beast:copy)if(beast.actor && Alive(beast) && Distance2(wearer.actor,beast.actor)<=Range2()){
        ++count;const auto type=ReadRecord(At<Address>(beast.stats,0x60).value);const float weight=SpeciesBonus(type);
        total+=weight;maximum=(std::max)(maximum,weight);if(damageDiagnostics)++counts[SpeciesIndex(type)];}
    nearbyTotal=total;nearbyMaximum=maximum;
    nearbyCount=count;const bool found=count!=0;
    if(found!=nearby){nearby=found;Log(found?"nearby living beast: player damage bonus active":"no nearby living beast: player damage bonus inactive");}
    TraceAura(wearer,counts,total,maximum,count);
    return count;
}
inline bool NearBeast(const masks::Grant& wearer){return NearBeasts(wearer)!=0;}
inline float Bonus(const masks::Grant& wearer){
    const auto count=NearBeasts(wearer);if(!count)return 0;
    const float percent=damagePercent.load();
    return LimitBonus(config.weighted?(stackDamage.load()?nearbyTotal.load():nearbyMaximum.load())*percent/100:
        percent*(stackDamage.load()?count:1));
}
inline float Damage(Address source,float damage,Address definition=0,Address target=0,const char* phase="damage-calculation"){
    const float percent=damagePercent.load();
    if(!installed || !config.enabled || percent<=0 || !std::isfinite(damage) || damage<=0 || !rider::Equipped(source))return damage;
    const auto wearer=Wearer();if(wearer.stats!=source)return damage;
    const float bonus=Bonus(wearer),multiplier=1+bonus/100,scaled=damage*multiplier;
    const bool fallback=!std::isfinite(scaled);const float result=fallback?damage:scaled;
    if(damageDiagnostics){const auto attack=ReadRecord(definition),type=ReadRecord(At<Address>(target,0x60).value);
        char line[800]{};std::snprintf(line,sizeof(line),"attack=%s target=%s targetStats=%p input=%.6f bonus=+%.2f%% multiplier=%.4f output=%.6f fallback=%u phase=%s; calculated damage, not measured health loss",
            attack.nameComplete?attack.name.data():"<unavailable>",type.nameComplete?type.name.data():"<unavailable>",reinterpret_cast<void*>(target),damage,bonus,multiplier,result,unsigned(fallback),phase);DamageLog(line);}
    return result;
}
inline void Update(Address stats){
    if(previousUpdate)previousUpdate(stats);if(!installed || !rider::player(stats))return;
    const auto wearer=Wearer();const auto health=At<float>(stats,0x42C);
    if(damageDiagnostics && !wearer.instance){std::lock_guard<std::mutex> lock(auraMutex);auraTraceValid=false;}
    const float percent=config.enabled && config.swordGlow && wearer.stats==stats && health.readable &&
        std::isfinite(health.value) && health.value>0?Bonus(wearer):0;
    empress_sword_fx::SyncBonus(stats,wearer.actor,percent,empress_sword_fx::Style::FellRider);
}
inline Resources Resolve(const masks::Grant& g){
    Resources r;r.variables=g.variables;
    using Link=Address(__fastcall*)(Address,Address,unsigned,const Address*);using One=Address(__fastcall*)(Address);
    const auto donor=ring_might::Lookup(0x2700488,"5Armor_4Epic_Command_OnFollowerDie");
    const auto schema=At<Address>(image,0x264CF60).value,procSchema=At<Address>(image,0x2652E20).value;
    if(!donor||!schema||!procSchema)return {};
    const Address zero=0;const auto link=reinterpret_cast<Link>(image+0x115AE24);
    const auto proc=link(donor,schema+0x650,0,&zero);if(!ReadRecord(proc).Named("ProcDef_WrathRecover_AllyDie"))return {};
    r.predicate=reinterpret_cast<One>(image+0x7A2BC8)(proc);r.resource=link(proc,procSchema+0xB0,0,&zero);
    r.formula=masks::LookupOwner(At<Address>(g.variables,0x58).value,"Oper_Wrath_OnFollowerDie");
    if(!ReadRecord(r.predicate).Named("Kill_AnyAlly")||!ReadRecord(r.resource).Named("Wrath_OnAllyDie")||!r.formula)return {};return r;
}
using ResolveFn=Resources(*)(const masks::Grant&);inline ResolveFn resolve=&Resolve;
inline bool FormulaPolicy(Address variables,Address formula,Address other,float& result){
    if(installed && rewarding && variables==grantVariables && formula==grantFormula && grantFormula){result=grantAmount;return true;}
    return previousFormula?previousFormula(variables,formula,other,result):false;
}
inline float __fastcall Formula(Address variables,Address formula,Address other){float result=0;
    return FormulaPolicy(variables,formula,other,result)?result:originalFormula(variables,formula,other);}
inline void DeathEvent(Address event){
    if(previousEvent)previousEvent(event);
    if(!installed || !config.enabled || rewarding || !rider::active.load() || !eventPredicate || !resourceGain)return;
    const auto type=At<unsigned>(event,0x1D4);if(!type.readable || type.value!=20)return;
    const auto target=At<Address>(event,0x158);if(!target.readable)return;
    const auto beast=ReadBeast(target.value);if(!beast.actor)return;
    const auto wearer=Wearer();if(!wearer.instance || Distance2(wearer.actor,beast.actor)>Range2())return;
    const auto health=At<float>(wearer.stats,0x42C);if(!health.readable || !std::isfinite(health.value) || health.value<=0)return;
    if(resources.variables!=wearer.variables || !resources.resource)resources=resolve(wearer);
    if(!resources.predicate||!resources.resource||!resources.formula || !eventPredicate(event,resources.predicate,0))return;
    const auto kind=ReadRecord(At<Address>(beast.stats,0x60).value);
    const bool large=kind.Named("AI_FellBeast") || std::strncmp(kind.name.data(),"Troll_",6)==0;
    const auto meter=At<Address>(wearer.stats,0x340).value;
    const auto maximum=At<float>(meter,0x368);
    const float amount=large && maximum.readable?maximum.value:config.smallBeastWrath;
    if(!meter || !maximum.readable || !std::isfinite(maximum.value) || maximum.value<=0 || maximum.value>1000000 ||
        !std::isfinite(amount) || amount<=0 || !rider::LiveRider(wearer) || !ClaimDeath(beast))return;
    struct Scope {bool old=rewarding;Address v=grantVariables,f=grantFormula;float amount=grantAmount;
        ~Scope(){rewarding=old;grantVariables=v;grantFormula=f;grantAmount=amount;}} scope;
    rewarding=true;grantVariables=wearer.variables;grantFormula=resources.formula;grantAmount=amount;
    const auto before=At<float>(meter,0x310);
    resourceGain(wearer.stats,resources.resource,1);
    if(before.readable && rider::LiveRider(wearer))Feedback(meter,before.value,maximum.value);
    if(diagnostics){char line[240]{};std::snprintf(line,sizeof(line),"allied %s died nearby: %s Wrath requested (%.1f units); native meter limits retained",kind.name.data(),large?"full":"bonus",amount);Log(line);}
}
inline void __fastcall Buff(Address buff,Address stats,Address context){originalBuff(buff,stats,context);Observe(stats);}
inline void __fastcall Cleanup(Address actor){Forget(actor);originalCleanup(actor);}
inline Address __fastcall Event(Address unused,Address event){DeathEvent(event);const auto result=originalEvent(unused,event);
    if(masks::eventObserverAfter)masks::eventObserverAfter(event);return result;}
inline bool Remove(){
    for(auto& hook:hooks)if(hook){if(!hook->unHook())return false;hook.reset();}
    for(auto& gateway:gateways)if(!gateway.Remove())return false;
    if(sharedActors){if(grunt_command::onStatsObserved==&Observe)grunt_command::onStatsObserved=previousObserve;
        if(grunt_command::onActorCleanup==&Forget)grunt_command::onActorCleanup=previousCleanup;}
    if(sharedEvent && masks::eventObserverBefore==&DeathEvent)masks::eventObserverBefore=previousEvent;
    if(formulaOwner==FormulaOwner::Wraith && vulnerability::formulaOverride==&FormulaPolicy)vulnerability::formulaOverride=previousFormula;
    if(formulaOwner==FormulaOwner::Mask && masks::additionalFormula==&FormulaPolicy)masks::additionalFormula=previousFormula;
    if(grunt_command::onPlayerStatsUpdate==&Update)grunt_command::onPlayerStatsUpdate=previousUpdate;
    empress_sword_fx::ClearOwned(empress_sword_fx::Style::FellRider);previousUpdate=nullptr;
    installed=false;maxDamageBonusPercent=-1;resources={};nextScan=0;lastSource=0;nearby=false;nearbyCount=0;nearbyTotal=nearbyMaximum=0;rewarding=false;grantVariables=grantFormula=0;grantAmount=0;
    {std::lock_guard<std::mutex> lock(auraMutex);lastAuraTrace={};auraTraceValid=false;}damageDiagnostics=false;damageOutput=nullptr;
    {std::lock_guard<std::mutex> lock(beastMutex);beasts={};replaceSlot=0;}
    previousObserve=previousCleanup=previousEvent=nullptr;previousFormula=nullptr;formulaOwner=FormulaOwner::None;
    sharedActors=sharedEvent=false;originalBuff=nullptr;originalCleanup=nullptr;originalEvent=nullptr;originalFormula=nullptr;
    resourceGain=nullptr;eventPredicate=nullptr;wrathHUD=nullptr;return true;
}
inline bool Install(Address base,Config requested={},bool log=false,bool damageLog=false){
    if(installed)return false;for(const auto& hook:hooks)if(hook)return false;
    if(!std::isfinite(requested.damagePercent)||requested.damagePercent<0||requested.damagePercent>10000||
        !std::isfinite(requested.rangeMetres)||requested.rangeMetres<=0||requested.rangeMetres>1000||
        !std::isfinite(requested.smallBeastWrath)||requested.smallBeastWrath<0||requested.smallBeastWrath>100000)return false;
    for(float value:{requested.smallPercent,requested.caragorPercent,requested.graugPercent,requested.drakePercent})
        if(!std::isfinite(value)||value<0||value>10000)return false;
    if(!std::isfinite(requested.maxDamageBonusPercent) || (requested.maxDamageBonusPercent!=-1 && (requested.maxDamageBonusPercent<0 || requested.maxDamageBonusPercent>10000)))return false;
    config=requested;maxDamageBonusPercent=config.maxDamageBonusPercent;damagePercent=requested.damagePercent;stackDamage=requested.stackDamage;diagnostics=log;damageDiagnostics=damageLog;image=base;
    if(!config.enabled && !config.observeWhenDisabled)return true;if(!rider::installed)return false;
    const auto hook=[&](unsigned slot,Address rva,Address callback,const std::array<unsigned char,12>& signature,bool floating=false){
        if(Read<std::array<unsigned char,12>>(base+rva).value!=signature || !gateways[slot].Create(callback,floating))return false;
        hooks[slot]=std::make_unique<PLH::x64Detour>(base+rva,gateways[slot].entry,&trampolines[slot]);
        if(!hooks[slot]->hook()){hooks[slot].reset();return false;}return true;};
    constexpr std::array<unsigned char,12> buff{0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x18,0x55,0x57};
    constexpr std::array<unsigned char,12> cleanup{0x48,0x89,0x5c,0x24,0x08,0x57,0x48,0x83,0xec,0x20,0x48,0x8b};
    constexpr std::array<unsigned char,12> event{0x48,0x89,0x5c,0x24,0x18,0x48,0x89,0x74,0x24,0x20,0x48,0x89};
    constexpr std::array<unsigned char,12> formula{0x40,0x53,0x48,0x83,0xec,0x20,0x4c,0x8b,0xca,0x4c,0x8b,0xd1};
    constexpr std::array<unsigned char,12> resource{0x48,0x85,0xd2,0x0f,0x84,0x2d,0x0f,0,0,0x55,0x41,0x54};
    if(Read<std::array<unsigned char,12>>(base+0xE93AB0).value!=resource)return false;
    if(grunt_command::buffHook && grunt_command::cleanupHook){sharedActors=true;
        previousObserve=grunt_command::onStatsObserved;previousCleanup=grunt_command::onActorCleanup;
        grunt_command::onStatsObserved=&Observe;grunt_command::onActorCleanup=&Forget;
    }else{
        if(!hook(0,0x452ED8,reinterpret_cast<Address>(&Buff),buff) || !hook(1,0x360988,reinterpret_cast<Address>(&Cleanup),cleanup)){Remove();return false;}
        originalBuff=PLH::FnCast(trampolines[0],static_cast<BuffFn>(nullptr));originalCleanup=PLH::FnCast(trampolines[1],static_cast<CleanupFn>(nullptr));}
    if(masks::eventHook && masks::originalEvent){sharedEvent=true;previousEvent=masks::eventObserverBefore;masks::eventObserverBefore=&DeathEvent;}
    else{if(!hook(2,0x2DB5DC,reinterpret_cast<Address>(&Event),event)){Remove();return false;}
        originalEvent=PLH::FnCast(trampolines[2],static_cast<EventFn>(nullptr));}
    if(vulnerability::formulaHook){formulaOwner=FormulaOwner::Wraith;previousFormula=vulnerability::formulaOverride;vulnerability::formulaOverride=&FormulaPolicy;}
    else if(masks::formulaHook){formulaOwner=FormulaOwner::Mask;previousFormula=masks::additionalFormula;masks::additionalFormula=&FormulaPolicy;}
    else{if(!hook(3,0x363DB0,reinterpret_cast<Address>(&Formula),formula,true)){Remove();return false;}
        originalFormula=PLH::FnCast(trampolines[3],static_cast<FormulaFn>(nullptr));formulaOwner=FormulaOwner::Own;}
    resourceGain=reinterpret_cast<masks::ResourceFn>(base+0xE93AB0);eventPredicate=reinterpret_cast<masks::PredicateFn>(base+0x2787A8);
    // The meter's native setter uses this HUD path with pulse=true for regeneration.
    // Replay only the visual update after a real gain; never grant the resource twice.
    constexpr std::array<unsigned char,12> hud{0x48,0x8b,0xc4,0x48,0x89,0x58,0x10,0x48,0x89,0x68,0x18,0x57};
    if(config.wrathFeedback){
        if(Read<std::array<unsigned char,12>>(base+0x4AABE4).value==hud)wrathHUD=reinterpret_cast<HudFn>(base+0x4AABE4);
        else Log("Wrath HUD signature unavailable; rewards remain enabled without the pulse",true);}
    installed=true;previousUpdate=grunt_command::onPlayerStatsUpdate;grunt_command::onPlayerStatsUpdate=&Update;
    // Optional seed from the already-owned command cache; no roster/world scan.
    if(sharedActors){std::array<grunt_command::Binding,512> copy;{std::lock_guard<std::mutex> lock(grunt_command::stateMutex);copy=grunt_command::enemies;}
        for(const auto& entry:copy)if(entry.stats)Observe(entry.stats);}
    char line[350]{};std::snprintf(line,sizeof(line),"v3 installed; allied beast deaths: graug/drake full Wrath, others %.1f; damage mode=%s configured=%.1f%% within %.1fm; stacking=%s; Wrath pulse=%s",config.smallBeastWrath,config.weighted?"species weights scaled by configured percentage":"uniform percentage",damagePercent.load(),config.rangeMetres,stackDamage.load()?"additive":"off",wrathHUD?"on":"off");Log(line);
    DamageLog("enabled; aura changes plus each eligible positive player damage calculation; native health loss is not measured");return true;
}
} // namespace sow::fell_rider_rewards
