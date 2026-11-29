#pragma once
#include "sow_cheat_death.hpp"

// Cosmetic item conflict only; never add a hood or rewrite a scar/death record.
namespace sow::plague_hood {
using AddFn=bool(__fastcall*)(Address,Address,Address,Address);
inline AddFn original=nullptr;
inline std::unique_ptr<PLH::x64Detour> hook;
inline QueryGateway gateway;
inline std::uint64_t trampoline=0;
inline bool installed=false;
inline constexpr std::array<unsigned char,12> signature{0x48,0x8b,0xc4,0x48,0x89,0x58,0x08,0x48,0x89,0x68,0x10,0x48};
inline bool PoisonHead(const Record& r){return r.Named("orc_poison_head_01") || r.Named("orc_poison_head_02");}
inline bool BlightRole(const Record& r){return r.Named("Role_PlagueBringer") || r.Named("Role_Blight") || r.Named("Role_Poisoned");}
inline bool __fastcall Add(Address inventory,Address member,Address itemReference,Address appearance){
    // Incoming runtime item: type +2C, armor slot +30, definition +38, source
    // +100. Native source 5 = role equipment; 10 = scar equipment.
    const auto incoming=installed?Read<Address>(itemReference):Field<Address>{};
    if(incoming.readable && incoming.value && At<std::uint8_t>(incoming.value,0x100).value==10 &&
       At<std::uint32_t>(incoming.value,0x2C).value>=10 && At<std::uint32_t>(incoming.value,0x30).readable && At<std::uint32_t>(incoming.value,0x30).value==0 &&
       member && inventory==member+0x50 && appearance && At<Address>(member,0x2D8).value==appearance){
        const auto next=At<Address>(incoming.value,0x38),existing=At<Address>(inventory,0x50);
        if(next.readable && PoisonHead(ReadRecord(next.value)) && existing.readable && existing.value &&
           At<std::uint8_t>(existing.value,0x100).value==5 && BlightRole(ReadRecord(At<Address>(member,0x318).value))){
            const auto old=At<Address>(existing.value,0x38);
            const auto a=At<Address>(next.value,0x18),b=At<Address>(old.value,0x18);
            if(old.readable && a.readable && a.value && b.readable && a.value==b.value && ReadRecord(old.value).Named("Blight_Helmet")){
                // Report a handled cosmetic item so 1407BB8C4 still commits the
                // scar/history and usage counter. Native caller owns/disposes
                // the unused incoming item; existing hood/reference is retained.
                cheat_death::Log("plague-hood retained; cosmetic empty helmet omitted; native scar bookkeeping continues item=%s",ReadRecord(next.value).name.data());return true;
            }
        }
    }
    return original(inventory,member,itemReference,appearance);
}
inline bool Remove(){
    if(hook){if(!hook->unHook())return false;hook.reset();}
    if(!gateway.Remove())return false;
    installed=false;original=nullptr;return true;
}
inline bool Install(Address base,bool enabled=true){
    if(installed || hook)return false;
    if(!enabled){sow::console::Puts("[PlagueHood] disabled; native item conflicts retained");return true;}
    const auto bytes=Read<std::array<unsigned char,12>>(base+0x61B868);
    if(!bytes.readable || bytes.value!=signature || !gateway.Create(reinterpret_cast<Address>(&Add)))return false;
    hook=std::make_unique<PLH::x64Detour>(base+0x61B868,gateway.entry,&trampoline);
    if(!hook->hook()){hook.reset();Remove();return false;}
    original=PLH::FnCast(trampoline,static_cast<AddFn>(nullptr));installed=true;
    sow::console::Puts("[PlagueHood] v1 installed; retain equipped Blight hood during poison scars; native selection/history retained");return true;
}
} // namespace sow::plague_hood
