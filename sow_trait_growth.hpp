#pragma once
#include "sow_query_gateway.hpp"
#include "sow_cheat_death.hpp"
#include "sow_ring_might.hpp"
#include <cstdio>

namespace sow::trait_growth {
using DrawFn=Address(__fastcall*)(Address);
using UIntFn=unsigned(__fastcall*)(Address);
inline DrawFn originalDraw=nullptr;
inline UIntFn originalCap=nullptr,originalRowMax=nullptr,originalRewardMax=nullptr,rowMin=nullptr;
inline std::array<std::unique_ptr<PLH::x64Detour>,4> hooks;
inline std::array<std::uint64_t,4> trampolines{};
inline std::array<QueryGateway,4> gateways;
inline bool installed=false,diagnostics=false,extendGrowth=true,restoreGarrison=true;
inline unsigned maximumLevel=85;
inline thread_local Address memberScope=0;
using AppendFn=bool(__fastcall*)(Address,const Address*);
inline AppendFn append=nullptr;
inline Address(*lookup)(Address,const char*)=&ring_might::Lookup;

inline bool Eligible(Address member){
    const auto flags=At<std::uint64_t>(member,0x508);
    const auto level=At<unsigned>(member,0x4B8);
    const auto faction=ReadRecord(At<Address>(member,0x178).value);
    const auto cls=ReadRecord(At<Address>(member,0x278).value);
    // Ordinary living main-campaign captains. Undead/preset locks retain their
    // native meaning; DisableTraitChanges is not assumed to mean "garrison".
    constexpr auto excluded=1ull|4ull|(1ull<<21)|(1ull<<25)|(1ull<<38)|(1ull<<51);
    return member && flags.readable && !(flags.value&excluded) && level.readable && level.value<100 &&
        cheat_death::MainFaction(faction) && At<Address>(member,0x168).value &&
        !At<Address>(member,0x190).value && ReadRecord(At<Address>(member,0x318).value).nameComplete &&
        cls.nameComplete && (std::strncmp(cls.name.data(),"Orc_",4)==0 || std::strncmp(cls.name.data(),"Olog_",5)==0 ||
            std::strncmp(cls.name.data(),"OlogHai_Infantry",16)==0);
}
inline bool(*eligible)(Address)=&Eligible;
inline bool RestoreGarrison(Address member){
    if(!restoreGarrison || !eligible(member) || !(At<std::uint64_t>(member,0x508).value&(1ull<<27)) ||
        !ReadRecord(At<Address>(member,0x180).value).Named("Faction_Player"))return false;
    const auto begin=At<Address>(member,0x1F8),end=At<Address>(member,0x200);
    // Do not overwrite a surviving custom/partial progression list.
    if(!begin.readable || !end.readable || begin.value!=end.value)return false;
    const auto cls=ReadRecord(At<Address>(member,0x278).value);
    const char* baseName=nullptr;
    constexpr std::pair<const char*,const char*> baseClasses[]{
        {"Orc_Infantry","Traits_Infantry"},{"Orc_Spearman","Traits_Spearman"},
        {"Orc_Defender","Traits_Defender"},{"Orc_Berserker","Traits_Savage"},
        {"Orc_Archer","Traits_Archer"},{"Olog_","Traits_Olog"},{"OlogHai_Infantry","Traits_Olog"}};
    for(const auto& [prefix,bundle]:baseClasses)
        if(cls.nameComplete && std::strncmp(cls.name.data(),prefix,std::strlen(prefix))==0)baseName=bundle;
    if(!baseName)return false;
    const auto first=At<Address>(member,0x1B0),last=At<Address>(member,0x1B8);
    if(!first.readable || !last.readable || last.value<first.value || (last.value-first.value)%8 ||
        last.value-first.value>4096 || (!first.value && last.value))return false;
    const char* specialized=nullptr;unsigned specializations=0;
    constexpr const char* specs[]{"Destroyer","Tracker","Assassin","BeastMaster","Commander",
        "CombatMaster","Marksman","Tank","Berserker","Trickster"};
    for(Address p=first.value;p<last.value;p+=8){
        const auto marker=ReadRecord(Read<Address>(p).value);if(!marker.nameComplete)return false;
        for(const auto* name:specs){char key[80]{};std::snprintf(key,sizeof(key),"Marker_Specialization_%s",name);
            if(marker.Named(key)){if(!specialized || std::strcmp(specialized,name)!=0){specialized=name;++specializations;}}}
    }
    if(specializations>1 || At<Address>(member,0x1B0).value!=first.value || At<Address>(member,0x1B8).value!=last.value)return false;
    std::array<Address,4> desired{};unsigned count=0;
    // Faction_Player's own native RewardXPLevelSetup is Default. The base-class
    // and specialization attachments mirror XPLevelRewardSetupToAdd records.
    desired[count++]=lookup(0x2701C58,"Default");
    desired[count++]=lookup(0x2701C58,baseName);
    // Champion Tank reward definitions explicitly REMOVE Traits_Tank. The
    // marker alone cannot distinguish that history, so do not guess this table.
    if(specialized && std::strcmp(specialized,"Tank")!=0){
        char name[80]{};std::snprintf(name,sizeof(name),"Traits_%s",specialized);
        desired[count++]=lookup(0x2701C58,name);
        if(std::strcmp(specialized,"Berserker")==0)desired[count++]=lookup(0x2701C58,"BER_Hate");
    }
    for(unsigned i=0;i<count;++i)if(!desired[i] || !ReadRecord(desired[i]).nameComplete)return false;
    // Recheck immediately before native allocation/append. This runs on the
    // native level-up thread, never the console or a background memory writer.
    if(At<Address>(member,0x1F8).value!=begin.value || At<Address>(member,0x200).value!=end.value)return false;
    for(unsigned i=0;i<count;++i)if(!append(member+0x1F8,&desired[i]))return false;
    return At<Address>(member,0x200).value-At<Address>(member,0x1F8).value==count*8;
}
inline unsigned ExtendTerminalBand(unsigned native,unsigned minimum){
    // Only extend the final broad vanilla 60-level band. Earlier bands,
    // level-specific checkpoints and an unlimited (zero) maximum stay native.
    return memberScope && installed && extendGrowth && native==60 && minimum<native && maximumLevel>native ? maximumLevel:native;
}
inline unsigned __fastcall Cap(Address member){
    const auto native=originalCap(member);
    return installed && extendGrowth && memberScope==member && maximumLevel && native<maximumLevel-1 ? maximumLevel-1:native;
}
inline unsigned __fastcall RowMax(Address row){
    const auto native=originalRowMax(row);
    return installed && memberScope && native==60 ? ExtendTerminalBand(native,rowMin(row)):native;
}
inline unsigned __fastcall RewardMax(Address reward){
    const auto native=originalRewardMax(reward);
    // Faction reward MaxXPLevel is a second upper bound, independent of the row.
    return installed && extendGrowth && memberScope && native==60 && maximumLevel>native ? maximumLevel:native;
}
inline Address __fastcall Draw(Address member){
    struct Restore {Address previous=memberScope;~Restore(){memberScope=previous;}} restore;
    memberScope=installed && eligible(member)?member:0;
    const bool restored=memberScope && RestoreGarrison(member);
    const auto cursor=At<unsigned>(member,0x4C0),level=At<unsigned>(member,0x4B8);
    const auto begin=At<Address>(member,0x1F8),end=At<Address>(member,0x200);
    const auto nativeCap=memberScope && diagnostics?originalCap(member):0;
    const auto result=originalDraw(member);
    if(memberScope && diagnostics){
        char line[480]{};
        const bool valid=begin.readable && end.readable && end.value>=begin.value && (end.value-begin.value)%8==0 && end.value-begin.value<=2048;
        std::snprintf(line,sizeof(line),"[TraitGrowth] member=%p level=%u cursorBefore=%u nativeStop=%u configuredStop=%u rewardBundles=%llu bundlesReadable=%u cursorAfter=%u restoredGarrison=%u; native rolls retained\n",
            reinterpret_cast<void*>(member),level.value+1,cursor.value,nativeCap,maximumLevel,
            static_cast<unsigned long long>(valid?(end.value-begin.value)/8:0),unsigned(valid),At<unsigned>(member,0x4C0).value,unsigned(restored));
        OutputDebugStringA(line);if(GetConsoleWindow()){sow::console::Write(line);}
    }
    return result;
}
inline bool Remove(){
    bool ok=true;for(auto& h:hooks)if(h){if(!h->unHook()){ok=false;continue;}h.reset();}
    if(!ok)return false;for(auto& g:gateways)ok=g.Remove()&&ok;
    if(ok){installed=false;memberScope=0;}return ok;
}
inline bool Install(bool enabled=true,unsigned maxLevel=85,bool log=false,bool unlockGarrison=true){
    if(installed)return false;for(const auto& h:hooks)if(h)return false;
    if(maxLevel<2 || maxLevel>100)return false;
    diagnostics=log;maximumLevel=maxLevel;extendGrowth=enabled;restoreGarrison=unlockGarrison;if(!enabled && !unlockGarrison)return true;
    const auto image=reinterpret_cast<Address>(GetModuleHandleW(nullptr));
    struct Signature {Address rva;std::array<unsigned char,12> bytes;};
    constexpr Signature signatures[]{
        {0x34F9F0,{0x48,0x8b,0xc4,0x48,0x89,0x58,0x10,0x48,0x89,0x70,0x18,0x48}},
        {0xF847A0,{0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x8b,0x91,0x80,0x01,0}},
        {0x353014,{0x48,0x83,0xec,0x28,0x4c,0x8b,0xd1,0xe8,0x40,0,0,0}},
        {0x79A6AC,{0x48,0x83,0xec,0x28,0x4c,0x8b,0xd1,0xe8,0x40,0,0,0}},
        {0x353084,{0x48,0x83,0xec,0x28,0x4c,0x8b,0xd1,0xe8,0x40,0,0,0}},
        {0x114C2F4,{0x48,0x83,0xec,0x28,0x4c,0x8b,0xc2,0xe8,0x84,0x13,0x45,0xff}}};
    for(const auto& s:signatures){const auto actual=Read<std::array<unsigned char,12>>(image+s.rva);if(!actual.readable || actual.value!=s.bytes)return false;}
    rowMin=reinterpret_cast<UIntFn>(image+signatures[4].rva);
    append=reinterpret_cast<AppendFn>(image+signatures[5].rva);
    const Address replacements[]{reinterpret_cast<Address>(&Draw),reinterpret_cast<Address>(&Cap),reinterpret_cast<Address>(&RowMax),reinterpret_cast<Address>(&RewardMax)};
    for(unsigned i=0;i<4;++i){
        if(!gateways[i].Create(replacements[i])){Remove();return false;}
        hooks[i]=std::make_unique<PLH::x64Detour>(image+signatures[i].rva,gateways[i].entry,&trampolines[i]);
        if(!hooks[i]->hook()){hooks[i].reset();Remove();return false;}
    }
    originalDraw=PLH::FnCast(trampolines[0],static_cast<DrawFn>(nullptr));
    originalCap=PLH::FnCast(trampolines[1],static_cast<UIntFn>(nullptr));
    originalRowMax=PLH::FnCast(trampolines[2],static_cast<UIntFn>(nullptr));
    originalRewardMax=PLH::FnCast(trampolines[3],static_cast<UIntFn>(nullptr));
    installed=true;
    char line[260]{};std::snprintf(line,sizeof(line),"[TraitGrowth] v1 installed; extend=%u maxLevel=%u restoreGarrison=%u; missing progression restored on next level change; native chances retained\n",unsigned(extendGrowth),maximumLevel,unsigned(restoreGarrison));
    OutputDebugStringA(line);if(GetConsoleWindow()){sow::console::Write(line);}return true;
}
} // namespace sow::trait_growth
