#pragma once
#include "sow_cheat_death.hpp"
#include "sow_ring_might.hpp"

// Army-screen orders: retain the native predicates, assignment and job storage.
// Only transient query/iterator results change; member ranks and GameDB stay intact.
namespace sow::army_orders {
struct Config {bool leaderCommands=true;int ambusherLimit=6;bool diagnostics=false;};
inline Config config{};
inline bool installed=false;
inline Address image=0;
using PredicateFn=bool(__fastcall*)(Address,Address);
using ValidateFn=bool(__fastcall*)(Address,Address,Address,Address);
using GetterFn=Address(__fastcall*)(Address);
using ViewFn=Address(__fastcall*)(Address,Address);
using MemberFlagFn=bool(__fastcall*)(Address);
using HierarchyFn=bool(__fastcall*)(Address,Address,Address);
inline HierarchyFn originalHierarchy=nullptr;
using PositionFn=Address(__fastcall*)(Address,Address);
inline PositionFn resolvePosition=nullptr;
inline PredicateFn originalPredicate=nullptr;
inline ValidateFn originalValidate=nullptr;
inline GetterFn originalOverlord=nullptr,originalWarchief=nullptr;
inline ViewFn originalRows=nullptr,originalGroup=nullptr;
inline MemberFlagFn isFollower=nullptr,isOverlord=nullptr,isWarchief=nullptr;
inline std::array<std::unique_ptr<PLH::x64Detour>,7> hooks;
inline std::array<std::uint64_t,7> trampolines{};
inline std::array<QueryGateway,7> gateways;
inline bool AnyHook(){for(const auto& h:hooks)if(h)return true;return false;}
inline std::atomic<Address> lastUiMember{0},lastJobMember{0};
struct Scope {Address member=0,record=0;};
inline thread_local Scope uiScope{},jobScope{};
inline thread_local bool overlordRestriction=false;
struct RestoreScope {
    Scope& slot;Scope old;
    RestoreScope(Scope& s,Scope value):slot(s),old(s){slot=value;}
    ~RestoreScope(){slot=old;}
};
inline void Log(const char* message,Address member=0,bool force=false) {
    if(!force && !config.diagnostics)return;
    char line[320]{};std::snprintf(line,sizeof(line),"[ArmyOrders] %s member=%p\n",message,reinterpret_cast<void*>(member));
    OutputDebugStringA(line);if(GetConsoleWindow()){sow::console::Write(line);}
}
inline bool MainWorld() {
    const auto globals=At<Address>(image,0x26FFAA8);
    const auto system=At<Address>(globals.value,0x6C68);
    return globals.readable && globals.value && system.readable && system.value &&
        cheat_death::MainFaction(ReadRecord(At<Address>(system.value,0x1B8).value));
}
using WorldFn=bool(*)();inline WorldFn mainWorld=&MainWorld;
inline bool Eligible(Address member) {
    if(!member || !mainWorld() || !isFollower || !isOverlord || !isWarchief)return false;
    const auto flags=At<std::uint32_t>(member,0x508);
    if(!flags.readable || (flags.value&4) || !cheat_death::MainFaction(ReadRecord(At<Address>(member,0x178).value)))return false;
    return isFollower(member) && (isOverlord(member) || isWarchief(member));
}
inline bool FollowerPredicate(const Record& r) {
    return r.Named("IsAliveCaptainFollower") || r.Named("IsAliveCaptainOrWarchiefFollower");
}
inline bool PlayerJob(const Record& r) {
    return r.nameComplete && std::strncmp(r.name.data(),"PS_",3)==0;
}
inline bool __fastcall Predicate(Address member,Address record) {
    // This positive Overlord predicate belongs to an earlier failure rule.
    // Leave every other use (promotion, bodyguards, normal display) native.
    if(installed && config.leaderCommands && overlordRestriction &&
        ReadRecord(record).Named("IsAliveOverlordFollower") && Eligible(member)) {
        if(config.diagnostics && lastUiMember.exchange(member)!=member)
            Log("owned leader; Overlord-versus-nonfollower failure rule omitted",member);
        return false;
    }
    const bool allowed=installed && config.leaderCommands && FollowerPredicate(ReadRecord(record)) && Eligible(member);
    RestoreScope scope(uiScope,allowed?Scope{member,record}:Scope{});
    if(allowed && config.diagnostics && lastUiMember.exchange(member)!=member)
        Log("owned leader; captain-only UI rank clauses omitted",member);
    return originalPredicate(member,record);
}
inline bool __fastcall Hierarchy(Address context,Address position,Address record) {
    const bool previous=overlordRestriction;
    struct Restore {bool value;~Restore(){overlordRestriction=value;}}restore{previous};
    overlordRestriction=false;
    if(installed && config.leaderCommands && mainWorld() && resolvePosition &&
        ReadRecord(record).Named("CaptIsOverlordFollower_HLIsNotFollower")) {
        const auto target=resolvePosition(0,position);
        const auto flags=At<std::uint32_t>(target,0x508);
        // Do not turn this mission exception into permission to move an
        // Overlord into an empty/dead slot or to target another owned member.
        overlordRestriction=target && flags.readable && !(flags.value&4) &&
            cheat_death::MainFaction(ReadRecord(At<Address>(target,0x178).value)) &&
            !isFollower(target);
    }
    return originalHierarchy(context,position,record);
}
inline Address __fastcall Overlord(Address record) {
    return installed && uiScope.member && uiScope.record==record?0:originalOverlord(record);
}
inline Address __fastcall Warchief(Address record) {
    return installed && uiScope.member && uiScope.record==record?0:originalWarchief(record);
}
inline bool __fastcall Validate(Address context,Address member,Address job,Address output) {
    const bool allowed=installed && config.leaderCommands && PlayerJob(ReadRecord(job)) && Eligible(member);
    RestoreScope scope(jobScope,allowed?Scope{member,job}:Scope{});
    return originalValidate(context,member,job,output);
}
// Layout shared by native property views and iterators. The last eight bytes
// are current/end indices; all writes below are to the caller's transient view.
inline bool DirectView(Address output,Address record,unsigned count) {
    const auto owner=Read<Address>(output),data=At<Address>(output,8);
    const auto type=At<std::uint16_t>(output,0x18),size=At<std::uint16_t>(output,0x1A);
    const auto start=At<unsigned>(output,0x28),end=At<unsigned>(output,0x2C);
    const auto flags=At<std::uint8_t>(record,1);
    return record && owner.readable && owner.value==record && data.readable && data.value &&
        type.readable && (type.value&0xFF3F)==10 && size.readable && size.value==count &&
        start.readable && !start.value && end.readable && end.value==count && flags.readable && !(flags.value&0x10);
}
template<class T>inline void ViewWrite(Address output,std::size_t offset,T value){std::memcpy(reinterpret_cast<void*>(output+offset),&value,sizeof(value));}
inline Address __fastcall Rows(Address output,Address job) {
    const auto result=originalRows(output,job);
    if(!installed || !jobScope.member || jobScope.record!=job || result!=output || !DirectView(output,job,1))return result;
    const auto data=At<Address>(output,8).value;
    if(!ReadRecord(Read<Address>(data).value).Named("Captain"))return result;
    ViewWrite(output,0x1A,std::uint16_t(0));ViewWrite(output,0x2C,0u);
    if(config.diagnostics && lastJobMember.exchange(jobScope.member)!=jobScope.member)
        Log("owned leader; explicit player-job Captain row filter omitted",jobScope.member);
    return result;
}
struct Binding {Address group=0,owner=0;std::array<Address,20> jobs{};};
inline std::array<std::unique_ptr<const Binding>,3> bindingStorage;
inline std::array<std::atomic<const Binding*>,3> binding{};
inline std::array<std::atomic<unsigned>,3> groupStatus{};
inline std::mutex bindingMutex;
inline int GroupKind(const Record& record) {
    if(record.Named("AmbushGroup"))return 0;
    if(record.Named("BackupGroup"))return 1;
    if(record.Named("Backup2Group"))return 2;
    return -1;
}
inline constexpr const char* groupPrefixes[]{"PS_Ambusher_","PS_Backup_","PS_Backup2_"};
inline void GroupStatus(unsigned kind,unsigned status,Address group,Address view) {
    if(!config.diagnostics || groupStatus[kind].exchange(status)==status)return;
    char line[256]{};
    std::snprintf(line,sizeof(line),"group=%s status=%s nativeCount=%u flags=0x%02X configured=%d",
        ReadRecord(group).name.data(),status==1?"expanded":status==2?"unsupported-view":"record-resolution-failed",
        unsigned(At<std::uint16_t>(view,0x1A).value),unsigned(At<std::uint8_t>(group,1).value),config.ambusherLimit);
    Log(line);
}
inline Address LookupOwner(Address owner,const char* name) {
    const auto count=At<unsigned>(owner,0x28);
    const auto entries=At<Address>(owner,0x38);
    if(!owner || !count.readable || !count.value || count.value>1000000 || !entries.readable || !entries.value)return 0;
    using Hash=unsigned(__fastcall*)(const char*,Address,unsigned);
    using Find=Address(__fastcall*)(Address,const unsigned*,unsigned);
    const auto hash=reinterpret_cast<Hash>(image+0x423E70)(name,0,0);
    const auto found=reinterpret_cast<Find>(image+0x278540)(entries.value,&hash,count.value);
    return found && At<Address>(found,0x18).value==owner && ReadRecord(found).Named(name)?found:0;
}
using LookupFn=Address(*)(Address,const char*);inline LookupFn lookup=&LookupOwner;
inline const Binding* Bind(unsigned kind,Address group,Address output) {
    if(const auto* current=binding[kind].load())return current->group==group?current:nullptr;
    const auto data=At<Address>(output,8).value;
    const auto first=Read<Address>(data).value,second=Read<Address>(data+8).value;
    const auto owner=At<Address>(first,0x18).value;
    char firstName[32]{},secondName[32]{};
    std::snprintf(firstName,sizeof(firstName),"%s01",groupPrefixes[kind]);
    std::snprintf(secondName,sizeof(secondName),"%s02",groupPrefixes[kind]);
    if(!owner || At<Address>(second,0x18).value!=owner || !ReadRecord(first).Named(firstName) ||
        !ReadRecord(second).Named(secondName))return nullptr;
    Binding resolved;resolved.group=group;resolved.owner=owner;resolved.jobs[0]=first;resolved.jobs[1]=second;
    for(int i=2;i<config.ambusherLimit;++i) {
        char name[32]{};std::snprintf(name,sizeof(name),"%s%02d",groupPrefixes[kind],i+1);
        if(!(resolved.jobs[std::size_t(i)]=lookup(owner,name)))return nullptr;
    }
    std::lock_guard<std::mutex> lock(bindingMutex);
    auto& storage=bindingStorage[kind];
    if(!storage){storage=std::make_unique<const Binding>(resolved);binding[kind].store(storage.get());}
    return storage->group==group?storage.get():nullptr;
}
inline Address __fastcall Group(Address output,Address group) {
    const auto result=originalGroup(output,group);
    if(!installed || config.ambusherLimit<=2 || !mainWorld() || result!=output)return result;
    const int kind=GroupKind(ReadRecord(group));if(kind<0)return result;
    if(!DirectView(output,group,2)){GroupStatus(unsigned(kind),2,group,output);return result;}
    const auto* records=Bind(unsigned(kind),group,output);
    if(!records){GroupStatus(unsigned(kind),3,group,output);return result;}
    const auto data=At<Address>(output,8).value;
    if(Read<Address>(data).value!=records->jobs[0] || Read<Address>(data+8).value!=records->jobs[1] ||
        At<Address>(records->jobs[0],0x18).value!=records->owner){GroupStatus(unsigned(kind),3,group,output);return result;}
    GroupStatus(unsigned(kind),1,group,output);
    ViewWrite(output,8,reinterpret_cast<Address>(records->jobs.data()));
    ViewWrite(output,0x1A,static_cast<std::uint16_t>(config.ambusherLimit));
    ViewWrite(output,0x2C,static_cast<unsigned>(config.ambusherLimit));
    return result;
}
inline bool Remove() {
    bool ok=true;
    for(auto& hook:hooks)if(hook){if(!hook->unHook()){ok=false;continue;}hook.reset();}
    if(!ok)return false;
    for(auto& gate:gateways)ok=gate.Remove()&&ok;
    if(!ok)return false;
    installed=false;originalPredicate=nullptr;originalValidate=nullptr;originalOverlord=nullptr;originalWarchief=nullptr;
    originalRows=nullptr;originalGroup=nullptr;originalHierarchy=nullptr;resolvePosition=nullptr;
    for(unsigned i=0;i<binding.size();++i){binding[i].store(nullptr);bindingStorage[i].reset();groupStatus[i].store(0);}
    lastUiMember.store(0);lastJobMember.store(0);return true;
}
inline bool Install(Config settings={}) {
    if(installed)return false;for(const auto& h:hooks)if(h)return false;
    if(settings.ambusherLimit!=-1 && (settings.ambusherLimit<2 || settings.ambusherLimit>20))return false;
    config=settings;if(!config.leaderCommands && config.ambusherLimit<=2)return true;
    image=ring_might::Base();
    constexpr std::array<Address,7> rvas{0x189CC50,0x18AA56C,0x18B0140,0x18B051C,0x621834,0x797180,0x18AB270};
    constexpr std::array<std::array<unsigned char,12>,7> signatures{{
        {0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x7c,0x24,0x10,0x55,0x48},
        {0x48,0x89,0x5c,0x24,0x08,0x55,0x56,0x57,0x48,0x8b,0xec,0x48},
        {0x48,0x83,0xec,0x28,0x4c,0x8b,0xd1,0xe8,0x20,0x17,0,0},
        {0x48,0x83,0xec,0x28,0x4c,0x8b,0xd1,0xe8,0x40,0x14,0,0},
        {0x40,0x53,0xb8,0x40,0x10,0,0,0xe8,0x30,0x7c,0x51,0},
        {0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x7c,0x24,0x10,0x55,0x48},
        {0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x4c,0x24,0x08,0x55,0x56}}};
    const std::array<Address,7> callbacks{reinterpret_cast<Address>(&Group),reinterpret_cast<Address>(&Predicate),
        reinterpret_cast<Address>(&Overlord),reinterpret_cast<Address>(&Warchief),reinterpret_cast<Address>(&Validate),reinterpret_cast<Address>(&Rows),reinterpret_cast<Address>(&Hierarchy)};
    for(unsigned i=0;i<hooks.size();++i) {
        if((i==0 && config.ambusherLimit<=2) || (i!=0 && !config.leaderCommands))continue;
        if(Read<std::array<unsigned char,12>>(image+rvas[i]).value!=signatures[i] || !gateways[i].Create(callbacks[i])){Remove();return false;}
        hooks[i]=std::make_unique<PLH::x64Detour>(image+rvas[i],gateways[i].entry,&trampolines[i]);
        if(!hooks[i]->hook()){hooks[i].reset();Remove();return false;}
    }
    originalGroup=PLH::FnCast(trampolines[0],static_cast<ViewFn>(nullptr));
    originalPredicate=PLH::FnCast(trampolines[1],static_cast<PredicateFn>(nullptr));
    originalOverlord=PLH::FnCast(trampolines[2],static_cast<GetterFn>(nullptr));
    originalWarchief=PLH::FnCast(trampolines[3],static_cast<GetterFn>(nullptr));
    originalValidate=PLH::FnCast(trampolines[4],static_cast<ValidateFn>(nullptr));
    originalRows=PLH::FnCast(trampolines[5],static_cast<ViewFn>(nullptr));
    originalHierarchy=PLH::FnCast(trampolines[6],static_cast<HierarchyFn>(nullptr));
    isFollower=reinterpret_cast<MemberFlagFn>(image+0x16E094);
    isOverlord=reinterpret_cast<MemberFlagFn>(image+0x4FA75C);
    isWarchief=reinterpret_cast<MemberFlagFn>(image+0x4F91AC);
    resolvePosition=reinterpret_cast<PositionFn>(image+0x188CE30);
    installed=true;
    char line[160]{};std::snprintf(line,sizeof(line),"v2 installed; owned leader commands=%u; reinforcement limit=%d; Ambush/Backup/Backup2 groups; native assignments retained",
        unsigned(config.leaderCommands),config.ambusherLimit);Log(line,0,true);return true;
}
} // namespace sow::army_orders
