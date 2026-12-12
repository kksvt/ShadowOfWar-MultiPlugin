#pragma once
#include "sow_grunt_aggression.hpp"
#include "sow_mask_buffs.hpp"
#include "sow_give_gear_catalog.hpp"
#include <string>
#include <string_view>
#include <vector>

namespace sow::give_gear {
inline bool Equal(std::string_view a,std::string_view b) {
    if(a.size()!=b.size())return false;
    for(std::size_t i=0;i<a.size();++i){auto lower=[](char c){return c>='A'&&c<='Z'?char(c+32):c;};if(lower(a[i])!=lower(b[i]))return false;}return true;
}
inline std::string Alias(std::string_view s){std::string out;for(char c:s){if(c>='A'&&c<='Z')c=char(c+32);if((c>='a'&&c<='z')||(c>='0'&&c<='9'))out+=c;}return out;}
inline const GearEntry* FindGear(std::string_view name) {
    for(const auto& g:gearCatalog)if(Equal(g.record,name))return &g;
    const GearEntry* match=nullptr;const auto alias=Alias(name);if(alias.empty())return nullptr;
    for(const auto& g:gearCatalog)if(Equal(g.primary,name)||Alias(g.label)==alias){if(match)return nullptr;match=&g;}return match;
}
inline bool AllowedBonus(const GearEntry& g,std::string_view name) {
    std::string_view pool(g.secondary);while(!pool.empty()){const auto end=pool.find('|');const auto part=pool.substr(0,end);if(Equal(part,name))return true;if(end==pool.npos)break;pool.remove_prefix(end+1);}return false;
}
inline const BonusEntry* FindBonus(const GearEntry& g,std::string_view name) {
    const BonusEntry* match=nullptr;const auto alias=Alias(name);
    for(const auto& b:bonusCatalog)if(b.slot==g.slot){
        if(Equal(b.record,name)||Equal(b.ng,name))return &b;
        if(!alias.empty()&&Alias(b.label)==alias){if(match)return nullptr;match=&b;}}
    return match;
}
inline const LookEntry* FindLook(std::string_view name) {
    if(Equal(name,"RangerSword"))name="Player_1HS_RangerSwordT1_Tint1_2Common";
    for(const auto& l:lookCatalog)if(Equal(l.record,name))return &l;
    const LookEntry* match=nullptr;const auto alias=Alias(name);
    for(const auto& l:lookCatalog)if(!alias.empty()&&Alias(l.label)==alias){if(match)return nullptr;match=&l;}return match;
}
using One=Address(__fastcall*)(Address);
using BuildFn=Address(__fastcall*)(Address,Address,Address,unsigned,Address);
using AddAffixFn=void(__fastcall*)(Address,Address);
using CloneOriginFn=Address(__fastcall*)(Address,Address,Address);
using AddFn=unsigned(__fastcall*)(Address,Address,unsigned,Address,bool,bool,Address*,bool);
using ChallengeFn=Address(__fastcall*)(Address,Address,const Address*,const unsigned*,Address,Address,bool*);
struct API {One construct=nullptr,destroy=nullptr,builder=nullptr,level=nullptr;BuildFn build=nullptr;AddAffixFn affix=nullptr;CloneOriginFn origin=nullptr;AddFn add=nullptr;ChallengeFn challenge=nullptr;};
inline API native{};
inline Address image=0;
// Existing localized "Rewards" string, verified in the inspected string DB.
// Native origin save reader 0x1C019F8: +0x18 NameHash, +0x1C RarityHash.
struct OriginData {Address gear=0,description=0,role=0;unsigned nameHash=0,rarityHash=0;};
static_assert(sizeof(OriginData)==0x20 && offsetof(OriginData,nameHash)==0x18 && offsetof(OriginData,rarityHash)==0x1C);
inline constexpr unsigned grantSourceString=0x35548B6C;
inline bool Initialize(Address base) {
    struct Signature{Address rva;std::array<unsigned char,12> bytes;};
    constexpr Signature signatures[]{
        {0x1C7CCC,{0x48,0x83,0xEC,0x28,0xE8,0xC3,0,0,0,0x83,0x49,0x20}},
        {0x1C7DB4,{0x40,0x53,0x48,0x83,0xEC,0x20,0x48,0x8D,0x05,0x37,0x2E,0xE1}},
        {0x11565A4,{0x48,0x83,0xEC,0x38,0x48,0x8B,0x44,0x24,0x60,0x48,0x89,0x44}},
        {0xFB98A0,{0x48,0x85,0xD2,0x0F,0x84,0x43,0x10,0,0,0x48,0x89,0x54}},
        {0x7B2BAC,{0x48,0x89,0x5C,0x24,0x08,0x57,0x48,0x83,0xEC,0x20,0x48,0x8B}},
        {0x1C0D9C,{0x48,0x83,0xEC,0x28,0x4C,0x8B,0xD1,0xE8,0x40,0,0,0}},
        {0x645D5C,{0x48,0x89,0x5C,0x24,0x08,0x48,0x89,0x74,0x24,0x10,0x57,0x48}},
        {0x4F76B4,{0x48,0x83,0xEC,0x28,0x48,0x8B,0x91,0xC8,0,0,0,0x48}}};
    for(const auto& s:signatures){const auto bytes=Read<std::array<unsigned char,12>>(base+s.rva);if(!bytes.readable||bytes.value!=s.bytes)return false;}
    constexpr std::array<unsigned char,12> addBytes{0x48,0x8B,0xC4,0x48,0x89,0x58,0x08,0x4C,0x89,0x48,0x20,0x44};
    const bool ownAdd=grunt_aggression::addHook && grunt_aggression::addHook->isHooked() && grunt_aggression::addTrampoline;
    const auto bytes=Read<std::array<unsigned char,12>>(base+0x1C1224);
    if(!ownAdd && (!bytes.readable||bytes.value!=addBytes))return false;
    native={reinterpret_cast<One>(base+0x1C7CCC),reinterpret_cast<One>(base+0x1C7DB4),reinterpret_cast<One>(base+0x1C0D9C),reinterpret_cast<One>(base+0x4F76B4),
        reinterpret_cast<BuildFn>(base+0x11565A4),reinterpret_cast<AddAffixFn>(base+0xFB98A0),reinterpret_cast<CloneOriginFn>(base+0x7B2BAC),
        reinterpret_cast<AddFn>(ownAdd?grunt_aggression::addTrampoline:base+0x1C1224),reinterpret_cast<ChallengeFn>(base+0x645D5C)};
    image=base;return true;
}
inline Address Lookup(Address rva,const char* name){return ring_might::Lookup(rva,name);}
inline Address(*lookup)(Address,const char*)=&Lookup;
inline Address Sibling(Address existing,const char* name){return mask_buffs::LookupOwner(At<Address>(existing,0x18).value,name);}
inline Address(*sibling)(Address,const char*)=&Sibling;
inline bool HasAffix(Address item,Address definition) {
    const auto begin=At<Address>(item,0x78),end=At<Address>(item,0x80);
    if(!begin.readable||!end.readable||end.value<begin.value||(end.value-begin.value)%8||(end.value-begin.value)/8>64)return false;
    for(auto p=begin.value;p<end.value;p+=8)if(Read<Address>(Read<Address>(p).value).value==definition)return true;return false;
}
inline bool SlotCount(Address inventory,unsigned slot,unsigned& result) {
    if(slot>=25)return false;
    const auto begin=At<Address>(inventory,0x4D0+slot*0x18),end=At<Address>(inventory,0x4D8+slot*0x18);
    if(!begin.readable||!end.readable||end.value<begin.value||(end.value-begin.value)%8||(end.value-begin.value)/8>100000)return false;
    result=static_cast<unsigned>((end.value-begin.value)/8);return true;
}
struct Result {const char* error=nullptr;Address instance=0;unsigned level=0,count=0;bool confirmed=false;};
template<class T>inline void Set(Address object,unsigned offset,T value){std::memcpy(reinterpret_cast<void*>(object+offset),&value,sizeof(value));}
// Operates only on a fresh native temporary. Add clones it into the inventory;
// its arrays/origin are destroyed with the matching native destructor afterward.
inline Result Give(Address inventory,unsigned level,const GearEntry& g,const BonusEntry* secondary,const LookEntry* look,bool unlocked=true) {
    level=(std::min)(level,90u);
    Result result;result.level=level;
    if(!native.construct||!native.destroy||!native.builder||!native.build||!native.affix||!native.origin||!native.add){result.error="native gear service unavailable";return result;}
    if(level<1||level>90||!inventory||!SlotCount(inventory,g.slot,result.count)){result.error="inventory/level unavailable";return result;}
    if(result.count>=250){result.error="slot already holds 250+ items; destroy unwanted gear first to avoid native automatic pruning";return result;}
    for(unsigned slot=0;slot<25;++slot){unsigned count=0;if(!SlotCount(inventory,slot,count)){result.error="equipment slot list is unreadable";return result;}
        if(count>250){result.error="another equipment slot exceeds 250 items; reduce it first because a native save may prune it";return result;}}
    if(look && (look->slot!=g.slot||look->weapon!=g.weapon)){result.error="appearance belongs to a different equipment slot";return result;}
    if(secondary && (secondary->slot!=g.slot||FindBonus(g,secondary->record)!=secondary)){result.error="secondary bonus is not a supported same-slot bonus";return result;}
    const auto item=lookup(0x2700530,g.item),gear=lookup(0x2701FC0,g.record);
    const auto main=*g.primary?lookup(0x2700488,g.primary):0;
    const auto extra=secondary?lookup(0x2700488,secondary->record):0;
    if(!item||!gear||(*g.primary&&!main)||(secondary&&!extra)){result.error="required gear/affix record not loaded";return result;}
    const auto builder=native.builder(item);
    if(!ReadRecord(builder).Named(g.builder)){result.error="native item builder differs from inspected catalog";return result;}
    alignas(16) std::array<unsigned char,0x110> temporary{};
    const auto data=reinterpret_cast<Address>(temporary.data());native.construct(data);
    struct Destroy{Address data;~Destroy(){native.destroy(data);}} destroy{data};
    const auto rng=At<Address>(inventory,0x760);
    if(!rng.readable){result.error="inventory random seed unavailable";return result;}
    native.build(data,item,builder,level,rng.value);
    const auto appearance=At<Address>(data,g.weapon?0x40:0x48).value;
    if(!appearance||At<unsigned>(data,g.weapon?0x2C:0x30).value!=(g.weapon?g.slot:g.slot-10)||At<Address>(data,0x38).value!=item){result.error="native builder produced incompatible equipment";return result;}
    if(look){const auto replacement=sibling(appearance,look->record);if(!replacement){result.error="appearance record not loaded";return result;}
        Set(data,g.weapon?0x40u:0x48u,replacement);}
    if(At<Address>(data,0xB0).value||At<Address>(data,0xB8).value){result.error="builder requires a special origin/challenge; unsupported recipe";return result;}
    if(!unlocked){
        if(!main||!native.challenge||HasAffix(data,main)){result.error="recipe cannot supply a safely locked primary bonus";return result;}
        // Native challenge constructor clones this empty loot-query vector; no
        // fictional captain/context and no borrowed stack storage are retained.
        alignas(8) std::array<unsigned char,0x18> context{};bool nativeUnlocked=false;
        native.challenge(data+0xB8,0,&gear,&level,reinterpret_cast<Address>(context.data()),data,&nativeUnlocked);
        const auto challenge=At<Address>(data,0xB8).value;
        if(nativeUnlocked||!challenge||At<Address>(challenge,0x18).value!=data||At<Address>(challenge,0x20).value!=gear||
            !At<Address>(challenge,0x28).value||!At<Address>(challenge,8).value){
            result.error="native recipe has no available locked upgrade challenge at this level; nothing granted";return result;}
    }
    if(unlocked && main && !HasAffix(data,main))native.affix(data,main);
    if(extra && !HasAffix(data,extra))native.affix(data,extra);
    if((main&&(HasAffix(data,main)!=unlocked))||(extra&&!HasAffix(data,extra))){result.error="native affix application failed";return result;}
    // The origin supplies the NG display name without a fictional captain.
    // A locked primary retains its owned native challenge for normal unlocking.
    OriginData origin;origin.gear=gear;origin.nameHash=grantSourceString;
    native.origin(data+0xB0,0,reinterpret_cast<Address>(&origin));
    if(!At<Address>(data,0xB0).value){result.error="native gear origin allocation failed";return result;}
    Address created=0;
    const auto added=native.add(inventory,item,1,data,false,true,&created,false);
    if(!added||!created){result.error="native inventory rejected the grant (including unique-item restrictions)";return result;}
    result.instance=created;result.level=At<unsigned>(created,0x24).value;
    result.confirmed=At<Address>(created,0x38).value==item &&
        At<Address>(created,g.weapon?0x40:0x48).value==At<Address>(data,g.weapon?0x40:0x48).value &&
        (!main||HasAffix(created,main)==unlocked) && (!extra||HasAffix(created,extra)) &&
        Read<Address>(At<Address>(created,0xB0).value).value==gear &&
        At<unsigned>(At<Address>(created,0xB0).value,0x18).value==grantSourceString &&
        At<unsigned>(At<Address>(created,0xB0).value,0x1C).value==0 && result.level==level;
    if(!unlocked){const auto challenge=At<Address>(created,0xB8).value;
        result.confirmed=result.confirmed && challenge && At<Address>(challenge,0x18).value==created &&
            At<Address>(challenge,0x20).value==gear && At<Address>(challenge,0x28).value && At<Address>(challenge,8).value;}
    return result;
}
inline void Remove(){native={};image=0;}
} // namespace sow::give_gear
