#pragma once
#include "sow_cheat_death.hpp"
#include "sow_ring_might.hpp"
#include <cwchar>

namespace sow::cheat_death_recovery {
namespace cd=cheat_death;
struct Identity {Address seed=0,value=0,faction=0;};
struct Pending {Address member=0,definition=0,scar=0;Identity id{};unsigned returns=0,attempts=0;bool legacy=false,wasPending=false,awaitingMark=false;};
struct Entry {unsigned long long seed=0,identity=0;unsigned returns=0;char role[64]{},scar[64]{},faction[64]{},ambush[64]{};};
inline std::array<Pending,32> pending{};
inline std::mutex mutex;
inline bool installed=false,keyDown=false;
inline bool automaticRecovery=true;
inline thread_local bool polling=false;
inline ULONGLONG nextPoll=0;
inline QueryGateway tickGateway;
inline std::unique_ptr<PLH::x64Detour> tickHook;
inline std::uint64_t tickTrampoline=0;
inline cd::QueryLink originalTick=nullptr;
inline void(*debugTick)(Address)=nullptr;
using FlagFn=void(__fastcall*)(Address,unsigned,bool);
inline FlagFn setFlag=nullptr;
inline bool NativeEnabled(){const auto value=At<std::uint8_t>(cd::image,0x267D598);return value.readable && value.value!=0;}
inline bool(*nativeEnabled)()=&NativeEnabled;
inline Identity Token(Address member){const auto token=At<std::array<Address,3>>(member,0x168);return token.readable?Identity{token.value[0],token.value[1],token.value[2]}:Identity{};}
inline bool Same(const Identity& a,const Identity& b){return a.seed && a.seed==b.seed && a.value==b.value && a.faction==b.faction;}
inline Address Resolve(const Identity& id){
    const auto fs=cd::world();if(!fs || !id.seed || !id.faction || !cd::MainCampaign())return 0;
    const auto faction=At<Address>(fs,0x1B8),slots=At<Address>(fs,0x98),owner=At<Address>(fs,0xA8);const auto count=At<unsigned>(fs,0xA0);
    if(!faction.readable || faction.value!=id.faction || !slots.readable || !slots.value || !owner.readable || !owner.value || !count.readable || count.value>4096 || At<Address>(id.faction,0x18).value!=owner.value)return 0;
    Address pool=0;unsigned matches=0;
    for(unsigned i=0;i<count.value;++i){const auto entry=slots.value+Address(i)*0x290;if(Read<Address>(entry).value==id.faction){pool=At<Address>(entry,0x28).value;++matches;}}
    if(matches!=1 || !pool)return 0;
    const auto begin=At<Address>(pool,0x18),end=At<Address>(pool,0x20);
    if(!begin.readable || !end.readable || !begin.value || end.value<begin.value || (end.value-begin.value)%8 || (end.value-begin.value)/8>8192)return 0;
    const auto index=static_cast<unsigned>(id.value>>32);if(index>=(end.value-begin.value)/8)return 0;
    const auto member=Read<Address>(begin.value+Address(index)*8);
    return member.readable && member.value && Same(Token(member.value),id)?member.value:0;
}
inline bool Queued(Address manager,Address definition,const Identity& id){
    const auto begin=At<Address>(manager,0x338),end=At<Address>(manager,0x340);
    if(!begin.readable || !end.readable || end.value<begin.value || (end.value-begin.value)%8 || end.value-begin.value>4096 || (!begin.value && end.value))return false;
    for(Address slot=begin.value;slot<end.value;slot+=8){const auto request=Read<Address>(slot).value;
        if(request && At<Address>(request,0x20).value==definition && At<Address>(request,0x28).value==id.faction && At<unsigned>(request,0x30).value==static_cast<unsigned>(id.value>>32))return true;}
    return false;
}
inline bool Store(const Pending& item){std::lock_guard<std::mutex> lock(mutex);
    for(const auto& p:pending)if(p.member && Same(p.id,item.id) && p.definition==item.definition)return true;
    for(auto& p:pending)if(!p.member){p=item;return true;}return false;
}
inline void Remember(Address manager,Address definition,Address member){
    if(!installed || polling || !cd::RetryAmbush(ReadRecord(definition)))return;
    const auto id=Token(member);if(!id.seed || Queued(manager,definition,id))return;
    Pending item{member,definition,At<Address>(member,0x348).value,id,At<unsigned>(member,0x500).value,0,false,true};
    item.awaitingMark=cd::TransformationAmbush(ReadRecord(definition));
    if(Store(item))cd::Log("deferred-request remembered member=%p ambush=%s; waiting for final dead flag",reinterpret_cast<void*>(member),ReadRecord(definition).name.data());
}

// The transformation event can consume/clear the scar before native marking
// returns. Snapshot that completed state, without changing the native member.
inline void MarkFinished(Address member){
    if(!installed)return;
    const auto id=Token(member);const auto scar=At<Address>(member,0x348);
    const auto flags=At<std::uint64_t>(member,0x508);const auto count=At<unsigned>(member,0x500);
    std::lock_guard<std::mutex> lock(mutex);
    for(auto& p:pending)if(p.member==member && p.awaitingMark && Same(p.id,id)){
        if(!scar.readable || !flags.readable || !(flags.value&16) || !count.readable || count.value!=p.returns ||
            (scar.value && scar.value!=p.scar)){cd::Log("deferred transformation dropped after marking; identity/state changed member=%p",reinterpret_cast<void*>(member));p={};continue;}
        p.scar=scar.value;p.awaitingMark=false;
        cd::Log("deferred transformation finalized member=%p scar=%s; waiting for final dead flag",reinterpret_cast<void*>(member),p.scar?ReadRecord(p.scar).name.data():"<cleared>");
    }
}
enum class Result {Wait,Done,Invalid,Retry};
inline Result Process(Pending& p,Address manager){
    const auto member=Resolve(p.id);if(!member || member!=p.member)return Result::Invalid;
    if(p.awaitingMark)return Result::Wait;
    const auto flags=At<std::uint64_t>(member,0x508);const auto scar=At<Address>(member,0x348);const auto returns=At<unsigned>(member,0x500);
    if(!flags.readable || !scar.readable || scar.value!=p.scar || !returns.readable || returns.value!=p.returns)return Result::Invalid;
    if(Queued(manager,p.definition,p.id))return Result::Done;
    const bool transformation=cd::TransformationAmbush(ReadRecord(p.definition));
    if(!p.legacy && !(flags.value&16))return Result::Invalid;
    if(!(flags.value&4))return p.legacy?Result::Invalid:Result::Wait;
    if((!p.scar ? !transformation : !ReadRecord(p.scar).nameComplete) || !cd::RetryAmbush(ReadRecord(p.definition)) || !cd::originalQueue || !setFlag)return Result::Invalid;
    if(!cd::SnapshotQueue(manager,p.definition).valid)return Result::Wait;
    if(!nativeEnabled() || Read<Address>(manager).value || !At<std::uint8_t>(manager,0x368).value || !At<std::uint8_t>(manager,0x369).value || At<std::uint8_t>(manager,0x36B).value)return Result::Wait;
    const bool wasPending=(flags.value&16)!=0;
    if(!wasPending)setFlag(member,4,true);
    {struct Restore{Address previous=cd::retryingTransformation;~Restore(){cd::retryingTransformation=previous;}}restore;
        if(transformation)cd::retryingTransformation=p.definition;
        cd::originalQueue(manager,p.definition,member);}++p.attempts;
    const bool accepted=Queued(manager,p.definition,p.id);
    if(!accepted && !wasPending && Same(Token(member),p.id) && At<unsigned>(member,0x500).value==p.returns && At<Address>(member,0x348).value==p.scar)setFlag(member,4,false);
    cd::Log("%s member=%p role=%s queued=%u attempt=%u scar=%s ambush=%s; counts retained",p.legacy?"recovery-request":"deferred-request",reinterpret_cast<void*>(member),ReadRecord(At<Address>(member,0x318).value).name.data(),unsigned(accepted),p.attempts,p.scar?ReadRecord(p.scar).name.data():"<cleared>",ReadRecord(p.definition).name.data());
    return accepted?Result::Done:p.attempts>=10?Result::Invalid:Result::Retry;
}
inline bool Parse(FILE* file,std::array<Entry,8>& entries,unsigned& parsed){
    parsed=0;
    char line[400]{};unsigned count=0;
    while(std::fgets(line,sizeof(line),file)){
        if(line[0]=='#' || line[0]=='\n' || line[0]=='\r')continue;
        if(count>=entries.size() || (!std::strchr(line,'\n') && !std::feof(file)))return false;
        auto& e=entries[count];char extra[2]{};
        const int fields=sscanf_s(line,"%llx %llx %u %63s %63s %63s %63s %1s",&e.seed,&e.identity,&e.returns,e.role,unsigned(sizeof(e.role)),e.scar,unsigned(sizeof(e.scar)),e.faction,unsigned(sizeof(e.faction)),e.ambush,unsigned(sizeof(e.ambush)),extra,unsigned(sizeof(extra)));
        if((fields!=6 && fields!=7) || !e.seed || !e.returns)return false;
        if(fields==7 && std::strcmp(e.ambush,"CheatDeath_Ambush") && std::strcmp(e.ambush,"CheatDeath_Betrayal") &&
            std::strcmp(e.ambush,"CheatDeath_Bleedout_Betrayal") && std::strcmp(e.ambush,"CheatDeath_FollowerStillLoyal") && std::strcmp(e.ambush,"RoleTransformation_Ambush"))return false;
        for(unsigned i=0;i<count;++i)if(entries[i].seed==e.seed && entries[i].identity==e.identity)return false;
        ++count;
    }
    parsed=count;return count>0 && !std::ferror(file);
}
inline bool Match(const Entry& entry,Address faction,Pending& output,Address definition){
    if(!ReadRecord(faction).Named(entry.faction))return false;
    Identity id{Address(entry.seed),Address(entry.identity),faction};const auto member=Resolve(id);if(!member)return false;
    const auto flags=At<std::uint64_t>(member,0x508);const auto returns=At<unsigned>(member,0x500);const auto scar=At<Address>(member,0x348);
    const bool transformation=cd::TransformationAmbush(ReadRecord(definition));
    if(!flags.readable || !(flags.value&4) || !returns.readable || returns.value!=entry.returns || !scar.readable ||
        (!std::strcmp(entry.scar,"-") ? (!transformation || scar.value!=0) : !ReadRecord(scar.value).Named(entry.scar)) ||
        !ReadRecord(At<Address>(member,0x318).value).Named(entry.role))return false;
    output={member,definition,scar.value,id,returns.value,0,true,(flags.value&16)!=0};return true;
}
inline bool Claim(const wchar_t* path,const std::array<Pending,8>& items,unsigned entryCount){
    if(!entryCount || entryCount>items.size())return false;
    std::lock_guard<std::mutex> lock(mutex);unsigned free=0;for(const auto& p:pending)free+=!p.member;
    if(free<entryCount){cd::Log("recovery backlog full; no changes");return false;}
    for(unsigned i=0;i<entryCount;++i)for(const auto& item:pending)if(item.member && Same(item.id,items[i].id)){cd::Log("recovery identity already tracked; no changes");return false;}
    wchar_t claimed[MAX_PATH]{};if(wcscpy_s(claimed,path) || wcscat_s(claimed,L".claimed"))return false;
    // Claim before any game change; never overwrite an earlier claim or replay on restart.
    if(!MoveFileW(path,claimed)){cd::Log("recovery file could not be claimed; no changes; error=%lu",GetLastError());return false;}
    for(unsigned i=0;i<entryCount;++i)for(auto& item:pending)if(!item.member){item=items[i];break;}
    cd::Log("recovery manifest claimed; %u verified dead captains scheduled for native queue submission",entryCount);
    return true;
}
inline void RecoveryFile(){
    wchar_t path[MAX_PATH]{};const auto size=GetModuleFileNameW(nullptr,path,MAX_PATH);if(!size || size>=MAX_PATH)return;
    auto* slash=std::wcsrchr(path,L'\\');if(!slash)return;slash[1]=0;
    wchar_t base[MAX_PATH]{};if(wcscpy_s(base,path) || wcscat_s(path,L"plugins\\SoW-CheatDeath-recover-transform-once.txt"))return;
    FILE* file=nullptr;bool transformationFile=true;
    if(_wfopen_s(&file,path,L"r") || !file){
        transformationFile=false;if(wcscpy_s(path,base) || wcscat_s(path,L"plugins\\SoW-CheatDeath-recover-once.txt"))return;
        if(_wfopen_s(&file,path,L"r") || !file){cd::Log("recovery file unavailable; no changes");return;}
    }
    std::array<Entry,8> entries{};unsigned entryCount=0;const bool valid=Parse(file,entries,entryCount);std::fclose(file);
    if(!valid){cd::Log("recovery manifest invalid; expected 1..8 unique exact identities; no changes");return;}
    const auto faction=At<Address>(cd::world(),0x1B8).value;
    if(!cd::MainCampaign()){cd::Log("recovery unavailable outside loaded main-campaign region; no changes");return;}
    std::array<Pending,8> items{};
    for(unsigned i=0;i<entryCount;++i){const auto& e=entries[i];const auto definition=ring_might::Lookup(0x2701C00,e.ambush[0]?e.ambush:"CheatDeath_Ambush");
        if(!cd::RetryAmbush(ReadRecord(definition)) || (transformationFile && !cd::TransformationAmbush(ReadRecord(definition))) ||
            !Match(e,faction,items[i],definition)){cd::Log("recovery identity/role/scar/count/dead-state check failed at entry=%u; no changes",i);return;}}
    Claim(path,items,entryCount);
}
inline void Poll(Address manager){
    if(!installed || !automaticRecovery || polling || !cd::installed || !cd::MainCampaign() || At<Address>(cd::world(),0x30).value!=manager)return;
    struct Guard{Guard(){polling=true;}~Guard(){polling=false;}}guard;
    DWORD foreground=0;GetWindowThreadProcessId(GetForegroundWindow(),&foreground);
    const bool down=foreground==GetCurrentProcessId() && (GetAsyncKeyState(VK_F10)&0x8000)!=0;
    const bool pressed=down && !keyDown;keyDown=down;
    if(pressed)RecoveryFile();
    const auto now=GetTickCount64();if(now<nextPoll)return;nextPoll=now+1000;
    std::array<Pending,32> copy;{std::lock_guard<std::mutex> lock(mutex);copy=pending;}
    for(unsigned i=0;i<copy.size();++i){auto& item=copy[i];if(!item.member)continue;
        // Leaving a region pauses its backlog; only resolve in the requested owned roster.
        if(At<Address>(cd::world(),0x1B8).value!=item.id.faction)continue;
        const auto result=Process(item,manager);
        if(result==Result::Invalid)cd::Log("recovery backlog entry dropped member=%p; identity/state changed or native retry bound reached",reinterpret_cast<void*>(item.member));
        std::lock_guard<std::mutex> lock(mutex);
        if(Same(pending[i].id,item.id) && pending[i].definition==item.definition){
            if(result==Result::Done || result==Result::Invalid)pending[i]={};else pending[i]=item;
        }
    }
}
inline Address __fastcall Tick(Address manager){const auto answer=originalTick(manager);if(debugTick)debugTick(manager);Poll(manager);return answer;}
inline bool Remove(){installed=false;cd::onRejectedDeathRequest=nullptr;cd::onDeathMarkFinished=nullptr;
    if(tickHook && !tickHook->unHook())return false;tickHook.reset();
    if(!tickGateway.Remove())return false;originalTick=nullptr;setFlag=nullptr;
    {std::lock_guard<std::mutex> lock(mutex);pending={};}keyDown=false;nextPoll=0;return true;
}
inline bool Install(bool automatic=true){
    if(installed || tickHook || !cd::installed || !cd::queueHook)return false;
    const auto base=cd::image;
    constexpr std::array<unsigned char,12> updateBytes{0x48,0x89,0x5c,0x24,0x08,0x57,0x48,0x83,0xec,0x20,0x48,0x8b};
    constexpr std::array<unsigned char,12> flagBytes{0x48,0x81,0xc1,0x08,0x05,0,0,0xe9,0xcc,0x7a,0x03,0xff};
    if(Read<std::array<unsigned char,12>>(base+0x1E2A58).value!=updateBytes || Read<std::array<unsigned char,12>>(base+0x1156740).value!=flagBytes)return false;
    constexpr std::array<unsigned char,8> hashBytes{0x0f,0xb6,0x01,0x84,0xc0,0x74,0x27,0x4c};
    constexpr std::array<unsigned char,10> findBytes{0x45,0x33,0xc9,0x4c,0x8b,0xd9,0x41,0x83,0xe8,0x01};
    if(Read<std::array<unsigned char,8>>(base+0x423E70).value!=hashBytes || Read<std::array<unsigned char,10>>(base+0x278540).value!=findBytes)return false;
    if(!tickGateway.Create(reinterpret_cast<Address>(&Tick)))return false;
    tickHook=std::make_unique<PLH::x64Detour>(base+0x1E2A58,tickGateway.entry,&tickTrampoline);
    if(!tickHook->hook()){tickHook.reset();tickGateway.Remove();return false;}
    originalTick=PLH::FnCast(tickTrampoline,static_cast<cd::QueryLink>(nullptr));
    setFlag=reinterpret_cast<FlagFn>(base+0x1156740);automaticRecovery=automatic;
    cd::onRejectedDeathRequest=automatic?&Remember:nullptr;cd::onDeathMarkFinished=automatic?&MarkFinished:nullptr;installed=true;
    if(automatic)cd::Log("recovery v2 installed; ordinary/transformation duplicate retry; F10 consumes an optional identity-checked one-shot recovery manifest");return true;
}
} // namespace sow::cheat_death_recovery
