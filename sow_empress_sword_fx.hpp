#pragma once
#include "sow_mask_buffs.hpp"
#include "sow_empress_sword_trail.hpp"
#include "sow_empress_might_fx.hpp"

// Cosmetic equipment-FX controller only. Never apply a Combat/Buffs record.
namespace sow::empress_sword_fx {
using Getter=Address(__fastcall*)(Address);
using CreateFn=Address(__fastcall*)(Address*);
using InitFn=bool(__fastcall*)(Address,Address,Address,Address);
using DestroyFn=void(__fastcall*)(Address,Address);
using LinkFn=Address(__fastcall*)(Address,Address,unsigned,const Address*);
inline CreateFn create=nullptr;inline InitFn init=nullptr;inline DestroyFn destroy=nullptr;
inline Getter originalSequence=nullptr;
inline std::unique_ptr<PLH::x64Detour> hook;inline QueryGateway gateway;inline std::uint64_t trampoline=0;
inline bool enabled=false,diagnostics=false;inline Address image=0;
using ParametersFn=void(__fastcall*)(Address,Address,float);
using FloatParameterFn=void(__fastcall*)(Address,unsigned,float);
// k_fEmissiveLUT, the native "k_f" prefix + FX property "EmissiveLUT".
inline constexpr unsigned paletteHash=0xA8F210E9;
inline constexpr float redPalette=5.0f; // Shipped emissivelut_5_cursed: red.
inline unsigned strengthHash=0; // k_fWeaponEmissiveScale; resolved with the native hash.
enum class Style {Empress,FellRider};
inline Style ownerStyle=Style::Empress;
inline std::atomic<float> selectedPalette{redPalette},selectedStrength{1};
inline std::atomic<float> selectedBonusPercent{0};
// Few stable levels: smoke draws sample intensity once. Restarting only on
// these boundaries avoids retaining queue-owned handles or rebinding per frame.
inline float Strength(float bonus){
    if(bonus<50)return 0.1f;if(bonus<75)return 0.65f;if(bonus<100)return 1.5f;
    if(bonus<200)return 3.0f;if(bonus<300)return 3.5f;return 4.0f;
}
inline ULONGLONG(*clock)()=&GetTickCount64;
inline ULONGLONG nextStrengthChange=0;
inline std::atomic<bool> nativeMightActive{false};
inline bool MightHasPriority(){return nativeMightActive.load(std::memory_order_relaxed) && selectedBonusPercent.load(std::memory_order_relaxed)<=50.0f;}
inline empress_sword_trail::Appearance TrailAppearance(){
    const float palette=selectedPalette.load(std::memory_order_relaxed),strength=selectedStrength.load(std::memory_order_relaxed);
    return palette==1.0f?empress_sword_trail::Appearance{7.0f,{0.025f*strength,0.001f*strength,0.06f*strength}}:
        empress_sword_trail::Appearance{redPalette,{strength,strength,strength}};
}
inline ParametersFn originalParameters=nullptr,originalInitialParameters=nullptr;
inline std::unique_ptr<PLH::x64Detour> parametersHook,initialParametersHook;
inline std::uint64_t parametersTrampoline=0,initialParametersTrampoline=0;
inline std::atomic<bool> tintActive{false},tintReported{false};
inline void(*report)(const char*)=nullptr;
using Header=std::array<unsigned char,0x28>;
struct alignas(16) Pair {Header config{},sequence{};};
struct Alias {Address config=0,sequence=0;};
using Aliases=std::vector<Alias>;
inline std::atomic<std::shared_ptr<const Aliases>> aliases{std::make_shared<const Aliases>()};
struct MightMapping {Address canonical=0,red=0,sheathedCanonical=0,sheathedRed=0;};
inline std::atomic<std::shared_ptr<const MightMapping>> preparedMight{nullptr};
// Complete canonical headers, with original payload/defaults/category owner.
// These tiny copies remain process-lifetime for asynchronous sequence exits.
inline Alias Copy(Address config,Address sequence){
    const auto c=Read<Header>(config),s=Read<Header>(sequence);
    if(!c.readable || !s.readable || !At<Address>(config,0x18).value || !At<Address>(sequence,0x18).value ||
        (c.value[1]&0x10) || (s.value[1]&0x10))return {};
    const auto current=aliases.load();
    for(const auto& a:*current)if(Read<Header>(a.config).value==c.value && Read<Header>(a.sequence).value==s.value)return a;
    if(current->size()>=16)return {};
    auto* pair=static_cast<Pair*>(VirtualAlloc(nullptr,sizeof(Pair),MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));if(!pair)return {};
    std::memcpy(pair->config.data(),c.value.data(),sizeof(Header));std::memcpy(pair->sequence.data(),s.value.data(),sizeof(Header));
    Alias a{reinterpret_cast<Address>(pair->config.data()),reinterpret_cast<Address>(pair->sequence.data())};
    auto next=std::make_shared<Aliases>(*current);next->push_back(a);aliases.store(next);return a;
}
inline Address __fastcall Sequence(Address config){
    const auto current=aliases.load();for(const auto& a:*current)if(config==a.config)return a.sequence;
    return originalSequence(config);
}
inline void Log(const char* line){if(report)report(line);}
// Optional bounded first-activation audit, controlled by Empress diagnostics. Never
// print from the render callbacks: the game-thread service emits two lines.
struct Ownership {unsigned stage=0;Address key=0,frame=0,group=0,groupType=0,link=0,sequence=0;};
inline std::atomic<bool> traceArmed{false};inline bool traceUsed=false;
inline ULONGLONG traceDue=0;
inline const char* traceSetup="not started";
inline std::atomic<unsigned> traceInitial{0},traceUpdates{0},traceSamples{0},traceProps{0},tracePalette{0},traceWrites{0};
inline std::array<std::atomic<unsigned>,6> traceOwners{};
inline std::atomic<unsigned> traceBest{0};
inline std::atomic<Address> traceKey{0},traceFrame{0},traceGroup{0},traceGroupType{0},traceLink{0},traceSequence{0};
inline std::atomic<Address> tracePropsType{0},traceParameterType{0};inline std::atomic<unsigned> traceHash{0};
inline void RecordOwnership(const Ownership& o){
    traceOwners[o.stage].fetch_add(1,std::memory_order_relaxed);
    unsigned previous=traceBest.load(std::memory_order_relaxed);
    if(o.stage+1>previous && traceBest.compare_exchange_strong(previous,o.stage+1)){
        traceKey=o.key;traceFrame=o.frame;traceGroup=o.group;traceGroupType=o.groupType;traceLink=o.link;traceSequence=o.sequence;
    }
}
inline void FinishTrace(){
    if(!traceArmed.exchange(false) || !diagnostics)return;
    char line[700]{};
    std::snprintf(line,sizeof(line),"[EmpressSword] palette=%.1f strength=%.2f nativeMight=%u setup=%s initial=%u update=%u sampled=%u ownershipRejects(type/group/link/instance/sequence)=%u/%u/%u/%u/%u owned=%u props=%u paletteFields=%u writes=%u mightRedirects=%u\n",
        selectedPalette.load(),selectedStrength.load(),unsigned(nativeMightActive.load()),traceSetup,traceInitial.load(),traceUpdates.load(),(std::min)(4096u,traceSamples.load()),traceOwners[0].load(),traceOwners[1].load(),traceOwners[2].load(),traceOwners[3].load(),traceOwners[4].load(),traceOwners[5].load(),traceProps.load(),tracePalette.load(),traceWrites.load(),empress_might_fx::redirected.load());
    sow::console::Write(line);OutputDebugStringA(line);
    std::snprintf(line,sizeof(line),"[EmpressSword] sampleStage=%u key=%016llX frame=%016llX group=%016llX groupType=%016llX link=%016llX sequence=%016llX propsType=%016llX parameterType=%016llX paletteHash=%08X trailAttempts=%u trailBinds=%u trailDrawType=%016llX trailSetter=%016llX; observational samples\n",
        traceBest.load()?traceBest.load()-1:0,static_cast<unsigned long long>(traceKey.load()),static_cast<unsigned long long>(traceFrame.load()),static_cast<unsigned long long>(traceGroup.load()),static_cast<unsigned long long>(traceGroupType.load()),static_cast<unsigned long long>(traceLink.load()),static_cast<unsigned long long>(traceSequence.load()),static_cast<unsigned long long>(tracePropsType.load()),static_cast<unsigned long long>(traceParameterType.load()),traceHash.load(),empress_sword_trail::attempts.load(),empress_sword_trail::bound.load(),static_cast<unsigned long long>(empress_sword_trail::observedDrawType.load()),static_cast<unsigned long long>(empress_sword_trail::observedSetter.load()));
    sow::console::Write(line);OutputDebugStringA(line);
}
inline bool PrivateSequence(Address sequence){
    const auto current=aliases.load();for(const auto& a:*current)if(sequence==a.sequence)return true;return false;
}
inline bool OwnSequenceFrame(Address frame,Ownership o={},Ownership* audit=nullptr){
    const auto done=[&](bool result){if(audit)*audit=o;return result;};
    if(frame<0xB8)return done(false);o.stage=1;o.frame=frame;
    const auto group=frame-0xB8;
    o.group=group;
    const auto g=Read<std::array<Address,3>>(group);
    if(!g.readable)return done(false);o.groupType=g.value[0];o.link=g.value[2];
    if(g.value[0]!=image+0x1DAB360 || g.value[1]!=image+0x1DAB350)return done(false);
    o.stage=2;if(!g.value[2] || Read<Address>(g.value[2]).value!=group)return done(false);
    o.stage=3;
    // Native sequence enter/loop/exit groups register a two-way link to their
    // instance's +20/+28/+30 handles. Its D0 record must be OUR private sequence.
    for(Address offset:{Address(0x20),Address(0x28),Address(0x30)}){
        if(g.value[2]<offset)continue;const auto instance=g.value[2]-offset;
        if(Read<Address>(instance).value==image+0x1DB7540){
            o.stage=4;o.sequence=At<Address>(instance,0xD0).value;
            if(PrivateSequence(o.sequence)){o.stage=5;return done(true);}
        }
    }
    return done(false);
}
inline bool OwnMaterialGroup(Address key,Ownership* audit=nullptr){
    Ownership o;o.key=key;const auto fields=Read<std::array<Address,4>>(key);
    if(!fields.readable || fields.value[0]!=image+0x1DC37A0){if(audit)*audit=o;return false;}
    return OwnSequenceFrame(fields.value[2],o,audit);
}
inline bool OwnTrailFrame(Address frame){return tintActive.load(std::memory_order_relaxed) && OwnSequenceFrame(frame);}
inline void Tint(Address key,Address parameters){
    if(!tintActive.load(std::memory_order_relaxed))return;
    const bool tracing=traceArmed.load(std::memory_order_relaxed) && traceSamples.fetch_add(1,std::memory_order_relaxed)<4096;
    Ownership audit;const bool owned=OwnMaterialGroup(key,tracing?&audit:nullptr);
    if(tracing)RecordOwnership(audit);if(!owned)return;
    const auto props=At<Address>(key,0x18).value;
    // Talion's sword shader emits a palette index, not EmissiveTintColor RGB.
    // Native float entries start at B0, stride 20; CurseSword's second entry is
    // EmissiveLUT=4 (green Nazgul). Select the shipped red palette on OUR handle.
    // Animated masks A1/A5 do not indicate presence: constant curves are valid.
    const auto propsType=At<Address>(props,0x78).value;if(tracing)tracePropsType=propsType;
    if(propsType!=image+0x26825E0)return;
    if(tracing)++traceProps;
    unsigned hash=0;
    for(unsigned i=0;i<8;++i)if(At<unsigned>(props,0xB0+0x20*i).value==paletteHash){hash=paletteHash;break;}
    if(tracing)traceHash=hash;
    if(!hash)return;if(tracing)++tracePalette;
    const auto object=Read<Address>(parameters).value;
    const auto parameterType=Read<Address>(object).value;if(tracing)traceParameterType=parameterType;
    const auto setter=At<Address>(parameterType,0x18).value;
    if(!object || parameterType!=image+0x1DC47B8 || !setter)return;
    // CMaterialOverrideHandle::SetParamFloat; its queued copy retains no pointer
    // to our stack. Native strength/mask and all unrelated parameters stay intact.
    // Both effects use one blade palette slot. Might keeps green through +50%;
    // above that the mask blade wins. Its independent trail keeps its color.
    const bool might=MightHasPriority();
    reinterpret_cast<FloatParameterFn>(setter)(object,hash,might?4.0f:selectedPalette.load(std::memory_order_relaxed));
    // Override only a parameter explicitly present in this private controller.
    for(unsigned i=0;strengthHash && i<8;++i)if(At<unsigned>(props,0xB0+0x20*i).value==strengthHash){
        reinterpret_cast<FloatParameterFn>(setter)(object,strengthHash,might?1.0f:selectedStrength.load(std::memory_order_relaxed));break;}
    if(tracing)++traceWrites;
    if(!tintReported.exchange(true))Log("mask sword palette and intensity submitted to private FX; canonical unrelated effects excluded");
}
inline void __fastcall Parameters(Address key,Address parameters,float time){originalParameters(key,parameters,time);if(traceArmed.load(std::memory_order_relaxed))++traceUpdates;Tint(key,parameters);}
inline void __fastcall InitialParameters(Address key,Address parameters,float time){originalInitialParameters(key,parameters,time);if(traceArmed.load(std::memory_order_relaxed))++traceInitial;Tint(key,parameters);}
using HashFn=unsigned(__fastcall*)(const char*,Address,unsigned);
using LookupFn=Address(*)(Address,const char*);
using OwnerFn=Address(*)(Address,const char*);
inline const char* resolveFailure=nullptr;
inline Alias Missing(const char* reason){resolveFailure=reason;return {};}
inline Alias ResolveBindings(Address schema,LookupFn lookup,LinkFn link,HashFn hash,OwnerFn sibling,Getter sequenceGetter,Getter playerGetter){
    resolveFailure=nullptr;
    const auto item=lookup(0x2700488,"5Cape_Base_Chameleon");
    if(!ReadRecord(item).Named("5Cape_Base_Chameleon"))return Missing("CurseSword binding failed: inventory donor 5Cape_Base_Chameleon unavailable");
    const auto sequence=lookup(0x2701BD0,"CurseSword");
    if(!ReadRecord(sequence).Named("CurseSword"))return Missing("CurseSword binding failed: FX sequence CurseSword unavailable");
    // The donor's buff link is schema+2A8, hash 5D94FA03, type record (10).
    // The descriptive label EnteringBuff hashes to 0D35F1C5 and is NOT its key.
    if(!schema || At<unsigned>(schema,0x2A8).value!=0x5D94FA03 || At<unsigned>(schema,0x2AC).value!=10)
        return Missing("CurseSword binding failed: inventory buff-link schema unavailable");
    const Address zero=0;
    const auto seed=link(item,schema+0x2A8,0,&zero);
    if(!ReadRecord(seed).Named("Equip_5Cape_Chameleon"))return Missing("CurseSword binding failed: donor Equip_5Cape_Chameleon unavailable");
    const auto donor=sibling(At<Address>(seed,0x18).value,"PC_Buff_Weapon_Ability_Sword");
    if(!ReadRecord(donor).Named("PC_Buff_Weapon_Ability_Sword"))return Missing("CurseSword binding failed: sword combat-buff donor unavailable");
    const unsigned slot=hash("ClientFXAttachItemSlot",0,0);
    if(!ReadRecord(link(donor,reinterpret_cast<Address>(&slot),0,&zero)).Named("Melee"))
        return Missing("CurseSword binding failed: sword donor Melee attachment unavailable");
    if(!ReadRecord(sequenceGetter(donor)).Named("PC_WeaponAbility_Sword"))
        return Missing("CurseSword binding failed: sword donor original sequence mismatch");
    // Player-specific FX must not supersede the private CurseSword selection.
    if(playerGetter(donor))return Missing("CurseSword binding failed: sword donor has player-specific FX override");
    const auto result=Copy(donor,sequence);
    return result.config && result.sequence?result:Missing("CurseSword binding failed: private canonical header copy rejected");
}
inline void PrepareMight(const Alias& records,LookupFn lookup){
    preparedMight.store(nullptr);
    if(!records.config || !records.sequence)return;
    const auto canonical=lookup(0x2701BD0,"CurseSword"),sheathed=lookup(0x2701BD0,"CurseSword_Sheathed");
    if(!ReadRecord(canonical).Named("CurseSword"))return;
    MightMapping mapping{canonical,records.sequence,0,0};
    if(ReadRecord(sheathed).Named("CurseSword_Sheathed")){
        const auto copy=Copy(records.config,sheathed);
        if(copy.sequence){mapping.sheathedCanonical=sheathed;mapping.sheathedRed=copy.sequence;}
    }
    preparedMight.store(std::make_shared<const MightMapping>(mapping));
}
inline Alias Resolve(){
    const auto result=ResolveBindings(Read<Address>(image+0x264CF60).value,&ring_might::Lookup,
        reinterpret_cast<LinkFn>(image+0x115AE24),reinterpret_cast<HashFn>(image+0x423E70),
        &mask_buffs::LookupOwner,originalSequence,reinterpret_cast<Getter>(image+0x7A4548));
    PrepareMight(result,&ring_might::Lookup);return result;
}
inline Alias(*resolve)()=&Resolve;
struct Identity {Address stats=0,actor=0;unsigned handle=0;};
struct MightOwner {Identity id{};MightMapping mapping{};};
inline std::atomic<std::shared_ptr<const MightOwner>> mightOwner{nullptr};
struct State {Identity id{};Address controller=0;bool attempted=false;unsigned count=UINT32_MAX;ULONGLONG next=0;};
inline State state{};
inline bool Live(const Identity& id){const auto h=At<unsigned>(id.actor,0x2BFC);
    return h.readable && h.value==id.handle && ring_might::IsPlayer(id.stats) &&
        At<Address>(id.stats,0x28).value==id.actor && At<Address>(id.actor,0x26A8).value==id.stats;
}
inline Address RedirectMight(Address stats,Address sequence){
    if(!tintActive.load(std::memory_order_relaxed))return sequence;
    const auto owner=mightOwner.load();
    if(!owner || stats!=owner->id.stats || !Live(owner->id))return sequence;
    const auto& m=owner->mapping;
    const bool drawn=sequence==m.canonical && m.canonical;
    const bool sheathed=sequence==m.sheathedCanonical && m.sheathedCanonical;
    if(drawn || sheathed)
        empress_might_fx::nativeCurseSeen=true;
    // Keep the native green below/equal to 50%. Above that, its selected FX
    // also uses our owned alias, so a later Might update cannot repaint red/blue.
    if(selectedBonusPercent.load(std::memory_order_relaxed)>50.0f){
        if(drawn && m.red)return m.red;
        if(sheathed && m.sheathedRed)return m.sheathedRed;
    }
    return sequence;
}
inline void CompleteMight(Address stats,bool active){
    const auto owner=mightOwner.load();if(!owner || stats!=owner->id.stats)return;
    nativeMightActive=tintActive.load(std::memory_order_relaxed) && Live(owner->id) && active;
}
inline void Clear() noexcept {
    tintActive=false;tintReported=false;
    nativeMightActive=false;nextStrengthChange=0;
    mightOwner.store(nullptr);
    FinishTrace();
    empress_sword_trail::Clear();
    const auto previous=state.controller;state={};
    // The controller is our allocation, not an engine-owned buff-list entry.
    // Its intrusive host reference detaches/clears on host destruction. Always
    // release this owned controller, including after player identity changes.
    if(previous && destroy){destroy(0,previous);Log("CurseSword visual controller released; no combat buff removed");}
}
inline void ClearOwned(Style style){if(ownerStyle==style)Clear();}
inline void Observe(){
    if(traceArmed.load(std::memory_order_relaxed) && GetTickCount64()>=traceDue)FinishTrace();
    if(!diagnostics || !state.controller)return;const auto now=GetTickCount64();if(now<state.next)return;state.next=now+500;
    const auto begin=At<Address>(state.controller,0x28),end=At<Address>(state.controller,0x30);
    if(!begin.readable || !end.readable || end.value<begin.value || (end.value-begin.value)%8 || end.value-begin.value>8*128)return;
    const auto count=static_cast<unsigned>((end.value-begin.value)/8);
    if(count==state.count)return;state.count=count;
    char line[180]{};std::snprintf(line,sizeof(line),"CurseSword equipment FX instances=%u; %s",count,count?"native registration, appearance requires gameplay confirmation":"waiting for equipped weapon render models");Log(line);
}
inline void Sync(Address stats,Address actor,bool active){
    if(!enabled)return;if(!active){Clear();return;}
    const auto handle=At<unsigned>(actor,0x2BFC);const Identity id{stats,actor,handle.value};
    if(!handle.readable || !Live(id)){Clear();return;}
    if(state.attempted && state.id.stats==stats && state.id.actor==actor && state.id.handle==id.handle){Observe();return;}
    Clear();state.id=id;state.attempted=true;
    if(diagnostics && !traceUsed){traceUsed=true;traceSetup="resolving";traceDue=GetTickCount64()+3000;traceArmed=true;}
    const auto records=resolve();if(!records.config || !records.sequence){
        traceSetup=resolveFailure?resolveFailure:"configuration unavailable";Log(traceSetup);FinishTrace();return;
    }
    create(&state.controller);if(!state.controller){traceSetup="controller allocation failed";Log("CurseSword visual controller allocation failed");FinishTrace();return;}
    // Native per-item callbacks query ClientFXSequence again. Sequence() maps
    // only our complete private configuration, including on equipment changes.
    tintActive=true;
    if(!init(state.controller,records.config,records.sequence,stats)){
        tintActive=false;
        const auto failed=state.controller;state.controller=0;destroy(0,failed);
        traceSetup="native initialization rejected";Log("CurseSword native equipment FX initialization rejected; damage retained");FinishTrace();return;
    }
    traceSetup="controller initialized";
    const auto mapping=preparedMight.load();
    if(mapping && mapping->red==records.sequence)mightOwner.store(std::make_shared<const MightOwner>(MightOwner{id,*mapping}));
    Log("CurseSword cosmetic equipment FX initialized; no curse damage or combat buff granted");Observe();
}
inline void SyncBonus(Address stats,Address actor,float percent,Style style=Style::Empress){
    if(!enabled)return;
    if(!std::isfinite(percent) || percent<=0){ClearOwned(style);return;}
    if(ownerStyle!=style){Clear();ownerStyle=style;}
    selectedBonusPercent=percent;
    selectedPalette=style==Style::FellRider?redPalette:1.0f;
    const auto strength=Strength(percent);const auto now=clock();
    const bool changed=state.controller && selectedStrength.load()!=strength && now>=nextStrengthChange;
    if(changed)Clear();
    if(!state.controller)selectedStrength=strength;
    Sync(stats,actor,true);
    if(changed)nextStrengthChange=now+500;
}
inline bool Remove(){
    Clear();enabled=false;
    if(!empress_might_fx::Remove())return false;
    if(!empress_sword_trail::Remove())return false;
    for(auto* h:{&parametersHook,&initialParametersHook}){if(*h){if(!(*h)->unHook())return false;h->reset();}}
    if(hook){if(!hook->unHook())return false;hook.reset();}
    if(!gateway.Remove())return false;
    create=nullptr;init=nullptr;destroy=nullptr;originalSequence=nullptr;originalParameters=nullptr;originalInitialParameters=nullptr;image=0;report=nullptr;return true;
}
inline bool Install(Address base,bool requested,bool log=false){
    if(enabled)return base==image;
    if(hook || parametersHook || initialParametersHook)return false;if(!requested)return true;
    diagnostics=log;
    constexpr std::array<unsigned char,12> c{0x40,0x53,0x48,0x83,0xEC,0x20,0x48,0x8B,0xD9,0xB9,0x50,0};
    constexpr std::array<unsigned char,12> i{0x48,0x89,0x5C,0x24,0x08,0x48,0x89,0x6C,0x24,0x10,0x48,0x89};
    constexpr std::array<unsigned char,12> d{0x48,0x85,0xD2,0x74,0x22,0x53,0x48,0x83,0xEC,0x20,0x48,0x8B};
    constexpr std::array<unsigned char,12> g{0x48,0x83,0xEC,0x28,0x4C,0x8B,0xD1,0xE8,0x40,0,0,0};
    constexpr std::array<unsigned char,16> p{0x48,0x8B,0xC4,0x48,0x89,0x58,0x18,0x48,0x89,0x50,0x10,0x48,0x89,0x48,0x08,0x55};
    if(!base || Read<std::array<unsigned char,12>>(base+0x733F48).value!=c || Read<std::array<unsigned char,12>>(base+0x158B70).value!=i ||
        Read<std::array<unsigned char,12>>(base+0x158988).value!=d || Read<std::array<unsigned char,12>>(base+0x452DF8).value!=g ||
        Read<std::array<unsigned char,16>>(base+0x249988).value!=p || Read<std::array<unsigned char,16>>(base+0x2E94EC).value!=p ||
        !gateway.Create(reinterpret_cast<Address>(&Sequence)))return false;
    hook=std::make_unique<PLH::x64Detour>(base+0x452DF8,gateway.entry,&trampoline);
    if(!hook->hook()){hook.reset();gateway.Remove();return false;}
    originalSequence=PLH::FnCast(trampoline,static_cast<Getter>(nullptr));
    parametersHook=std::make_unique<PLH::x64Detour>(base+0x249988,reinterpret_cast<Address>(&Parameters),&parametersTrampoline);
    if(!parametersHook->hook()){parametersHook.reset();Remove();return false;}
    originalParameters=PLH::FnCast(parametersTrampoline,static_cast<ParametersFn>(nullptr));
    initialParametersHook=std::make_unique<PLH::x64Detour>(base+0x2E94EC,reinterpret_cast<Address>(&InitialParameters),&initialParametersTrampoline);
    if(!initialParametersHook->hook()){initialParametersHook.reset();Remove();return false;}
    originalInitialParameters=PLH::FnCast(initialParametersTrampoline,static_cast<ParametersFn>(nullptr));
    image=base;create=reinterpret_cast<CreateFn>(base+0x733F48);init=reinterpret_cast<InitFn>(base+0x158B70);
    strengthHash=reinterpret_cast<unsigned(__fastcall*)(const char*,Address,unsigned)>(base+0x423E70)("k_fWeaponEmissiveScale",0,0);
    destroy=reinterpret_cast<DestroyFn>(base+0x158988);
    if(!empress_sword_trail::Install(base,&OwnTrailFrame,log,&TrailAppearance))
        sow::console::Write("[EmpressSword] trail overlay installation unavailable; red blade retained\n");
    if(!empress_might_fx::Install(base,&RedirectMight,log))
        sow::console::Write("[EmpressSword] native Might visual bridge unavailable; private sword indicator retained\n");
    else empress_might_fx::completed=&CompleteMight;
    enabled=true;return true;
}
} // namespace sow::empress_sword_fx
