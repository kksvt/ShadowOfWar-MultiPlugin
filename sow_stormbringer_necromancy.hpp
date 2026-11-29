#pragma once
#include "sow_cheat_death.hpp"
#include "sow_defender_slots.hpp"
#include "sow_ring_might.hpp"

namespace sow::stormbringer_necromancy {
using RewardFn=Address(__fastcall*)(Address,Address,Address,bool);
using AppendFn=bool(__fastcall*)(Address,const Address*);
using ItemFn=bool(__fastcall*)(Address,Address,Address,unsigned char,Address);
inline RewardFn original=nullptr;inline AppendFn append=nullptr;inline ItemFn giveItem=nullptr;
inline defender_slots::PushFn push=nullptr;inline defender_slots::EraseFn erase=nullptr;
inline defender_slots::UpdateFn rebuild=nullptr;
inline Address image=0;inline bool installed=false;inline thread_local bool applying=false;
inline std::unique_ptr<PLH::x64Detour> hook;inline QueryGateway gateway;inline std::uint64_t trampoline=0;
inline constexpr std::array<unsigned char,12> signature{0x48,0x8b,0xc4,0x48,0x89,0x58,0x10,0x44,0x88,0x48,0x20,0x4c};
struct Records {Address skin=0,curseItem=0;std::array<Address,2> markers{},pickers{},traits{};};
inline Address LookupOwner(Address owner,const char* name) {
    const auto n=At<unsigned>(owner,0x28);const auto entries=At<Address>(owner,0x38);
    if(!owner || !n.readable || !n.value || n.value>1000000 || !entries.readable || !entries.value)return 0;
    using Hash=unsigned(__fastcall*)(const char*,Address,unsigned);
    using Find=Address(__fastcall*)(Address,const unsigned*,unsigned);
    const auto hash=reinterpret_cast<Hash>(image+0x423E70)(name,0,0);
    const auto r=reinterpret_cast<Find>(image+0x278540)(entries.value,&hash,n.value);
    return At<Address>(r,0x18).value==owner && ReadRecord(r).Named(name)?r:0;
}
inline bool List(Address member,Address offset,std::array<Address,512>& values,std::size_t& size) {
    const auto b=At<Address>(member,offset),e=At<Address>(member,offset+8);const auto cap=At<unsigned>(member,offset+16);
    if(!b.readable || !e.readable || !cap.readable || e.value<b.value || (e.value-b.value)%8 ||
       (e.value-b.value)/8>512 || (e.value-b.value)/8>cap.value || cap.value>4096 || (!b.value && e.value))return false;
    size=(e.value-b.value)/8;
    for(std::size_t i=0;i<size;++i){const auto r=Read<Address>(b.value+8*i);if(!r.readable || !ReadRecord(r.value).nameComplete)return false;values[i]=r.value;}
    return At<Address>(member,offset).value==b.value && At<Address>(member,offset+8).value==e.value;
}
inline bool MainMember(Address member) {
    const auto world=At<Address>(At<Address>(image,0x26FFAA8).value,0x6C68).value;
    return world && cheat_death::MainFaction(ReadRecord(At<Address>(world,0x1B8).value)) &&
        cheat_death::MainFaction(ReadRecord(At<Address>(member,0x178).value));
}
using MainFn=bool(*)(Address);inline MainFn mainMember=&MainMember;
inline Records Resolve(Address member) {
    Records r;const auto slots=defender_slots::ReadSlots(member);
    std::array<Address,512> markers{},traits{};std::size_t nm=0,nt=0;
    if(!slots.valid || !slots.size || !List(member,0x1B0,markers,nm) || !nm || !List(member,0x198,traits,nt))return {};
    Address traitOwner=nt?At<Address>(traits[0],0x18).value:0;
    for(std::size_t i=0;!traitOwner && i<slots.size;++i)traitOwner=At<Address>(slots.slots[i].trait,0x18).value;
    const auto markerOwner=At<Address>(markers[0],0x18).value,pickerOwner=At<Address>(slots.slots[0].picker,0x18).value;
    r.skin=ring_might::Lookup(0x2700530,"orc_Cursed");r.curseItem=ring_might::Lookup(0x2700530,"Item_HasACurseTrait");
    r.markers={LookupOwner(markerOwner,"Marker_StatusEffect_Curse"),LookupOwner(markerOwner,"Marker_IsNecromancer")};
    r.pickers={LookupOwner(pickerOwner,"Picker_RaiseDead"),LookupOwner(pickerOwner,"Picker_Necromancer_SelfRes")};
    r.traits={LookupOwner(traitOwner,"Raise_Dead"),LookupOwner(traitOwner,"Necromancer_SelfRes")};
    if(!r.skin || !r.curseItem || !r.markers[0] || !r.markers[1] || !r.pickers[0] || !r.pickers[1] || !r.traits[0] || !r.traits[1])return {};
    return r;
}
using ResolveFn=Records(*)(Address);inline ResolveFn resolve=&Resolve;
inline bool Has(Address member,Address offset,Address record) {
    std::array<Address,512> values{};std::size_t n=0;
    return List(member,offset,values,n) && std::find(values.begin(),values.begin()+n,record)!=values.begin()+n;
}
inline bool Pin(Address member,Address picker,Address trait) {
    auto slots=defender_slots::ReadSlots(member);if(!slots.valid || !defender_slots::Editable(member))return false;
    bool kept=false;
    for(std::size_t i=slots.size;i>0;--i)if(slots.slots[i-1].picker==picker) {
        const auto& s=slots.slots[i-1];
        if(!kept && s.trait==trait && !s.unlocked && !s.flags && s.option==0){kept=true;continue;}
        if((s.trait && s.trait!=trait) || !erase(member+0x1E0,static_cast<unsigned>(i-1)))return false;
    }
    if(kept)return true;
    slots=defender_slots::ReadSlots(member);if(!slots.valid || slots.size>=512)return false;
    const defender_slots::Slot s{picker,trait,0,0,0,0};
    if(!push(member+0x1E0,&s))return false;
    const auto after=defender_slots::ReadSlots(member);
    return after.valid && after.size==slots.size+1 && after.slots[after.size-1].picker==picker && after.slots[after.size-1].trait==trait;
}
inline bool Apply(Address member) {
    if(!member || !mainMember(member) || !ReadRecord(At<Address>(member,0x318).value).Named("Role_StormBringer") ||
       !defender_slots::Editable(member) || !append || !push || !erase || !rebuild || !giveItem)return false;
    const auto r=resolve(member);const auto slots=defender_slots::ReadSlots(member);
    std::array<Address,512> markers{};std::size_t nm=0;
    const auto appearance=At<Address>(member,0x2D8);
    if(!r.skin || !r.curseItem || !r.markers[0] || !r.markers[1] || !r.pickers[0] || !r.pickers[1] || !r.traits[0] || !r.traits[1] ||
       !appearance.readable || !appearance.value || !slots.valid || slots.size>510 || !List(member,0x1B0,markers,nm) || nm>510)return false;
    for(const auto marker:r.markers)if(!Has(member,0x1B0,marker)) {
        if(!append(member+0x1B0,&marker) || !Has(member,0x1B0,marker))return false;
    }
    for(unsigned i=0;i<2;++i)if(!Pin(member,r.pickers[i],r.traits[i]))return false;
    rebuild(member,0); // Native trait items/catalysts/UI, after the reward's own removals.
    const bool traits=Has(member,0x198,r.traits[0]) && Has(member,0x198,r.traits[1]);
    const bool cursed=giveItem(member+0x50,member,r.curseItem,9,appearance.value);
    const bool skin=giveItem(member+0x50,member,r.skin,9,appearance.value);
    cheat_death::Log("Stormbringer extras member=%p necromancy=%u curseItem=%u cursedSkin=%u; native title/arm retained",
        reinterpret_cast<void*>(member),unsigned(traits),unsigned(cursed),unsigned(skin));
    return traits && skin;
}
inline Address __fastcall Reward(Address member,Address reward,Address context,bool allowSpawn) {
    const bool ours=installed && !applying && ReadRecord(reward).Named("ResReward_ChangeRole_Stormbringer");
    const auto result=original(member,reward,context,allowSpawn);
    if(ours){struct Guard{bool old=applying;~Guard(){applying=old;}} guard;applying=true;Apply(member);}
    return result;
}
inline bool Remove(){
    if(hook){if(!hook->unHook())return false;hook.reset();}
    if(!gateway.Remove())return false;
    installed=false;original=nullptr;append=nullptr;giveItem=nullptr;push=nullptr;erase=nullptr;rebuild=nullptr;return true;
}
inline bool Install(Address base,bool enabled=true) {
    if(installed || hook)return false;if(!enabled)return true;image=base;
    const auto bytes=Read<std::array<unsigned char,12>>(base+0x351AF8);
    if(!bytes.readable || bytes.value!=signature || !gateway.Create(reinterpret_cast<Address>(&Reward)))return false;
    hook=std::make_unique<PLH::x64Detour>(base+0x351AF8,gateway.entry,&trampoline);
    if(!hook->hook()){hook.reset();Remove();return false;}
    original=PLH::FnCast(trampoline,static_cast<RewardFn>(nullptr));append=reinterpret_cast<AppendFn>(base+0x115FF60);
    giveItem=reinterpret_cast<ItemFn>(base+0x355474);push=reinterpret_cast<defender_slots::PushFn>(base+0x7CD0CC);
    erase=reinterpret_cast<defender_slots::EraseFn>(base+0x7A7378);rebuild=reinterpret_cast<defender_slots::UpdateFn>(base+0x3528A0);
    installed=true;sow::console::Puts("[Stormbringer] v1 installed; cursed skin + raise dead/self-resurrection after native transformation");return true;
}
} // namespace sow::stormbringer_necromancy
