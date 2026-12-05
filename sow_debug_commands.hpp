#pragma once
#include "sow_cheat_death_recovery.hpp"
#include "sow_nemesis_generation.hpp"
#include "sow_console_inspect.hpp"
#include "sow_forced_return_rewards.hpp"
#include "sow_fell_rider_rewards.hpp"
#include "sow_empress_chain_carry.hpp"
#include <thread>
#include <string>
#include <sstream>
#include <deque>

namespace sow::debug_commands {
namespace cd=cheat_death;namespace recovery=cheat_death_recovery;namespace returns=forced_return_rewards;
inline bool installed=false;inline Address image=0;
inline std::atomic<bool> stopping{false};inline std::thread reader;
inline HANDLE input=INVALID_HANDLE_VALUE;inline DWORD savedMode=0;inline bool changedMode=false;
inline std::mutex commandMutex,policyMutex,outputMutex,pendingMutex;
inline std::deque<std::string> commands;
inline void Print(const char* fmt,...){char text[1024]{};va_list args;va_start(args,fmt);vsnprintf(text,sizeof(text),fmt,args);va_end(args);
    std::lock_guard<std::mutex> lock(outputMutex);sow::console::Print("[SoWDebug] %s\n",text);}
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
inline std::array<std::unique_ptr<PLH::x64Detour>,3> hooks;
inline std::array<QueryGateway,3> gateways;inline std::array<std::uint64_t,3> trampolines{};
using PersonalityPickFn=Address(__fastcall*)(Address,Address,Address,Address);
inline PersonalityPickFn originalPersonalityPick=nullptr;
struct Policy {Address scar=0,role=0;};inline Policy forced{};
inline std::atomic<float> forgeChancePercent{5.0f}; // Selected Forge Destroyer, not every imported duplicate.
struct Pending {recovery::Identity id{};Address member=0,role=0;bool death=false,seenDead=false;};
inline std::array<Pending,32> pending{};inline ULONGLONG nextPoll=0;
inline thread_local Address generating=0,requestedRole=0,creatingRole=0,creatingPersonality=0;
inline thread_local bool personalityPicked=false;
inline Policy GetPolicy(){std::lock_guard<std::mutex> lock(policyMutex);return forced;}
inline Address Roles(){return At<Address>(image,0x2701D70).value;}
inline Address Personalities(){return At<Address>(image,0x2701A88).value;}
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
    for(unsigned i=0;i<count.value;++i){const auto record=entries.value+Address(i)*0x28;
        if(At<Address>(record,0x18).value==owner && ReadRecord(record).Named(name))return record;}
    return 0;
}
inline Address LookupRole(const char* name){return LookupOwner(roleOwner(),name);}
inline bool AllowedPersonality(Address value){const auto record=ReadRecord(value);
    return value && record.nameComplete && personalityOwner() && At<Address>(value,0x18).value==personalityOwner();}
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
inline bool Store(Address member,Address role,bool death){
    std::lock_guard<std::mutex> lock(pendingMutex);
    const auto id=recovery::Token(member);if(!id.seed || !role)return false;
    for(auto& item:pending)if(!item.member || recovery::Same(item.id,id)){item={id,member,role,death};return true;}return false;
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
inline Address __fastcall Pick(Address context,Address=0,Address caller=0){
    // Initial builder creation calls the picker directly (BBFB2E), before the
    // later F859A0 generation path can establish generating/requestedRole.
    const bool builder=creatingRole && caller==image+0x1BBFB33;
    const auto desired=builder?creatingRole:(generating?requestedRole:0);
    if(installed && desired){SingleRoleList list(desired);
        const auto result=pickSingle(context,list.AddressOf());
        if(result==desired){if(builder)Print("builder role selected=%s",ReadRecord(desired).name.data());return result;}
        Print("requested role rejected by native generation predicates: %s; native fallback retained",ReadRecord(desired).name.data());}
    return originalPick(context);
}
inline void __fastcall Generate(Address member,Address runtime){
    struct Restore {Address member=generating,role=requestedRole;~Restore(){generating=member;requestedRole=role;}} restore;
    generating=0;requestedRole=0;
    bool olog=false;
    if(installed && cd::MainMember(member) && !At<Address>(member,0x318).value && !At<Address>(member,0x190).value && Body(member,olog)){
        generating=member;requestedRole=creatingRole;
        {std::lock_guard<std::mutex> lock(pendingMutex);for(const auto& p:pending)if(!p.death && p.member==member && recovery::Same(p.id,recovery::Token(member)))requestedRole=p.role;}
        const float trialChance=forgeChancePercent.load();
        if(!requestedRole && !olog && trialChance>0 && !(At<std::uint64_t>(member,0x508).value&(1ull<<27))){
            const auto seed=At<Address>(member,0x168).value;
            if(float((seed^(seed>>32))%10000)<trialChance*100)requestedRole=LookupRole("NemesisForge_Role_Destroyer");}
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
inline void Spawn(Address role,bool olog,Address personality=0){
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
    struct Restore {Address previous=creatingRole,personality=creatingPersonality;bool picked=personalityPicked;
        ~Restore(){creatingRole=previous;creatingPersonality=personality;personalityPicked=picked;}} restore;
    creatingRole=role;creatingPersonality=personality;personalityPicked=false;
    const auto member=create(cd::world(),builder,At<Address>(runtime,0xD8).value,0);
    if(!member){Print("native builder rejected creation; selected seat remains empty");return;}
    if(personality)Print("spawn personality requested=%s actual=%s pickerReached=%u",ReadRecord(personality).name.data(),ReadRecord(At<Address>(member,0x270).value).name.data(),unsigned(personalityPicked));
    Store(member,role,false);
    const auto assigned=AssignedCaptainSeat(runtime,member);bool placed=assigned.member!=0;
    if(placed)chosen=assigned;
    else {const auto fresh=ScanSeats(runtime);chosen=fresh.empty;
        if(fresh.complete && chosen.row)placed=place(runtime,member,chosen.row,static_cast<unsigned char>(chosen.seat));}
    Print("spawn requested member=%p role=%s placed=%u seat=%u nativeAssigned=%u; generation confirmation follows",reinterpret_cast<void*>(member),ReadRecord(role).name.data(),unsigned(placed),chosen.seat,unsigned(assigned.member!=0));
}
inline bool NameToken(const std::string& value){if(value.empty() || value.size()>191)return false;
    for(unsigned char c:value)if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.'))return false;return true;}
inline void List(Address owner,const std::string& filter,unsigned page){
    const auto count=At<unsigned>(owner,0x28);const auto entries=At<Address>(owner,0x38);
    if(!owner || !count.readable || count.value>10000 || !entries.readable || !entries.value){Print("database category not loaded");return;}
    unsigned matched=0,printed=0;constexpr unsigned pageSize=25;
    for(unsigned i=0;i<count.value;++i){const auto name=ReadRecord(entries.value+Address(i)*0x28);
        if(!name.nameComplete || (!filter.empty() && std::string(name.name.data()).find(filter)==std::string::npos))continue;
        if(matched++/pageSize==page){Print("%s",name.name.data());++printed;}}
    Print("%u matching records; page %u (%u displayed). Syntax: listTitles|listScars|listPersonalities [filter|-] [page, starts at 0]",matched,page,printed);
}
inline void Execute(const std::string& line){
    std::istringstream stream(line);std::vector<std::string> args;std::string token;
    while(stream>>token){if(args.size()==4){Print("too many arguments");return;}args.push_back(token);}
    if(args.empty())return;const auto& cmd=args[0];
    if(cmd=="empressChainDamage" || cmd=="empressChainStatus"){
        namespace ec=empress_chain_carry;
        if(cmd=="empressChainDamage"){
            try{if(args.size()!=2)throw 1;std::size_t end=0;const float value=args[1]=="native"?-1.0f:std::stof(args[1],&end);
                if((args[1]!="native" && end!=args[1].size()) || !std::isfinite(value) || (value!=-1 && (value<0 || value>10000)))throw 1;
                if(!ec::SetDamagePercent(value)){Print("Empress chain tuning unavailable; percentage unchanged");return;}
            }catch(...){Print("syntax: empressChainDamage <native|-1|0..10000>; percentage per confirmed chain kill; native selects original percentage, not original formula; 0 disables damage bonus");return;}
        }else if(args.size()!=1){Print("syntax: empressChainStatus");return;}
        ec::Status();
        return;
    }
    if(cmd=="help"){Print("revealIntel [all]; listAmbushes [page]; listCheatDeath [page]; spawnCaptain <Role> [orc|olog] [Personality]; forceCheatDeath <Scar|Role> [Role]; forceCheatDeath off; listTitles [filter|-] [page]; listScars [filter|-] [page]; listPersonalities [filter|-] [page]; cheatDeathChance <-1|0..100>; forgeChance <0..100>; fellRiderDamage <0..10000>; fellRiderStacking <on|off>; fellRiderStatus; empressChainDamage <native|-1|0..10000>; empressChainStatus; status");return;}
    if(cmd=="fellRiderStatus" || cmd=="fellRiderDamage" || cmd=="fellRiderStacking"){
        namespace fr=fell_rider_rewards;
        if(cmd=="fellRiderStatus"){
            if(args.size()!=1){Print("syntax: fellRiderStatus");return;}
        }else if(cmd=="fellRiderDamage"){
            try{if(args.size()!=2)throw 1;std::size_t end=0;const float value=std::stof(args[1],&end);
                if(end!=args[1].size() || !std::isfinite(value)||value<0||value>10000)throw 1;
                if(!fr::SetDamagePercent(value)){Print("Fell Rider beast bonuses unavailable; damage unchanged");return;}
            }catch(...){Print("syntax: fellRiderDamage <0..10000>; percentage, 0 disables damage bonus");return;}
        }else{
            if(args.size()!=2 || (args[1]!="on" && args[1]!="off")){Print("syntax: fellRiderStacking <on|off>");return;}
            if(!fr::SetStackDamage(args[1]=="on")){Print("Fell Rider beast bonuses unavailable; stacking unchanged");return;}
        }
        Print("Fell Rider bonuses=%s damage=+%.2f%% stacking=%s (%s); radius=%.1fm; session changes reset on restart",
            fr::installed&&fr::config.enabled?"installed":"unavailable",fr::damagePercent.load(),fr::stackDamage.load()?"on":"off",
            fr::stackDamage.load()?"additive per nearby living beast":"one bonus",fr::config.rangeMetres);return;
    }
    if(cmd=="revealIntel"){
        if(args.size()>2 || (args.size()==2 && args[1]!="all")){Print("syntax: revealIntel [all]; default is current region");return;}
        console_inspect::Reveal(args.size()==2);return;
    }
    if(cmd=="listAmbushes" || cmd=="listCheatDeath"){
        unsigned page=0;try{if(args.size()>2)throw 1;if(args.size()==2){if(args[1].empty() || args[1][0]<'0' || args[1][0]>'9')throw 1;std::size_t end=0;
            const auto parsed=std::stoul(args[1],&end);if(end!=args[1].size() || parsed>10000)throw 1;page=parsed;}}
        catch(...){Print("invalid page; syntax: listAmbushes|listCheatDeath [page, starts at 0]");return;}
        if(cmd=="listAmbushes")console_inspect::ListQueues(console_inspect::Snapshot(),false,page);else console_inspect::ListCheatDeath(page);return;
    }
    if(cmd=="listTitles" || cmd=="listScars" || cmd=="listPersonalities"){
        unsigned page=0;try{if(args.size()>3)throw 1;if(args.size()==3){std::size_t end=0;page=std::stoul(args[2],&end);if(end!=args[2].size() || page>10000)throw 1;}}catch(...){Print("invalid page");return;}
        List(cmd=="listTitles"?roleOwner():(cmd=="listScars"?scarOwner():personalityOwner()),args.size()>1&&args[1]!="-"?args[1]:"",page);return;}
    if(cmd=="status"){const auto p=GetPolicy();Print("force scar=%s role=%s forgeChance=%.2f%%",ReadRecord(p.scar).name.data(),ReadRecord(p.role).name.data(),forgeChancePercent.load());Print("Cheat Death chance=%.2f (-1=native); consoleOverride=%u; delay/scar settings retained",cd::ChancePercent(),unsigned(cd::consoleChancePercent.load()!=-2.0f));return;}
    if(cmd=="cheatDeathChance"){
        try{if(args.size()!=2)throw 1;std::size_t end=0;const float value=std::stof(args[1],&end);
            if(end!=args[1].size() || !std::isfinite(value) || (value!=-1 && (value<0 || value>100)))throw 1;
            if(!cd::installed){Print("Cheat Death hooks unavailable; chance unchanged");return;}
            cd::consoleChancePercent.store(value);
            Print("Cheat Death chance=%.2f (-1=native); future eligible rolls, including forced-title tests; existing queued returns unchanged",value);
        }catch(...){Print("syntax: cheatDeathChance <-1|0..100>");}return;}
    if(cmd=="forgeChance" && args.size()==2){try{std::size_t end=0;float p=std::stof(args[1],&end);if(end!=args[1].size() || !std::isfinite(p)||p<0||p>100)throw 1;forgeChancePercent=p;Print("Forge Destroyer trial chance=%.2f%% for new ordinary enemy Orcs; native predicates retained",p);}catch(...){Print("expected 0..100");}return;}
    if(cmd=="forceCheatDeath" && args.size()==2 && args[1]=="off"){std::lock_guard<std::mutex> lock(policyMutex);forced={};Print("forced future returns disabled; already marked returns retain their pending title");return;}
    if((cmd!="spawnCaptain" && cmd!="forceCheatDeath") || args.size()<2 || args.size()>(cmd=="spawnCaptain"?4u:3u) || !NameToken(args[1])){Print("unknown command or arguments; type help");return;}
    if(cmd=="spawnCaptain"){
        const auto role=LookupRole(args[1].c_str());if(!AllowedRole(role)){Print("unknown/unsupported captain role: %s; try listTitles <filter>",args[1].c_str());return;}
        bool olog=DefaultOlog(role);Address personality=0;std::size_t next=2;
        if(next<args.size() && (args[next]=="orc" || args[next]=="olog")){olog=args[next]=="olog";++next;}
        if(next<args.size()){
            if(!NameToken(args[next])){Print("invalid personality name");return;}
            personality=LookupOwner(personalityOwner(),args[next].c_str());
            if(!AllowedPersonality(personality)){Print("unknown personality; try listPersonalities");return;}++next;}
        if(next!=args.size()){Print("syntax: spawnCaptain <Role> [orc|olog] [Personality]");return;}
        Spawn(role,olog,personality);return;
    }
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
inline bool Submit(std::string line){if(line.size()>255)return false;std::lock_guard<std::mutex> lock(commandMutex);
    if(commands.size()>=16)return false;commands.push_back(std::move(line));return true;}
inline void Tick(Address manager){
    if(!installed || At<Address>(cd::world(),0x30).value!=manager)return;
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
    if(ok){installed=false;vacate=nullptr;originalPersonalityPick=nullptr;creatingPersonality=0;personalityPicked=false;cd::consoleChancePercent.store(-2.0f);if(changedMode)SetConsoleMode(input,savedMode);changedMode=false;pending={};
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
    const auto removal=ResolveVacate();
    if(!removal){Print("install refused: seat-removal signature or owned preservation-hook state mismatch");return false;}
    if(!gateways[0].Create(reinterpret_cast<Address>(&Generate)) || !gateways[1].Create(reinterpret_cast<Address>(&Pick),false,true) || !gateways[2].Create(reinterpret_cast<Address>(&PickPersonality))){Remove();return false;}
    for(unsigned i=0;i<3;++i){const Address rva=i==2?0x1BDA7AC:(i?0x1BD7934:0xF859A0);
        hooks[i]=std::make_unique<PLH::x64Detour>(image+rva,gateways[i].entry,&trampolines[i]);
        if(!hooks[i]->hook()){hooks[i].reset();Remove();return false;}}
    originalGenerate=PLH::FnCast(trampolines[0],static_cast<GenerateFn>(nullptr));originalPick=PLH::FnCast(trampolines[1],static_cast<One>(nullptr));
    originalPersonalityPick=PLH::FnCast(trampolines[2],static_cast<PersonalityPickFn>(nullptr));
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
    stopping.store(false);installed=true;
    try{reader=std::thread(&InputLoop);}catch(...){Remove();return false;}
    Print("v14 installed; Empress chain damage and Fell Rider damage/stacking commands; forced-return death status; type help; commands run on game thread; Forge Destroyer trial=%.1f%%",forgeChancePercent.load());return true;
}
} // namespace sow::debug_commands
