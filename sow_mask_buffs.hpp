#pragma once
#include "sow_gear_resurrection.hpp"
#include "sow_wraith_burn_vulnerability.hpp"

// Extra mask effects, scoped to native player equipment applications. No GameDB
// writes, focus refunds, global invulnerability or damage-calculation procs.
namespace sow::mask_buffs {
using PositionAOE = Address(__fastcall*)(Address, Address, Address, Address);
using IndexFn = unsigned(__fastcall*)(Address);
using ApplyFn = ring_might::ApplyFn;
using FormulaFn = wraith_burn_vulnerability::FormulaFn;
using CreateAOE = raise_dead_bridge::CreateAOE;
enum class Mask { None, Empress, General };
inline bool installed=false, empressEnabled=true, generalEnabled=true, diagnostics=false;
inline std::unique_ptr<PLH::x64Detour> positionHook, formulaHook;
inline std::uint64_t positionTrampoline=0, formulaTrampoline=0;
inline QueryGateway formulaGateway;
using EventFn=Address(__fastcall*)(Address,Address);
using PredicateFn=bool(__fastcall*)(Address,Address,Address);
using ResourceFn=void(__fastcall*)(Address,Address,unsigned);
using OneRecord=Address(__fastcall*)(Address);
using IteratorFn=Address(__fastcall*)(Address,Address);
using DoneFn=bool(__fastcall*)(Address);
inline std::unique_ptr<PLH::x64Detour> eventHook;
inline QueryGateway eventGateway;inline std::uint64_t eventTrampoline=0;
inline EventFn originalEvent=nullptr;inline PredicateFn eventPredicate=nullptr;
inline void(*eventObserverBefore)(Address)=nullptr;
inline void(*eventObserverAfter)(Address)=nullptr;
inline wraith_burn_vulnerability::FormulaOverride additionalFormula=nullptr;
inline ResourceFn resourceGain=nullptr;
inline IteratorFn attackCategories=nullptr;inline OneRecord categoryValue=nullptr;inline DoneFn iteratorDone=nullptr;
inline thread_local bool rewarding=false;
inline thread_local Address gainVariables=0,gainFormula=0;
inline CreateAOE retaliationCreate=nullptr;
inline std::unique_ptr<PLH::x64Detour> curseHitHook,cursePropertyHook;
inline std::uint64_t curseHitTrampoline=0,cursePropertyTrampoline=0;
inline QueryGateway cursePropertyGateway;
inline wraith_burn::HitFn originalCurseHit=nullptr;
// Optional non-damaging hit policy when General owns the dispatcher without WB.
inline wraith_burn::HitObserverFn curseHitPolicy=nullptr;
inline wraith_burn::StateOnlyFn originalCurseProperty=nullptr;
inline wraith_burn::RecordGetterFn curseTickAttack=nullptr,curseAttackCore=nullptr;
inline wraith_burn::ExternalStatePolicy previousStatePolicy=nullptr;
inline Address stateGateBase=0;
inline bool ownsCurseGate=false;
inline thread_local wraith_burn::ExternalHitScope curseHit{};
inline PositionAOE originalPosition=nullptr;
inline FormulaFn originalFormula=nullptr;
inline IndexFn indexOf=nullptr;
inline ApplyFn previousBefore=nullptr, previousAfter=nullptr;
inline raise_dead_bridge::CreationOverride previousCreation=nullptr;
inline thread_local bool updating=false, creating=false;
inline std::mutex mutex;
constexpr std::array<const char*,6> costNames{
    "InstantDrain_SloMoEnergy_CBChain", "Value_SloMoEnergy_CBChain",
    "InstantDrain_SloMoEnergy_StealthChain", "Value_SloMoEnergy_StealthChain",
    "InstantDrain_SloMoEnergy_WrathDashCombo", "Value_SloMoEnergy_WrathDashCombo"};
struct Grant {
    Address instance=0, definition=0, stats=0, actor=0, variables=0, manager=0;
    Address chance=0, machineAOE=0, curseAOE=0;
    Address hitPredicate=0,mightResource=0,mightFormula=0;
    std::array<Address,6> costs{};
    Mask mask=Mask::None;
};
using Registry=std::array<Grant,32>;
inline Registry grants{};
inline std::atomic<std::shared_ptr<const Registry>> registry{std::make_shared<const Registry>()};
inline std::atomic<bool> empressActive{false}, generalActive{false};
inline std::atomic<unsigned> costLogged{0};
inline void Log(const char* event, bool force=false) {
    if(!force && !diagnostics)return;
    char text[300]{};std::snprintf(text,sizeof(text),"[MaskBuffs] %s\n",event);
    OutputDebugStringA(text);if(GetConsoleWindow()){sow::console::Write(text);}
}
inline Mask Select(const Record& r) {
    if(empressEnabled && r.Named("5Cape_5Lgnd_SetProp_Ringwraith_Nazgul_Sisters"))return Mask::Empress;
    if(generalEnabled && r.Named("5Cape_5Lgnd_SetProp_Ringwraith_Nazgul_ArPharzn"))return Mask::General;
    return Mask::None;
}
inline bool Live(const Grant& g) {
    if(!g.instance || !g.stats || !g.actor || !g.variables || !g.manager)return false;
    const auto definition=Read<Address>(g.instance);
    const auto actor=At<Address>(g.stats,0x28), player=At<Address>(g.stats,0x40);
    const auto back=At<Address>(g.actor,0x26A8), vars=At<Address>(g.stats,0x318);
    const auto manager=At<Address>(g.stats,0x320);
    return definition.readable && definition.value==g.definition && actor.readable && actor.value==g.actor &&
        player.readable && player.value==g.actor && back.readable && back.value==g.stats &&
        vars.readable && vars.value==g.variables && manager.readable && manager.value==g.manager;
}
inline void PublishLocked() {
    registry.store(std::make_shared<const Registry>(grants));
    bool e=false,g=false;
    for(const auto& item:grants){e|=item.mask==Mask::Empress;g|=item.mask==Mask::General;}
    empressActive.store(e);generalActive.store(g);
}
inline Address LookupOwner(Address owner,const char* name) {
    const auto count=At<unsigned>(owner,0x28);
    const auto entries=At<Address>(owner,0x38);
    if(!owner || !count.readable || !count.value || count.value>1000000 || !entries.readable || !entries.value)return 0;
    using Hash=unsigned(__fastcall*)(const char*,Address,unsigned);
    using Find=Address(__fastcall*)(Address,const unsigned*,unsigned);
    const auto base=ring_might::Base();
    const auto hash=reinterpret_cast<Hash>(base+0x423E70)(name,0,0);
    const auto result=reinterpret_cast<Find>(base+0x278540)(entries.value,&hash,count.value);
    return result && At<Address>(result,0x18).value==owner && ReadRecord(result).Named(name)?result:0;
}
using ResolveFn=Grant(*)(Address,Address);
inline Grant ResolveNative(Address instance,Address stats) {
    Grant g;g.instance=instance;g.stats=stats;
    if(!ring_might::IsPlayer(stats))return {};
    g.definition=Read<Address>(instance).value;g.mask=Select(ReadRecord(g.definition));
    if(g.mask==Mask::None)return {};
    g.actor=At<Address>(stats,0x28).value;g.variables=At<Address>(stats,0x318).value;g.manager=At<Address>(stats,0x320).value;
    if(!Live(g))return {};
    if(g.mask==Mask::Empress) {
        const auto owner=At<Address>(g.variables,0x58).value;
        for(std::size_t i=0;i<g.costs.size();++i)if(!(g.costs[i]=LookupOwner(owner,costNames[i])))return {};
    } else {
        const auto donor=ring_might::Lookup(0x2700488,"1Sword_5Lgnd_SetProp_Machine");
        if(!donor || !gear_resurrection::native.chance)return {};
        g.chance=gear_resurrection::native.chance(donor);
        g.machineAOE=ring_might::Lookup(0x27008F0,"5Lgnd_Machine_GlaiveExplode_AoE");
        g.curseAOE=ring_might::Lookup(0x27008F0,"PC_CurseAoE_OnHoGKill");
        if(!ReadRecord(g.chance).Named("C_Machine_ExplodeOnGlaiveHit") || !g.machineAOE || !g.curseAOE)return {};
        // Resolve shipped procs only to obtain their category-owned records.
        // We do not register/alter the Dark armor's poison proc or its chance.
        using Link=Address(__fastcall*)(Address,Address,unsigned,const Address*);
        const Address fallback=0;
        const auto schema=At<Address>(ring_might::Base(),0x264CF60).value;
        const auto procSchema=At<Address>(ring_might::Base(),0x2652E20).value;
        const auto dark=ring_might::Lookup(0x2700488,"4Armor_5Lgnd_SetProp_Dark");
        const auto follower=ring_might::Lookup(0x2700488,"5Armor_5Lgnd_Might_OnFollowerHitEnemy");
        if(!schema || !procSchema || !dark || !follower){Log("General new reward bindings unavailable; existing mask effects retained",true);return g;}
        const auto link=reinterpret_cast<Link>(ring_might::Base()+0x115AE24);
        const auto hitProc=link(dark,schema+0x650,0,&fallback);
        const auto mightProc=link(follower,schema+0x650,0,&fallback);
        if(!ReadRecord(hitProc).Named("ProcDef_AoEPoison_OnHit") ||
           !ReadRecord(mightProc).Named("ProcDef_Might_OnFollowerHitEnemy")){Log("General proc donors unavailable; existing mask effects retained",true);return g;}
        g.hitPredicate=reinterpret_cast<OneRecord>(ring_might::Base()+0x7A2BC8)(hitProc);
        const auto donorResource=link(mightProc,procSchema+0xB0,0,&fallback);
        g.mightResource=LookupOwner(At<Address>(donorResource,0x18).value,"MightGain_PoisonTick");
        g.mightFormula=LookupOwner(At<Address>(g.variables,0x58).value,"MightGain_Dark_PoisonTick");
        if(!ReadRecord(g.hitPredicate).Named("AI_HitPlayer"))g.hitPredicate=0;
        if(!g.hitPredicate || !g.mightResource || !g.mightFormula)Log("General some new reward bindings unavailable; existing mask effects retained",true);
    }
    return g;
}
inline ResolveFn resolve=&ResolveNative;
inline void RemoveGrant(Address instance,Address stats) {
    Grant removed;
    {
        std::lock_guard<std::mutex> lock(mutex);
        for(auto& g:grants)if(g.instance==instance && g.stats==stats){removed=g;g={};break;}
        if(removed.instance)PublishLocked();
    }
    if(removed.mask==Mask::General && Live(removed)) {
        gear_resurrection::native.subtract(removed.manager,removed.chance,1.0f);
        Log("General glaive trigger removed before native unequip");
    }
}
inline void __fastcall Before(Address instance,bool enable,Address stats,int level,Address modifiers) {
    if(!enable && !updating){
        struct Guard{bool old=updating;Guard(){updating=true;}~Guard(){updating=old;}} guard;
        RemoveGrant(instance,stats);
    }
    if(previousBefore)previousBefore(instance,enable,stats,level,modifiers);
}
inline void __fastcall After(Address instance,bool enable,Address stats,int level,Address modifiers) {
    if(previousAfter)previousAfter(instance,enable,stats,level,modifiers);
    if(!installed || !enable || updating)return;
    struct Guard{bool old=updating;Guard(){updating=true;}~Guard(){updating=old;}} guard;
    {
        std::lock_guard<std::mutex> lock(mutex);
        for(const auto& g:grants)if(g.instance==instance && g.stats==stats && Live(g))return;
    }
    const auto added=resolve(instance,stats);
    if(!added.instance){
        if(Select(ReadRecord(Read<Address>(instance).value))!=Mask::None)
            Log("mask affix found; player/record bindings unavailable; native mask retained");
        return;
    }
    bool stored=false;
    {
        std::lock_guard<std::mutex> lock(mutex);
        for(auto& g:grants)if(!g.instance || !Live(g)){g=added;stored=true;break;}
        if(stored)PublishLocked();
    }
    if(!stored){Log("equipment tracking full; mask extras not applied",true);return;}
    if(added.mask==Mask::General)gear_resurrection::native.add(added.manager,added.chance,1.0f);
    else costLogged.store(0);
    Log(added.mask==Mask::Empress?"Empress equipped; three chain costs and Focus thresholds overridden":"General equipped; curse AOE and native glaive trigger ready");
}
inline bool Cost(Address variables,Address record,Address other,float& result) {
    if(additionalFormula && additionalFormula(variables,record,other,result))return true;
    if(installed && rewarding && variables && variables==gainVariables && record && record==gainFormula) {
        result=1.0f;return true; // Only our synchronous resource grant, not normal Dark-set ticks.
    }
    if(!installed || !empressActive.load() || !variables || !record)return false;
    const auto current=registry.load();
    for(const auto& g:*current)if(g.mask==Mask::Empress && g.variables==variables) {
        for(unsigned i=0;i<g.costs.size();++i)if(g.costs[i] && record==g.costs[i] && Live(g)) {
            result=0;
            if(diagnostics && !(costLogged.fetch_or(1u<<i)&(1u<<i))) {
                char text[160]{};std::snprintf(text,sizeof(text),"Empress Focus formula=%s -> 0",costNames[i]);Log(text);
            }
            return true;
        }
    }
    return false;
}
inline float __fastcall Formula(Address variables,Address record,Address other) {
    float result=0;if(Cost(variables,record,other,result))return result;
    return originalFormula(variables,record,other);
}
inline Grant General(Address stats) {
    if(!installed || !generalActive.load())return {};
    const auto current=registry.load();
    for(const auto& g:*current)if(g.mask==Mask::General && g.stats==stats && Live(g))return g;
    return {};
}
// 4EAD54 consumes (AOE instance, tick record, FX path, position). Substitute
// only this visual argument; target collection and curse dispatch stay native.
using ExplosionFXFn=void(__fastcall*)(Address,Address,Address,Address);
inline ExplosionFXFn originalExplosionFX=nullptr;
inline std::unique_ptr<PLH::x64Detour> explosionFXHook;
inline std::uint64_t explosionFXTrampoline=0;
inline constexpr char redCurseFX[]="fx\\weapons\\grenades\\curse\\curse_gren_explo.fxp";
inline constexpr char nativeCurseFX[]="fx\\characters\\enemy\\nazgul_kraken\\suladan\\suladan_decimate_aoe.fxp";
struct ExplosionRequest {Address aoe=0;Grant grant{};ULONGLONG until=0;};
inline std::array<ExplosionRequest,64> explosionRequests{};
inline std::mutex explosionMutex;
struct ExplosionScope {
    Grant grant{};bool used=false;ExplosionScope* previous=nullptr;
    inline static thread_local ExplosionScope* current=nullptr;
    explicit ExplosionScope(const Grant& g):grant(g),previous(current){current=this;}
    ~ExplosionScope(){current=previous;}
};
template<class Invoke>inline Address RedCurse(const Grant& g,Invoke invoke) {
    ExplosionScope scope(g);
    const auto result=invoke();
    if(result && !scope.used && Live(g)) {
        const auto now=GetTickCount64();
        std::lock_guard<std::mutex> lock(explosionMutex);
        // The native curse AOE is a single zero-delay tick. A full table falls
        // back to the original visual rather than displacing an active request.
        for(auto& request:explosionRequests)if(!request.aoe || request.until<=now || request.aoe==result) {
            request={result,g,now+5000};break;
        }
    }
    return result;
}
inline bool RedExplosion(Address aoe,Address tick,Address path) {
    if(!installed || !generalEnabled || !generalActive.load() || !aoe ||
       !ReadRecord(tick).Named("PC_CurseAoE_OnHoGKill_Tick"))return false;
    const auto source=At<Address>(aoe,0x38),root=At<Address>(aoe,0xD0);
    if(!source.readable || !root.readable)return false;
    Grant g;
    const auto pending=ExplosionScope::current;
    if(pending && !pending->used && source.value==pending->grant.stats && root.value==pending->grant.curseAOE) {
        pending->used=true;g=pending->grant;
    } else {
        const auto now=GetTickCount64();
        std::lock_guard<std::mutex> lock(explosionMutex);
        for(auto& request:explosionRequests)if(request.aoe==aoe) {
            if(request.until>now && source.value==request.grant.stats && root.value==request.grant.curseAOE)g=request.grant;
            request={};break; // One FX emission per native zero-delay tick.
        }
    }
    if(!g.instance || !Live(g) || General(g.stats).instance!=g.instance)return false;
    const auto original=Read<std::array<char,sizeof(nativeCurseFX)>>(path);
    return original.readable && std::memcmp(original.value.data(),nativeCurseFX,sizeof(nativeCurseFX))==0;
}
inline void __fastcall ExplosionFX(Address aoe,Address tick,Address path,Address position) {
    originalExplosionFX(aoe,tick,RedExplosion(aoe,tick,path)?reinterpret_cast<Address>(redCurseFX):path,position);
}
inline bool InstallExplosionFX(Address base) {
    constexpr std::array<unsigned char,15> bytes{0x48,0x8B,0xC4,0x48,0x89,0x58,0x08,0x48,0x89,0x70,0x10,0x48,0x89,0x78,0x18};
    if(Read<std::array<unsigned char,15>>(base+0x4EAD54).value!=bytes)return false;
    explosionFXHook=std::make_unique<PLH::x64Detour>(base+0x4EAD54,reinterpret_cast<Address>(&ExplosionFX),&explosionFXTrampoline);
    if(!explosionFXHook->hook()){explosionFXHook.reset();return false;}
    originalExplosionFX=PLH::FnCast(explosionFXTrampoline,static_cast<ExplosionFXFn>(nullptr));return true;
}
// Native 2DAC84 emits successful-hit events 15 (AI) / 16 (player).
// This is downstream of attack resolution; prediction calls never arrive here.
inline bool MeleeAttack(Address attack) {
    if(!attack || !attackCategories || !categoryValue || !iteratorDone)return false;
    alignas(16) std::array<unsigned char,0x30> iterator{};
    const auto address=reinterpret_cast<Address>(iterator.data());
    attackCategories(address,attack);
    for(unsigned count=0;count<128 && !iteratorDone(address);++count) {
        if(ReadRecord(categoryValue(address)).Named("M_Generic_Melee"))return true;
        unsigned index=0;std::memcpy(&index,iterator.data()+0x28,4);++index;
        std::memcpy(iterator.data()+0x28,&index,4);
    }
    return false;
}
inline bool EnemyForMight(Address target) {
    const auto actor=At<Address>(target,0x28),player=At<Address>(target,0x40);
    if(!actor.readable || !actor.value || !player.readable || player.value || At<Address>(actor.value,0x26A8).value!=target)return false;
    for(const auto off:{0x2700u,0x23B8u,0x2C04u}) {
        const auto f=At<unsigned char>(actor.value,off);if(!f.readable || f.value)return false;
    }
    return true;
}
inline void RewardEvent(Address event) {
    if(!installed || !generalActive.load() || rewarding)return;
    const auto type=At<unsigned>(event,0x1D4);const auto hit=At<unsigned char>(event,0x1D9);
    if(!type.readable || (type.value!=15 && type.value!=16) || !hit.readable || !hit.value)return;
    const auto source=At<Address>(event,0x128),target=At<Address>(event,0x158),attack=At<Address>(event,0x68);
    if(!source.readable || !source.value || !target.readable || !target.value || source.value==target.value || !attack.readable || !attack.value)return;
    struct Guard {bool old=rewarding;~Guard(){rewarding=old;}} guard;rewarding=true;
    if(type.value==15) {
        const auto g=General(target.value);
        if(g.instance && g.hitPredicate && eventPredicate && MeleeAttack(attack.value) &&
           eventPredicate(event,g.hitPredicate,0) && retaliationCreate && Live(g)) {
            // Native source is the wearer, so the curse retains player attribution.
            retaliationCreate(0,g.stats,g.curseAOE,false);
            Log("General melee retaliation; native curse AOE requested (100%)");
        }
    } else if(ReadRecord(attack.value).Named("Curse_DoT_NoRequiredBonusKind_NoRecoil") && EnemyForMight(target.value)) {
        const auto g=General(source.value);
        if(g.instance && g.mightResource && g.mightFormula && resourceGain && Live(g)) {
            struct Scope {Address v=gainVariables,f=gainFormula;~Scope(){gainVariables=v;gainFormula=f;}} scope;
            gainVariables=g.variables;gainFormula=g.mightFormula;
            resourceGain(g.stats,g.mightResource,1); // Native meter limits/notifications retained.
            Log("General player-attributed curse hit; +1 Might requested");
        }
    }
}
inline Address __fastcall Event(Address unused,Address event) {
    if(eventObserverBefore)eventObserverBefore(event);
    const auto result=originalEvent(unused,event);RewardEvent(event);
    if(eventObserverAfter)eventObserverAfter(event);return result;
}
inline bool InstallEvents(Address base) {
    constexpr std::array<unsigned char,12> expected{0x48,0x89,0x5c,0x24,0x18,0x48,0x89,0x74,0x24,0x20,0x48,0x89};
    const auto bytes=Read<std::array<unsigned char,12>>(base+0x2DB5DC);
    if(!bytes.readable || bytes.value!=expected || !eventGateway.Create(reinterpret_cast<Address>(&Event)))return false;
    eventHook=std::make_unique<PLH::x64Detour>(base+0x2DB5DC,eventGateway.entry,&eventTrampoline);
    if(!eventHook->hook()){eventHook.reset();eventGateway.Remove();return false;}
    originalEvent=PLH::FnCast(eventTrampoline,static_cast<EventFn>(nullptr));
    eventPredicate=reinterpret_cast<PredicateFn>(base+0x2787A8);resourceGain=reinterpret_cast<ResourceFn>(base+0xE93AB0);
    attackCategories=reinterpret_cast<IteratorFn>(base+0x2774E0);categoryValue=reinterpret_cast<OneRecord>(base+0x2774B4);
    iteratorDone=reinterpret_cast<DoneFn>(base+0x2774A8);
    retaliationCreate=PLH::FnCast(raise_dead_bridge::creationTrampoline,static_cast<CreateAOE>(nullptr));return true;
}
inline bool CurseStateOnly(Address source,Address target,Address tick,Address caller,Address core,bool native){
    const bool prior=native || (previousStatePolicy && previousStatePolicy(source,target,tick,caller,core,false));
    if(prior || !installed || !generalEnabled || !generalActive.load() || caller!=stateGateBase+0x2EE757 || !source || !target || source==target ||
        !core || !curseTickAttack || !curseAttackCore || !ReadRecord(tick).Named("PC_CurseAoE_OnHoGKill_Tick") || !General(source).instance)return prior;
    const auto state=At<Address>(target,0x2F0),actor=At<Address>(target,0x28),player=At<Address>(target,0x40);
    if(!state.readable || !state.value || At<Address>(state.value,0x18).value!=target ||
        !actor.readable || !actor.value || At<Address>(actor.value,0x26A8).value!=target || !player.readable || player.value)return prior;
    const auto active=ReadRecord(At<Address>(state.value,0x58).value);
    if(!active.Named("KnockDown") && !active.Named("Stunned"))return prior;
    const auto attack=curseTickAttack(tick);
    if(!ReadRecord(attack).Named("CurseAoE_OnPerfectCounter") || curseAttackCore(attack)!=core)return prior;
    // Enable only the incoming state-only property. Alignment, damage/type,
    // chance, resistance and downstream state compatibility remain native.
    Log("General curse state-only exception for stunned/knocked-down target");return true;
}
inline bool __fastcall CurseHit(Address position,Address source,Address target,Address tick,char fifth,char sixth){
    struct Restore {wraith_burn::ExternalHitScope saved=curseHit;~Restore(){curseHit=saved;}} restore;
    curseHit={source,target,tick};return curseHitPolicy?
        curseHitPolicy(position,source,target,tick,fifth,sixth,originalCurseHit):originalCurseHit(position,source,target,tick,fifth,sixth);
}
inline bool __fastcall CurseProperty(Address core,Address unused,Address caller){
    (void)unused;return CurseStateOnly(curseHit.source,curseHit.target,curseHit.tick,caller,core,originalCurseProperty(core));
}
inline bool InstallCurseGate(Address base){
    stateGateBase=base;curseTickAttack=reinterpret_cast<wraith_burn::RecordGetterFn>(base+0x2E6E40);
    curseAttackCore=reinterpret_cast<wraith_burn::RecordGetterFn>(base+0x30E758);
    if(wraith_burn::hitHook && wraith_burn::stateOnlyHook){
        previousStatePolicy=wraith_burn::externalStatePolicy;wraith_burn::externalStatePolicy=&CurseStateOnly;return true;
    }
    if(wraith_burn::hitHook || wraith_burn::stateOnlyHook || wraith_burn::externalOwnsStateHooks || wraith_burn::externalStatePolicy)return false;
    constexpr std::array<unsigned char,12> hit{0x48,0x89,0x5c,0x24,0x18,0x48,0x89,0x4c,0x24,0x08,0x55,0x56};
    constexpr std::array<unsigned char,12> property{0x48,0x83,0xec,0x28,0x4c,0x8b,0xc1,0xe8,0x3c,0,0,0};
    if(Read<std::array<unsigned char,12>>(base+0x2E6BFC).value!=hit || Read<std::array<unsigned char,12>>(base+0x2EFA34).value!=property ||
        !cursePropertyGateway.Create(reinterpret_cast<Address>(&CurseProperty),false,true))return false;
    curseHitHook=std::make_unique<PLH::x64Detour>(base+0x2E6BFC,reinterpret_cast<Address>(&CurseHit),&curseHitTrampoline);
    if(!curseHitHook->hook()){curseHitHook.reset();cursePropertyGateway.Remove();return false;}
    originalCurseHit=PLH::FnCast(curseHitTrampoline,static_cast<wraith_burn::HitFn>(nullptr));
    ownsCurseGate=true;wraith_burn::externalOwnsStateHooks=true;
    cursePropertyHook=std::make_unique<PLH::x64Detour>(base+0x2EFA34,cursePropertyGateway.entry,&cursePropertyTrampoline);
    if(!cursePropertyHook->hook()){cursePropertyHook.reset();return false;}
    originalCurseProperty=PLH::FnCast(cursePropertyTrampoline,static_cast<wraith_burn::StateOnlyFn>(nullptr));
    wraith_burn::externalOwnsStateHooks=true;return true;
}
inline bool RemoveCurseGate(){
    if(curseHitHook){if(!curseHitHook->unHook())return false;curseHitHook.reset();}
    if(cursePropertyHook){if(!cursePropertyHook->unHook())return false;cursePropertyHook.reset();}
    if(!cursePropertyGateway.Remove())return false;
    if(wraith_burn::externalStatePolicy==&CurseStateOnly)wraith_burn::externalStatePolicy=previousStatePolicy;
    if(ownsCurseGate)wraith_burn::externalOwnsStateHooks=false;
    ownsCurseGate=false;previousStatePolicy=nullptr;
    originalCurseHit=nullptr;originalCurseProperty=nullptr;curseTickAttack=nullptr;curseAttackCore=nullptr;return true;
}
inline bool PlainLight(const Record& r) {
    return r.Named("WraithAoE_Lvl1") || r.Named("WraithAoE_Lvl2") || r.Named("WraithAoE_Lvl1_Wide") ||
        r.Named("WraithAoE_Lvl1_HC_Low") || r.Named("WraithAoE_Lvl2_HC_Low");
}
// The roll table is separate from the ordinary chance-stat table queried at
// F203C. 77DADC rolls the 16-byte entries at manager+228; our grant contributes 1.
inline int OtherMachineGrant(const Grant& g) {
    if(!indexOf)return -1;
    const auto owner=At<Address>(g.manager,0x238), table=At<Address>(g.manager,0x228);
    const auto count=At<unsigned>(g.manager,0x230);
    if(!owner.readable || !owner.value || At<Address>(g.chance,0x18).value!=owner.value ||
        !table.readable || !table.value || !count.readable || count.value>1000000)return -1;
    const auto index=indexOf(g.chance);
    if(index>=count.value)return -1;
    const auto key=Read<Address>(table.value+16ull*index);
    const auto value=Read<float>(table.value+16ull*index+8);
    if(!key.readable || key.value!=g.chance || !value.readable || !std::isfinite(value.value))return -1;
    return value.value>1.0001f?1:0;
}
inline Address __fastcall Position(Address manager,Address stats,Address position,Address aoe) {
    const auto g=creating?Grant{}:General(stats);
    if(!g.instance || aoe!=g.machineAOE)return originalPosition(manager,stats,position,aoe);
    const auto other=OtherMachineGrant(g);
    if(other<0)return originalPosition(manager,stats,position,aoe);
    struct Guard{bool old=creating;Guard(){creating=true;}~Guard(){creating=old;}} guard;
    // Preserve an independently equipped Threshing Sword's ordinary explosion.
    if(other) {
        const auto original=originalPosition(manager,stats,position,aoe);
        if(original)RedCurse(g,[&]{return originalPosition(manager,stats,position,g.curseAOE);});
        Log("glaive hit; retained machine explosion and added curse");return original;
    }
    const auto result=RedCurse(g,[&]{return originalPosition(manager,stats,position,g.curseAOE);});
    Log(result?"glaive hit; native curse explosion requested":"glaive curse AOE creation failed");
    return result;
}
inline Address Create(Address context,Address stats,Address aoe,bool flag,CreateAOE next) {
    const auto invoke=[&](Address record){return previousCreation?previousCreation(context,stats,record,flag,next):next(context,stats,record,flag);};
    const auto g=creating?Grant{}:General(stats);
    if(!g.instance)return invoke(aoe);
    if(aoe==g.machineAOE) {
        const auto other=OtherMachineGrant(g);
        if(other<0)return invoke(aoe);
        struct Guard{bool old=creating;Guard(){creating=true;}~Guard(){creating=old;}} guard;
        if(other) {
            const auto original=invoke(aoe);if(original)RedCurse(g,[&]{return next(context,stats,g.curseAOE,flag);});return original;
        }
        return RedCurse(g,[&]{return invoke(g.curseAOE);});
    }
    const auto result=invoke(aoe);
    if(result && PlainLight(ReadRecord(aoe)) && Live(g)) {
        struct Guard{bool old=creating;Guard(){creating=true;}~Guard(){creating=old;}} guard;
        RedCurse(g,[&]{return next(0,stats,g.curseAOE,false);});
        Log("plain Elven Light; additional native curse explosion requested");
    }
    return result;
}
inline bool Remove() {
    // Called only with game threads quiescent. Keep callbacks if an unhook fails.
    if(explosionFXHook){if(!explosionFXHook->unHook())return false;explosionFXHook.reset();}
    originalExplosionFX=nullptr;
    {std::lock_guard<std::mutex> lock(explosionMutex);explosionRequests={};}
    if(eventHook){if(!eventHook->unHook())return false;eventHook.reset();}
    if(!eventGateway.Remove())return false;
    originalEvent=nullptr;eventPredicate=nullptr;resourceGain=nullptr;attackCategories=nullptr;categoryValue=nullptr;iteratorDone=nullptr;retaliationCreate=nullptr;
    if(positionHook){if(!positionHook->unHook())return false;positionHook.reset();}
    if(formulaHook){if(!formulaHook->unHook())return false;formulaHook.reset();}
    if(!formulaGateway.Remove())return false;
    if(!RemoveCurseGate())return false;
    installed=false;
    if(wraith_burn_vulnerability::formulaOverride==&Cost)wraith_burn_vulnerability::formulaOverride=nullptr;
    if(raise_dead_bridge::creationOverride==&Create)raise_dead_bridge::creationOverride=previousCreation;
    if(ring_might::beforeApplyObserver==&Before)ring_might::beforeApplyObserver=previousBefore;
    if(ring_might::afterApplyObserver==&After)ring_might::afterApplyObserver=previousAfter;
    Registry previous;
    {std::lock_guard<std::mutex> lock(mutex);previous=grants;grants={};PublishLocked();}
    for(const auto& g:previous)if(g.mask==Mask::General && Live(g))gear_resurrection::native.subtract(g.manager,g.chance,1.0f);
    previousBefore=nullptr;previousAfter=nullptr;previousCreation=nullptr;
    originalPosition=nullptr;originalFormula=nullptr;indexOf=nullptr;return true;
}
inline bool Install(bool empress=true,bool general=true,bool log=false) {
    if(installed || explosionFXHook || eventHook || eventGateway.entry || positionHook || formulaHook || formulaGateway.entry || curseHitHook || cursePropertyHook || cursePropertyGateway.entry)return false;
    if(!empress && !general)return true;
    if(!ring_might::applyHook || !gear_resurrection::installed || !raise_dead_bridge::creationHook ||
        ((empress || general) && wraith_burn_vulnerability::formulaOverride))return false;
    empressEnabled=empress;generalEnabled=general;diagnostics=log;
    const auto base=ring_might::Base();
    constexpr std::array<unsigned char,12> positionBytes{0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x6c,0x24,0x10,0x48,0x89};
    constexpr std::array<unsigned char,12> formulaBytes{0x40,0x53,0x48,0x83,0xec,0x20,0x4c,0x8b,0xca,0x4c,0x8b,0xd1};
    constexpr std::array<unsigned char,12> indexBytes{0x48,0x83,0xec,0x28,0x48,0x85,0xc9,0x75,0x05,0x83,0xc8,0xff};
    if(Read<std::array<unsigned char,12>>(base+0x1898E8).value!=indexBytes)return false;
    if(general) {
        if(!InstallEvents(base) || !InstallCurseGate(base) || !InstallExplosionFX(base)){Remove();return false;}
        if(Read<std::array<unsigned char,12>>(base+0xFDEFC).value!=positionBytes)return false;
        positionHook=std::make_unique<PLH::x64Detour>(base+0xFDEFC,reinterpret_cast<Address>(&Position),&positionTrampoline);
        if(!positionHook->hook()){positionHook.reset();Remove();return false;}
        originalPosition=PLH::FnCast(positionTrampoline,static_cast<PositionAOE>(nullptr));
    }
    if((empress || general) && !wraith_burn_vulnerability::formulaHook) {
        if(Read<std::array<unsigned char,12>>(base+0x363DB0).value!=formulaBytes ||
            !formulaGateway.Create(reinterpret_cast<Address>(&Formula),true)){Remove();return false;}
        formulaHook=std::make_unique<PLH::x64Detour>(base+0x363DB0,formulaGateway.entry,&formulaTrampoline);
        if(!formulaHook->hook()){formulaHook.reset();Remove();return false;}
        originalFormula=PLH::FnCast(formulaTrampoline,static_cast<FormulaFn>(nullptr));
    }
    previousBefore=ring_might::beforeApplyObserver;previousAfter=ring_might::afterApplyObserver;
    previousCreation=raise_dead_bridge::creationOverride;
    indexOf=reinterpret_cast<IndexFn>(base+0x1898E8);
    installed=true;
    ring_might::beforeApplyObserver=&Before;ring_might::afterApplyObserver=&After;
    if(general)raise_dead_bridge::creationOverride=&Create;
    if((empress || general) && wraith_burn_vulnerability::formulaHook)wraith_burn_vulnerability::formulaOverride=&Cost;
    char text[220]{};std::snprintf(text,sizeof(text),"v4 installed; Empress=%u General=%u; red/black Elven Light/glaive FX; retaliation=100%%; curse hit Might=1; stunned/KD=%u; equip masks after installation",
        unsigned(empress),unsigned(general),unsigned(general));Log(text);
    return true;
}
} // namespace sow::mask_buffs
