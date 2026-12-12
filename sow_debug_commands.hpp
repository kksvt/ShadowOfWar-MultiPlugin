#pragma once
#include "sow_cheat_death_recovery.hpp"
#include "sow_spawn_tint.hpp"
#include "sow_spawn_tint_models.hpp"
#include "sow_nemesis_generation.hpp"
#include "sow_console_inspect.hpp"
#include "sow_forced_return_rewards.hpp"
#include "sow_fell_rider_rewards.hpp"
#include "sow_empress_chain_carry.hpp"
#include "sow_settings.hpp"
#include "sow_give_gear.hpp"
#include <random>
#include <thread>
#include <string>
#include <sstream>
#include <deque>
#include <string_view>

namespace sow::debug_commands {
namespace cd=cheat_death;namespace recovery=cheat_death_recovery;namespace returns=forced_return_rewards;
inline bool installed=false;inline Address image=0;
inline std::atomic<bool> stopping{false};inline std::thread reader;
inline HANDLE input=INVALID_HANDLE_VALUE;inline DWORD savedMode=0;inline bool changedMode=false;
inline std::mutex commandMutex,policyMutex,outputMutex,pendingMutex;
inline std::deque<std::string> commands;
inline void(*output)(const char*)=nullptr;
inline void Print(const char* fmt,...){char text[1024]{};va_list args;va_start(args,fmt);vsnprintf(text,sizeof(text),fmt,args);va_end(args);
    std::lock_guard<std::mutex> lock(outputMutex);if(output)output(text);else sow::console::Print("[SoWDebug] %s\n",text);}
inline char LowerAscii(char ch){return ch>='A' && ch<='Z'?char(ch+('a'-'A')):ch;}
inline bool EqualAscii(std::string_view a,std::string_view b){
    if(a.size()!=b.size())return false;for(std::size_t i=0;i<a.size();++i)if(LowerAscii(a[i])!=LowerAscii(b[i]))return false;return true;}
inline std::string FoldAscii(std::string_view value){std::string result(value);for(auto& ch:result)ch=LowerAscii(ch);return result;}
inline bool ContainsAscii(std::string_view value,std::string_view needle){return FoldAscii(value).find(FoldAscii(needle))!=std::string::npos;}
using Pair=Address(__fastcall*)(Address,Address);
using One=Address(__fastcall*)(Address);
using GenerateFn=void(__fastcall*)(Address,Address);
using CreateFn=Address(__fastcall*)(Address,Address,Address,Address);
using PlaceFn=bool(__fastcall*)(Address,Address,Address,unsigned char);
using VacateFn=void(__fastcall*)(Address,Address);
using CompatibleFn=bool(__fastcall*)(Address,Address,Address);
using PlayerFn=Address(__fastcall*)();
inline GenerateFn originalGenerate=nullptr;inline One originalPick=nullptr,characterType=nullptr,rank=nullptr;
inline PlayerFn player=nullptr;
inline Pair pickSingle=nullptr;inline CreateFn create=nullptr;inline PlaceFn place=nullptr;
inline One deathEvent=nullptr;inline VacateFn vacate=nullptr;
inline CompatibleFn classCheck=nullptr,personalityCheck=nullptr;inline bool(__fastcall* severAllowed)(Address)=nullptr;
inline std::array<std::unique_ptr<PLH::x64Detour>,6> hooks;
inline std::array<QueryGateway,6> gateways;inline std::array<std::uint64_t,6> trampolines{};
using PersonalityPickFn=Address(__fastcall*)(Address,Address,Address,Address);
inline PersonalityPickFn originalPersonalityPick=nullptr;
struct Policy {Address scar=0,role=0;};inline Policy forced{};
inline std::atomic<float> forgeChancePercent{settings::army::nemesisForgeChancePercent}; // Total Forge-pool offer probability.
inline One originalTribePick=nullptr;
inline CreateFn originalCreate=nullptr;
using WeightFn=float(__fastcall*)(Address);
inline WeightFn originalRoleWeight=nullptr;
struct Pending {recovery::Identity id{};Address member=0,role=0;bool death=false,seenDead=false;spawn_tint::Kind tint=spawn_tint::Kind::Native;};
inline std::array<Pending,32> pending{};inline ULONGLONG nextPoll=0;
inline thread_local Address generating=0,requestedRole=0,creatingRole=0,creatingPersonality=0;
inline thread_local bool personalityPicked=false;
inline thread_local Address creatingTribe=0;
inline thread_local bool tribePicked=false,naturalCreation=false,offeringForge=false;
inline Policy GetPolicy(){std::lock_guard<std::mutex> lock(policyMutex);return forced;}
inline Address Roles(){return At<Address>(image,0x2701D70).value;}
inline Address Personalities(){return At<Address>(image,0x2701A88).value;}
inline Address Tribes(){return At<Address>(image,0x2701D80).value;}
inline Address Scars(){return At<Address>(cd::world(),0x138).value;}
using OwnerFn=Address(*)();inline OwnerFn roleOwner=&Roles,scarOwner=&Scars,personalityOwner=&Personalities;
using HashFn=std::uint32_t(__fastcall*)(const char*,Address,unsigned);inline HashFn hashName=nullptr;
inline Address Builder(const char* name){return ring_might::Lookup(0x2701BE8,name);}
inline Address(*builderLookup)(const char*)=&Builder;
inline Address Model(const char* name){return ring_might::Lookup(0x27018B8,name);}
inline Address(*modelLookup)(const char*)=&Model;
inline Address LookupOwner(Address owner,const char* name){
    const auto count=At<unsigned>(owner,0x28);const auto entries=At<Address>(owner,0x38);
    if(!owner || !count.readable || count.value>10000 || !entries.readable || !entries.value)return 0;
    Address match=0;bool ambiguous=false;
    for(unsigned i=0;i<count.value;++i){const auto record=entries.value+Address(i)*0x28;const auto value=ReadRecord(record);
        if(At<Address>(record,0x18).value!=owner || !value.nameComplete)continue;
        if(value.Named(name))return record;
        if(EqualAscii(value.name.data(),name)){ambiguous|=match!=0;match=record;}}
    return ambiguous?0:match;
}
inline Address LookupRole(const char* name){return LookupOwner(roleOwner(),name);}
inline bool AllowedPersonality(Address value){const auto record=ReadRecord(value);
    return value && record.nameComplete && personalityOwner() && At<Address>(value,0x18).value==personalityOwner();}
inline OwnerFn tribeOwner=&Tribes;
struct TribeName{const char* alias;const char* record;};
inline constexpr TribeName tribeNames[]{
    {"Dark","TribeDef_Dark"},{"Feral","TribeDef_Feral"},{"Machine","TribeDef_Machine"},
    {"Marauder","TribeDef_Marauder"},{"Mystic","TribeDef_Sorcerous"},{"Outlaw","TribeDef_Outlaw"},
    {"Slaughter","TribeDef_Slaughter"},{"Terror","TribeDef_Terror"},{"Warmonger","TribeDef_Warmonger"},
    {"Undead","TribeDef_Undead"}};
inline bool AllowedTribe(Address tribe){
    const auto record=ReadRecord(tribe);
    if(!tribe || !record.nameComplete || !tribeOwner() || At<Address>(tribe,0x18).value!=tribeOwner())return false;
    for(const auto& item:tribeNames)if(record.Named(item.record))return true;return false;
}
inline Address LookupTribe(const std::string& name){
    for(const auto& item:tribeNames)if(EqualAscii(name,item.alias)||EqualAscii(name,item.record))return LookupOwner(tribeOwner(),item.record);
    return 0;
}
inline Address __fastcall PickTribe(Address builder,Address=0,Address caller=0){
    if(installed && creatingRole && creatingTribe && !tribePicked && caller==image+0x1BBFA43 && AllowedTribe(creatingTribe)){
        tribePicked=true;return creatingTribe; // Before role, equipment and armor initialization.
    }
    return originalTribePick(builder);
}
inline Address __fastcall CreateCaptain(Address world,Address builder,Address faction,Address extra){
    struct Restore{bool old=naturalCreation;~Restore(){naturalCreation=old;}}restore;
    naturalCreation=installed && settings::army::enableNemesisForgeTitles && !creatingRole && !extra &&
        world==cd::world() && cd::MainCampaign() && (!faction || faction==At<Address>(world,0x1B8).value) && ReadRecord(builder).Named("Captain");
    return originalCreate(world,builder,faction,extra);
}
inline bool ForgeRole(const Record& role){return role.nameComplete && std::strncmp(role.name.data(),"NemesisForge_Role_",18)==0;}
inline float __fastcall RoleWeight(Address role){
    const auto native=originalRoleWeight(role);
    // Two shipped Forge roles have base zero. Give just those a small positive
    // entry weight while offering this pool; every compatibility predicate stays native.
    return installed && offeringForge && native==0 && ForgeRole(ReadRecord(role))?0.1f:native;
}
inline Address __fastcall PickPersonality(Address faction,Address ai,Address included,Address excluded){
    const auto native=originalPersonalityPick(faction,ai,included,excluded);
    // Only the first personality selection inside an explicit Captain creation.
    // Native initialization subsequently builds its personality markers/items.
    if(!installed || !creatingRole || !creatingPersonality || personalityPicked ||
        faction!=At<Address>(cd::world(),0x1B8).value || !AllowedPersonality(creatingPersonality))return native;
    personalityPicked=true;
    Print("builder personality selected=%s",ReadRecord(creatingPersonality).name.data());return creatingPersonality;
}
inline bool AllowedRole(Address role){const auto name=ReadRecord(role);
    return name.nameComplete && (std::strncmp(name.name.data(),"Role_",5)==0 || std::strncmp(name.name.data(),"NemesisForge_Role_",18)==0) &&
        At<Address>(role,0x18).value==roleOwner();}
inline bool Body(Address member,bool& olog){
    const auto cls=ReadRecord(At<Address>(member,0x278).value);
    if(!cls.nameComplete)return false;olog=std::strncmp(cls.name.data(),"Olog_",5)==0 || cls.Named("OlogHai_Infantry");
    return olog || std::strncmp(cls.name.data(),"Orc_",4)==0;
}
inline bool RoleCompatible(Address member,Address role){
    if(!AllowedRole(role) || !classCheck || !personalityCheck || !characterType)return false;
    const auto cls=At<Address>(member,0x278),personality=At<Address>(member,0x270);
    if(!cls.readable || !cls.value || !personality.readable || !personality.value)return false;
    const auto type=characterType(cls.value);if(!type)return false;
    alignas(16) std::array<unsigned char,0x190> context{};const auto ptr=reinterpret_cast<Address>(context.data());
    std::memcpy(context.data()+0x148,&type,8);std::memcpy(context.data()+0x140,&personality.value,8);
    float weight=1;return classCheck(ptr,role,reinterpret_cast<Address>(&weight)) && personalityCheck(ptr,role,reinterpret_cast<Address>(&weight));
}
inline bool ModelAllowed(Address role,const char* name){
    const auto model=modelLookup(name);if(!model)return false;const auto type=characterType(model);if(!type)return false;
    alignas(16) std::array<unsigned char,0x190> context{};std::memcpy(context.data()+0x148,&type,8);
    float weight=1;return classCheck(reinterpret_cast<Address>(context.data()),role,reinterpret_cast<Address>(&weight));
}
inline bool DefaultOlog(Address role){
    for(const auto* model:{"Orc_Infantry","Orc_Spearman","Orc_Archer","Orc_Defender","Orc_Berserker"})if(ModelAllowed(role,model))return false;
    return ModelAllowed(role,"Olog_Infantry");
}
inline bool ScarCompatible(Address member,Address scar){
    bool olog=false;if(!Body(member,olog) || At<Address>(scar,0x18).value!=scarOwner())return false;
    const auto r=ReadRecord(scar);
    // Conservative first version: known physical Orc scars; Olog stitched-head
    // path remains distinct. Other database scars are listable, not forced blindly.
    if(olog)return r.Named("HeadRemoved_Olog") || r.Named("Slashface_CutsFace");
    return cd::FirstScarWeight(r)>0;
}
inline bool OrdinaryMember(Address member){
    bool olog=false;return cd::MainMember(member) && Body(member,olog) && !At<Address>(member,0x190).value &&
        rank && ReadRecord(rank(At<Address>(member,0x268).value)).Named("Captain") &&
        At<Address>(member,0x178).value==At<Address>(cd::world(),0x1B8).value;
}
inline bool EligibleForced(Address member,const Policy& p){
    bool olog=false;const auto* spec=returns::Find(ReadRecord(p.role));
    const auto role=ReadRecord(p.role),scar=ReadRecord(p.scar);
    // Native Olog scar lists contain Burns and CutsHead; the Slashface reward
    // adds its dedicated Olog cuts. Limit these additions to reviewed families.
    const bool specialOlogScar=spec && Body(member,olog) && olog &&
        ((role.Named("Role_Beast") && scar.Named("Burns")) ||
         ((role.Named("Role_SlashFace") || role.Named("Role_Immortal") || role.Named("Role_Survivor")) && scar.Named("CutsHead")));
    const bool scarOK=ScarCompatible(member,p.scar) || specialOlogScar;
    return p.scar && OrdinaryMember(member) && scarOK && (!spec || (Body(member,olog) && (spec->eitherBody || olog==spec->olog))) && (!p.role || RoleCompatible(member,p.role));
}
// One concise death-time status. A queued reward is not a guaranteed ambush.
inline void DeathStatus(Address member,const Policy& p,const char* status,const char* reason){
    char line[1536]{};std::snprintf(line,sizeof(line),
        "[ForcedReturn] death-status member=%p currentRole=%s requestedRole=%s status=%s reason=%s personality=%s class=%s\n",
        reinterpret_cast<void*>(member),ReadRecord(At<Address>(member,0x318).value).name.data(),ReadRecord(p.role).name.data(),status,reason,
        ReadRecord(At<Address>(member,0x270).value).name.data(),ReadRecord(At<Address>(member,0x278).value).name.data());returns::LogLine(line);
}
inline const char* StormbringerBlocker(Address member){
    const auto begin=At<Address>(member,0x1B0),end=At<Address>(member,0x1B8);
    if(!begin.readable || !end.readable || end.value<begin.value || (!begin.value && end.value) ||
        (end.value-begin.value)%8 || end.value-begin.value>512*8)return "marker snapshot unavailable; exact native prerequisite unknown";
    bool voice=false,deranged=false,butterfly=false;
    for(Address at=begin.value;at<end.value;at+=8){const auto value=Read<Address>(at);const auto marker=ReadRecord(value.value);
        if(!value.readable || !value.value || !marker.nameComplete)return "marker snapshot incomplete; exact native prerequisite unknown";
        voice|=marker.Named("PersonalityMarker_Professional1") || marker.Named("PersonalityMarker_Twisted2");
        deranged|=marker.Named("Marker_Deranged");butterfly|=marker.Named("Marker_SpecialButterfly");}
    if(At<Address>(member,0x1B0).value!=begin.value || At<Address>(member,0x1B8).value!=end.value)return "marker snapshot changed; exact native prerequisite unknown";
    if(!voice)return "observed blocker: requires Professional1 or Twisted2 personality marker";
    if(deranged)return "observed blocker: Marker_Deranged is excluded";
    if(butterfly)return "observed blocker: Marker_SpecialButterfly is excluded";
    return "voice/mental markers pass; another native prerequisite failed";
}
inline char ForceRoll(Address member,Address death,char native){
    const auto p=GetPolicy();if(!p.scar)return native;
    if(!EligibleForced(member,p)){
        if(cd::MainMember(member))DeathStatus(member,p,"not-eligible-for-forcing","body/class/personality or ordinary-captain scope rejected; native decision retained");return native;}
    const auto begin=At<Address>(member,0x228),end=At<Address>(member,0x230);
    if(!begin.readable || !end.readable || end.value<begin.value || (end.value-begin.value)%8 ||
        end.value-begin.value>512 || (!begin.value && end.value)){
        DeathStatus(member,p,"not-eligible-for-forcing","sever-effect list unreadable; native decision retained");return native;}
    for(Address at=begin.value;at<end.value;at+=8){const auto item=Read<Address>(at);
        if(!item.readable || (item.value && (!severAllowed || !severAllowed(item.value)))){
            DeathStatus(member,p,"not-eligible-for-forcing","sever effect blocks forcing or is unreadable; native decision retained");return native;}}
    if(!deathEvent || !deathEvent(death)){
        DeathStatus(member,p,"not-eligible-for-forcing","death has no supported native return event; native decision retained");return native;}
    // Explicit chance control also governs forced-scar/title tests.
    if(cd::consoleChancePercent.load()!=-2.0f && !native){
        DeathStatus(member,p,"not-marked","native decision rejected under explicit chance control; full transformation eligibility not evaluated");return native;}
    // Full reward checks happen after native marking stores the requested scar.
    // Avoid a premature 'eligible' claim here; Marked prints the final status.
    return cd::consoleChancePercent.load()!=-2.0f?native:1;
}
inline Address ForceScar(Address member,Address,Address native){const auto p=GetPolicy();return EligibleForced(member,p)?p.scar:native;}
inline bool Store(Address member,Address role,bool death,spawn_tint::Kind tint=spawn_tint::Kind::Native){
    std::lock_guard<std::mutex> lock(pendingMutex);
    const auto id=recovery::Token(member);if(!id.seed || !role)return false;
    for(auto& item:pending)if(!item.member || recovery::Same(item.id,id)){item={id,member,role,death,false,tint};return true;}return false;
}
inline void Marked(Address member){const auto p=GetPolicy();if(!p.scar || !EligibleForced(member,p))return;
    const auto scar=At<Address>(member,0x348),flags=At<std::uint64_t>(member,0x508);
    const bool accepted=scar.readable && flags.readable && scar.value==p.scar && (flags.value&16);
    if(!accepted){DeathStatus(member,p,"mark-not-accepted","native marking did not confirm the requested scar and pending-return flag");return;}
    if(!p.role){DeathStatus(member,p,"scar-marked","requested scar stored; no transformation title requested; native ambush gates retained");return;}
    returns::PreparationReport report;
    const auto result=returns::Prepare(member,p.role,p.scar,&report);
    if(result==returns::Result::Queued){DeathStatus(member,p,"eligible-and-queued","native transformation reward confirmed; native ambush timing/gates retained");return;}
    if(result==returns::Result::Unmapped){
        const bool tracked=Store(member,p.role,true);
        DeathStatus(member,p,tracked?"title-only-tracked":"title-tracking-full","no mapped full transformation reward; full transformation eligibility unverified");return;}
    DeathStatus(member,p,"transformation-rejected",report.detail.data());
    if(ReadRecord(p.role).Named("Role_StormBringer") && std::strncmp(report.detail.data(),"full reward prerequisites failed",32)==0)
        DeathStatus(member,p,"prerequisite-detail",StormbringerBlocker(member));
}
struct SingleRoleList {
    std::array<unsigned char,0x28> record{};std::array<unsigned char,16> attribute{};Address value=0;
    explicit SingleRoleList(Address role):value(role){
        // Roles is a single native record-array attribute. Borrow no writable DB storage.
        record[0]=1;record[1]=1;
        const auto hash=hashName("Roles",0,0);
        std::memcpy(attribute.data(),&hash,4);attribute[0xA]=10;attribute[0xC]=1;
        const auto attrs=reinterpret_cast<Address>(attribute.data()),data=reinterpret_cast<Address>(&value);
        std::memcpy(record.data()+8,&attrs,8);std::memcpy(record.data()+0x10,&data,8);
    }
    Address AddressOf()const{return reinterpret_cast<Address>(record.data());}
};
struct ForgeRoleList {
    std::array<unsigned char,0x28> record{};std::array<unsigned char,16> attribute{};
    std::vector<Address> values;
    explicit ForgeRoleList(Address owner){
        const auto count=At<unsigned>(owner,0x28);const auto entries=At<Address>(owner,0x38);
        if(!owner || !count.readable || count.value>10000 || !entries.readable || !entries.value)return;
        for(unsigned i=0;i<count.value;++i){const auto role=entries.value+Address(i)*0x28;
            if(At<Address>(role,0x18).value==owner && ForgeRole(ReadRecord(role)))values.push_back(role);}
        if(values.empty() || values.size()>1024){values.clear();return;}
        record[0]=1;record[1]=1;const auto hash=hashName("Roles",0,0);
        std::memcpy(attribute.data(),&hash,4);attribute[0xA]=10;
        const auto size=static_cast<std::uint16_t>(values.size());std::memcpy(attribute.data()+0xC,&size,2);
        const auto attrs=reinterpret_cast<Address>(attribute.data()),data=reinterpret_cast<Address>(values.data());
        std::memcpy(record.data()+8,&attrs,8);std::memcpy(record.data()+0x10,&data,8);
    }
    ForgeRoleList(const ForgeRoleList&)=delete;ForgeRoleList& operator=(const ForgeRoleList&)=delete;
    Address AddressOf()const{return reinterpret_cast<Address>(record.data());}
};
inline std::atomic<std::uint64_t> offerSequence{0};
inline bool OfferForge(){
    const auto chance=forgeChancePercent.load();if(!std::isfinite(chance)||chance<=0)return false;if(chance>=100)return true;
    auto seed=(offerSequence.fetch_add(1)+1)*0x9E3779B97F4A7C15ull+GetTickCount64();
    seed=(seed^(seed>>30))*0xBF58476D1CE4E5B9ull;seed=(seed^(seed>>27))*0x94D049BB133111EBull;seed^=seed>>31;
    return double(seed%1000000)<double(chance)*10000;
}
inline Address TryForge(Address context){
    const auto faction=At<Address>(context,0x130),type=At<Address>(context,0x148),preferred=At<Address>(context,0x150);
    if(!faction.readable || faction.value!=At<Address>(cd::world(),0x1B8).value || !type.readable || !preferred.readable ||
        !ReadRecord(type.value).nameComplete || std::strncmp(ReadRecord(type.value).name.data(),"Orc_",4)!=0 ||
        At<Address>(context,0x158).value || !OfferForge())return 0;
    ForgeRoleList list(roleOwner());if(list.values.empty())return 0;
    struct Restore{bool old=offeringForge;~Restore(){offeringForge=old;}}restore;offeringForge=true;
    const auto result=pickSingle(context,list.AddressOf());
    // The single-list helper retries after dropping a preferred tribe. A Forge
    // offer must not weaken the original builder's tribe constraint.
    const bool tribeRetained=At<Address>(context,0x150).value==preferred.value;
    std::memcpy(reinterpret_cast<void*>(context+0x150),&preferred.value,8);
    if(!tribeRetained || std::find(list.values.begin(),list.values.end(),result)==list.values.end())return 0;
    Print("Forge pool selected=%s candidates=%zu; native compatibility/weights retained",ReadRecord(result).name.data(),list.values.size());
    return result;
}
inline Address RetryDuplicateTitle(Address context,Address desired,Address list){
    const auto raw=Read<std::array<unsigned char,0x190>>(context);
    if(!raw.readable)return 0;
    Address begin=0,end=0;std::memcpy(&begin,raw.value.data()+0x10,8);std::memcpy(&end,raw.value.data()+0x18,8);
    if(!begin || end<begin || (end-begin)%8 || (end-begin)/8>4096)return 0;
    std::vector<Address> exclusions;bool removed=false;
    for(Address at=begin;at<end;at+=8){const auto role=Read<Address>(at);if(!role.readable)return 0;
        if(role.value==desired)removed=true;else exclusions.push_back(role.value);}
    if(!removed)return 0;
    // This private, borrowed context is never destroyed by native code. Only
    // the exact requested title is removed; all compatibility/weight gates and
    // group exclusions remain native. No faction/global role list is changed.
    alignas(16) auto local=raw.value;
    const auto b=reinterpret_cast<Address>(exclusions.data()),e=b+exclusions.size()*8;
    std::memcpy(local.data()+0x10,&b,8);std::memcpy(local.data()+0x18,&e,8);
    const auto result=pickSingle(reinterpret_cast<Address>(local.data()),list);
    if(result==desired)Print("requested title selected after scoped duplicate-title exclusion retry: %s",ReadRecord(desired).name.data());
    return result==desired?result:0;
}
inline Address __fastcall Pick(Address context,Address=0,Address caller=0){
    // Initial builder creation calls the picker directly (BBFB2E), before the
    // later F859A0 generation path can establish generating/requestedRole.
    const bool builder=creatingRole && caller==image+0x1BBFB33;
    const auto desired=builder?creatingRole:(generating?requestedRole:0);
    if(installed && desired){SingleRoleList list(desired);
        const auto result=pickSingle(context,list.AddressOf());
        if(result==desired){if(builder)Print("builder role selected=%s",ReadRecord(desired).name.data());return result;}
        if(const auto retry=RetryDuplicateTitle(context,desired,list.AddressOf()))return retry;
        Print("requested role rejected by native generation predicates: %s; native fallback retained",ReadRecord(desired).name.data());}
    if(installed && !desired && settings::army::enableNemesisForgeTitles &&
        ((naturalCreation && caller==image+0x1BBFB33) || generating)){
        if(const auto forge=TryForge(context))return forge;
    }
    return originalPick(context);
}
inline void __fastcall Generate(Address member,Address runtime){
    struct Restore {Address member=generating,role=requestedRole;~Restore(){generating=member;requestedRole=role;}} restore;
    generating=0;requestedRole=0;
    bool olog=false;
    if(installed && cd::MainMember(member) && !At<Address>(member,0x318).value && !At<Address>(member,0x190).value && Body(member,olog)){
        generating=member;requestedRole=creatingRole;
        {std::lock_guard<std::mutex> lock(pendingMutex);for(const auto& p:pending)if(!p.death && p.member==member && recovery::Same(p.id,recovery::Token(member)))requestedRole=p.role;}
        if(!requestedRole && (olog || (At<std::uint64_t>(member,0x508).value&(1ull<<27))))generating=0;
    }
    originalGenerate(member,runtime);
    if(generating && requestedRole)Print("generated member=%p requested=%s actual=%s",reinterpret_cast<void*>(member),ReadRecord(requestedRole).name.data(),ReadRecord(At<Address>(member,0x318).value).name.data());
}
inline Address Runtime(){const auto fs=cd::world();const auto key=At<Address>(fs,0x1B8).value;
    const auto begin=At<Address>(fs,0x98).value;const auto count=At<unsigned>(fs,0xA0);
    if(!begin || !count.readable || count.value>256)return 0;
    for(unsigned i=0;i<count.value;++i)if(Read<Address>(begin+Address(i)*0x290).value==key)return begin+Address(i)*0x290+8;return 0;
}
inline bool Ready(){const auto runtime=Runtime();if(!cd::MainCampaign() || !runtime || At<Address>(runtime,0x1F8).value ||
    !At<std::uint8_t>(runtime,0x219).value || At<std::uint8_t>(cd::world(),0x208).value)return false;
    const auto actor=player?player():0;const auto stats=At<Address>(actor,0x26A8).value;
    const auto health=At<float>(stats,0x42C);
    return actor && stats && At<Address>(stats,0x28).value==actor && At<Address>(stats,0x40).value==actor &&
        health.readable && std::isfinite(health.value) && health.value>0;
}
// Placement requires a genuinely empty, unlocked slot. Detach dead occupants
// through the native bookkeeping routine; never overwrite an occupied index.
struct Seat {Address row=0,member=0;unsigned seat=0,index=~0u;recovery::Identity id{};};
struct SeatScan {bool complete=true;Seat empty{};std::vector<Seat> occupied;unsigned locked=0;};
inline SeatScan ScanSeats(Address runtime){
    SeatScan out;const auto rows=nemesis_generation::Vector(runtime,0xF8,0x100,0x28,64);
    if(!rows.valid || !rows.count){out.complete=false;return out;}
    for(unsigned i=0;i<rows.count;++i){const auto entry=rows.begin+Address(i)*0x28;
        const auto row=Read<Address>(entry);if(!row.readable || !row.value){out.complete=false;continue;}
        const auto name=ReadRecord(rank?rank(row.value):0);if(!name.nameComplete){out.complete=false;continue;}
        if(!name.Named("Captain"))continue;
        const auto seats=nemesis_generation::Vector(entry,8,0x10,4,255);
        const auto capacity=At<unsigned>(entry,0x20),locks=At<unsigned>(entry,0x24);
        if(!seats.valid || !capacity.readable || !locks.readable || capacity.value>32){out.complete=false;continue;}
        for(unsigned n=0;n<seats.count && n<capacity.value;++n){
            if(locks.value&(1u<<n)){++out.locked;continue;}
            const auto index=Read<int>(seats.begin+Address(n)*4);if(!index.readable){out.complete=false;continue;}
            Seat slot;slot.row=row.value;slot.seat=n;
            if(index.value==-1){if(!out.empty.row)out.empty=slot;continue;}
            if(index.value<0){out.complete=false;continue;}
            slot.index=static_cast<unsigned>(index.value);out.occupied.push_back(slot);
        }
    }
    return out;
}
inline Seat AssignedCaptainSeat(Address runtime,Address member){
    const auto id=recovery::Token(member);const auto index=static_cast<unsigned>(id.value>>32);
    const auto row=At<Address>(member,0x268);const auto number=At<std::uint8_t>(member,0x51B);
    const auto flags=At<std::uint64_t>(member,0x508);
    if(!id.seed || id.faction!=At<Address>(runtime,0xD8).value || !row.readable || !row.value || !number.readable ||
        !flags.readable || (flags.value&4) || console_inspect::Resolve(id.faction,index)!=member)return {};
    const auto scan=ScanSeats(runtime);if(!scan.complete)return {};
    for(auto seat:scan.occupied)if(seat.index==index && seat.row==row.value && seat.seat==number.value){seat.member=member;seat.id=id;return seat;}
    return {};
}
inline const char* ReclaimBlock(Address runtime,Seat& seat,const console_inspect::Queues& queues){
    const auto key=At<Address>(runtime,0xD8);if(!key.readable || !key.value)return "unreadable";
    const auto member=console_inspect::Resolve(key.value,seat.index);if(!member)return "identity";
    const auto id=recovery::Token(member);
    seat.member=member;seat.id=id;
    const auto row=At<Address>(member,0x268);const auto number=At<std::uint8_t>(member,0x51B);
    const auto flags=At<std::uint64_t>(member,0x508);
    if(!id.seed || !row.readable || row.value!=seat.row || !number.readable || number.value!=seat.seat || !flags.readable)return "identity";
    // Bit 21 is IsMockDead, not an independent reservation. Ordinary graves
    // can carry it together with IsDead. Never reclaim on IsMockDead alone.
    if(!(flags.value&4))return flags.value&(1ull<<21)?"mock-dead-only":"living";
    if(flags.value&16)return "pending-return";
    if((flags.value&(1ull<<27)) && (flags.value&(1ull<<28)))return "special-follower-state";
    const auto actor=At<Address>(member,0x48),preset=At<Address>(member,0x190),job=At<Address>(member,0x4F0);
    if(!actor.readable || !preset.readable || !job.readable)return "unreadable";
    if(actor.value)return "spawned-actor";if(preset.value)return "preset";if(job.value)return "assigned-job";
    if(!queues.available || !queues.complete || queues.active)return "ambush-state";
    for(const auto& request:queues.requests)if(!request.valid || (request.faction==key.value && request.index==seat.index))return "queued-event";
    {std::lock_guard<std::mutex> lock(recovery::mutex);
        for(const auto& item:recovery::pending)if(item.member && recovery::Same(item.id,id))return "recovery";}
    {std::lock_guard<std::mutex> lock(pendingMutex);
        for(const auto& item:pending)if(item.member && recovery::Same(item.id,id))return "debug-tracking";}
    if(returns::Reserved(id))return "return-reward";
    const auto groups=nemesis_generation::Vector(runtime,0x90,0x98,8,256);
    if(!groups.valid)return "unreadable-missions";
    for(unsigned i=0;i<groups.count;++i){const auto group=Read<Address>(groups.begin+Address(i)*8);
        if(!group.readable || !group.value)return "unreadable-missions";
        const auto refs=nemesis_generation::Vector(group.value,0x18,0x20,0x40,64);if(!refs.valid)return "unreadable-missions";
        for(unsigned n=0;n<refs.count;++n){const auto ref=refs.begin+Address(n)*0x40;
            const auto faction=At<Address>(ref,0x28);const auto index=At<unsigned>(ref,0x30);
            if(!faction.readable || !index.readable)return "unreadable-missions";
            if(faction.value==key.value && index.value==seat.index)return "mission";}
    }
    return nullptr;
}
inline void ApplySpawnTint(Address member,spawn_tint::Kind tint,const char* stage){
    if(tint==spawn_tint::Kind::Native)return;
    const auto r=spawn_tint::Apply(member,tint);
    Print("spawn tint=%s stage=%s called=%u nativeReturn=%u stored=%u channels=%u composed=%u appearance=%u refreshed=%u; native state, visible appearance not confirmed",
        spawn_tint::Name(tint),stage,unsigned(r.called),unsigned(r.accepted),unsigned(r.stored),unsigned(r.channels),unsigned(r.composed),unsigned(r.appearanceConfirmed),unsigned(r.refreshed));
}
inline void Spawn(Address role,bool olog,Address personality=0,Address tribe=0,spawn_tint::Kind tint=spawn_tint::Kind::Native){
    if(!spawn_tint::Available(tint)){Print("requested tint service/records unavailable; no captain created");return;}
    if(tribe && (!AllowedTribe(tribe) || !originalTribePick)){Print("tribe service/record unavailable; no captain created");return;}
    if(personality){
        if(!AllowedPersonality(personality) || !originalPersonalityPick || !personalityCheck){Print("personality service/record unavailable; no captain created");return;}
        alignas(16) std::array<unsigned char,0x190> context{};float weight=1;
        std::memcpy(context.data()+0x140,&personality,8);
        if(!personalityCheck(reinterpret_cast<Address>(context.data()),role,reinterpret_cast<Address>(&weight))){Print("requested title excludes that personality; no captain created");return;}
    }
    if(!Ready()){Print("spawn refused: loaded main-campaign free roam required");return;}
    unsigned free=0;{std::lock_guard<std::mutex> lock(pendingMutex);for(const auto& p:pending){if(!p.member)++free;
        else if(!p.death){Print("a previous spawn is still being initialized; no additional captain created");return;}}}
    if(!free){Print("pending tracking full; no captain created");return;}
    const auto builder=builderLookup(olog?"Captain_Olog":"Captain");
    if(!builder || !create || !place){Print("native Captain builder/placement unavailable");return;}
    const auto runtime=Runtime();auto scan=ScanSeats(runtime);auto chosen=scan.empty;
    if(!chosen.row){
        if(!scan.complete || !vacate){Print("no empty unlocked Captain seat; incomplete hierarchy or native removal unavailable; no captain replaced");return;}
        const auto queues=console_inspect::Snapshot();Seat corpse{};unsigned living=0,protectedCount=0;const char* last="none";
        for(auto seat:scan.occupied){const auto reason=ReclaimBlock(runtime,seat,queues);
            if(!reason){corpse=seat;break;}last=reason;if(std::strcmp(reason,"living")==0)++living;else {
                ++protectedCount;const auto flags=At<std::uint64_t>(seat.member,0x508);
                Print("seat protected member=%p index=%u seat=%u role=%s flags=0x%llX flagsReadable=%u reason=%s",
                    reinterpret_cast<void*>(seat.member),seat.index,seat.seat,ReadRecord(At<Address>(seat.member,0x318).value).name.data(),
                    static_cast<unsigned long long>(flags.value),unsigned(flags.readable),reason);}}
        if(!corpse.member){Print("no reusable Captain seat; living=%u protected=%u locked=%u lastBlock=%s; no captain replaced",living,protectedCount,scan.locked,last);return;}
        // Native removal can notify listeners and reallocate hierarchy arrays.
        // Revalidate before the call, then discard every saved seat pointer.
        if(!Ready() || Runtime()!=runtime){Print("region changed; no seat vacated");return;}
        const auto fresh=ScanSeats(runtime);bool found=false;
        for(auto seat:fresh.occupied)if(seat.row==corpse.row && seat.seat==corpse.seat && seat.index==corpse.index &&
            !ReclaimBlock(runtime,seat,console_inspect::Snapshot()) && seat.member==corpse.member && recovery::Same(seat.id,corpse.id)){found=true;break;}
        if(!fresh.complete || !found){Print("dead-seat reservation changed; no seat vacated");return;}
        vacate(runtime,corpse.member);
        const auto oldRow=At<Address>(corpse.member,0x268);const auto oldSeat=At<std::uint8_t>(corpse.member,0x51B);
        const auto oldFlags=At<std::uint64_t>(corpse.member,0x508);
        if(!recovery::Same(recovery::Token(corpse.member),corpse.id) || !oldRow.readable || oldRow.value || !oldSeat.readable || oldSeat.value!=0xFF ||
            !oldFlags.readable || !(oldFlags.value&4) || (oldFlags.value&16) ||
            !Ready() || Runtime()!=runtime){Print("native dead-seat removal not confirmed; no captain created");return;}
        scan=ScanSeats(runtime);chosen=scan.empty;
        if(!scan.complete || !chosen.row){Print("native removal left no verified empty unlocked seat; no captain created");return;}
        Print("vacated dead Captain seat through native routine member=%p; roster identity and death flags retained",reinterpret_cast<void*>(corpse.member));
    }
    struct Restore {Address previous=creatingRole,personality=creatingPersonality,tribe=creatingTribe;bool picked=personalityPicked,tribeWasPicked=tribePicked;
        ~Restore(){creatingRole=previous;creatingPersonality=personality;personalityPicked=picked;creatingTribe=tribe;tribePicked=tribeWasPicked;}} restore;
    creatingRole=role;creatingPersonality=personality;personalityPicked=false;creatingTribe=tribe;tribePicked=false;
    const auto member=create(cd::world(),builder,At<Address>(runtime,0xD8).value,0);
    if(!member){Print("native builder rejected creation; selected seat remains empty");return;}
    if(personality)Print("spawn personality requested=%s actual=%s pickerReached=%u",ReadRecord(personality).name.data(),ReadRecord(At<Address>(member,0x270).value).name.data(),unsigned(personalityPicked));
    if(tribe)Print("spawn tribe requested=%s actual=%s pickerReached=%u",ReadRecord(tribe).name.data(),ReadRecord(At<Address>(member,0x328).value).name.data(),unsigned(tribePicked));
    Store(member,role,false,tint);
    const auto assigned=AssignedCaptainSeat(runtime,member);bool placed=assigned.member!=0;
    if(placed)chosen=assigned;
    else {const auto fresh=ScanSeats(runtime);chosen=fresh.empty;
        if(fresh.complete && chosen.row)placed=place(runtime,member,chosen.row,static_cast<unsigned char>(chosen.seat));}
    if(placed)ApplySpawnTint(member,tint,"placed");
    Print("spawn requested member=%p role=%s placed=%u seat=%u nativeAssigned=%u; generation confirmation follows",reinterpret_cast<void*>(member),ReadRecord(role).name.data(),unsigned(placed),chosen.seat,unsigned(assigned.member!=0));
}
inline bool NameToken(const std::string& value){if(value.empty() || value.size()>191)return false;
    for(unsigned char c:value)if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.'))return false;return true;}
inline void List(Address owner,const std::string& filter,unsigned page){
    const auto count=At<unsigned>(owner,0x28);const auto entries=At<Address>(owner,0x38);
    if(!owner || !count.readable || count.value>10000 || !entries.readable || !entries.value){Print("database category not loaded");return;}
    unsigned matched=0,printed=0;constexpr unsigned pageSize=25;const auto needle=FoldAscii(filter);
    for(unsigned i=0;i<count.value;++i){const auto name=ReadRecord(entries.value+Address(i)*0x28);
        if(!name.nameComplete || (!needle.empty() && FoldAscii(name.name.data()).find(needle)==std::string::npos))continue;
        if(matched++/pageSize==page){Print("%s",name.name.data());++printed;}}
    Print("%u matching records; page %u (%u displayed). Syntax: listTitles|listScars|listPersonalities [filter|-] [page, starts at 0]",matched,page,printed);
}
using Arguments=std::vector<std::string>; // Includes the canonical command name at index 0.
using CommandHandler=void(*)(const Arguments&);
using CurrentValue=void(*)();
struct Command {
    const char* name;
    const char* arguments;
    const char* description;
    unsigned minimum=0,maximum=0; // Argument counts exclude the command name.
    CommandHandler run=nullptr;
    CurrentValue current=nullptr;
};
inline void Usage(const char* name);
inline bool ParseNumber(const std::string& text,float& value){
    try{std::size_t end=0;value=std::stof(text,&end);return end==text.size() && std::isfinite(value);}catch(...){return false;}
}
inline bool ParsePage(const Arguments& args,std::size_t position,unsigned& page){
    page=0;if(args.size()<=position)return true;
    const auto& text=args[position];if(text.empty())return false;
    for(char ch:text)if(ch<'0' || ch>'9')return false;
    try{std::size_t end=0;const auto value=std::stoul(text,&end);if(end!=text.size() || value>10000)return false;page=static_cast<unsigned>(value);return true;}catch(...){return false;}
}
inline void CurrentChance(){
    const float chance=cd::ChancePercent();const bool overridden=cd::consoleChancePercent.load()!=-2.0f;
    if(chance==-1)Print("current cheatDeathChance=native (-1); source=%s; hooks=%s",overridden?"console override":"startup configuration",cd::installed?"active":"unavailable");
    else Print("current cheatDeathChance=%.2f%%; source=%s; hooks=%s",chance,overridden?"console override":"startup configuration",cd::installed?"active":"unavailable");
}
inline void CurrentForge(){Print("current forgeChance=%.2f%%; all Forge roles, new ordinary enemy Orcs; pool enabled=%u; native predicates retained",forgeChancePercent.load(),unsigned(settings::army::enableNemesisForgeTitles));}
inline void CurrentForced(){
    const auto policy=GetPolicy();const auto scar=ReadRecord(policy.scar),role=ReadRecord(policy.role);
    Print("current forceCheatDeath=%s scar=%s role=%s; already marked returns retain their pending policy",
        policy.scar?"on":"off",scar.nameComplete?scar.name.data():"<none>",role.nameComplete?role.name.data():"<none>");
}
inline void CurrentFellDamage(){
    namespace fr=fell_rider_rewards;const auto wearer=fr::Wearer();const float active=wearer.instance?fr::Bonus(wearer):0;
    Print("current fellRiderDamage=%.2f%% (%s); activeDamage=+%.2f%%; stacking=%s; radius=%.1fm; bonuses=%s",
        fr::damagePercent.load(),fr::config.weighted?"overall species-weight scale":"uniform beast percentage",active,
        fr::stackDamage.load()?"on":"off",fr::config.rangeMetres,fr::installed&&fr::config.enabled?"installed":"unavailable");
}
inline void CurrentFellStacking(){Print("current fellRiderStacking=%s; bonuses=%s",fell_rider_rewards::stackDamage.load()?"on":"off",
    fell_rider_rewards::installed&&fell_rider_rewards::config.enabled?"installed":"unavailable");}
inline void CurrentCap(const char* name,float cap){if(cap<0)Print("current %s=unlimited (-1)",name);else Print("current %s=+%.2f%% maximum added damage",name,cap);}
inline void CurrentFellCap(){CurrentCap("fellRiderDamageCap",fell_rider_rewards::maxDamageBonusPercent.load());}
inline void CurrentEmpressCap(){CurrentCap("empressDamageCap",empress_chain_carry::maxDamageBonusPercent.load());}
inline void CurrentEmpress(){
    const float value=empress_chain_carry::damagePercent.load();
    if(value<0)Print("current empressChainDamage=native (-1); equipped mask's original percentage per credited kill");
    else Print("current empressChainDamage=%.2f%% per credited kill",value);
    empress_chain_carry::Status();
}
inline void RunStatus(const Arguments&){CurrentForced();CurrentForge();CurrentChance();}
inline void RunChance(const Arguments& args){
    float value=-1;if(!EqualAscii(args[1],"native") && !ParseNumber(args[1],value)){Usage(args[0].c_str());return;}
    if(value!=-1 && (value<0 || value>100)){Usage(args[0].c_str());return;}
    if(!cd::installed){Print("Cheat Death hooks unavailable; chance unchanged");return;}
    cd::consoleChancePercent.store(value);CurrentChance();Print("future eligible rolls only; existing queued returns unchanged");
}
inline void RunForge(const Arguments& args){
    float value=0;if(!ParseNumber(args[1],value) || value<0 || value>100){Usage(args[0].c_str());return;}
    forgeChancePercent=value;CurrentForge();
}
inline void RunFellDamage(const Arguments& args){
    float value=0;if(!ParseNumber(args[1],value) || value<0 || value>10000){Usage(args[0].c_str());return;}
    if(!fell_rider_rewards::SetDamagePercent(value)){Print("Fell Rider beast bonuses unavailable; damage unchanged");return;}CurrentFellDamage();
}
inline void RunFellStacking(const Arguments& args){
    if(!EqualAscii(args[1],"on") && !EqualAscii(args[1],"off")){Usage(args[0].c_str());return;}
    if(!fell_rider_rewards::SetStackDamage(EqualAscii(args[1],"on"))){Print("Fell Rider beast bonuses unavailable; stacking unchanged");return;}CurrentFellStacking();
}
inline void RunFellStatus(const Arguments&){CurrentFellDamage();CurrentFellCap();}
inline void RunDamageCap(const Arguments& args,bool fell){
    float value=-1;if(!EqualAscii(args[1],"off") && !ParseNumber(args[1],value)){Usage(args[0].c_str());return;}
    if(value!=-1 && (value<0 || value>10000)){Usage(args[0].c_str());return;}
    if(!(fell?fell_rider_rewards::SetDamageCap(value):empress_chain_carry::SetDamageCap(value))){Print("mask damage service unavailable; cap unchanged");return;}
    if(fell)CurrentFellCap();else CurrentEmpressCap();
}
inline void RunFellCap(const Arguments& args){RunDamageCap(args,true);}
inline void RunEmpressCap(const Arguments& args){RunDamageCap(args,false);}
inline void RunEmpressDamage(const Arguments& args){
    float value=-1;if(!EqualAscii(args[1],"native") && !ParseNumber(args[1],value)){Usage(args[0].c_str());return;}
    if(value!=-1 && (value<0 || value>10000)){Usage(args[0].c_str());return;}
    if(!empress_chain_carry::SetDamagePercent(value)){Print("Empress chain tuning unavailable; percentage unchanged");return;}CurrentEmpress();
}
inline void RunEmpressStatus(const Arguments&){CurrentEmpress();CurrentEmpressCap();}
inline void RunReveal(const Arguments& args){
    if(args.size()==2 && !EqualAscii(args[1],"all")){Usage(args[0].c_str());return;}console_inspect::Reveal(args.size()==2);
}
inline void RunAmbushes(const Arguments& args){
    unsigned page=0;if(!ParsePage(args,1,page)){Usage(args[0].c_str());return;}console_inspect::ListQueues(console_inspect::Snapshot(),false,page);
}
inline void RunCheatDeathList(const Arguments& args){
    unsigned page=0;if(!ParsePage(args,1,page)){Usage(args[0].c_str());return;}console_inspect::ListCheatDeath(page);
}
inline void RunCatalog(Address owner,const Arguments& args){
    unsigned page=0;if(!ParsePage(args,2,page)){Usage(args[0].c_str());return;}
    List(owner,args.size()>1 && args[1]!="-"?args[1]:"",page);
}
inline void RunTitles(const Arguments& args){RunCatalog(roleOwner(),args);}
inline void RunScars(const Arguments& args){RunCatalog(scarOwner(),args);}
inline void RunPersonalities(const Arguments& args){RunCatalog(personalityOwner(),args);}
inline void RunTribes(const Arguments& args){
    for(const auto& item:tribeNames)if(args.size()==1 || ContainsAscii(item.alias,args[1]) || ContainsAscii(item.record,args[1]))
        Print("%s -> %s",item.alias,item.record);
}
inline void RunTints(const Arguments& args){
    unsigned page=0;if(!ParsePage(args,2,page)){Usage(args[0].c_str());return;}
    const auto filter=args.size()>1 && args[1]!="-"?args[1]:"";
    unsigned matches=0,printed=0;
    for(const auto& item:spawn_tint::catalog){
        if(!filter.empty() && !ContainsAscii(item.alias,filter) &&
            (!item.item || !ContainsAscii(item.item,filter)) && !ContainsAscii(item.colours,filter))continue;
        const auto index=matches++;if(index<page*20 || printed>=20)continue;++printed;
        Print("%s -> %s; available=%u; %s",item.alias,item.item?item.item:"<native generated colors>",
            unsigned(spawn_tint::Available(item.kind)),item.colours);
    }
    Print("%u matching tints; page %u (%u displayed). listTints [filter|-] [page, starts at 0]; use spawnCaptain <Role> tint=<alias or item record>",matches,page,printed);
}
inline void RunSpawn(const Arguments& args){
    if(!NameToken(args[1])){Usage(args[0].c_str());return;}
    const auto role=LookupRole(args[1].c_str());if(!AllowedRole(role)){Print("unknown/unsupported captain role: %s; try listTitles <filter>",args[1].c_str());return;}
    bool olog=DefaultOlog(role),bodySpecified=false,tintSpecified=false;Address personality=0,tribe=0;spawn_tint::Kind tint=spawn_tint::Kind::Native;
    for(std::size_t next=2;next<args.size();++next){const auto& token=args[next];
        if(token.size()>=5 && EqualAscii(std::string_view(token).substr(0,5),"tint=")){
            if(tintSpecified){Print("tint specified more than once");return;}tintSpecified=true;
            const auto value=std::string_view(token).substr(5);
            if(!spawn_tint::Parse(value,tint)){Print("unknown tint; try listTints; omit tint= or use tint=Native for generated colors");return;}continue;
        }
        if(token.size()>6 && EqualAscii(std::string_view(token).substr(0,6),"tribe=")){
            if(tribe){Print("tribe specified more than once");return;}
            tribe=LookupTribe(token.substr(6));if(!AllowedTribe(tribe)){Print("unknown/unsupported tribe; try listTribes");return;}continue;
        }
        if(EqualAscii(token,"orc") || EqualAscii(token,"olog")){
            if(bodySpecified){Print("body specified more than once");return;}bodySpecified=true;olog=EqualAscii(token,"olog");continue;
        }
        if(personality || !NameToken(token)){Usage(args[0].c_str());return;}
        personality=LookupOwner(personalityOwner(),token.c_str());
        if(!AllowedPersonality(personality)){Print("unknown personality; try listPersonalities, or tribe=<name>");return;}
    }
    Spawn(role,olog,personality,tribe,tint);return;
}
inline void RunForced(const Arguments& args){
    if(EqualAscii(args[1],"off")){
        if(args.size()!=2){Usage(args[0].c_str());return;}
        {std::lock_guard<std::mutex> lock(policyMutex);forced={};}
        Print("forced future returns disabled; already marked returns retain their pending title");return;
    }
    if(!NameToken(args[1])){Usage(args[0].c_str());return;}
    Policy p{};p.scar=LookupOwner(scarOwner(),args[1].c_str());
    if(!p.scar){p.role=LookupRole(args[1].c_str());if(!AllowedRole(p.role)){Print("unknown scar/title");return;}
        const auto r=ReadRecord(p.role);const char* scar="CutsHead";
        if(const auto* spec=returns::Find(r))scar=spec->scar;
        p.scar=LookupOwner(scarOwner(),scar);
    }
    // Only unambiguous structural bookmarks imply a special role. Burns/Poison/
    // ordinary physical scars alone retain their ordinary native meaning.
    if(!p.role){const auto scar=ReadRecord(p.scar);const char* implied=nullptr;
        for(const auto& pair:{std::pair<const char*,const char*>{"ScarBookmark_Role_Machine","Role_Machine"},{"ScarBookmark_Role_Stormbringer","Role_StormBringer"},{"ScarBookmark_Role_Claw","Role_Claw"},{"HeadRemoved_Olog","Role_Stitch"}})if(scar.Named(pair.first))implied=pair.second;
        if(implied){p.role=LookupRole(implied);if(!AllowedRole(p.role)){Print("bookmark role database unavailable");return;}}}
    if(args.size()==3){p.role=LookupRole(args[2].c_str());if(!AllowedRole(p.role)){Print("unknown/unsupported title");return;}}
    if(!p.scar){Print("scar database unavailable");return;}
    if(!cd::FirstScarWeight(ReadRecord(p.scar)) && !ReadRecord(p.scar).Named("HeadRemoved_Olog") && !ReadRecord(p.scar).Named("Slashface_CutsFace")){
        Print("scar is listed in the database but is not covered by the debug structural-compatibility policy");return;}
    if(returns::Find(ReadRecord(p.role)) && !returns::installed){Print("native transformation service unavailable; special return policy not changed");return;}
    {std::lock_guard<std::mutex> lock(policyMutex);forced=p;}
    if(const auto* spec=returns::Find(ReadRecord(p.role)))Print("special return uses native reward=%s; prerequisites retained; no post-spawn title override",spec->reward);
    else if(p.role)Print("requested title has no mapped special return reward; title-only debug override");
    Print("forced future returns scar=%s role=%s; main-campaign ordinary captains; structural/sever restrictions retained",ReadRecord(p.scar).name.data(),ReadRecord(p.role).name.data());
}
inline void RunHelp(const Arguments& args);

inline void RunGearList(const Arguments& args) {
    namespace gg=give_gear;
    unsigned page=0;if(!ParsePage(args,2,page)){Usage(args[0].c_str());return;}
    const std::string filter=args.size()>1&&args[1]!="-"?args[1]:"";
    const auto selected=gg::FindGear(filter);unsigned count=0,shown=0;
    const auto emit=[&](const char* record,const char* label,const char* detail,unsigned slot){
        const char* type=slot==0?"Sword":slot==1?"Dagger":slot==2?"Bow":slot==11?"Cloak":slot==12?"Armor":"Ring";
        if(!selected && !filter.empty() && !ContainsAscii(record,filter) && !ContainsAscii(label,filter) && !ContainsAscii(detail,filter) && !ContainsAscii(type,filter))return;
        if(count++/20==page){Print("%s | %s | %s%s%s",record,label,type,*detail?" | ":"",detail);++shown;}};
    if(EqualAscii(args[0],"listGear")) {
        // A gear-name filter still behaves as a filter, not an unfiltered list.
        for(const auto& g:gg::gearCatalog){if(selected && &g!=selected)continue;emit(g.record,g.label,g.primary,g.slot);}
    } else if(EqualAscii(args[0],"listGearBonuses")) {
        for(const auto& b:gg::bonusCatalog){if(selected && selected->slot!=b.slot)continue;emit(b.record,b.label,b.description,b.slot);}
    } else for(const auto& l:gg::lookCatalog){if(selected && (l.slot!=selected->slot||l.weapon!=selected->weapon))continue;emit(l.record,l.label,"",l.slot);}
    Print("%u matches; page %u (%u displayed). %s [filter|Gear|-] [page]; pages start at 0",count,page,shown,args[0].c_str());
}
inline void RunGiveGear(const Arguments& args) {
    namespace gg=give_gear;
    const auto gear=gg::FindGear(args[1]);
    if(!gear){Print("unknown or ambiguous gear; use listGear (exact NG record or unique name such as Humiliator)");return;}
    std::string secondaryName,lookName,levelName,unlockName;bool secondSet=false,lookSet=false,levelSet=false,unlockSet=false;
    for(std::size_t i=2;i<args.size();++i){const auto split=args[i].find('=');
        if(split!=std::string::npos){const auto key=args[i].substr(0,split),value=args[i].substr(split+1);
            if(value.empty()){Usage("giveGear");return;}
            if(EqualAscii(key,"secondary")&&!secondSet){secondaryName=value;secondSet=true;}
            else if(EqualAscii(key,"look")&&!lookSet){lookName=value;lookSet=true;}
            else if(EqualAscii(key,"level")&&!levelSet){levelName=value;levelSet=true;}
            else if(EqualAscii(key,"unlocked")&&!unlockSet){unlockName=value;unlockSet=true;}
            else {Usage("giveGear");return;}}
        else if(!secondSet){secondaryName=args[i];secondSet=true;}
        else if(!lookSet){lookName=args[i];lookSet=true;}
        else if(!levelSet){levelName=args[i];levelSet=true;}
        else if(!unlockSet){unlockName=args[i];unlockSet=true;}
        else {Usage("giveGear");return;}}
    unsigned requestedLevel=0;bool unlocked=true;
    if(levelSet&&!EqualAscii(levelName,"native")&&levelName!="-"){
        if(levelName.empty()||levelName.find_first_not_of("0123456789")!=std::string::npos){Print("level must be a positive whole number (capped at 90), native or -");return;}
        // Saturating parse also accepts arbitrarily large positive inputs safely.
        for(char c:levelName)requestedLevel=(std::min)(90u,requestedLevel*10u+unsigned(c-'0'));
        if(!requestedLevel){Print("level must be at least 1 (maximum grant level 90)");return;}}
    if(unlockSet){if(EqualAscii(unlockName,"false")||EqualAscii(unlockName,"off")||unlockName=="0")unlocked=false;
        else if(!EqualAscii(unlockName,"true")&&!EqualAscii(unlockName,"on")&&unlockName!="1"){Print("unlocked must be true/false, on/off or 1/0");return;}}
    const gg::BonusEntry* bonus=nullptr;const gg::LookEntry* look=nullptr;
    if(secondSet&&!EqualAscii(secondaryName,"native")&&!EqualAscii(secondaryName,"random")&&secondaryName!="-"&&!EqualAscii(secondaryName,"none")) {
        bonus=gg::FindBonus(*gear,secondaryName);if(!bonus){Print("unknown/ambiguous/incompatible secondary; use listGearBonuses %s",gear->record);return;}}
    else if(!secondSet||!EqualAscii(secondaryName,"none")) {
        std::vector<const gg::BonusEntry*> pool;for(const auto& b:gg::bonusCatalog)if(b.slot==gear->slot&&gg::AllowedBonus(*gear,b.record))pool.push_back(&b);
        if(!pool.empty()){static std::mt19937 rng(static_cast<unsigned>(GetTickCount64()));bonus=pool[std::uniform_int_distribution<std::size_t>(0,pool.size()-1)(rng)];}}
    if(lookSet&&!EqualAscii(lookName,"native")&&lookName!="-") {
        look=gg::FindLook(lookName);if(!look){Print("unknown or ambiguous appearance; use listGearLooks %s; RangerSword is also accepted",gear->record);return;}}
    if(!cd::MainCampaign()||!player){Print("giveGear requires the loaded main campaign player");return;}
    const auto actor=player(),stats=At<Address>(actor,0x26A8).value;
    const auto inventory=wraith_burn::PlayerInventory(stats);
    if(!actor||!inventory||At<Address>(inventory,0x440).value!=stats){Print("live player inventory is unavailable; return to gameplay");return;}
    if(!gg::Initialize(image)){Print("giveGear unavailable: native service signature mismatch");return;}
    const auto manager=At<Address>(image,0x26FFAA8).value;
    const auto progression=At<Address>(manager,0x6D20).value;
    if(!requestedLevel&&!progression){Print("player level unavailable");return;}
    const auto result=gg::Give(inventory,requestedLevel?requestedLevel:static_cast<unsigned>(gg::native.level(progression)),*gear,bonus,look,unlocked);
    if(result.error){Print("giveGear refused: %s",result.error);return;}
    Print("gear granted %s (%s) level=%u id=%u secondary=%s look=%s unlocked=%u verified=%u; native inventory copy",
        gear->record,gear->label,result.level,At<unsigned>(result.instance,0x20).value,bonus?bonus->record:"<none>",
        ReadRecord(At<Address>(result.instance,gear->weapon?0x40:0x48).value).name.data(),unsigned(unlocked),unsigned(result.confirmed));
    if(!result.confirmed)Print("native grant returned an item but its identity/affixes/look did not all verify; inspect it before repeating the command");
}

// Add a command here with its handler, usage, argument bounds and optional
// current-value callback. Help and dispatch use the same definitions.
inline constexpr std::array commandTable{
    Command{"help","[command]","list commands or inspect one command without running it",0,1,&RunHelp},
    Command{"status","","show forced-return and chance settings",0,0,&RunStatus},
    Command{"revealIntel","[all]","reveal the current region by default, or all regions",0,1,&RunReveal},
    Command{"listAmbushes","[page]","inspect native ambush requests; pages start at 0",0,1,&RunAmbushes},
    Command{"listCheatDeath","[page]","inspect pending Cheat Death; pages start at 0",0,1,&RunCheatDeathList},
    Command{"listTitles","[filter|-] [page]","list title records; pages start at 0",0,2,&RunTitles},
    Command{"listScars","[filter|-] [page]","list scar records; pages start at 0",0,2,&RunScars},
    Command{"listPersonalities","[filter|-] [page]","list personality records; pages start at 0",0,2,&RunPersonalities},
    Command{"listTribes","[filter]","list supported spawn tribe aliases and records",0,1,&RunTribes},
    Command{"listTints","[filter|-] [page]","list supported native tint palettes, affected colors and availability; pages start at 0",0,2,&RunTints},
    Command{"listGear","[filter|-] [page]","list supported main-campaign named gear and NG records",0,2,&RunGearList},
    Command{"listGearBonuses","[Gear|filter|-] [page]","list native secondary bonuses; a gear name filters compatible choices",0,2,&RunGearList},
    Command{"listGearLooks","[Gear|filter|-] [page]","list player appearance records; a gear name filters the equipment slot",0,2,&RunGearList},
    Command{"giveGear","<Gear|NG_record> [secondary=<affix|random|none>] [look=<record|native>] [level=<1..90|native>] [unlocked=<true|false>]","grant one item; default player level/unlocked; levels capped at 90; optional values also positional",1,5,&RunGiveGear},
    Command{"spawnCaptain","<Role> [orc|olog] [Personality] [tribe=<name>] [tint=<name>]","create in a verified reusable army seat; use listTints for palette names",1,5,&RunSpawn},
    Command{"forceCheatDeath","<off|Scar|Role> [Role]","set future forced returns; structural checks remain",1,2,&RunForced,&CurrentForced},
    Command{"cheatDeathChance","<native|-1|0..100>","chance percent; -1/native keeps native chances",1,1,&RunChance,&CurrentChance},
    Command{"forgeChance","<0..100>","all-Forge-pool offer chance for new ordinary enemy Orcs",1,1,&RunForge,&CurrentForge},
    Command{"fellRiderDamage","<0..10000>","overall weight scale in weighted mode; 0 disables bonus",1,1,&RunFellDamage,&CurrentFellDamage},
    Command{"fellRiderDamageCap","<-1|off|0..10000>","maximum added bonus after stacking/scale; -1/off unlimited",1,1,&RunFellCap,&CurrentFellCap},
    Command{"fellRiderStacking","<on|off>","add beast weights or use the strongest single weight",1,1,&RunFellStacking,&CurrentFellStacking},
    Command{"fellRiderStatus","","show configured and active beast damage bonus",0,0,&RunFellStatus},
    Command{"empressChainDamage","<native|-1|0..10000>","percentage per credited chain kill; 0 disables bonus",1,1,&RunEmpressDamage,&CurrentEmpress},
    Command{"empressDamageCap","<-1|off|0..10000>","maximum accumulated added bonus; -1/off unlimited",1,1,&RunEmpressCap,&CurrentEmpressCap},
    Command{"empressChainStatus","","show chain damage and remaining duration",0,0,&RunEmpressStatus}
};
inline const Command* FindCommand(std::string_view name){for(const auto& item:commandTable)if(EqualAscii(name,item.name))return &item;return nullptr;}
inline void ShowUsage(const Command& item){
    Print("syntax: %s%s%s; %s",item.name,*item.arguments?" ":"",item.arguments,item.description);
    if(item.current)item.current();
}
inline void Usage(const char* name){if(const auto* item=FindCommand(name))ShowUsage(*item);}
inline void RunHelp(const Arguments& args){
    if(args.size()==2){if(const auto* item=FindCommand(args[1]))ShowUsage(*item);else Print("unknown command: %s; type help",args[1].c_str());return;}
    for(const auto& item:commandTable)Print("%s%s%s - %s",item.name,*item.arguments?" ":"",item.arguments,item.description);
    Print("names, option keywords, record lookups and filters are case-insensitive; bare tuning commands show current values without changing them");
}
inline void Execute(const std::string& line){
    std::istringstream stream(line);std::string token;if(!(stream>>token))return;
    const auto* item=FindCommand(token);if(!item){Print("unknown command: %s; type help",token.c_str());return;}
    Arguments args{item->name};
    while(stream>>token){if(args.size()-1>=item->maximum){ShowUsage(*item);return;}args.push_back(token);}
    const auto count=args.size()-1;
    if(!count){ShowUsage(*item);if(item->minimum)return;}
    if(count<item->minimum || count>item->maximum){ShowUsage(*item);return;}
    item->run(args);
}
inline bool Submit(std::string line){if(line.size()>255)return false;std::lock_guard<std::mutex> lock(commandMutex);
    if(commands.size()>=16)return false;commands.push_back(std::move(line));return true;}
inline void Tick(Address manager){
    if(!installed || At<Address>(cd::world(),0x30).value!=manager)return;
    spawn_tint_models::Tick();
    std::string line;{std::lock_guard<std::mutex> lock(commandMutex);if(!commands.empty()){line=std::move(commands.front());commands.pop_front();}}
    if(!line.empty())Execute(line);
    const auto now=GetTickCount64();if(now<nextPoll || !cd::MainCampaign())return;nextPoll=now+500;
    std::array<Pending,32> copy;{std::lock_guard<std::mutex> lock(pendingMutex);copy=pending;}
    for(unsigned i=0;i<copy.size();++i){auto& item=copy[i];if(!item.member || At<Address>(cd::world(),0x1B8).value!=item.id.faction)continue;
        const auto originalId=item.id;const auto member=recovery::Resolve(item.id);
        if(member!=item.member)item={};
        else if(item.death){if(At<std::uint64_t>(member,0x508).value&4){item.seenDead=true;
                std::lock_guard<std::mutex> lock(pendingMutex);if(recovery::Same(pending[i].id,originalId))pending[i].seenDead=true;continue;}
            if(!item.seenDead)continue;
            if(RoleCompatible(member,item.role)){cd::originalSetRole(member,item.role);Print("return title applied requested=%s actual=%s",ReadRecord(item.role).name.data(),ReadRecord(At<Address>(member,0x318).value).name.data());}
            else Print("return title rejected by class/personality compatibility");item={};
        }else if(At<Address>(member,0x318).value && AssignedCaptainSeat(Runtime(),member).member){
            const auto actual=At<Address>(member,0x318).value;
            ApplySpawnTint(member,item.tint,"generation-complete");
            Print("%s requested=%s actual=%s",actual==item.role?"spawn complete":"spawn finished with native fallback",ReadRecord(item.role).name.data(),ReadRecord(actual).name.data());item={};}
        if(!item.member){std::lock_guard<std::mutex> lock(pendingMutex);if(recovery::Same(pending[i].id,originalId))pending[i]={};}}
}
inline void InputLoop(){std::string line;INPUT_RECORD events[32]{};
    while(!stopping.load()){
        if(WaitForSingleObject(input,100)!=WAIT_OBJECT_0)continue;DWORD count=0;
        if(!ReadConsoleInputW(input,events,32,&count))break;
        for(DWORD i=0;i<count;++i){const auto& e=events[i];if(e.EventType!=KEY_EVENT || !e.Event.KeyEvent.bKeyDown)continue;
            const auto c=e.Event.KeyEvent.uChar.UnicodeChar;
            if(c==L'\r'){sow::console::PutChar('\n');if(!Submit(line))Print("input queue full or line too long");else Print("queued; resume the game to execute");line.clear();}
            else if(c==L'\b'){if(!line.empty()){line.pop_back();sow::console::Write("\b \b");}}
            else if(c>=32 && c<127 && line.size()<255){line.push_back(char(c));sow::console::PutChar(char(c));}
            
        }
    }
}
inline bool Remove(){
    stopping.store(true);if(reader.joinable()){CancelSynchronousIo(reader.native_handle());reader.join();}
    recovery::debugTick=nullptr;cd::debugRoll=nullptr;cd::debugScar=nullptr;cd::debugMarked=nullptr;console_inspect::Remove();
    bool ok=returns::Remove();for(auto& h:hooks)if(h){if(!h->unHook()){ok=false;continue;}h.reset();}
    if(!ok)return false;for(auto& g:gateways)ok=g.Remove()&&ok;
    if(ok)ok=spawn_tint_models::Remove();
    if(ok){give_gear::Remove();spawn_tint::Remove();installed=false;vacate=nullptr;originalPersonalityPick=nullptr;originalTribePick=nullptr;originalCreate=nullptr;originalRoleWeight=nullptr;
        creatingPersonality=creatingTribe=0;personalityPicked=tribePicked=naturalCreation=offeringForge=false;
        cd::consoleChancePercent.store(-2.0f);if(changedMode)SetConsoleMode(input,savedMode);changedMode=false;pending={};
        {std::lock_guard<std::mutex> lock(commandMutex);commands.clear();}{std::lock_guard<std::mutex> lock(policyMutex);forced={};}}
    return ok;
}
inline constexpr std::array<unsigned char,12> removalSignature{
    0x48,0x89,0x5c,0x24,0x18,0x48,0x89,0x74,0x24,0x20,0x55,0x57};
inline void __fastcall ProtectedVacate(Address runtime,Address member){
    // Retain the existing removal context and unrelated-mission protection.
    // Calling originalRemove directly would skip that context.
    (void)nemesis_preservation::RemoveMember(runtime,member,0);
}
inline VacateFn ResolveVacate(){
    namespace preservation=nemesis_preservation;
    Address entry=image+0x61B274;
    if(preservation::installed){
        if(preservation::image!=image || !preservation::hooks[0] || !preservation::hooks[0]->isHooked() ||
            !preservation::originalRemove || !preservation::trampolines[0] ||
            reinterpret_cast<Address>(preservation::originalRemove)!=preservation::trampolines[0])return nullptr;
        // The owning installer checked all 12 original bytes before detouring.
        // A trampoline need only copy the overwritten instructions, so its
        // jump-back can occur before byte 12. Verify the first whole instruction.
        const auto first=Read<std::array<unsigned char,5>>(preservation::trampolines[0]);
        constexpr std::array<unsigned char,5> expected{0x48,0x89,0x5c,0x24,0x18};
        if(!first.readable || first.value!=expected)return nullptr;
        return &ProtectedVacate;
    }
    const auto bytes=Read<std::array<unsigned char,12>>(entry);
    if(!bytes.readable || bytes.value!=removalSignature)return nullptr;
    return reinterpret_cast<VacateFn>(entry);
}
inline bool Install(){
    if(installed || !cd::installed || !recovery::installed || !GetConsoleWindow())return false;
    for(const auto& hook:hooks)if(hook)return false;
    image=ring_might::Base();
    struct Signature{Address rva;std::array<unsigned char,12> bytes;};
    constexpr Signature signatures[]{
        {0xf859a0,{0x48,0x8b,0xc4,0x48,0x89,0x48,0x8,0x55,0x41,0x55,0x41,0x57}},
        {0x1bd7934,{0x48,0x89,0x5c,0x24,0x8,0x48,0x89,0x74,0x24,0x10,0x48,0x89}},
        {0x1bd7b00,{0x48,0x8b,0xc4,0x48,0x89,0x58,0x8,0x57,0x48,0x83,0xec,0x30}},
        {0x1b5b824,{0x48,0x89,0x5c,0x24,0x8,0x48,0x89,0x6c,0x24,0x10,0x48,0x89}},
        {0x61e13c,{0x48,0x89,0x5c,0x24,0x8,0x48,0x89,0x74,0x24,0x10,0x48,0x89}},
        {0x1bdb4f0,{0x48,0x8b,0xc4,0x48,0x89,0x58,0x8,0x48,0x89,0x68,0x10,0x48}},
        {0x1bdb5e4,{0x48,0x8b,0xc4,0x48,0x89,0x58,0x8,0x48,0x89,0x68,0x10,0x48}},
        {0x11980c,{0x48,0x83,0xec,0x28,0x4c,0x8b,0xd1,0xe8,0x40,0x0,0x0,0x0}},
        {0x6de488,{0x48,0x83,0xec,0x28,0x4c,0x8b,0xc1,0xe8,0x3c,0x0,0x0,0x0}},
        {0x1e4f54,{0x48,0x83,0xec,0x28,0x4c,0x8b,0xd1,0xe8,0x40,0x0,0x0,0x0}},
        {0x2f9f90,{0x48,0x8b,0x5,0xd1,0xac,0x73,0x2,0x48,0x3b,0x5,0xd2,0xac}}};
    for(const auto& s:signatures){const auto b=Read<std::array<unsigned char,12>>(image+s.rva);if(!b.readable || b.value!=s.bytes){
        Print("install refused: native signature mismatch RVA=0x%llX readable=%u",static_cast<unsigned long long>(s.rva),unsigned(b.readable));return false;}}
    constexpr std::array<unsigned char,12> personalitySignature{0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x6c,0x24,0x10,0x48,0x89};
    if(Read<std::array<unsigned char,12>>(image+0x1BDA7AC).value!=personalitySignature){Print("personality picker signature mismatch");return false;}
    constexpr Signature additions[]{
        {0x1BBEE10,{0x48,0x83,0xec,0x38,0x4c,0x8b,0x81,0xc8,0,0,0,0x45}},
        {0x1BD8CEC,{0x48,0x83,0xec,0x28,0x4c,0x8b,0xd1,0xe8,0x9c,0x12,0,0}}};
    for(const auto& sig:additions)if(Read<std::array<unsigned char,12>>(image+sig.rva).value!=sig.bytes){Print("tribe/Forge service signature mismatch");return false;}
    const auto removal=ResolveVacate();
    if(!removal){Print("install refused: seat-removal signature or owned preservation-hook state mismatch");return false;}
    constexpr Address rvas[]{0xF859A0,0x1BD7934,0x1BDA7AC,0x1BBEE10,0x1B5B824,0x1BD8CEC};
    const Address callbacks[]{reinterpret_cast<Address>(&Generate),reinterpret_cast<Address>(&Pick),reinterpret_cast<Address>(&PickPersonality),
        reinterpret_cast<Address>(&PickTribe),reinterpret_cast<Address>(&CreateCaptain),reinterpret_cast<Address>(&RoleWeight)};
    for(unsigned i=0;i<hooks.size();++i){
        if(!gateways[i].Create(callbacks[i],i==5,i==1||i==3)){Remove();return false;}
        hooks[i]=std::make_unique<PLH::x64Detour>(image+rvas[i],gateways[i].entry,&trampolines[i]);
        if(!hooks[i]->hook()){hooks[i].reset();Remove();return false;}}
    originalGenerate=PLH::FnCast(trampolines[0],static_cast<GenerateFn>(nullptr));originalPick=PLH::FnCast(trampolines[1],static_cast<One>(nullptr));
    originalPersonalityPick=PLH::FnCast(trampolines[2],static_cast<PersonalityPickFn>(nullptr));
    originalTribePick=PLH::FnCast(trampolines[3],static_cast<One>(nullptr));
    originalCreate=PLH::FnCast(trampolines[4],static_cast<CreateFn>(nullptr));
    originalRoleWeight=PLH::FnCast(trampolines[5],static_cast<WeightFn>(nullptr));
    vacate=removal;
    pickSingle=reinterpret_cast<Pair>(image+0x1BD7B00);create=reinterpret_cast<CreateFn>(image+0x1B5B824);place=reinterpret_cast<PlaceFn>(image+0x61E13C);
    classCheck=reinterpret_cast<CompatibleFn>(image+0x1BDB4F0);personalityCheck=reinterpret_cast<CompatibleFn>(image+0x1BDB5E4);
    characterType=reinterpret_cast<One>(image+0x11980C);rank=reinterpret_cast<One>(image+0x1E4F54);player=reinterpret_cast<PlayerFn>(image+0x2F9F90);
    if(!console_inspect::Install(rank))Print("revealIntel unavailable: native intel signature mismatch; queue inspection remains available");
    hashName=reinterpret_cast<HashFn>(image+0x423E70);
    deathEvent=cd::originalDeathEvent;
    if(!deathEvent){constexpr std::array<unsigned char,12> bytes{0x48,0x83,0xec,0x28,0x4c,0x8b,0xd1,0xe8,0x34,0x0e,0,0};
        if(Read<std::array<unsigned char,12>>(image+0x1BBC468).value!=bytes){Remove();return false;}
        deathEvent=reinterpret_cast<One>(image+0x1BBC468);}
    severAllowed=reinterpret_cast<bool(__fastcall*)(Address)>(image+0x6DE488);
    input=GetStdHandle(STD_INPUT_HANDLE);if(input==INVALID_HANDLE_VALUE || !GetConsoleMode(input,&savedMode)){Remove();return false;}
    if(!SetConsoleMode(input,savedMode&~(ENABLE_LINE_INPUT|ENABLE_ECHO_INPUT))){Remove();return false;}changedMode=true;
    cd::debugRoll=&ForceRoll;cd::debugScar=&ForceScar;cd::debugMarked=&Marked;recovery::debugTick=&Tick;
    if(!returns::Install(image))Print("native special-return reward service unavailable: signature/hook check failed; ordinary console commands remain available");
    if(!spawn_tint::Initialize(image))Print("spawn tint unavailable: native signature mismatch; other commands retained");
    else if(!spawn_tint_models::Install(image))Print("spawn tint model synchronization unavailable: native signature/hook check failed");
    stopping.store(false);installed=true;
    try{reader=std::thread(&InputLoop);}catch(...){Remove();return false;}
    Print("v24 installed; giveGear / listGear / listGearBonuses / listGearLooks; native tint catalog; all Forge roles offered at %.1f%%; type help; commands run on game thread",forgeChancePercent.load());return true;
}
} // namespace sow::debug_commands
