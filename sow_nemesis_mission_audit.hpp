#pragma once
// Observation only: bounded snapshots on native transitions, file I/O off-thread.
// Removal requires quiescent detours and must run outside DllMain's loader lock.
#include "sow_cheat_death.hpp"
#include "sow_ring_might.hpp"
#include <condition_variable>
#include <chrono>
#include <thread>
#include <share.h>

namespace sow::mission_audit {
inline Address image=0;
inline std::atomic<bool> accepting{false};
inline std::array<std::unique_ptr<PLH::x64Detour>,5> hooks;
inline std::array<QueryGateway,5> gateways;
inline std::array<std::uint64_t,5> trampolines{};
inline constexpr std::size_t maxParticipants=64,capacity=128;
using Name=std::array<char,192>;
struct GenerationWeight {
    Address record=0;Name name{};unsigned count=0;float native=0,effective=0;bool valid=false;
    bool operator==(const GenerationWeight&)const=default;
};
struct Participant {
    Address key=0,member=0,job=0;int index=-1;unsigned flags=0,memberFlags=0;
    bool valid=false;Name jobName{},role{};
};
struct Event {
    const char* kind="";Address mission=0,definition=0,faction=0,quest=0,caller=0,incoming=0;
    unsigned serial=0,deadline=0,turn=0,thread=0,count=0,captured=0;
    unsigned simDepth=0,turnDepth=0,travelDepth=0,processing=0;
    bool turnValid=false,missionValid=false,participantsValid=false,argument=false;
    ULONGLONG ms=0;Name definitionName{},factionName{},incomingName{};
    bool generationSummary=false;Address nativeGate=0;
    unsigned weightCalls=0,ordinaryWeightCalls=0,buildCalls=0,ordinaryBuildCalls=0,nativeBuildSuccess=0,accepted=0;
    unsigned assignmentCalls=0,alliedAssignments=0,enemyAssignments=0,tryCalls=0,ordinaryTryCalls=0;
    unsigned locationCandidates=0,locationAttempts=0,locationPromotions=0,locationStage=0;
    unsigned preparations=0,cooldownChecks=0,emptyCooldownPasses=0,cooldownRejected=0;
    unsigned opportunity=0;
    std::array<GenerationWeight,4> generationWeights{};
    bool selectionProbe=false;Address selectionMember=0;Name selectionRole{},selectionRow{};
    bool removalProbe=false;Address removedMember=0,removedFaction=0;int removedIndex=-1;
    unsigned removalRow=255,removalSeat=255;Name removalRole{};
    std::array<Participant,maxParticipants> participants{};
};
struct Context {Address incoming=0;unsigned sim=0,turn=0,travel=0;};
inline thread_local Context context{};
struct RestoreContext {Context saved=context;~RestoreContext(){context=saved;}};
inline std::mutex queueMutex;
inline std::condition_variable wake;
inline std::array<Event,capacity> queue{};
inline std::size_t head=0,tail=0,queued=0;
inline bool stopping=false;
inline std::atomic<unsigned> dropped{0};
inline std::thread writer;
inline FILE* file=nullptr;
inline std::array<char,MAX_PATH> logPath{};
inline Address World(){return At<Address>(At<Address>(image,0x26FFAA8).value,0x6C68).value;}
using WorldFn=Address(*)();inline WorldFn world=&World;
inline bool Track(){return accepting.load() && cheat_death::MainFaction(ReadRecord(At<Address>(world(),0x1B8).value));}
inline Name RecordName(Address pointer){const auto r=ReadRecord(pointer);return r.name;}
// Mirror the checked reference lookup using reads only. Do not call native
// member/job resolvers from the observer (they may assert on transient keys).
inline Address Resolve(Address fs,Address key,int index) {
    if(!key || index<0 || index>65535)return 0;
    const auto owner=At<Address>(fs,0xA8),keyOwner=At<Address>(key,0x18);
    const auto data=At<Address>(fs,0x98);const auto count=At<unsigned>(fs,0xA0);
    if(!owner.readable || !owner.value || !keyOwner.readable || owner.value!=keyOwner.value ||
        !data.readable || !data.value || !count.readable || count.value>256)return 0;
    for(unsigned i=0;i<count.value;++i) {
        const auto entry=data.value+Address(i)*0x290;
        if(Read<Address>(entry).value!=key)continue;
        const auto roster=At<Address>(entry+8,0x20).value;
        const auto begin=At<Address>(roster,0x18),end=At<Address>(roster,0x20);
        if(!begin.readable || !end.readable || !begin.value || end.value<begin.value ||
            (end.value-begin.value)%8 || end.value-begin.value>65536*8 ||
            Address(index)>=(end.value-begin.value)/8)return 0;
        const auto member=Read<Address>(begin.value+Address(index)*8).value;
        return At<Address>(member,0x178).value==key?member:0;
    }
    return 0;
}
inline Event Snapshot(const char* kind,Address mission=0,Address caller=0,bool argument=false) {
    Event e;e.kind=kind;e.mission=mission;e.caller=caller;e.argument=argument;
    e.ms=GetTickCount64();e.thread=GetCurrentThreadId();
    e.simDepth=context.sim;e.turnDepth=context.turn;e.travelDepth=context.travel;
    e.incoming=context.incoming;e.incomingName=RecordName(e.incoming);
    const auto fs=world();const auto turn=At<std::uint16_t>(fs,0x218);
    e.turn=turn.value;e.turnValid=turn.readable;
    if(!mission){e.faction=At<Address>(fs,0x1B8).value;e.factionName=RecordName(e.faction);return e;}
    const auto definition=At<Address>(mission,0x48),faction=At<Address>(mission,0x40);
    const auto serial=At<unsigned>(mission,0x94),deadline=At<unsigned>(mission,0x98);
    const auto processing=At<std::uint8_t>(mission,0x9D);
    e.definition=definition.value;e.faction=faction.value;
    e.missionValid=definition.readable && faction.readable && serial.readable && deadline.readable && processing.readable;
    e.definitionName=RecordName(e.definition);e.factionName=RecordName(e.faction);
    e.serial=serial.value;e.deadline=deadline.value;e.processing=processing.value;
    e.quest=At<Address>(mission,0x50).value;
    const auto begin=At<Address>(mission,0x18),end=At<Address>(mission,0x20);
    if(!begin.readable || !end.readable || end.value<begin.value ||
        (end.value-begin.value)%0x40 || end.value-begin.value>4096*0x40 || (!begin.value && end.value))return e;
    e.participantsValid=true;e.count=unsigned((end.value-begin.value)/0x40);
    e.captured=(std::min)(e.count,static_cast<unsigned>(maxParticipants));
    for(unsigned i=0;i<e.captured;++i) {
        auto& p=e.participants[i];const auto entry=begin.value+Address(i)*0x40;
        const auto key=At<Address>(entry,0x28),job=At<Address>(entry,8);
        const auto index=At<int>(entry,0x30);const auto flags=At<std::uint8_t>(entry,0x3A);
        p.key=key.value;p.index=index.value;p.job=job.value;p.flags=flags.value;
        p.valid=key.readable && job.readable && index.readable && flags.readable;
        p.jobName=RecordName(p.job);p.member=p.valid?Resolve(fs,p.key,p.index):0;
        p.memberFlags=At<unsigned>(p.member,0x508).value;
        p.role=RecordName(At<Address>(p.member,0x318).value);
    }
    return e;
}
inline void Enqueue(const Event& e) {
    std::unique_lock<std::mutex> lock(queueMutex,std::try_to_lock);
    if(!lock.owns_lock() || queued==capacity){dropped.fetch_add(1);return;}
    queue[tail]=e;tail=(tail+1)%capacity;++queued;lock.unlock();wake.notify_one();
}
inline void Capture(const char* kind,Address mission=0,Address caller=0,bool argument=false) {
    if(!accepting.load())return;
    // Keep outgoing main-region removals if the active-faction pointer is
    // temporarily empty/switched during travel. No native resolver is called.
    if(Track() || (mission && cheat_death::MainFaction(ReadRecord(At<Address>(mission,0x40).value))))
        Enqueue(Snapshot(kind,mission,caller,argument));
}
inline const char* CallerHint(Address caller) {
    if(caller>=image+0x1BF00C0 && caller<image+0x1BF0250)return "participant-or-expiry-check";
    if(caller>=image+0x61E814 && caller<image+0x61E930)return "new-mission-conflict";
    if(caller>=image+0x5969A4 && caller<image+0x596BC4)return "participant-change";
    if(caller>=image+0x5975F4 && caller<image+0x59785C)return "quest-binding";
    if(caller>=image+0x1BEFFB8 && caller<image+0x1BF004A)return "activation-validation";
    return "see-caller-RVA";
}
inline void Write(FILE* output,const Event& e) {
    std::fprintf(output,"[NemesisAudit] %s ms=%llu tid=%u callerRVA=0x%llX hint=%s mission=%p definition=%s definitionRecord=%p faction=%s factionRecord=%p serial=%u deadline=%u turn=%u turnValid=%u missionValid=%u quest=%p argument=%u processing=%u simDepth=%u turnDepth=%u travelDepth=%u incoming=%s incomingRecord=%p participants=%u captured=%u participantsValid=%u\n",
        e.kind,e.ms,e.thread,static_cast<unsigned long long>(e.caller>=image?e.caller-image:0),CallerHint(e.caller),
        reinterpret_cast<void*>(e.mission),e.definitionName.data(),reinterpret_cast<void*>(e.definition),e.factionName.data(),reinterpret_cast<void*>(e.faction),e.serial,e.deadline,e.turn,
        unsigned(e.turnValid),unsigned(e.missionValid),reinterpret_cast<void*>(e.quest),unsigned(e.argument),e.processing,
        e.simDepth,e.turnDepth,e.travelDepth,e.incomingName.data(),reinterpret_cast<void*>(e.incoming),e.count,e.captured,unsigned(e.participantsValid));
    if(e.generationSummary){
        std::fprintf(output,"  generation-summary gate1F8=%p weightCalls=%u ordinaryWeightCalls=%u assignments=%u alliedAssignments=%u enemyAssignments=%u tries=%u ordinaryTries=%u buildCalls=%u ordinaryBuildCalls=%u nativeBuildSuccess=%u accepted=%u\n",
            reinterpret_cast<void*>(e.nativeGate),e.weightCalls,e.ordinaryWeightCalls,e.assignmentCalls,e.alliedAssignments,e.enemyAssignments,e.tryCalls,e.ordinaryTryCalls,e.buildCalls,e.ordinaryBuildCalls,e.nativeBuildSuccess,e.accepted);
        for(const auto& weight:e.generationWeights)if(weight.record)std::fprintf(output,"  generation-weight category=%s count=%u native=%.6g effective=%.6g valid=%u\n",
            weight.name.data(),weight.count,double(weight.native),double(weight.effective),unsigned(weight.valid));
        constexpr std::array<const char*,8> stages{"idle","runtime-gated","runtime-inactive","wrong-faction","player-not-ready","unreadable-hierarchy","no-location-candidates","selection"};
        std::fprintf(output,"  generation-location candidates=%u attempts=%u promoted=%u stage=%s opportunity=%u\n",e.locationCandidates,e.locationAttempts,e.locationPromotions,
            e.locationStage<stages.size()?stages[e.locationStage]:"unknown",e.opportunity);
        std::fprintf(output,"  generation-preparation calls=%u cooldownChecks=%u emptyTableRepaired=%u cooldownRejected=%u\n",
            e.preparations,e.cooldownChecks,e.emptyCooldownPasses,e.cooldownRejected);
    }
    if(e.removalProbe)std::fprintf(output,"  hierarchy-removal member=%p key=%p index=%d role=%s queryRow=%u querySeat=%u\n",
        reinterpret_cast<void*>(e.removedMember),reinterpret_cast<void*>(e.removedFaction),e.removedIndex,
        e.removalRole.data(),e.removalRow,e.removalSeat);
    if(e.selectionProbe)std::fprintf(output,"  generation-selection member=%p role=%s row=%s\n",
        reinterpret_cast<void*>(e.selectionMember),e.selectionRole.data(),e.selectionRow.data());
    for(unsigned i=0;i<e.captured;++i){const auto& p=e.participants[i];
        std::fprintf(output,"  participant[%u] key=%p index=%d member=%p role=%s job=%s jobRecord=%p flags=0x%X memberFlags=0x%X referenceReadable=%u\n",
            i,reinterpret_cast<void*>(p.key),p.index,reinterpret_cast<void*>(p.member),p.role.data(),p.jobName.data(),reinterpret_cast<void*>(p.job),p.flags,p.memberFlags,unsigned(p.valid));}
}
inline void Writer() {
    for(;;){
        Event e;bool have=false,done=false;
        {std::unique_lock<std::mutex> lock(queueMutex);wake.wait_for(lock,std::chrono::milliseconds(250),[]{return stopping || queued;});
            if(queued){e=queue[head];head=(head+1)%capacity;--queued;have=true;}done=stopping && !queued && !have;}
        if(have)Write(file,e);
        const auto lost=dropped.exchange(0);if(lost)std::fprintf(file,"[NemesisAudit] dropped=%u; capture incomplete (writer backlog or queue contention)\n",lost);
        // Flush every event: abrupt game termination should retain completed writes.
        std::fflush(file);if(done)break;
    }
}
template<class Fn>inline Fn Native(unsigned i){return PLH::FnCast(trampolines[i],static_cast<Fn>(nullptr));}
using PairFn=Address(__fastcall*)(Address,Address);
using OneFn=Address(__fastcall*)(Address);
using ThreeFn=Address(__fastcall*)(Address,Address,Address);
using FourFn=Address(__fastcall*)(Address,Address,Address,Address);
inline Address __fastcall Clear(Address mission,Address argument,Address caller) {
    Capture("clear-request",mission,caller,(argument&255)!=0);
    return Native<PairFn>(0)(mission,argument);
}
inline Address __fastcall Simulate(Address mission,Address unused,Address caller) {
    (void)unused;RestoreContext restore;++context.sim;
    Capture("simulate-request",mission,caller);return Native<OneFn>(1)(mission);
}
inline Address __fastcall Add(Address runtime,Address mission,Address playerCreated,Address fourth) {
    RestoreContext restore;context.incoming=At<Address>(mission,0x48).value;
    Capture("add-begin",mission,0,(playerCreated&255)!=0);
    const auto result=Native<FourFn>(2)(runtime,mission,playerCreated,fourth);
    Capture("add-return",result,0,(playerCreated&255)!=0);return result;
}
inline Address __fastcall Advance(Address fs,Address second,Address third,Address caller) {
    RestoreContext restore;++context.turn;Capture("turn-begin",0,caller,(third&255)!=0);
    const auto result=Native<ThreeFn>(3)(fs,second,third);
    Capture("turn-end",0,caller,(third&255)!=0);return result;
}
inline Address __fastcall Travel(Address first,Address flag,Address caller) {
    RestoreContext restore;++context.travel;Capture("travel-request",0,caller,(flag&255)!=0);
    // World reset executes later: travelDepth does not span the loading screen.
    return Native<PairFn>(4)(first,flag);
}
inline void StopWriter(){
    {std::lock_guard<std::mutex> lock(queueMutex);stopping=true;}wake.notify_one();
    if(writer.joinable())writer.join();if(file){std::fclose(file);file=nullptr;}
}
inline FILE* OpenCapture(const char* path){return _fsopen(path,"w",_SH_DENYNO);}
inline bool Remove() {
    accepting.store(false);bool ok=true;
    for(auto& hook:hooks)if(hook){if(!hook->unHook()){ok=false;continue;}hook.reset();}
    if(!ok)return false;
    for(auto& gateway:gateways)ok=gateway.Remove()&&ok;
    if(!ok)return false;
    StopWriter();return true;
}
inline bool Install(bool enabled=true) {
    if(accepting.load() || writer.joinable())return false;
    for(const auto& h:hooks)if(h)return false;if(!enabled)return true;
    image=ring_might::Base();
    constexpr std::array<Address,5> rvas{0x61DB24,0x622A84,0x61DE2C,0x1B5EE88,0x18921A8};
    constexpr std::array<std::array<unsigned char,12>,5> signatures{{
        {0x48,0x89,0x5c,0x24,0x10,0x55,0x56,0x57,0x41,0x54,0x41,0x55},
        {0x48,0x89,0x5c,0x24,0x08,0x57,0x48,0x83,0xec,0x20,0x80,0x3d},
        {0x48,0x89,0x5c,0x24,0x10,0x4c,0x89,0x4c,0x24,0x20,0x55,0x56},
        {0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x55,0x57},
        {0x48,0x83,0xec,0x38,0x48,0x8b,0x0d,0xfd,0xd8,0xe6,0,0x45}}};
    for(unsigned i=0;i<rvas.size();++i){const auto bytes=Read<std::array<unsigned char,12>>(image+rvas[i]);if(!bytes.readable || bytes.value!=signatures[i])return false;}
    std::array<char,MAX_PATH> temp{};const auto length=GetTempPathA(MAX_PATH,temp.data());
    if(!length || length>=MAX_PATH)return false;
    SYSTEMTIME now{};GetSystemTime(&now);
    const int chars=std::snprintf(logPath.data(),logPath.size(),"%sSoW-NemesisMissions-%04u%02u%02uT%02u%02u%02uZ-%lu-%llu.log",
        temp.data(),now.wYear,now.wMonth,now.wDay,now.wHour,now.wMinute,now.wSecond,GetCurrentProcessId(),GetTickCount64());
    if(chars<0 || static_cast<std::size_t>(chars)>=logPath.size())return false;
    file=OpenCapture(logPath.data());if(!file)return false;
    std::fprintf(file,"[NemesisAudit] v1 observation only; PID=%lu image=%p; UTC filename, monotonic ms; clear-request is not proof of destruction; argument is native low-byte flag\n",GetCurrentProcessId(),reinterpret_cast<void*>(image));
    head=tail=queued=0;stopping=false;dropped.store(0);
    try{writer=std::thread(&Writer);}catch(...){std::fclose(file);file=nullptr;return false;}
    const std::array<Address,5> callbacks{reinterpret_cast<Address>(&Clear),reinterpret_cast<Address>(&Simulate),
        reinterpret_cast<Address>(&Add),reinterpret_cast<Address>(&Advance),reinterpret_cast<Address>(&Travel)};
    for(unsigned i=0;i<hooks.size();++i){
        // Caller is inserted only for functions with <=2 native arguments.
        // Add's original R8/R9 and Advance's original R8 must be forwarded intact.
        if(!gateways[i].Create(callbacks[i],false,i==0 || i==1 || i==4,i==3)){Remove();return false;}
        hooks[i]=std::make_unique<PLH::x64Detour>(image+rvas[i],gateways[i].entry,&trampolines[i]);
        if(!hooks[i]->hook()){hooks[i].reset();Remove();return false;}
    }
    accepting.store(true);
    sow::console::Print("[NemesisAudit] v1 installed; observation only; background log: %s\n",logPath.data());
    return true;
}
} // namespace sow::mission_audit
