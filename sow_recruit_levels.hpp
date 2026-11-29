#pragma once
#include "sow_query_gateway.hpp"
#include "sow_ring_might.hpp"
#include "sow_cheat_death.hpp"
#include <atomic>
#include <cstdio>

namespace sow::recruit_levels {
using PredicateFn=bool(__fastcall*)(Address,Address,Address);
using KindFn=unsigned(__fastcall*)(Address);
using LevelFn=Address(__fastcall*)(Address,unsigned);
using CapFn=unsigned(__fastcall*)(Address,bool,bool*);
inline PredicateFn originalPredicate=nullptr;
inline KindFn originalKind=nullptr;
inline LevelFn originalLevel=nullptr;
inline CapFn originalCap=nullptr;
inline Address image=0;
inline bool installed=false,diagnostics=false;
inline int followerMaxLevel=85; // Displayed level; -1 uses the native character maximum.
inline bool ValidMaxLevel(int value){return value==-1 || (value>=1 && value<=100);}
inline std::array<std::unique_ptr<PLH::x64Detour>,4> hooks;
inline std::array<std::uint64_t,4> trampolines{};
inline std::array<QueryGateway,4> gateways;
inline thread_local Address predicateScope=0;
struct LevelScope {Address member=0,character=0;unsigned requested=0;};
inline thread_local LevelScope levelScope{};
inline std::atomic<Address> lastTarget{0},lastMember{0};

inline void Log(const char* event,Address value=0,bool force=false){
    if(!force && !diagnostics)return;
    char line[300]{};std::snprintf(line,sizeof(line),"[RecruitLevels] %s subject=%p\n",event,reinterpret_cast<void*>(value));
    OutputDebugStringA(line);if(GetConsoleWindow()){sow::console::Write(line);}
}
inline bool OrcType(const Record& r){
    return r.Named("Orc_Infantry_FacA") || r.Named("Orc_Spearman_FacA") || r.Named("Orc_Defender_FacA") ||
        r.Named("Orc_Berserker_FacA") || r.Named("Orc_Archer_FacA") || r.Named("OlogHai_Infantry");
}
inline Address PlayerActor(){return At<Address>(At<Address>(image,0x26FFA98).value,0x888).value;}
inline bool Talion(){
    const auto actor=PlayerActor(),stats=At<Address>(actor,0x26A8).value;
    return actor && stats && At<Address>(stats,0x28).value==actor && ring_might::IsPlayer(stats) &&
        ReadRecord(At<Address>(stats,0x60).value).Named("Player_Character");
}
inline bool EligibleTarget(Address inventory,Address target){
    const auto stats=At<Address>(inventory,0x440).value,actor=At<Address>(stats,0x28).value;
    if(!actor || actor!=PlayerActor() || At<Address>(actor,0x2348).value!=inventory ||
        At<Address>(actor,0x26A8).value!=stats || !Talion() || !target || target==actor)return false;
    const auto targetStats=At<Address>(target,0x26A8).value;
    const auto index=At<int>(target,0x2710);const auto health=At<float>(targetStats,0x42C);
    return targetStats && At<Address>(targetStats,0x28).value==target &&
        OrcType(ReadRecord(At<Address>(targetStats,0x60).value)) && index.readable && index.value>=0 &&
        At<Address>(target,0x2708).value && health.readable && std::isfinite(health.value) && health.value>0;
}
inline bool EligibleFollower(Address member){
    if(!member)return false;
    const auto flags=At<std::uint64_t>(member,0x508),seed=At<Address>(member,0x168);
    const auto cls=ReadRecord(At<Address>(member,0x278).value);
    const auto faction=ReadRecord(At<Address>(member,0x178).value);
    const bool campaign=cheat_death::MainFaction(faction) || (faction.nameComplete && std::strncmp(faction.name.data(),"InvasionFaction_",16)==0);
    return flags.readable && (flags.value&(1ull<<27)) && !(flags.value&4) && seed.readable && seed.value &&
        campaign &&
        !At<Address>(member,0x190).value && ReadRecord(At<Address>(member,0x318).value).nameComplete &&
        cls.nameComplete && (std::strncmp(cls.name.data(),"Orc_",4)==0 || std::strncmp(cls.name.data(),"Olog_",5)==0 ||
            cls.Named("OlogHai_Infantry"));
}
inline bool(*eligibleTarget)(Address,Address)=&EligibleTarget;
inline bool(*eligibleFollower)(Address)=&EligibleFollower;

inline bool __fastcall Predicate(Address record,Address inventory,Address target){
    struct Restore {Address previous=predicateScope;~Restore(){predicateScope=previous;}}restore;
    predicateScope=0;
    if(installed && eligibleTarget(inventory,target)){
        // This negative option exists solely to display the level failure. Other
        // failed-recruit options (items, story gates) retain their native order.
        if(ReadRecord(record).Named("Recruit_Fail_Level_DisabledButton"))return false;
        predicateScope=record;
    }
    return originalPredicate(record,inventory,target);
}
inline unsigned __fastcall Kind(Address record){
    const auto kind=originalKind(record);
    // 0 = no level clause, 1 = player >= target, 2 = player < target.
    // Remove only the positive clause in a validated player interrogation scope.
    if(installed && predicateScope && predicateScope==record && kind==1){
        if(diagnostics && lastTarget.exchange(record)!=record)Log("player recruitment level clause omitted",record);
        return 0;
    }
    return kind;
}
inline Address __fastcall Level(Address member,unsigned requested){
    struct Restore {LevelScope previous=levelScope;~Restore(){levelScope=previous;}}restore;
    levelScope={};
    if(installed && eligibleFollower(member))levelScope={member,At<Address>(member,0x188).value,requested};
    return originalLevel(member,requested);
}
inline unsigned __fastcall Cap(Address character,bool follower,bool* playerLimited){
    const auto native=originalCap(character,follower,playerLimited);
    if(!installed || !playerLimited || !levelScope.member ||
        character!=levelScope.character)return native;
    bool ignored=false;
    const auto ordinary=originalCap(character,false,&ignored);
    const auto effective=followerMaxLevel==-1?ordinary:(std::min)(ordinary,static_cast<unsigned>(followerMaxLevel-1));
    if(effective==native)return native;
    *playerLimited=false;
    if(diagnostics && lastMember.exchange(levelScope.member)!=levelScope.member){
        char text[180]{};std::snprintf(text,sizeof(text),"follower cap native=%u effective=%u characterMax=%u configured=%d",native+1,effective+1,ordinary+1,followerMaxLevel);
        Log(text,levelScope.member);
    }
    return effective; // Native setter applies requested lower levels and the effective cap.
}
inline bool Remove(){
    bool ok=true;for(auto& h:hooks)if(h){if(!h->unHook()){ok=false;continue;}h.reset();}
    if(!ok)return false;for(auto& g:gateways)ok=g.Remove()&&ok;
    if(ok){installed=false;predicateScope=0;levelScope={};lastTarget=0;lastMember=0;}
    return ok;
}
inline bool Install(bool enabled=true,bool log=false,int maxLevel=85){
    if(installed)return false;for(const auto& h:hooks)if(h)return false;
    if(!ValidMaxLevel(maxLevel))return false;
    diagnostics=log;followerMaxLevel=maxLevel;if(!enabled)return true;image=ring_might::Base();
    struct Signature {Address rva;std::array<unsigned char,12> bytes;};
    constexpr Signature signatures[]{
        {0x6B8B14,{0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x6c,0x24,0x18,0x48,0x89}},
        {0x6B9198,{0x48,0x83,0xec,0x28,0x4c,0x8b,0xd1,0xe8,0x40,0,0,0}},
        {0x35188C,{0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x55,0x57}},
        {0x3517E0,{0x48,0x89,0x5c,0x24,0x08,0x57,0x48,0x83,0xec,0x20,0x49,0x8b}}};
    for(const auto& s:signatures){const auto actual=Read<std::array<unsigned char,12>>(image+s.rva);if(!actual.readable || actual.value!=s.bytes)return false;}
    const Address replacements[]{reinterpret_cast<Address>(&Predicate),reinterpret_cast<Address>(&Kind),reinterpret_cast<Address>(&Level),reinterpret_cast<Address>(&Cap)};
    for(unsigned i=0;i<4;++i){
        if(!gateways[i].Create(replacements[i])){Remove();return false;}
        hooks[i]=std::make_unique<PLH::x64Detour>(image+signatures[i].rva,gateways[i].entry,&trampolines[i]);
        if(!hooks[i]->hook()){hooks[i].reset();Remove();return false;}
    }
    originalPredicate=PLH::FnCast(trampolines[0],static_cast<PredicateFn>(nullptr));
    originalKind=PLH::FnCast(trampolines[1],static_cast<KindFn>(nullptr));
    originalLevel=PLH::FnCast(trampolines[2],static_cast<LevelFn>(nullptr));
    originalCap=PLH::FnCast(trampolines[3],static_cast<CapFn>(nullptr));
    installed=true;char text[220]{};std::snprintf(text,sizeof(text),"v2 installed; higher-level Orc/Olog recruitment; followerMaxLevel=%d; native character maximum and other recruitment checks retained",followerMaxLevel);
    Log(text,0,true);return true;
}
} // namespace sow::recruit_levels
