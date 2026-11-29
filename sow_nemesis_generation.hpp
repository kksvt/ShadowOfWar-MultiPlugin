#pragma once
#include "sow_nemesis_mission_audit.hpp"
#include "sow_nemesis_preservation.hpp"

namespace sow::nemesis_generation {
struct Config {bool enabled=true;unsigned targetPerCategory=5,maxNewPerUpdate=2;};
inline Config config{};inline bool installed=false;inline Address image=0;
struct Scope {
    Address runtime=0;unsigned accepted=0;
    unsigned weightCalls=0,ordinaryWeightCalls=0,buildCalls=0,ordinaryBuildCalls=0,nativeBuildSuccess=0;
    unsigned assignmentCalls=0,alliedAssignments=0,enemyAssignments=0,tryCalls=0,ordinaryTryCalls=0;
    std::array<mission_audit::GenerationWeight,4> weights{};
    bool supplemental=false;unsigned locationCandidates=0,locationAttempts=0,locationPromotions=0,locationStage=0;
    Address selectingMember=0,selectingCategory=0,preparingMember=0;
    unsigned preparations=0,cooldownChecks=0,emptyCooldownPasses=0,cooldownRejected=0;
    unsigned opportunity=0;
};
inline thread_local Scope scope{};
struct PassObservation {
    Address runtime=0,gate=0;unsigned turn=0,weights=0,ordinaryWeights=0,builds=0,ordinaryBuilds=0,nativeSuccess=0,accepted=0;
    unsigned assignments=0,allied=0,enemy=0,tries=0,ordinaryTries=0;
    std::array<mission_audit::GenerationWeight,4> categoryWeights{};
    unsigned locationCandidates=0,locationAttempts=0,locationPromotions=0,locationStage=0;
    unsigned preparations=0,cooldownChecks=0,emptyCooldownPasses=0,cooldownRejected=0;
    unsigned opportunity=0;
    bool operator==(const PassObservation&)const=default;
};
inline thread_local PassObservation lastPass{};
struct SelectionObservation {
    Address member=0,category=0,row=0,role=0;unsigned turn=0;bool result=false;
    bool operator==(const SelectionObservation&)const=default;
};
inline thread_local std::array<SelectionObservation,128> selectionSeen{};
inline thread_local unsigned selectionCursor=0;
inline bool SelectionChanged(const SelectionObservation& value){
    for(auto& seen:selectionSeen)if(seen.member==value.member && seen.category==value.category){
        if(seen==value)return false;seen=value;return true;}
    selectionSeen[selectionCursor++%selectionSeen.size()]=value;return true;
}
struct Restore {Scope saved=scope;~Restore(){scope=saved;}};
using OneFn=Address(__fastcall*)(Address);
using PairFn=Address(__fastcall*)(Address,Address);
using EnumerateFn=Address(__fastcall*)(Address,Address,Address);
using BuildFn=bool(__fastcall*)(Address,Address,Address,Address,Address,Address);
using TryFn=bool(__fastcall*)(Address,Address,Address,Address);
using TypeFn=unsigned(__fastcall*)(Address);
using MemberEligibleFn=bool(__fastcall*)(Address);
using PlayerFn=Address(__fastcall*)();
using CooldownFn=bool(__fastcall*)(Address,Address);
using PrepareFn=bool(__fastcall*)(Address,Address,Address,Address,Address);
using InitCooldownFn=void(__fastcall*)(Address,Address);
inline OneFn originalPass=nullptr,originalWeight=nullptr,clearGroup=nullptr;
inline PairFn originalQuestCandidate=nullptr;
inline EnumerateFn enumerateQuests=nullptr;
inline BuildFn originalBuild=nullptr;
inline PairFn originalAssign=nullptr;inline TryFn originalTry=nullptr;
inline OneFn refreshWeights=nullptr,rankOf=nullptr,notifyChanged=nullptr;
inline OneFn originalMaintenance=nullptr;inline CooldownFn originalCooldown=nullptr;inline PrepareFn originalPrepare=nullptr;
inline InitCooldownFn initCooldowns=nullptr;
inline TypeFn typeOf=nullptr;inline MemberEligibleFn memberEligible=nullptr;inline PlayerFn playerActor=nullptr;
inline std::mutex supplementalMutex;
struct Pace {Address runtime=0,world=0,roster=0;ULONGLONG last=0;unsigned cursor=0;};
inline Pace pace{};
inline std::atomic<ULONGLONG> nextOpportunity{0};
inline std::atomic<unsigned> opportunitySequence{0};
inline constexpr ULONGLONG locationRetryMs=15000;
using ClockFn=ULONGLONG(*)();inline ClockFn clock=&GetTickCount64;
inline std::array<std::unique_ptr<PLH::x64Detour>,9> hooks;
inline std::array<std::uint64_t,9> trampolines{};
inline std::array<QueryGateway,7> gateways;
// The builder has two stack arguments; preparation has one. Keep the shared
// QueryGateway unchanged and forward the selected number of native stack slots.
struct SixArgumentGateway {
    QueryGateway allocation;
    bool Create(Address target,unsigned stackArguments=2) {
        if(allocation.entry || !target || stackArguments<1 || stackArguments>2)return false;
        std::vector<unsigned char> code{0x51,0x52,0x41,0x50,0x41,0x51,0x41,0x52,0x41,0x53,
            0x48,0x81,0xec,0xa8,0,0,0};
        const auto xmm=[&](bool load,unsigned reg){
            const unsigned char instruction[]{0xf3,0x0f,static_cast<unsigned char>(load?0x6f:0x7f),
                static_cast<unsigned char>(0x84+(reg<<3)),0x24,static_cast<unsigned char>(0x40+reg*16),0,0,0};
            code.insert(code.end(),std::begin(instruction),std::end(instruction));
        };
        for(unsigned r=0;r<6;++r)xmm(false,r);
        // Entry RSP is current RSP+0xD8. Native stack args are entry+0x28/0x30.
        for(unsigned i=0;i<stackArguments;++i){
            const unsigned char copy[]{0x4c,0x8b,0x9c,0x24,static_cast<unsigned char>(i*8),1,0,0,
                0x4c,0x89,0x5c,0x24,static_cast<unsigned char>(0x20+i*8)};
            code.insert(code.end(),std::begin(copy),std::end(copy));
        }
        code.insert(code.end(),{0x48,0xb8});for(unsigned i=0;i<8;++i)code.push_back(static_cast<unsigned char>(target>>(8*i)));
        code.insert(code.end(),{0xff,0xd0});for(unsigned r=0;r<6;++r)xmm(true,r);
        code.insert(code.end(),{0x48,0x81,0xc4,0xa8,0,0,0,0x41,0x5b,0x41,0x5a,0x41,0x59,0x41,0x58,0x5a,0x59,0xc3});
        if(code.size()>0xE0)return false;
        auto* memory=static_cast<unsigned char*>(VirtualAlloc(nullptr,256,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));
        if(!memory)return false;std::memcpy(memory,code.data(),code.size());
        const unsigned char unwind[]{1,17,8,0,17,1,21,0,10,2,8,2,6,2,4,2,2,2,1,2};
        std::memcpy(memory+0xE0,unwind,sizeof(unwind));DWORD old=0;
        if(!VirtualProtect(memory,256,PAGE_EXECUTE_READ,&old) || !FlushInstructionCache(GetCurrentProcess(),memory,256)){
            VirtualFree(memory,0,MEM_RELEASE);return false;}
        allocation.entry=reinterpret_cast<Address>(memory);allocation.unwind={0,static_cast<DWORD>(code.size()),0xE0};
        if(!RtlAddFunctionTable(&allocation.unwind,1,allocation.entry)){
            VirtualFree(memory,0,MEM_RELEASE);allocation.entry=0;allocation.unwind={};return false;}
        return true;
    }
    bool Remove(){return allocation.Remove();}
};
inline SixArgumentGateway builderGateway;
inline SixArgumentGateway preparationGateway;
inline int Category(Address record){
    const auto name=ReadRecord(record);
    if(name.Named("PowerStruggle") || name.Named("PowerStruggle_Act2"))return 0;
    if(name.Named("Hunting") || name.Named("Hunting_Act2"))return 1;
    return -1;
}
inline unsigned CategorySlot(Address record){const auto name=ReadRecord(record);
    return name.Named("PowerStruggle")?0u:name.Named("PowerStruggle_Act2")?1u:name.Named("Hunting")?2u:3u;}
inline bool EligibleRuntime(Address runtime){
    const auto faction=At<Address>(runtime,0xD8);
    const auto active=At<Address>(mission_audit::world(),0x1B8);
    return faction.readable && faction.value && active.readable && faction.value==active.value &&
        cheat_death::MainFaction(ReadRecord(faction.value));
}
using EligibleFn=bool(*)(Address);inline EligibleFn eligibleRuntime=&EligibleRuntime;
inline bool Active(){return installed && scope.runtime;}
inline void Audit(const char* kind,Address mission=0,Address category=0){
    if(!mission_audit::accepting.load())return;
    auto event=mission_audit::Snapshot(kind,mission);
    event.incoming=category;event.incomingName=mission_audit::RecordName(category);
    mission_audit::Enqueue(event);
}
struct Range {Address begin=0;unsigned count=0;bool valid=false;};
inline Range Vector(Address owner,Address start,Address finish,unsigned stride,unsigned limit){
    const auto begin=At<Address>(owner,start),end=At<Address>(owner,finish);
    if(!begin.readable || !end.readable || end.value<begin.value || (!begin.value && end.value) ||
        (end.value-begin.value)%stride || (end.value-begin.value)/stride>limit)return {};
    return {begin.value,static_cast<unsigned>((end.value-begin.value)/stride),true};
}
inline Address LocalMember(Address runtime,int index){
    if(index<0)return 0;const auto faction=At<Address>(runtime,0xD8);
    const auto roster=At<Address>(runtime,0x20);const auto members=Vector(roster.value,0x18,0x20,8,65536);
    if(!faction.readable || !faction.value || !roster.readable || !members.valid || unsigned(index)>=members.count)return 0;
    const auto member=Read<Address>(members.begin+Address(index)*8).value;
    return member && At<Address>(member,0x178).value==faction.value && At<int>(member,0x174).value==index?member:0;
}
// A Location is an ambient assignment, not an ordinary mission. Admit only the
// exact single-member, questless native form; every other event stays reserved.
inline bool BackgroundLocation(Address runtime,Address mission,Address expectedMember=0){
    if(!typeOf || !mission)return false;
    const auto definition=At<Address>(mission,0x48),faction=At<Address>(mission,0x40),quest=At<Address>(mission,0x50);
    const auto processing=At<std::uint8_t>(mission,0x9D);const auto deadline=At<unsigned>(mission,0x98);
    if(!definition.readable || !ReadRecord(definition.value).Named("Location") || typeOf(definition.value)!=2 ||
        !faction.readable || !faction.value || faction.value!=At<Address>(runtime,0xD8).value ||
        !quest.readable || quest.value || !processing.readable || processing.value || !deadline.readable || !deadline.value)return false;
    const auto refs=Vector(mission,0x18,0x20,0x40,1);
    if(!refs.valid || refs.count!=1 || !ReadRecord(Read<Address>(refs.begin).value).Named("Location_01") ||
        !ReadRecord(At<Address>(refs.begin,8).value).Named("Location"))return false;
    const auto key=At<Address>(refs.begin,0x28);const auto index=At<int>(refs.begin,0x30);
    if(!key.readable || key.value!=faction.value || !index.readable || index.value<0)return false;
    const auto member=LocalMember(runtime,index.value);
    return member && (!expectedMember || member==expectedMember) && At<Address>(member,0x4F0).value==mission;
}
inline bool UnfilledOptional(Address entry){
    const auto key=At<Address>(entry,0x28),builder=At<Address>(entry,0x20);
    const auto index=At<int>(entry,0x30);const auto flags=At<std::uint8_t>(entry,0x3A);
    // Constructor 61F604 leaves key=0/index=-1; bit0 is Required and bit5
    // denotes a committed binding. Native successful construction retains
    // unfilled optional slots, including expanded reinforcement groups.
    return key.readable && !key.value && index.readable && index.value==-1 &&
        builder.readable && !builder.value && flags.readable && !(flags.value&0x21);
}
// Real mission references (including optional ones) stay reserved. Native commit
// may replace only the verified ambient Location when an ordinary mission wins.
inline const char* Conflict(Address runtime,Address mission){
    const auto fresh=Vector(mission,0x18,0x20,0x40,64);
    const auto existing=Vector(runtime,0x90,0x98,8,256);
    if(!fresh.valid || !fresh.count || !existing.valid)return "generation-rejected-unreadable";
    const auto definition=At<Address>(mission,0x48);
    if(!definition.readable || !definition.value)return "generation-rejected-unreadable";
    const auto group=clearGroup(definition.value);
    unsigned resolved=0;
    for(unsigned i=0;i<fresh.count;++i){
        const auto entry=fresh.begin+Address(i)*0x40;
        if(UnfilledOptional(entry))continue;
        const auto key=At<Address>(entry,0x28);const auto index=At<int>(entry,0x30);
        if(!key.readable || !key.value || !index.readable || index.value<0)return "generation-rejected-unresolved-participant";
        if(key.value!=At<Address>(runtime,0xD8).value)return "generation-rejected-foreign-participant";
        const auto member=LocalMember(runtime,index.value);
        const auto job=At<Address>(member,0x4F0);const auto flags=At<std::uint64_t>(member,0x508);
        if(!member || !job.readable || !flags.readable)return "generation-rejected-unreadable";
        ++resolved;
        if((flags.value&4) || (job.value && (!BackgroundLocation(runtime,job.value,member) || At<Address>(member,0x48).value)))return "generation-rejected-busy-participant";
        for(unsigned j=0;j<existing.count;++j){
            const auto old=Read<Address>(existing.begin+Address(j)*8);
            if(!old.readable || !old.value)return "generation-rejected-unreadable";
            if(BackgroundLocation(runtime,old.value))continue;
            const auto oldDefinition=At<Address>(old.value,0x48);
            if(!oldDefinition.readable || !oldDefinition.value)return "generation-rejected-unreadable";
            if(group && group==clearGroup(oldDefinition.value))return "generation-rejected-group-conflict";
            const auto reserved=Vector(old.value,0x18,0x20,0x40,64);
            if(!reserved.valid)return "generation-rejected-unreadable";
            for(unsigned k=0;k<reserved.count;++k){
                const auto prior=reserved.begin+Address(k)*0x40;
                const auto oldKey=At<Address>(prior,0x28);const auto oldIndex=At<int>(prior,0x30);
                if(!oldKey.readable || !oldIndex.readable)return "generation-rejected-unreadable";
                if(key.value==oldKey.value && index.value==oldIndex.value)return "generation-rejected-participant-conflict";
            }
        }
    }
    return resolved?nullptr:"generation-rejected-no-participants";
}
inline bool FreeQuest(Address quest){const auto bound=At<Address>(quest,0x210);return bound.readable && !bound.value;}
inline Address QuestManager(){return At<Address>(At<Address>(image,0x26FFAA8).value,0x6C60).value;}
using ManagerFn=Address(*)();inline ManagerFn questManager=&QuestManager;
inline Address __fastcall QuestCandidate(Address context,Address quest){
    const auto mission=At<Address>(context,0x18).value;
    if(Active() && Category(At<Address>(mission,0x60).value)>=0 && !FreeQuest(quest))return 0;
    return originalQuestCandidate(context,quest);
}
inline bool HasFreeQuest(Address mission){
    const auto manager=questManager();
    if(!manager)return false;
    // Mirrors 0x1405975F4's transient candidate collector; no quest is bound here.
    struct Choices {unsigned count=0,padding=0;std::array<std::array<Address,4>,24> values{};} choices;
    unsigned first=0,second=0;bool allowSteal=false;
    Address definition=At<Address>(mission,0x48).value,noStealDefinition=0;
    const std::array<Address,7> query{manager,reinterpret_cast<Address>(&first),reinterpret_cast<Address>(&second),mission,
        reinterpret_cast<Address>(&choices),reinterpret_cast<Address>(&noStealDefinition),reinterpret_cast<Address>(&allowSteal)};
    enumerateQuests(manager,definition,reinterpret_cast<Address>(query.data()));
    if(!choices.count || choices.count>choices.values.size())return false;
    for(unsigned i=0;i<choices.count;++i)if(!FreeQuest(choices.values[i][0]))return false;
    return true;
}
using FreeQuestFn=bool(*)(Address);inline FreeQuestFn hasFreeQuest=&HasFreeQuest;
inline bool PlayerReady(){
    if(!playerActor)return false;const auto actor=playerActor();const auto stats=At<Address>(actor,0x26A8);
    const auto health=At<float>(stats.value,0x42C);
    return actor && stats.readable && stats.value && At<Address>(stats.value,0x28).value==actor &&
        At<Address>(stats.value,0x40).value==actor && health.readable && std::isfinite(health.value) && health.value>0;
}
using ReadyFn=bool(*)();inline ReadyFn playerReady=&PlayerReady;
inline Address __fastcall Assign(Address runtime,Address member);
inline bool LocationCandidate(Address runtime,Address member){
    if(!member || !rankOf || At<Address>(member,0x178).value!=At<Address>(runtime,0xD8).value)return false;
    const auto flags=At<std::uint64_t>(member,0x508),actor=At<Address>(member,0x48),preset=At<Address>(member,0x190);
    if(!flags.readable || (flags.value&(4ull|16ull|(1ull<<21))) ||
        ((flags.value&(1ull<<27)) && (flags.value&(1ull<<28))) || !actor.readable || actor.value || !preset.readable || preset.value)return false;
    const auto row=At<Address>(member,0x268);
    return row.readable && row.value && ReadRecord(rankOf(row.value)).Named("Captain") &&
        BackgroundLocation(runtime,At<Address>(member,0x4F0).value,member);
}
inline void OfferBackgroundLocations(Address runtime){
    if(!refreshWeights || !rankOf || !notifyChanged || !memberEligible || !originalAssign ||
        scope.accepted>=config.maxNewPerUpdate)return;
    std::unique_lock<std::mutex> lock(supplementalMutex,std::try_to_lock);if(!lock.owns_lock())return;
    const auto fs=mission_audit::world(),roster=At<Address>(runtime,0x20).value;
    if(pace.runtime!=runtime || pace.world!=fs || pace.roster!=roster)pace={runtime,fs,roster,0,0};
    const auto now=clock();if(pace.last && now-pace.last<locationRetryMs)return;
    pace.last=now;
    nextOpportunity.store(now+locationRetryMs,std::memory_order_relaxed);
    scope.opportunity=opportunitySequence.fetch_add(1,std::memory_order_relaxed)+1;
    const auto gate=At<Address>(runtime,0x1F8);const auto ready=At<std::uint8_t>(runtime,0x219);
    scope.locationStage=1;if(!gate.readable || gate.value)return;
    scope.locationStage=2;if(!ready.readable || !ready.value)return;
    scope.locationStage=3;if(!eligibleRuntime(runtime))return;
    scope.locationStage=4;if(!playerReady())return;
    const auto rows=Vector(runtime,0xF8,0x100,0x28,64);
    const auto pool=Vector(roster,0x18,0x20,8,65536);scope.locationStage=5;if(!rows.valid || !pool.valid)return;
    std::array<Address,64> candidates{};unsigned count=0;
    for(unsigned r=0;r<rows.count && count<candidates.size();++r){
        const auto rowEntry=rows.begin+Address(r)*0x28;const auto row=Read<Address>(rowEntry).value;
        if(!row || !ReadRecord(rankOf(row)).Named("Captain"))continue;
        const auto seats=Vector(rowEntry,8,0x10,4,256);if(!seats.valid)continue;
        for(unsigned s=0;s<seats.count && count<candidates.size();++s){
            const auto index=Read<int>(seats.begin+Address(s)*4);
            if(!index.readable || index.value<0 || unsigned(index.value)>=pool.count)continue;
            const auto member=Read<Address>(pool.begin+Address(index.value)*8).value;
            if(At<int>(member,0x174).value!=index.value || At<Address>(member,0x268).value!=row || !LocationCandidate(runtime,member))continue;
            candidates[count++]=member;
        }
    }
    scope.locationCandidates=count;scope.locationStage=6;if(!count)return;
    scope.locationStage=7;
    // Native recount/weight refresh, not faction progression: no timestamp,
    // expiry, simulation, rank, actor or current-assignment pointer writes here.
    refreshWeights(runtime);const auto before=scope.accepted;
    const unsigned first=pace.cursor%count;unsigned inspected=0;
    struct RestoreSupplemental {bool old=scope.supplemental;~RestoreSupplemental(){scope.supplemental=old;}} restore;
    scope.supplemental=true;
    for(;inspected<count && inspected<6 && scope.accepted<config.maxNewPerUpdate;++inspected){
        const auto member=candidates[(first+inspected)%count];
        if(!LocationCandidate(runtime,member) || !memberEligible(member))continue;
        ++scope.locationAttempts;const auto old=At<Address>(member,0x4F0).value;
        Assign(runtime,member);
        const auto current=At<Address>(member,0x4F0).value;
        if(current && current!=old && typeOf(At<Address>(current,0x48).value)==1){
            ++scope.locationPromotions;Audit("generation-location-promoted",current,At<Address>(current,0x60).value);
        }
    }
    pace.cursor=(first+inspected)%count;scope.supplemental=restore.old;
    if(scope.accepted>before)notifyChanged(runtime);
}
inline void Observe(Address runtime,const Field<Address>& gate){
    const auto turn=At<std::uint16_t>(mission_audit::world(),0x218);
    const PassObservation current{runtime,gate.value,turn.value,scope.weightCalls,scope.ordinaryWeightCalls,
        scope.buildCalls,scope.ordinaryBuildCalls,scope.nativeBuildSuccess,scope.accepted,
        scope.assignmentCalls,scope.alliedAssignments,scope.enemyAssignments,scope.tryCalls,scope.ordinaryTryCalls,scope.weights,
        scope.locationCandidates,scope.locationAttempts,scope.locationPromotions,scope.locationStage,
        scope.preparations,scope.cooldownChecks,scope.emptyCooldownPasses,scope.cooldownRejected,scope.opportunity};
    // The native generation entry is gated by maintenance's dirty flag.
    // Observe only transitions and bounded opportunities, never every frame.
    if(!(current==lastPass) && mission_audit::accepting.load()){
        auto event=mission_audit::Snapshot(gate.readable && gate.value?"generation-gated":"generation-pass-summary");
        event.generationSummary=true;event.nativeGate=gate.value;
        event.weightCalls=scope.weightCalls;event.ordinaryWeightCalls=scope.ordinaryWeightCalls;
        event.buildCalls=scope.buildCalls;event.ordinaryBuildCalls=scope.ordinaryBuildCalls;
        event.nativeBuildSuccess=scope.nativeBuildSuccess;event.accepted=scope.accepted;
        event.assignmentCalls=scope.assignmentCalls;event.alliedAssignments=scope.alliedAssignments;event.enemyAssignments=scope.enemyAssignments;
        event.tryCalls=scope.tryCalls;event.ordinaryTryCalls=scope.ordinaryTryCalls;event.generationWeights=scope.weights;
        event.locationCandidates=scope.locationCandidates;event.locationAttempts=scope.locationAttempts;event.locationPromotions=scope.locationPromotions;
        event.locationStage=scope.locationStage;
        event.preparations=scope.preparations;event.cooldownChecks=scope.cooldownChecks;
        event.emptyCooldownPasses=scope.emptyCooldownPasses;event.cooldownRejected=scope.cooldownRejected;
        event.opportunity=scope.opportunity;
        mission_audit::Enqueue(event);lastPass=current;
    }
}
inline Address __fastcall Pass(Address runtime){
    if(!installed || scope.runtime || !eligibleRuntime(runtime))return originalPass(runtime);
    Restore restore;scope={runtime,0};const auto gate=At<Address>(runtime,0x1F8);
    const auto result=originalPass(runtime);OfferBackgroundLocations(runtime);
    if(scope.accepted && !scope.opportunity)nextOpportunity.store(clock()+locationRetryMs,std::memory_order_relaxed);
    Observe(runtime,gate);return result;
}
inline Address __fastcall Maintenance(Address runtime){
    const auto result=originalMaintenance(runtime);
    if(!installed || scope.runtime || clock()<nextOpportunity.load(std::memory_order_relaxed) || !eligibleRuntime(runtime))return result;
    // Same native thread, after maintenance has settled its mission iteration.
    // Do not rerun turn advancement, expiry or the full native generation pass.
    Restore restore;scope={runtime,0};OfferBackgroundLocations(runtime);
    if(scope.locationStage)Observe(runtime,At<Address>(runtime,0x1F8));return result;
}
inline bool EmptyCooldownTable(Address member){
    const auto table=At<Address>(member,0x258);if(!table.readable || !table.value)return false;
    const auto entries=Read<Address>(table.value),owner=At<Address>(table.value,0x10);
    const auto count=At<unsigned>(table.value,8);
    return entries.readable && !entries.value && count.readable && !count.value && owner.readable && !owner.value;
}
inline Address CooldownCategory(){return At<Address>(image,0x2701A18).value;}
using CategoryOwnerFn=Address(*)();inline CategoryOwnerFn cooldownCategory=&CooldownCategory;
inline bool __fastcall Cooldown(Address member,Address record,Address caller){
    const bool result=originalCooldown(member,record);
    const bool tracked=Active() && scope.supplemental && scope.preparingMember==member && scope.selectingMember==member &&
        Category(scope.selectingCategory)>=0 && caller==image+0x596DCE;
    if(!tracked)return result;++scope.cooldownChecks;if(result)return true;
    const auto name=ReadRecord(record);const int category=Category(scope.selectingCategory);
    if(((category==0 && name.Named("PowerStruggle_CD")) || (category==1 && name.Named("HuntingMission_CD"))) &&
        initCooldowns && EmptyCooldownTable(member) && LocationCandidate(scope.runtime,member)){
        const auto owner=cooldownCategory();const auto count=At<unsigned>(owner,0x28);
        if(owner && owner==At<Address>(record,0x18).value && count.readable && count.value && count.value<=64){
            // Same initializer as the native cooldown setter. The exact empty
            // loaded table has no saved deadline to erase. Initializing its key
            // slots also lets future native cooldown setters retain deadlines.
            initCooldowns(At<Address>(member,0x258).value,owner);
            if(originalCooldown(member,record)){++scope.emptyCooldownPasses;return true;}
        }
    }
    ++scope.cooldownRejected;return false;
}
inline bool __fastcall Prepare(Address runtime,Address member,Address category,Address random,Address group){
    const bool tracked=Active() && runtime==scope.runtime && scope.supplemental && Category(category)>=0;
    struct RestorePreparing{Address old=scope.preparingMember;~RestorePreparing(){scope.preparingMember=old;}} restore;
    scope.preparingMember=tracked?member:0;if(tracked)++scope.preparations;
    return originalPrepare(runtime,member,category,random,group);
}
inline Address __fastcall Weight(Address entry){
    const auto result=originalWeight(entry);
    if(!Active())return result;
    ++scope.weightCalls;const auto category=Read<Address>(entry).value;if(Category(category)<0)return result;
    ++scope.ordinaryWeightCalls;
    const auto count=At<unsigned>(entry,0xC);const auto native=At<float>(entry,8);
    auto& observed=scope.weights[CategorySlot(category)];observed.record=category;observed.name=mission_audit::RecordName(category);
    observed.count=count.value;observed.valid=count.readable && native.readable && std::isfinite(native.value);
    observed.native=observed.valid?native.value:0;observed.effective=observed.native;
    if(!count.readable || !native.readable || !std::isfinite(native.value) || native.value<0)return result;
    float weight=0;
    if(scope.accepted<config.maxNewPerUpdate && count.value<config.targetPerCategory)
        weight=(std::max)(native.value,10.0f*float(config.targetPerCategory-count.value)/float(config.targetPerCategory));
    // Only the native runtime's transient selection cache is modified.
    std::memcpy(reinterpret_cast<void*>(entry+8),&weight,sizeof(weight));observed.effective=weight;return result;
}
inline Address __fastcall Assign(Address runtime,Address member){
    if(Active() && runtime==scope.runtime){
        ++scope.assignmentCalls;
        const auto flags=At<std::uint64_t>(member,0x508);
        if(flags.readable){if(flags.value&(1ull<<27))++scope.alliedAssignments;else ++scope.enemyAssignments;}
    }
    return originalAssign(runtime,member);
}
inline bool __fastcall Try(Address runtime,Address member,Address category,Address random){
    const bool tracked=Active() && runtime==scope.runtime;
    if(tracked){++scope.tryCalls;if(Category(category)>=0)++scope.ordinaryTryCalls;}
    // Keep the row setup's ordering and follower filter, but do not manufacture
    // ambient, story, siege or online events in this extra opportunity.
    if(tracked && scope.supplemental && Category(category)<0)return false;
    struct RestoreSelection{Address member=scope.selectingMember,category=scope.selectingCategory;
        ~RestoreSelection(){scope.selectingMember=member;scope.selectingCategory=category;}} restore;
    if(tracked){scope.selectingMember=member;scope.selectingCategory=category;}
    const bool result=originalTry(runtime,member,category,random);
    if(tracked && mission_audit::accepting.load() && Category(category)>=0){
        const auto role=At<Address>(member,0x318).value,row=At<Address>(member,0x268).value;
        const SelectionObservation observation{member,category,row,role,At<std::uint16_t>(mission_audit::world(),0x218).value,result};
        if(!SelectionChanged(observation))return result;
        auto event=mission_audit::Snapshot(result?"generation-selection-succeeded":"generation-selection-failed-before-commit");
        event.incoming=category;event.incomingName=mission_audit::RecordName(category);
        event.selectionProbe=true;event.selectionMember=member;
        event.selectionRole=mission_audit::RecordName(role);event.selectionRow=mission_audit::RecordName(row);
        mission_audit::Enqueue(event);
    }
    return result;
}
inline bool __fastcall Build(Address output,Address definition,Address category,Address runtime,Address flag,Address bindings){
    const bool tracked=Active() && runtime==scope.runtime && Category(category)>=0;
    if(Active()){++scope.buildCalls;if(tracked)++scope.ordinaryBuildCalls;}
    if(tracked && scope.accepted>=config.maxNewPerUpdate){Audit("generation-rejected-pass-limit",0,category);return false;}
    const auto result=originalBuild(output,definition,category,runtime,flag,bindings);
    if(Active() && result)++scope.nativeBuildSuccess;
    if(!result || !tracked)return result;
    const char* failure=Conflict(runtime,output);
    if(!failure && !hasFreeQuest(output))failure="generation-rejected-no-free-quest";
    if(failure){Audit(failure,output,category);return false;}
    ++scope.accepted;Audit("generation-candidate-accepted",output,category);return true;
}
inline bool Remove(){
    bool ok=nemesis_preservation::Remove();for(auto& hook:hooks)if(hook){if(!hook->unHook()){ok=false;continue;}hook.reset();}
    if(!ok)return false;for(auto& gateway:gateways)ok=gateway.Remove()&&ok;
    ok=builderGateway.Remove()&&ok;ok=preparationGateway.Remove()&&ok;
    if(!ok)return false;installed=false;lastPass={};pace={};nextOpportunity=0;opportunitySequence=0;return true;
}
inline bool Install(Config settings={}){
    if(installed)return false;for(const auto& hook:hooks)if(hook)return false;
    if(settings.targetPerCategory<1 || settings.targetPerCategory>12 || settings.maxNewPerUpdate<1 || settings.maxNewPerUpdate>4)return false;
    config=settings;if(!config.enabled)return true;image=ring_might::Base();
    constexpr std::array<Address,9> rvas{0x597A9C,0x5963E0,0x7DFF2C,0x19EFAB4,0x5924EC,0x5935DC,0x1BC0C2C,0xFE1CA0,0x596C38};
    constexpr std::array<std::array<unsigned char,12>,9> signatures{{
        {0x48,0x8b,0xc4,0x48,0x89,0x58,0x10,0x48,0x89,0x70,0x18,0x48},
        {0x48,0x89,0x5c,0x24,0x08,0x57,0x48,0x83,0xec,0x50,0x48,0x8b},
        {0x48,0x81,0xec,0xd8,0,0,0,0x83,0x64,0x24,0x40,0},
        {0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x6c,0x24,0x10,0x48,0x89},
        {0x48,0x8b,0xc4,0x48,0x89,0x58,0x08,0x48,0x89,0x70,0x18,0x48},
        {0x48,0x8b,0xc4,0x48,0x89,0x58,0x08,0x48,0x89,0x70,0x10,0x48},
        {0x48,0x83,0xec,0x28,0x48,0x8b,0x89,0x58,0x02,0,0,0x48},
        {0x48,0x89,0x4c,0x24,0x08,0x55,0x41,0x55,0x41,0x56,0x41,0x57},
        {0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x54,0x24,0x10,0x55,0x56}}};
    for(unsigned i=0;i<rvas.size();++i){const auto bytes=Read<std::array<unsigned char,12>>(image+rvas[i]);if(!bytes.readable || bytes.value!=signatures[i])return false;}
    constexpr std::array<Address,7> helperRvas{0x596270,0x1E4F54,0x7A97DC,0x59662C,0x597F28,0x2F9F90,0x1BBF840};
    constexpr std::array<std::array<unsigned char,12>,7> helperSignatures{{
        {0x48,0x89,0x5c,0x24,0x18,0x48,0x89,0x7c,0x24,0x20,0x55,0x48},
        {0x48,0x83,0xec,0x28,0x4c,0x8b,0xd1,0xe8,0x40,0,0,0},
        {0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x8b,0xd9,0xe8,0x26,0},
        {0x48,0x83,0xec,0x28,0x4c,0x8b,0xd1,0xe8,0x40,0,0,0},
        {0x40,0x53,0x48,0x83,0xec,0x20,0x48,0xb8,0,0,0,0},
        {0x48,0x8b,0x05,0xd1,0xac,0x73,0x02,0x48,0x3b,0x05,0xd2,0xac},
        {0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10,0x57,0x48}}};
    for(unsigned i=0;i<helperRvas.size();++i){const auto bytes=Read<std::array<unsigned char,12>>(image+helperRvas[i]);if(!bytes.readable || bytes.value!=helperSignatures[i])return false;}
    clearGroup=reinterpret_cast<OneFn>(image+0x61E9DC);enumerateQuests=reinterpret_cast<EnumerateFn>(image+0x59785C);
    refreshWeights=reinterpret_cast<OneFn>(image+0x596270);rankOf=reinterpret_cast<OneFn>(image+0x1E4F54);
    notifyChanged=reinterpret_cast<OneFn>(image+0x7A97DC);typeOf=reinterpret_cast<TypeFn>(image+0x59662C);
    // System.GetPlayer -> CPlayerObj. 0x631B1C returns a different player-related
    // object; it must not be interpreted using the actor/stats layout.
    memberEligible=reinterpret_cast<MemberEligibleFn>(image+0x597F28);playerActor=reinterpret_cast<PlayerFn>(image+0x2F9F90);
    initCooldowns=reinterpret_cast<InitCooldownFn>(image+0x1BBF840);
    const std::array<Address,9> callbacks{reinterpret_cast<Address>(&Pass),reinterpret_cast<Address>(&Weight),reinterpret_cast<Address>(&Build),reinterpret_cast<Address>(&QuestCandidate),reinterpret_cast<Address>(&Assign),reinterpret_cast<Address>(&Try),reinterpret_cast<Address>(&Cooldown),reinterpret_cast<Address>(&Maintenance),reinterpret_cast<Address>(&Prepare)};
    for(unsigned i=0;i<rvas.size();++i){
        const auto slot=i>=3?i-1:i;
        const bool created=i==2?builderGateway.Create(callbacks[i]):i==8?preparationGateway.Create(callbacks[i],1):gateways[slot].Create(callbacks[i],false,i==6);
        if(!created){Remove();return false;}
        const auto target=i==2?builderGateway.allocation.entry:i==8?preparationGateway.allocation.entry:gateways[slot].entry;
        hooks[i]=std::make_unique<PLH::x64Detour>(image+rvas[i],target,&trampolines[i]);
        if(!hooks[i]->hook()){hooks[i].reset();Remove();return false;}
        if(i==0)originalPass=PLH::FnCast(trampolines[i],static_cast<OneFn>(nullptr));
        if(i==1)originalWeight=PLH::FnCast(trampolines[i],static_cast<OneFn>(nullptr));
        if(i==2)originalBuild=PLH::FnCast(trampolines[i],static_cast<BuildFn>(nullptr));
        if(i==3)originalQuestCandidate=PLH::FnCast(trampolines[i],static_cast<PairFn>(nullptr));
        if(i==4)originalAssign=PLH::FnCast(trampolines[i],static_cast<PairFn>(nullptr));
        if(i==5)originalTry=PLH::FnCast(trampolines[i],static_cast<TryFn>(nullptr));
        if(i==6)originalCooldown=PLH::FnCast(trampolines[i],static_cast<CooldownFn>(nullptr));
        if(i==7)originalMaintenance=PLH::FnCast(trampolines[i],static_cast<OneFn>(nullptr));
        if(i==8)originalPrepare=PLH::FnCast(trampolines[i],static_cast<PrepareFn>(nullptr));
    }
    if(!nemesis_preservation::Install(image)){Remove();return false;}
    installed=true;
    sow::console::Print("[NemesisGeneration] v6 installed; maintenance-driven 15s opportunities; native empty cooldown-table repair; ordinary target=%u budget=%u; real missions reserved\n",config.targetPerCategory,config.maxNewPerUpdate);
    return true;
}
} // namespace sow::nemesis_generation
