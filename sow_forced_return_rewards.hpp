#pragma once
#include "sow_cheat_death_recovery.hpp"
#include "sow_ring_might.hpp"
#include <limits>

// Forced returns use shipped deferred rewards, not a late title-only mutation.
namespace sow::forced_return_rewards {
namespace recovery=cheat_death_recovery;
struct Spec {const char* role;const char* reward;const char* delay;const char* scar;bool olog=false;bool eitherBody=false;};
// Generated/reviewed against the inspected GameDB; see FORCED-RETURN-REWARDS.md.
inline constexpr Spec specs[]{
    {"Role_Forsaken","ResReward_TransformRole_Forsaken","ResReward_TransformRole_Forsaken_Delay","Shamed",false},
    {"Role_NamelessOne","ResReward_TransformRole_Forsaken","ResReward_TransformRole_Forsaken_Delay","Shamed",false},
    {"Role_Beast","ResReward_TransformRole_Beast","ResReward_TransformRole_Beast_Delay","Burns",true},
    {"Role_Specter","ResReward_PinnicleScar_Specter","ResReward_PinnicleScar_Specter_Delay","Curse",false},
    {"Role_WraithTouched","ResReward_PinnicleScar_Specter","ResReward_PinnicleScar_Specter_Delay","Curse",false},
    {"Role_Stitch","ResReward_TransformRole_Stitch","ResReward_TransformRole_Stitch_Delay","HeadRemoved_Olog",true},
    {"Role_Unkillable","ResReward_PinnicleScar_Unkillable","ResReward_PinnicleScar_Unkillable_Delay","CutsHead",false},
    {"Role_PlagueBringer","ResReward_TransformRole_Blight","ResReward_TransformRole_Blight_Delay","Poison",false},
    {"Role_Poisoned","ResReward_TransformRole_Blight","ResReward_TransformRole_Blight_Delay","Poison",false},
    {"Role_Blight","ResReward_TransformRole_Blight","ResReward_TransformRole_Blight_Delay","Poison",false},
    {"Role_Infested","ResReward_TransformRole_Infested","Reward_FledFlies_TransformRole_Infested_Delay","Mauled",false},
    {"Role_OfTheFlies","ResReward_TransformRole_Infested","Reward_FledFlies_TransformRole_Infested_Delay","Mauled",false},
    {"Role_BagHead","ResReward_PinnicleScar_BagHead","ResReward_PinnicleScar_BagHead_Delay","Sack_Head",false},
    {"Role_Faceless","ResReward_PinnicleScar_BagHead","ResReward_PinnicleScar_BagHead_Delay","Sack_Head",false},
    {"Role_RazorJaw","ResReward_PinnicleScar_RazorJaw","ResReward_PinnicleScar_RazorJaw_Delay","MetalJaw_Helmet",false},
    {"Role_Jaws","ResReward_PinnicleScar_RazorJaw","ResReward_PinnicleScar_RazorJaw_Delay","MetalJaw_Helmet",false},
    {"Role_LockJaw","ResReward_PinnicleScar_RazorJaw","ResReward_PinnicleScar_RazorJaw_Delay","MetalJaw_Helmet",false},
    {"Role_Unashamed","Reward_TransformRole_UnashamedAmbush",nullptr,"Shamed",false},
    {"Role_Defaced","ResReward_PinnicleScar_Defaced","ResReward_PinnicleScar_Defaced_Delay","Facepeele",false},
    {"Role_BrokenShield","ResReward_ChangeRole_BrokenShield","ResReward_ChangeRole_BrokenShield_Delay","CutsHead",false},
    {"Role_FlameOfWar","ResReward_TransformRole_FlameOfWar","ResReward_TransformRole_FlameOfWar_Delay","Burns",false},
    {"Role_Hook","ResReward_ChangeRole_Hook","ResReward_ChangeRole_Hook_Delay","LeftArm_ClawProsthetic",false},
    {"Role_IronSkull","ResReward_PinnicleScar_IronSkull","ResReward_PinnicleScar_IronSkull_Delay","ExposedBrain",false},
    {"Role_Machine","ResReward_TransformRole_Machine","ResReward_TransformRole_Machine_Delay","ScarBookmark_Role_Machine",false},
    {"Role_Claw","ResReward_ChangeRole_Claw","ResReward_ChangeRole_Claw_Delay","ScarBookmark_Role_Claw",false},
    {"Role_Survivor","ResReward_ChangeRole_Survivor","ResReward_ChangeRole_Survivor_Delay","CutsHead",false,true},
    {"Role_SlashFace","ResReward_PinnicleScar_Slashface","ResReward_PinnicleScar_Slashface_Delay","CutsHead",true},
    {"Role_Immortal","ResReward_PinnicleScar_Slashface","ResReward_PinnicleScar_Slashface_Delay","CutsHead",true},
    {"Role_Burned","ResReward_PinnicleScar_Burned","ResReward_PinnicleScar_Burned_Delay","Burns",false},
    {"Role_Inflamed","ResReward_PinnicleScar_Burned","ResReward_PinnicleScar_Burned_Delay","Burns",false},
    {"Role_StormBringer","ResReward_ChangeRole_Stormbringer","ResReward_ChangeRole_Stormbringer_Delay","ScarBookmark_Role_Stormbringer",false},
};
inline const Spec* Find(const Record& role){for(const auto& s:specs)if(role.Named(s.role))return &s;return nullptr;}
using ApplyFn=void(__fastcall*)(Address,Address,Address,bool);
using CheckFn=bool(__fastcall*)(Address,Address);
using AppendFn=bool(__fastcall*)(Address,const Address*);
using One=Address(__fastcall*)(Address);
using ChooseFn=Address(__fastcall*)(Address,Address,Address);
using SelectFn=Address(__fastcall*)(Address,Address,Address,Address);
using HashFn=std::uint32_t(__fastcall*)(const char*,Address,unsigned);
inline Address image=0;inline bool installed=false;
inline ApplyFn apply=nullptr;inline CheckFn eligible=nullptr;inline AppendFn append=nullptr;
inline One originalConsume=nullptr,originalAmbush=nullptr,roleFilter=nullptr,rewardOnSpawn=nullptr;
inline SelectFn originalSelect=nullptr;inline ChooseFn originalChoose=nullptr;inline HashFn hashName=nullptr;
inline std::array<std::unique_ptr<PLH::x64Detour>,4> hooks;
inline std::array<QueryGateway,4> gateways;inline std::array<std::uint64_t,4> trampolines{};
inline void LogLine(const char* line){
    sow::console::Write(line);OutputDebugStringA(line);
    if(!cheat_death::config.diagnostics)return;
    std::lock_guard<std::mutex> lock(cheat_death::logMutex);
    char path[MAX_PATH]{};const auto length=GetTempPathA(MAX_PATH,path);constexpr char suffix[]="SoW-CheatDeath.log";
    if(length && length+sizeof(suffix)<=MAX_PATH){std::memcpy(path+length,suffix,sizeof(suffix));FILE* file=nullptr;
        if(fopen_s(&file,path,"a")==0&&file){std::fputs(line,file);std::fclose(file);}}
}
struct PreparationReport {std::array<char,384> detail{};};
inline thread_local PreparationReport* preparationReport=nullptr;
inline thread_local Address reportMember=0;
inline void Log(const char* event,Address member,const Spec* spec,const char* detail){
    if(preparationReport && reportMember==member)std::snprintf(preparationReport->detail.data(),preparationReport->detail.size(),"%s",detail);
    char line[1024]{};std::snprintf(line,sizeof(line),"[ForcedReturn] %s member=%p role=%s %s\n",event,reinterpret_cast<void*>(member),spec?spec->role:"<native>",detail);LogLine(line);
}
inline Address Lookup(const char* name){return name?ring_might::Lookup(0x2701C48,name):0;}
inline Address(*lookup)(const char*)=&Lookup;
struct List {std::array<unsigned char,0x28> record{};std::array<unsigned char,16> attribute{};Address value;
    explicit List(Address role):value(role){record[0]=record[1]=1;const auto hash=hashName("Roles",0,0);
        std::memcpy(attribute.data(),&hash,4);attribute[0xA]=10;attribute[0xC]=1;
        const auto attrs=reinterpret_cast<Address>(attribute.data()),data=reinterpret_cast<Address>(&value);
        std::memcpy(record.data()+8,&attrs,8);std::memcpy(record.data()+0x10,&data,8);}
    Address Ptr()const{return reinterpret_cast<Address>(record.data());}
};
struct Rewards {bool valid=false;Address begin=0,end=0;std::vector<Address> values;};
inline Rewards ReadRewards(Address member){
    Rewards out;const auto a=At<Address>(member,0x1C8),b=At<Address>(member,0x1D0);
    if(!a.readable || !b.readable || b.value<a.value || (!a.value && b.value) || (b.value-a.value)%8 || b.value-a.value>64*8)return out;
    out.begin=a.value;out.end=b.value;
    for(Address p=a.value;p<b.value;p+=8){const auto v=Read<Address>(p);if(!v.readable)return out;out.values.push_back(v.value);}
    const auto againBegin=At<Address>(member,0x1C8),againEnd=At<Address>(member,0x1D0);
    out.valid=againBegin.readable && againEnd.readable && againBegin.value==a.value && againEnd.value==b.value;return out;
}
inline bool Contains(const Rewards& r,Address value){return r.valid && std::find(r.values.begin(),r.values.end(),value)!=r.values.end();}
inline const Spec* RewardSpec(Address reward){const auto name=ReadRecord(reward);for(const auto& s:specs)if(name.Named(s.reward))return &s;return nullptr;}
struct Pending {recovery::Identity id{};Address member=0,role=0,reward=0;const Spec* spec=nullptr;};
inline std::array<Pending,32> pending{};inline std::mutex mutex;
inline bool Reserved(const recovery::Identity& id){std::lock_guard<std::mutex> lock(mutex);
    for(const auto& p:pending)if(p.member && recovery::Same(p.id,id))return true;return false;}
inline void Forget(const recovery::Identity& id){std::lock_guard<std::mutex> lock(mutex);for(auto& p:pending)if(recovery::Same(p.id,id))p={};}
inline bool Remember(const Pending& item){std::lock_guard<std::mutex> lock(mutex);
    for(auto& p:pending)if(p.member && recovery::Same(p.id,item.id)){p=item;return true;}
    for(auto& p:pending)if(!p.member){p=item;return true;}return false;}
inline Pending FindPending(Address member){std::lock_guard<std::mutex> lock(mutex);const auto id=recovery::Token(member);
    for(const auto& p:pending)if(p.member==member && recovery::Same(p.id,id))return p;return {};}
struct SelectionTrace {unsigned queries=0,duplicates=0,priorities=0;};
inline void LogSelection(const char* event,Address member,const Spec* spec,const char* detail,const SelectionTrace& trace){
    char text[768]{};std::snprintf(text,sizeof(text),"%s; queries=%u duplicateQueries=%u priorityQueries=%u",detail,trace.queries,trace.duplicates,trace.priorities);Log(event,member,spec,text);
}
struct Scope {Address member=0,role=0,filter=0,unashamed=0;SelectionTrace* trace=nullptr;};inline thread_local Scope scope{};
struct RestoreScope {Scope previous=scope;~RestoreScope(){scope=previous;}};
// Only explicit forced-return queries may reuse a title already indexed in the
// region (even a decapitated captain can remain indexed). Never alter the game
// roster or its context: filter that one role from a stack copy of the query.
// The same explicit scope ignores the old title's replacement priority; equal
// priority otherwise rejects a transformation before class/personality checks.
inline Address __fastcall Select(Address context,Address filter,Address probability,Address selected){
    if(!installed || !scope.member || !scope.role || scope.filter!=filter)return originalSelect(context,filter,probability,selected);
    const auto snapshot=Read<std::array<unsigned char,0x190>>(context);
    if(!snapshot.readable)return originalSelect(context,filter,probability,selected);
    auto copy=snapshot.value;Address begin=0,end=0,oldRole=0,personality=0,ai=0;
    std::memcpy(&begin,copy.data()+0x10,8);std::memcpy(&end,copy.data()+0x18,8);
    std::memcpy(&oldRole,copy.data()+0x158,8);std::memcpy(&personality,copy.data()+0x140,8);std::memcpy(&ai,copy.data()+0x138,8);
    if(oldRole!=At<Address>(scope.member,0x318).value || personality!=At<Address>(scope.member,0x270).value || ai!=At<Address>(scope.member,0x188).value ||
       end<begin || (!begin && end) || (end-begin)%8 || end-begin>8192*8)return originalSelect(context,filter,probability,selected);
    std::vector<Address> roles;bool found=false;
    for(Address at=begin;at<end;at+=8){const auto role=Read<Address>(at);if(!role.readable)return originalSelect(context,filter,probability,selected);
        if(role.value==scope.role)found=true;else roles.push_back(role.value);}
    std::int32_t priorPriority=0;std::memcpy(&priorPriority,copy.data()+0x180,4);
    const auto priorityFloor=(std::numeric_limits<std::int32_t>::min)();
    if(scope.trace){++scope.trace->queries;if(found)++scope.trace->duplicates;if(oldRole && priorPriority!=priorityFloor)++scope.trace->priorities;}
    if(!found && !oldRole)return originalSelect(context,filter,probability,selected);
    if(found){begin=reinterpret_cast<Address>(roles.data());end=begin+roles.size()*8;
        std::memcpy(copy.data()+0x10,&begin,8);std::memcpy(copy.data()+0x18,&end,8);}
    if(oldRole)std::memcpy(copy.data()+0x180,&priorityFloor,4);
    return originalSelect(reinterpret_cast<Address>(copy.data()),filter,probability,selected);
}
enum class Result {Unmapped,Queued,Rejected};
inline Result Prepare(Address member,Address role,Address scar,PreparationReport* report=nullptr){
    struct Capture {PreparationReport* previous=preparationReport;Address member=reportMember;
        ~Capture(){preparationReport=previous;reportMember=member;}} capture;
    preparationReport=report;reportMember=member;
    if(report){*report={};std::snprintf(report->detail.data(),report->detail.size(),"no mapped native transformation reward");}
    const auto* spec=Find(ReadRecord(role));if(!spec)return Result::Unmapped;
    if(!installed || !apply || !eligible || !append || !originalChoose || !hashName || !roleFilter || !rewardOnSpawn || !originalSelect){Log("rejected",member,spec,"native reward service unavailable; no late title override");return Result::Rejected;}
    const auto id=recovery::Token(member);const auto flags=At<std::uint64_t>(member,0x508),stored=At<Address>(member,0x348);
    const auto reward=lookup(spec->reward),delay=spec->delay?lookup(spec->delay):0;
    if(!id.seed || !cheat_death::MainMember(member) || !flags.readable || !(flags.value&16) || (flags.value&(1ull<<38)) ||
        !stored.readable || stored.value!=scar || !ReadRecord(reward).Named(spec->reward) ||
        (spec->delay && (!ReadRecord(delay).Named(spec->delay) || rewardOnSpawn(delay)!=reward))){Log("rejected",member,spec,"identity/accepted-scar/reward validation failed; no late title override");return Result::Rejected;}
    auto before=ReadRewards(member);if(!before.valid){Log("rejected",member,spec,"pending rewards unreadable");return Result::Rejected;}
    for(const auto r:before.values)if(r!=reward && RewardSpec(r)){Log("rejected",member,spec,"another native return transformation is already queued; retained");return Result::Rejected;}
    const Pending item{id,member,role,reward,spec};
    if(Contains(before,reward)){
        if(!Remember(item)){Log("rejected",member,spec,"tracking full; existing native reward retained");return Result::Rejected;}
        Log("already queued",member,spec,"native reward retained; no duplicate");return Result::Queued;
    }
    if(before.values.size()>=64){Log("rejected",member,spec,"pending rewards at bound");return Result::Rejected;}
    SelectionTrace trace;RestoreScope restore;scope={member,role,roleFilter(reward),0,&trace};
    if(!eligible(member,reward)){LogSelection("rejected",member,spec,"full reward prerequisites failed",trace);return Result::Rejected;}
    if(delay){scope.filter=roleFilter(delay);if(!eligible(member,delay)){LogSelection("rejected",member,spec,"delay reward prerequisites failed",trace);return Result::Rejected;}}
    List list(role);scope.filter=list.Ptr();
    if(originalChoose(cheat_death::world(),member,list.Ptr())!=role){LogSelection("rejected",member,spec,"requested variant fails native role picker; no late title override",trace);return Result::Rejected;}
    if(!Remember(item)){Log("rejected",member,spec,"tracking full; no reward queued");return Result::Rejected;}
    if(!recovery::Same(recovery::Token(member),id) || At<Address>(member,0x1C8).value!=before.begin || At<Address>(member,0x1D0).value!=before.end){Forget(id);Log("rejected",member,spec,"member/reward list changed before scheduling");return Result::Rejected;}
    // Delay rewards set the native transformation markers and append the full
    // reward. Unashamed has no delay record; queue its shipped reward directly.
    scope.filter=roleFilter(reward);
    if(delay)apply(member,delay,0,true);else if(!append(member+0x1C8,&reward)){Forget(id);Log("rejected",member,spec,"native append failed");return Result::Rejected;}
    const auto after=ReadRewards(member);
    bool preserved=after.valid && after.values.size()>=before.values.size();
    for(std::size_t i=0;preserved && i<before.values.size();++i)preserved=after.values[i]==before.values[i];
    if(!recovery::Same(recovery::Token(member),id) || !Contains(after,reward) || !preserved){Forget(id);Log("unconfirmed",member,spec,"native scheduling not confirmed; no rollback or late title override");return Result::Rejected;}
    LogSelection("queued",member,spec,spec->reward,trace);return Result::Queued;
}
inline Address __fastcall Choose(Address world,Address member,Address filter){
    if(installed && scope.member==member && scope.role && scope.filter==filter && world==cheat_death::world()){
        RestoreScope restore;List list(scope.role);scope.filter=list.Ptr();return originalChoose(world,member,list.Ptr());}
    return originalChoose(world,member,filter);
}
inline Address __fastcall Ambush(Address reward){
    // This reward normally starts a separate living-captain shame ambush. When
    // consumed as a pending spawn reward it is already inside the return spawn.
    if(installed && scope.member && scope.unashamed==reward)return 0;
    return originalAmbush(reward);
}
inline Address __fastcall Consume(Address member){
    SelectionTrace trace;RestoreScope restore;scope={};
    const auto id=recovery::Token(member);const auto rewards=ReadRewards(member);const auto p=FindPending(member);
    const Spec* observed=nullptr;Address unashamed=0;
    if(installed && rewards.valid && cheat_death::MainMember(member)){
        for(const auto r:rewards.values)if(const auto* s=RewardSpec(r)){
            observed=s;if(ReadRecord(r).Named("Reward_TransformRole_UnashamedAmbush"))unashamed=r;}
        if(observed){scope.member=member;scope.unashamed=unashamed;scope.trace=&trace;
            if(p.member && Contains(rewards,p.reward)){scope.role=p.role;scope.filter=roleFilter(p.reward);}}
    }
    const auto result=originalConsume(member);
    if(scope.member && recovery::Same(recovery::Token(member),id)){
        if(unashamed && ReadRecord(At<Address>(member,0x318).value).Named("Role_Unashamed")){
            const auto cleanup=lookup("Reward_Unashamed_RemoveAmbush");
            if(ReadRecord(cleanup).Named("Reward_Unashamed_RemoveAmbush"))apply(member,cleanup,0,false);
            else Log("cleanup unavailable",member,observed,"Unashamed marker cleanup not applied");}
        char line[1024]{};std::snprintf(line,sizeof(line),"[ForcedReturn] consumed member=%p requested=%s actual=%s personality=%s queries=%u duplicateQueries=%u priorityQueries=%u; native spawn continues\n",
            reinterpret_cast<void*>(member),p.spec?p.spec->role:"<native family>",ReadRecord(At<Address>(member,0x318).value).name.data(),ReadRecord(At<Address>(member,0x270).value).name.data(),trace.queries,trace.duplicates,trace.priorities);LogLine(line);
    }
    if(p.member)Forget(id);return result;
}
inline bool Remove(){
    bool ok=true;for(auto& h:hooks)if(h){if(!h->unHook()){ok=false;continue;}h.reset();}
    if(!ok)return false;for(auto& g:gateways)ok=g.Remove()&&ok;
    if(ok){installed=false;pending={};scope={};originalConsume=originalAmbush=roleFilter=rewardOnSpawn=nullptr;originalChoose=nullptr;originalSelect=nullptr;apply=nullptr;eligible=nullptr;append=nullptr;hashName=nullptr;}
    return ok;
}
inline bool Install(Address base){
    if(installed)return false;for(const auto& h:hooks)if(h)return false;image=base;
    struct Signature {Address rva;std::array<unsigned char,12> bytes;};
    constexpr Signature checks[]{
        {0x7A6118,{0x48,0x89,0x5c,0x24,0x18,0x55,0x56,0x57,0x48,0x8b,0xec,0x48}},
        {0x1B5AE88,{0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x6c,0x24,0x10,0x48,0x89}},
        {0x3502B4,{0x48,0x83,0xec,0x28,0x4c,0x8b,0xd1,0xe8,0x40,0,0,0}},
        {0x1BD8144,{0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10,0x48,0x89}},
        {0x3511F4,{0x48,0x89,0x5c,0x24,0x08,0x57,0x48,0x83,0xec,0x20,0x48,0x8b}},
        {0x105AEC,{0x48,0x8b,0xc4,0x48,0x89,0x58,0x10,0x48,0x89,0x70,0x18,0x48}},
        {0x115FF60,{0x48,0x83,0xec,0x28,0x4c,0x8b,0xc2,0xe8,0x70,0xba,0x5d,0xff}},
        {0x350084,{0x48,0x83,0xec,0x28,0x4c,0x8b,0xd1,0xe8,0x40,0,0,0}},
        {0x350490,{0x48,0x83,0xec,0x28,0x4c,0x8b,0xd1,0xe8,0x40,0,0,0}}};
    for(const auto& s:checks){const auto b=Read<std::array<unsigned char,12>>(image+s.rva);if(!b.readable || b.value!=s.bytes)return false;}
    const Address targets[]{reinterpret_cast<Address>(&Consume),reinterpret_cast<Address>(&Choose),reinterpret_cast<Address>(&Ambush),reinterpret_cast<Address>(&Select)};
    for(unsigned i=0;i<4;++i){if(!gateways[i].Create(targets[i])){Remove();return false;}
        hooks[i]=std::make_unique<PLH::x64Detour>(image+checks[i].rva,gateways[i].entry,&trampolines[i]);
        if(!hooks[i]->hook()){hooks[i].reset();Remove();return false;}}
    originalConsume=PLH::FnCast(trampolines[0],static_cast<One>(nullptr));originalChoose=PLH::FnCast(trampolines[1],static_cast<ChooseFn>(nullptr));
    originalAmbush=PLH::FnCast(trampolines[2],static_cast<One>(nullptr));
    originalSelect=PLH::FnCast(trampolines[3],static_cast<SelectFn>(nullptr));
    apply=reinterpret_cast<ApplyFn>(image+0x3511F4);eligible=reinterpret_cast<CheckFn>(image+0x105AEC);append=reinterpret_cast<AppendFn>(image+0x115FF60);
    roleFilter=reinterpret_cast<One>(image+0x350084);rewardOnSpawn=reinterpret_cast<One>(image+0x350490);hashName=reinterpret_cast<HashFn>(image+0x423E70);
    installed=true;return true;
}
} // namespace sow::forced_return_rewards
