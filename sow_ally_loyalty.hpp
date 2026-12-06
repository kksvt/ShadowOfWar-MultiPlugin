#pragma once
#include "sow_cheat_death.hpp"
#include "sow_ring_might.hpp"

// Block betrayal at encounter admission, member-event effects and the combat
// faction-change action. Never blanket-hook the follower setter: it is also
// used by spawning, garrison operations, scripted characters and shunning.
namespace sow::ally_loyalty {
inline bool installed=false;
inline Address image=0;
using AttemptFn=char(__fastcall*)(Address,Address,Address);
using EventFn=Address(__fastcall*)(Address,Address);
using ActionFn=void(__fastcall*)(Address,Address,Address);
using FollowerFn=Address(__fastcall*)(Address,bool);
inline AttemptFn originalAttempt=nullptr;
inline EventFn originalEvent=nullptr;
inline ActionFn originalAction=nullptr;
inline FollowerFn originalFollower=nullptr;
inline std::array<std::unique_ptr<PLH::x64Detour>,4> hooks;
inline std::array<std::uint64_t,4> trampolines{};
inline std::array<QueryGateway,4> gateways;
inline thread_local Address transformationMember=0;
using LookupFn=Address(*)(Address,const char*);
inline LookupFn lookup=&ring_might::Lookup;
inline bool MainCampaign() {
    const auto globals=At<Address>(image,0x26FFAA8);
    const auto manager=At<Address>(globals.value,0x6C68);
    return globals.readable && globals.value && manager.readable && manager.value &&
        cheat_death::MainFaction(ReadRecord(At<Address>(manager.value,0x1B8).value));
}
inline bool(*mainCampaign)()=&MainCampaign;
using ResolveFn=bool(*)(Address,Address,Address*);
inline ResolveFn resolve=&ResolveNative;

inline bool OwnedOrdinary(Address member) {
    const auto flags=At<std::uint64_t>(member,0x508);
    const auto preset=At<Address>(member,0x190);
    const auto faction=At<Address>(member,0x178);
    return member && flags.readable && (flags.value&(1ull<<27)) && preset.readable && !preset.value &&
        faction.readable && cheat_death::MainFaction(ReadRecord(faction.value));
}
inline bool HostileReturn(const Record& r) {
    return r.Named("CheatDeath_Betrayal") || r.Named("CheatDeath_Bleedout_Betrayal");
}
inline bool BetrayalAttempt(const Record& r) {
    for(const auto* name:{"General_Betrayal_Periodic","PC_SummonBodyguard_Betrayal",
        "AI_BecomeHighestLevelFollower_Betrayal","AI_LevelUpBlocked_Betrayal","PC_Humiliated_Betrayal",
        "PC_Kill_BloodBrother_Betrayal","AI_Tortured_Betrayal",
        "HierarchyFull_3_Follower_Betrayal_1","HierarchyFull_3_Follower_Betrayal_2","HierarchyFull_3_Follower_Betrayal_3",
        "HierarchyFull_4_Follower_Betrayal_1","HierarchyFull_4_Follower_Betrayal_2",
        "HierarchyFull_4_Follower_Betrayal_3","HierarchyFull_4_Follower_Betrayal_4"})if(r.Named(name))return true;
    return false;
}
inline bool BetrayalEvent(const Record& r) {
    for(const auto* name:{"ActiveBetrayalFromAbuse","ActiveBetrayalAmbush","Ambush_Presented_Betrayal",
        "Ambush_Presented_Betrayal_ArbitraryReason","Ambush_Presented_Betrayal_BloodBro",
        "BrotherKilledByBrother","RescueFlipFollower",
        "Betrayal_Presented_3_Follower_Betrayal_1","Betrayal_Presented_3_Follower_Betrayal_2",
        "Betrayal_Presented_4_Follower_Betrayal_1","Betrayal_Presented_4_Follower_Betrayal_2",
        "Betrayal_Presented_4_Follower_Betrayal_3"})if(r.Named(name))return true;
    return false;
}
inline char __fastcall Attempt(Address manager,Address definition,Address member) {
    if(installed && mainCampaign()) {
        const auto record=ReadRecord(definition);
        if(BetrayalAttempt(record) && (!member || OwnedOrdinary(member)))return 0;
        if(HostileReturn(record) && OwnedOrdinary(member)) {
            // Use the full native loyal definition, including its pre-spawn,
            // presentation, completion and hierarchy handoff. No pending-bit edits.
            const auto loyal=lookup(0x2701C00,"CheatDeath_FollowerStillLoyal");
            if(!ReadRecord(loyal).Named("CheatDeath_FollowerStillLoyal"))return 0;
            definition=loyal;
        }
    }
    return originalAttempt(manager,definition,member);
}
inline Address __fastcall Event(Address member,Address context) {
    struct Restore{Address prior=transformationMember;~Restore(){transformationMember=prior;}}restore;
    transformationMember=0;
    if(installed && mainCampaign() && OwnedOrdinary(member)) {
        const auto record=ReadRecord(At<Address>(context,0x20).value);
        if(BetrayalEvent(record))return 0;
        if(record.Named("Active_RoleTransformation"))transformationMember=member;
    }
    return originalEvent(member,context);
}
inline void __fastcall Action(Address record,Address stats,Address source) {
    if(installed && ReadRecord(record).Named("False") && mainCampaign()) {
        const auto actor=At<Address>(stats,0x28),npc=At<Address>(stats,0x38);
        Address member=0;
        if(actor.readable && actor.value && npc.readable && npc.value &&
            At<Address>(actor.value,0x26A8).value==stats && At<Address>(npc.value,0x26A8).value==stats &&
            resolve(image+offset::actorToMemberRva,actor.value,&member) &&
            OwnedOrdinary(member))return;
    }
    originalAction(record,stats,source);
}
inline Address __fastcall Follower(Address member,bool value) {
    // A special return still receives its native role/scar/rewards. Suppress
    // only its loss of allegiance, while that exact member event is running.
    if(installed && !value && member && transformationMember==member && OwnedOrdinary(member))return 1;
    return originalFollower(member,value);
}
inline bool Remove() {
    installed=false;bool ok=true;
    for(auto& hook:hooks){if(hook && !hook->unHook()){ok=false;continue;}hook.reset();}
    if(ok){for(auto& gateway:gateways)if(!gateway.Remove())ok=false;}
    if(ok){originalAttempt=nullptr;originalEvent=nullptr;originalAction=nullptr;originalFollower=nullptr;}
    return ok;
}
inline bool Install(Address base,bool enabled=true) {
    if(installed)return false;for(const auto& hook:hooks)if(hook)return false;
    for(const auto& gateway:gateways)if(gateway.entry)return false;
    if(!enabled)return true;image=base;
    struct Signature{Address rva;std::array<unsigned char,12> bytes;};
    constexpr Signature signatures[]{
        {0x1C5E358,{0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x18,0x48,0x89}},
        {0x630644,{0x48,0x89,0x5c,0x24,0x20,0x55,0x56,0x57,0x41,0x54,0x41,0x55}},
        {0x1A6F0B8,{0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x18,0x57,0x48}},
        {0x7D52B0,{0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10,0x48,0x89}}};
    for(const auto& s:signatures)if(Read<std::array<unsigned char,12>>(base+s.rva).value!=s.bytes)return false;
    constexpr std::array<unsigned char,12> resolver{0x48,0x8b,0x05,0x81,0x21,0x57,0x02,0x48,0x8d,0x91,0x08,0x27};
    if(Read<std::array<unsigned char,12>>(base+offset::actorToMemberRva).value!=resolver)return false;
    const Address callbacks[]{reinterpret_cast<Address>(&Attempt),reinterpret_cast<Address>(&Event),reinterpret_cast<Address>(&Action),reinterpret_cast<Address>(&Follower)};
    for(unsigned i=0;i<4;++i){
        if(!gateways[i].Create(callbacks[i])){Remove();return false;}
        hooks[i]=std::make_unique<PLH::x64Detour>(base+signatures[i].rva,gateways[i].entry,&trampolines[i]);
        if(!hooks[i]->hook()){hooks[i].reset();Remove();return false;}
        if(i==0)originalAttempt=reinterpret_cast<AttemptFn>(trampolines[i]);
        else if(i==1)originalEvent=reinterpret_cast<EventFn>(trampolines[i]);
        else if(i==2)originalAction=reinterpret_cast<ActionFn>(trampolines[i]);
        else originalFollower=reinterpret_cast<FollowerFn>(trampolines[i]);
    }
    installed=true;sow::console::Puts("[AllyLoyalty] installed; ordinary campaign betrayals blocked; hostile follower returns use loyal encounter; shunning retained");
    return true;
}
} // namespace sow::ally_loyalty
