#pragma once
#include "sow_query_gateway.hpp"
#include <polyhook2/Detour/x64Detour.hpp>
#include <polyhook2/Misc.hpp>
#include <memory>
#include <mutex>
#include <atomic>
#include <cstdarg>
#include <cstdio>
namespace sow::cheat_death {
struct Config {bool enabled=true;float delayMinutes=2.0f,chancePercent=100.0f;bool repeatSpecialScars=true,diagnostics=true;};
// Console commands need the interception points, not automatic tuning. Keep
// native sentinel values even when the user's test preset remains configured.
inline Config RuntimeConfig(bool tuning,bool commands,Config requested){
    requested.enabled=tuning || commands;
    if(!tuning){requested.delayMinutes=-1;requested.chancePercent=-1;requested.repeatSpecialScars=false;requested.diagnostics=false;}
    return requested;
}
inline Config config{};
// -2 means no console override; -1 explicitly selects native probability.
inline std::atomic<float> consoleChancePercent{-2.0f};
inline float ChancePercent(){const auto value=consoleChancePercent.load();return value==-2.0f?config.chancePercent:value;}
inline bool installed=false;
inline Address image=0;
inline std::mutex logMutex;
inline void Log(const char* fmt,...) {
    if(!config.diagnostics)return;
    char body[1024]{},line[1080]{};va_list args;va_start(args,fmt);vsnprintf(body,sizeof(body),fmt,args);va_end(args);
    std::snprintf(line,sizeof(line),"[CheatDeath] %s\n",body);
    std::lock_guard<std::mutex> lock(logMutex);OutputDebugStringA(line);
    if(GetConsoleWindow()){sow::console::Write(line);}
    char path[MAX_PATH]{};const auto length=GetTempPathA(MAX_PATH,path);constexpr char suffix[]="SoW-CheatDeath.log";
    if(length && length+sizeof(suffix)<=MAX_PATH){std::memcpy(path+length,suffix,sizeof(suffix));FILE* file=nullptr;
        if(fopen_s(&file,path,"a")==0&&file){std::fputs(line,file);std::fclose(file);}}
}
inline Address World(){return At<Address>(At<Address>(image,0x26FFAA8).value,0x6C68).value;}
using WorldFn=Address(*)();inline WorldFn world=&World;
inline bool MainFaction(const Record& record) {
    for(const auto* name:{"Faction_volcano","Faction_island","Faction_desert","Faction_MtnPass","Faction_snowMtn","Faction_desert_Real","Faction_MinasIthil"})if(record.Named(name))return true;
    return false;
}
inline bool MainCampaign(){const auto fs=world();return fs && MainFaction(ReadRecord(At<Address>(fs,0x1B8).value));}
inline bool MainMember(Address member){return member && MainCampaign() && MainFaction(ReadRecord(At<Address>(member,0x178).value));}
inline bool ReturnAmbush(const Record& r){return r.Named("CheatDeath_Ambush") || r.Named("CheatDeath_Betrayal") || r.Named("CheatDeath_Bleedout_Betrayal") || r.Named("CheatDeath_FollowerStillLoyal");}
inline bool TransformationAmbush(const Record& r){return r.Named("RoleTransformation_Ambush");}
inline bool RetryAmbush(const Record& r){return ReturnAmbush(r) || TransformationAmbush(r);}
inline bool SpecialRole(const Record& r){
    for(const auto* name:{"Role_Machine","Role_StormBringer","Role_FlameOfWar","Role_PlagueBringer",
        "Role_Infested","Role_Stitch","Role_Beast","Role_Unashamed","Role_Claw","Role_Hook"})if(r.Named(name))return true;
    return false;
}
struct ScarPolicy {const char* name;float firstWeight;};
inline constexpr ScarPolicy scarPolicy[]{{"Curse",1000.0f},{"Metal_Head",1000.0f},{"LeftArm_ClawProsthetic",1000.0f},{"BruisedEyes",1000.0f},{"Facepeele",1000.0f},{"Mauled",1000.0f},{"ScarBookmark_Role_Claw",10000.0f},{"Shamed",1000.0f},{"ExposedBrain",1000.0f},{"ScarBookmark_Role_Machine",10000.0f},{"MetalJaw_Helmet",1000.0f},{"DaggerHead",1000.0f},{"ScarBookmark_Role_Stormbringer",10000.0f},{"RightLeg_ClawProsthetic",1000.0f},{"EyeGouge",1000.0f},{"CutsHead",1000.0f},{"Sack_Head",1000.0f},{"Branded_Slave",1000.0f},{"AxeHead",1000.0f},{"Poison",1000.0f},{"Burns",1000.0f}};
inline float FirstScarWeight(const Record& r){for(const auto& p:scarPolicy)if(r.Named(p.name))return p.firstWeight;return 0;}
using RollFn=char(__fastcall*)(Address,Address,Address,Address);
using QueryFloat=float(__fastcall*)(Address);
using QueryLink=Address(__fastcall*)(Address);
using ScoreFn=int(__fastcall*)(Address,unsigned,unsigned);
using MarkFn=void(__fastcall*)(Address,Address,Address);
using ScarFn=Address(__fastcall*)(Address,Address,Address,unsigned);
using WeightFn=float(__fastcall*)(Address,Address);
using PairFn=Address(__fastcall*)(Address,Address);
using RoleFn=Address(__fastcall*)(Address,Address);
inline RollFn originalRoll=nullptr;inline QueryFloat originalChance=nullptr;
inline QueryLink includedMarkers=nullptr,excludedMarkers=nullptr;
inline ScoreFn originalScore=nullptr;inline MarkFn originalMark=nullptr;inline ScarFn originalScar=nullptr;
inline WeightFn originalWeight=nullptr;inline PairFn originalDelay=nullptr;inline RoleFn originalRoleUse=nullptr,originalSetRole=nullptr;
inline std::unique_ptr<PLH::x64Detour> rollHook,chanceHook,scoreHook,markHook,scarHook,weightHook,delayHook,roleUseHook,setRoleHook;
inline std::uint64_t rollTrampoline=0,chanceTrampoline=0,scoreTrampoline=0,markTrampoline=0,scarTrampoline=0,weightTrampoline=0,delayTrampoline=0,roleUseTrampoline=0,setRoleTrampoline=0;
inline QueryGateway chanceGateway,scoreGateway,weightGateway,delayGateway,roleUseGateway,setRoleGateway;
struct RollScope {Address member=0,death=0,entry=0;int score=0;bool scoreKnown=false,chanceSeen=false,specialEntry=false;float nativeChance=0,effectiveChance=0;};
inline thread_local RollScope roll{};
inline thread_local Address marking=0,scarWorld=0;
// Optional debug policies; populated by the console module, no extra detours.
inline char(*debugRoll)(Address,Address,char)=nullptr;
inline Address(*debugScar)(Address,Address,Address)=nullptr;
inline void(*debugMarked)(Address)=nullptr;
using QueueFn=char(__fastcall*)(Address,Address,Address);
inline QueueFn originalQueue=nullptr;
inline void(*onRejectedDeathRequest)(Address,Address,Address)=nullptr;
inline void(*onDeathMarkFinished)(Address)=nullptr;
inline thread_local Address retryingTransformation=0;
inline PairFn originalEvent=nullptr;
inline QueryLink originalDeathEvent=nullptr;
inline std::unique_ptr<PLH::x64Detour> queueHook,eventHook,deathEventHook;
inline std::uint64_t queueTrampoline=0,eventTrampoline=0,deathEventTrampoline=0;
inline QueryGateway queueGateway,eventGateway,deathEventGateway;
struct Handoff {unsigned deathEventReads=0,eventSubmissions=0,queueCalls=0;Address deathEvent=0;};
inline thread_local Handoff handoff{};
struct QueueState {bool valid=false;unsigned count=0,sameRegion=0,otherRegion=0;Address active=0;};
inline QueueState SnapshotQueue(Address manager,Address definition) {
    QueueState out;out.active=Read<Address>(manager).value;
    const auto begin=At<Address>(manager,0x338),end=At<Address>(manager,0x340);
    if(!begin.readable || !end.readable || end.value<begin.value || (end.value-begin.value)%8 || end.value-begin.value>4096 || (!begin.value && end.value))return out;
    out.valid=true;out.count=unsigned((end.value-begin.value)/8);
    const auto faction=At<Address>(world(),0x1B8).value;
    for(Address slot=begin.value;slot<end.value;slot+=8){
        const auto request=Read<Address>(slot);if(!request.readable){out.valid=false;break;}
        if(!request.value || At<Address>(request.value,0x20).value!=definition)continue;
        const auto requestFaction=At<Address>(request.value,0x18);if(!requestFaction.readable){out.valid=false;break;}
        ++(requestFaction.value==faction?out.sameRegion:out.otherRegion);
    }
    return out;
}
inline char __fastcall Queue(Address manager,Address definition,Address member) {
    const bool tracked=installed && config.diagnostics && MainCampaign() && (marking || RetryAmbush(ReadRecord(definition)));
    const auto flags=At<std::uint64_t>(member,0x508);
    const bool retryCandidate=installed && onRejectedDeathRequest && marking==member && member && MainMember(member) &&
        At<Address>(member,0x178).value==At<Address>(world(),0x1B8).value && RetryAmbush(ReadRecord(definition)) && flags.readable && (flags.value&16) && !(flags.value&4);
    const auto before=(tracked || retryCandidate)?SnapshotQueue(manager,definition):QueueState{};
    if(tracked && marking)++handoff.queueCalls;
    const auto answer=originalQueue(manager,definition,member);
    if(tracked){const auto after=SnapshotQueue(manager,definition);
        Log("queue-request ambush=%s member=%p marking=%p nativeReturn=%u active=%p queue=%u->%u sameRegion=%u->%u otherRegion=%u->%u readable=%u/%u; unchanged counts do not identify every rejection",
            ReadRecord(definition).name.data(),reinterpret_cast<void*>(member),reinterpret_cast<void*>(marking),unsigned(answer!=0),reinterpret_cast<void*>(after.active),before.count,after.count,before.sameRegion,after.sameRegion,before.otherRegion,after.otherRegion,unsigned(before.valid),unsigned(after.valid));}
    if(retryCandidate && before.valid && before.sameRegion+before.otherRegion>0)onRejectedDeathRequest(manager,definition,member);
    return answer;
}
inline Address __fastcall Event(Address fs,Address context) {
    const bool tracked=installed && config.diagnostics && marking;
    const auto event=tracked?At<Address>(context,0x20).value:0;
    if(tracked){++handoff.eventSubmissions;Log("death-event-submit member=%p event=%s processingBusy=%u",reinterpret_cast<void*>(marking),ReadRecord(event).name.data(),unsigned(At<std::uint8_t>(fs,0x208).value));}
    return originalEvent(fs,context);
}
inline Address __fastcall DeathEvent(Address death) {
    const auto answer=originalDeathEvent(death);
    if(installed && config.diagnostics && marking){++handoff.deathEventReads;handoff.deathEvent=answer;}
    return answer;
}
inline std::atomic<Address> lastWorld{0};inline std::atomic<unsigned> lastTotal{0};
inline int __fastcall Score(Address member,unsigned kind,unsigned which){const auto answer=originalScore(member,kind,which);
    if(installed && member==roll.member && kind==0 && which==0){roll.score=answer;roll.scoreKnown=true;}return answer;}
inline float __fastcall Chance(Address entry){
    const float native=originalChance(entry);
    if(!installed || !roll.member || !MainMember(roll.member))return native;
    float effective=native;const bool special=includedMarkers(entry)!=0 || excludedMarkers(entry)!=0;
    // The native caller checks included/excluded markers, follower status and
    // score range BEFORE querying Chance. Override the selected probability,
    // including marker-qualified and zero-valued entries; never force a match.
    const float percent=ChancePercent();
    if(percent>=0 && std::isfinite(native))effective=percent/100.0f;
    roll.entry=entry;roll.chanceSeen=true;roll.specialEntry=special;roll.nativeChance=native;roll.effectiveChance=effective;
    return effective;
}
inline char __fastcall Roll(Address member,Address death,Address third,Address fourth){
    struct Restore{RollScope previous=roll;~Restore(){roll=previous;}} restore;
    roll={};const bool tracked=installed && MainMember(member);if(tracked){roll.member=member;roll.death=death;}
    const auto fs=tracked?world():0;const auto total=At<unsigned>(fs,0x21C).value;
    if(tracked){const auto previousWorld=lastWorld.exchange(fs);const auto previous=lastTotal.exchange(total);
        if(previousWorld==fs && total<previous)Log("world-total-decreased previous=%u current=%u; source not established",previous,total);}
    auto answer=originalRoll(member,death,third,fourth);
    if(tracked && debugRoll)answer=debugRoll(member,death,answer);
    if(tracked)Log("decision member=%p role=%s death=%s total=%u self=%u score=%d scoreKnown=%u chanceRead=%u markerEntry=%u chance=%.4f->%.4f eligibleRollPassed=%u; false before chance can be eligibility/table rejection",
        reinterpret_cast<void*>(member),ReadRecord(At<Address>(member,0x318).value).name.data(),ReadRecord(death).name.data(),
        total,At<unsigned>(member,0x500).value,roll.score,unsigned(roll.scoreKnown),unsigned(roll.chanceSeen),unsigned(roll.specialEntry),roll.nativeChance,roll.effectiveChance,unsigned(answer!=0));
    return answer;
}
inline Address __fastcall Delay(Address output,Address definition){
    const auto answer=originalDelay(output,definition);
    const auto record=ReadRecord(definition);
    const bool deathTransformation=TransformationAmbush(record) && ((marking && MainMember(marking)) || retryingTransformation==definition);
    if(!installed || !MainCampaign() || (!ReturnAmbush(record) && !deathTransformation) || answer!=output)return answer;
    const auto before=Read<std::array<float,2>>(output);if(!before.readable)return answer;
    if(config.delayMinutes>=0){const std::array<float,2> value{config.delayMinutes,config.delayMinutes};std::memcpy(reinterpret_cast<void*>(output),value.data(),sizeof(value));}
    const auto after=Read<std::array<float,2>>(output);
    Log("return-delay ambush=%s minutes=%.3f..%.3f->%.3f..%.3f; earliest queue attempt, native ambush gates retained",ReadRecord(definition).name.data(),before.value[0],before.value[1],after.value[0],after.value[1]);return answer;
}
inline Address __fastcall Scar(Address fs,Address previousScar,Address death,unsigned repeats){
    struct Restore{Address previous=scarWorld;~Restore(){scarWorld=previous;}} restore;
    scarWorld=installed && marking && MainMember(marking)?fs:0;
    auto answer=originalScar(fs,previousScar,death,repeats);
    if(scarWorld && debugScar)answer=debugScar(marking,death,answer);
    if(scarWorld)Log("scar-selected member=%p death=%s previous=%s selected=%s self=%u; null means no available scar",reinterpret_cast<void*>(marking),ReadRecord(death).name.data(),ReadRecord(previousScar).name.data(),ReadRecord(answer).name.data(),repeats);
    return answer;
}
struct ScarEntry {bool valid=false;float weight=0;unsigned uses=0;};
inline ScarEntry ReadScarEntry(Address fs,Address record){
    const auto begin=At<Address>(fs,0x128);const auto count=At<unsigned>(fs,0x130);const auto owner=At<Address>(fs,0x138);
    if(!begin.readable || !count.readable || !owner.readable || !owner.value || count.value>256 || owner.value!=At<Address>(record,0x18).value)return {};
    for(unsigned i=0;i<count.value;++i){const auto entry=begin.value+Address(i)*24;
        if(Read<Address>(entry).value==record && At<Address>(entry,8).value==record){const auto value=At<float>(entry,16);const auto uses=At<unsigned>(entry,20);
            if(value.readable && uses.readable && std::isfinite(value.value))return {true,value.value,uses.value};}}
    return {};
}
inline float __fastcall Weight(Address fs,Address record){
    const auto native=originalWeight(fs,record);if(!installed || fs!=scarWorld || !marking)return native;
    const auto entry=ReadScarEntry(fs,record);float effective=native;const auto first=FirstScarWeight(ReadRecord(record));
    if(config.repeatSpecialScars && entry.valid && entry.weight==native && first>0 && native>=0 && std::isfinite(native))effective=first;
    Log("scar-candidate member=%p scar=%s uses=%u cacheValid=%u weight=%.6g->%.6g",reinterpret_cast<void*>(marking),ReadRecord(record).name.data(),entry.uses,unsigned(entry.valid),native,effective);return effective;
}
struct RoleSeen{Address role=0;unsigned uses=0;bool changed=false;};
inline std::mutex seenMutex;inline std::array<RoleSeen,64> roleSeen{};
inline bool NewRoleObservation(Address role,unsigned uses,bool changed){std::lock_guard<std::mutex> lock(seenMutex);
    for(auto& s:roleSeen)if(s.role==role){if(s.uses==uses && s.changed==changed)return false;s={role,uses,changed};return true;}
    for(auto& s:roleSeen)if(!s.role){s={role,uses,changed};return true;}return false;}
// Private read-only replacement for only the role picker's uses/reduction pair.
// The native role setter/loader must receive the original writable cache entry.
alignas(8) inline constexpr std::array<std::uint32_t,2> noRolePenalty{0,0};
inline Address __fastcall RoleUse(Address table,Address role,Address caller){
    const auto native=originalRoleUse(table,role);
    if(!installed || caller!=image+0x1BD827C || !MainCampaign() || table!=world()+0xB0 || !native || !SpecialRole(ReadRecord(role)))return native;
    const auto uses=Read<unsigned>(native);const auto reduction=At<float>(native,4);
    if(!uses.readable || !reduction.readable || !std::isfinite(reduction.value) || reduction.value<0)return native;
    const bool changed=config.repeatSpecialScars && uses.value>0;
    if(NewRoleObservation(role,uses.value,changed))Log("role-candidate role=%s uses=%u penaltyPerUse=%.3f ignored=%u; other predicates/weights retained; member may be asynchronous",ReadRecord(role).name.data(),uses.value,reduction.value,unsigned(changed));
    return changed?reinterpret_cast<Address>(noRolePenalty.data()):native;
}
inline Address __fastcall SetRole(Address member,Address role){
    const bool tracked=installed && MainMember(member) && (marking==member || At<unsigned>(member,0x500).value>0);
    const auto previous=tracked?At<Address>(member,0x318).value:0;
    const auto answer=originalSetRole(member,role);
    if(tracked)Log("role-applied member=%p requested=%s previous=%s current=%s",reinterpret_cast<void*>(member),ReadRecord(role).name.data(),ReadRecord(previous).name.data(),ReadRecord(At<Address>(member,0x318).value).name.data());
    return answer;
}
inline void __fastcall Mark(Address member,Address death,Address third){
    struct Restore{Address previous=marking;Handoff previousHandoff=handoff;~Restore(){marking=previous;handoff=previousHandoff;}} restore;
    marking=installed && MainMember(member)?member:0;handoff={};
    originalMark(member,death,third);
    if(marking && onDeathMarkFinished)onDeathMarkFinished(member);
    if(marking && debugMarked)debugMarked(member);
    if(marking && config.diagnostics)Log("death-handoff member=%p eventReads=%u event=%s submissions=%u queueCalls=%u; marking is separate from scheduling",reinterpret_cast<void*>(marking),handoff.deathEventReads,ReadRecord(handoff.deathEvent).name.data(),handoff.eventSubmissions,handoff.queueCalls);
    if(marking)Log("mark-finished member=%p death=%s self=%u total=%u pending=%u storedScar=%s",reinterpret_cast<void*>(member),ReadRecord(death).name.data(),At<unsigned>(member,0x500).value,At<unsigned>(world(),0x21C).value,unsigned((At<std::uint64_t>(member,0x508).value&(1ull<<4))!=0),ReadRecord(At<Address>(member,0x348).value).name.data());
}
inline bool Remove(){installed=false;onRejectedDeathRequest=nullptr;onDeathMarkFinished=nullptr;bool ok=true;
    for(auto* h:{&queueHook,&eventHook,&deathEventHook,&rollHook,&chanceHook,&scoreHook,&markHook,&scarHook,&weightHook,&delayHook,&roleUseHook,&setRoleHook}){
        if(*h && !(*h)->unHook()){ok=false;continue;}h->reset();}
    if(ok){const bool a=chanceGateway.Remove(),b=scoreGateway.Remove(),c=weightGateway.Remove(),d=delayGateway.Remove(),e=roleUseGateway.Remove(),f=setRoleGateway.Remove();const bool g=queueGateway.Remove(),h=eventGateway.Remove(),i=deathEventGateway.Remove();ok=a&&b&&c&&d&&e&&f&&g&&h&&i;}
    if(ok){originalRoll=nullptr;originalChance=nullptr;originalScore=nullptr;originalMark=nullptr;originalScar=nullptr;originalWeight=nullptr;originalDelay=nullptr;originalRoleUse=nullptr;originalSetRole=nullptr;includedMarkers=nullptr;excludedMarkers=nullptr;originalQueue=nullptr;originalEvent=nullptr;originalDeathEvent=nullptr;}
    {std::lock_guard<std::mutex> lock(seenMutex);roleSeen={};}lastWorld=0;lastTotal=0;return ok;
}
inline bool Valid(const Config& c){return std::isfinite(c.delayMinutes) && (c.delayMinutes==-1 || (c.delayMinutes>=0 && c.delayMinutes<=1440)) && std::isfinite(c.chancePercent) && (c.chancePercent==-1 || (c.chancePercent>=0 && c.chancePercent<=100));}
inline bool Install(Config settings={}){
    if(installed || queueHook || eventHook || deathEventHook || rollHook || chanceHook || scoreHook || markHook || scarHook || weightHook || delayHook || roleUseHook || setRoleHook || !Valid(settings))return false;
    config=settings;if(!config.enabled)return true;image=reinterpret_cast<Address>(GetModuleHandleW(nullptr));
    struct Signature{Address rva;std::array<unsigned char,12> bytes;};
    constexpr Signature signatures[]{
        {0x6DBD4C,{0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x74,0x24,0x20,0x55,0x57}},
        {0x6DC504,{0x48,0x83,0xec,0x28,0x4c,0x8b,0xd1,0xe8,0x44,0,0,0}},
        {0x595364,{0x48,0x8b,0x89,0x50,0x01,0,0,0x41,0x8b,0xc0,0x44,0x8b}},
        {0x1BC5D44,{0x48,0x8b,0xc4,0x48,0x89,0x58,0x10,0x48,0x89,0x70,0x20,0x4c}},
        {0x1B5AA00,{0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x18,0x48,0x89}},
        {0x1B5C97C,{0x48,0x83,0xec,0x28,0x4c,0x8b,0xc2,0x4c,0x8b,0xc9,0x48,0x85}},
        {0x6DE0E0,{0x40,0x53,0x48,0x83,0xec,0x30,0x48,0x8b,0xd9,0xe8,0x62,0}},
        {0x1B5C18C,{0x48,0x83,0xec,0x28,0x4c,0x8b,0xc2,0x4c,0x8b,0xc9,0x48,0x85}},
        {0x1BC63F8,{0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x48,0x89}},
        {0x6DC1C4,{0x48,0x83,0xec,0x28,0x4c,0x8b,0xd1,0xe8,0x40,0,0,0}},
        {0x6DC348,{0x48,0x83,0xec,0x28,0x4c,0x8b,0xd1,0xe8,0x40,0,0,0}}};
    for(const auto& s:signatures)if(Read<std::array<unsigned char,12>>(image+s.rva).value!=s.bytes)return false;
    if(!chanceGateway.Create(reinterpret_cast<Address>(&Chance),true) || !scoreGateway.Create(reinterpret_cast<Address>(&Score)) || !weightGateway.Create(reinterpret_cast<Address>(&Weight),true) || !delayGateway.Create(reinterpret_cast<Address>(&Delay)) || !roleUseGateway.Create(reinterpret_cast<Address>(&RoleUse),false,true) || !setRoleGateway.Create(reinterpret_cast<Address>(&SetRole))){Remove();return false;}
    const auto hook=[&](auto& slot,Address rva,Address callback,std::uint64_t& trampoline,auto& original){
        slot=std::make_unique<PLH::x64Detour>(image+rva,callback,&trampoline);if(!slot->hook()){slot.reset();return false;}original=PLH::FnCast(trampoline,original);return true;};
    if(!hook(rollHook,0x6DBD4C,reinterpret_cast<Address>(&Roll),rollTrampoline,originalRoll) ||
       !hook(chanceHook,0x6DC504,chanceGateway.entry,chanceTrampoline,originalChance) ||
       !hook(scoreHook,0x595364,scoreGateway.entry,scoreTrampoline,originalScore) ||
       !hook(markHook,0x1BC5D44,reinterpret_cast<Address>(&Mark),markTrampoline,originalMark) ||
       !hook(scarHook,0x1B5AA00,reinterpret_cast<Address>(&Scar),scarTrampoline,originalScar) ||
       !hook(weightHook,0x1B5C97C,weightGateway.entry,weightTrampoline,originalWeight) ||
       !hook(delayHook,0x6DE0E0,delayGateway.entry,delayTrampoline,originalDelay) ||
       !hook(roleUseHook,0x1B5C18C,roleUseGateway.entry,roleUseTrampoline,originalRoleUse) ||
       !hook(setRoleHook,0x1BC63F8,setRoleGateway.entry,setRoleTrampoline,originalSetRole)){Remove();return false;}
    constexpr Signature queueSignature{0x6DDCB8,{0x4c,0x89,0x44,0x24,0x18,0x48,0x89,0x54,0x24,0x10,0x55,0x53}};
    if(Read<std::array<unsigned char,12>>(image+queueSignature.rva).value!=queueSignature.bytes ||
        !queueGateway.Create(reinterpret_cast<Address>(&Queue)) || !hook(queueHook,queueSignature.rva,queueGateway.entry,queueTrampoline,originalQueue)){Remove();return false;}
    if(config.diagnostics){
        constexpr Signature diagnosticsSignatures[]{
            {0x40C0AC,{0x48,0x89,0x5c,0x24,0x08,0x57,0x48,0x81,0xec,0x80,0,0}},
            {0x1BBC468,{0x48,0x83,0xec,0x28,0x4c,0x8b,0xd1,0xe8,0x34,0x0e,0,0}}};
        bool ready=true;for(const auto& sig:diagnosticsSignatures)ready=ready && Read<std::array<unsigned char,12>>(image+sig.rva).value==sig.bytes;
        if(!ready || !eventGateway.Create(reinterpret_cast<Address>(&Event)) || !deathEventGateway.Create(reinterpret_cast<Address>(&DeathEvent)) ||
            !hook(eventHook,0x40C0AC,eventGateway.entry,eventTrampoline,originalEvent) ||
            !hook(deathEventHook,0x1BBC468,deathEventGateway.entry,deathEventTrampoline,originalDeathEvent)){Remove();return false;}
    }
    includedMarkers=reinterpret_cast<QueryLink>(image+0x6DC1C4);excludedMarkers=reinterpret_cast<QueryLink>(image+0x6DC348);
    installed=true;Log("v4 installed; selected-entry chance includes marker entries; deferred duplicate retry available; main campaign only; delayMinutes=%.3f chancePercent=%.3f repeatScars=%u; native eligibility and ambush gates retained",config.delayMinutes,config.chancePercent,unsigned(config.repeatSpecialScars));return true;
}
} // namespace sow::cheat_death
