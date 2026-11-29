#pragma once
#include "sow_nemesis_mission_audit.hpp"

namespace sow::nemesis_preservation {
inline Address image=0;inline bool installed=false;
using RemoveFn=Address(__fastcall*)(Address,Address);
using MatchFn=bool(__fastcall*)(Address,Address);
inline RemoveFn originalRemove=nullptr;inline MatchFn originalMatch=nullptr;
inline std::array<std::unique_ptr<PLH::x64Detour>,2> hooks;
inline std::array<QueryGateway,2> gateways;
inline std::array<std::uint64_t,2> trampolines{};
struct Context {Address runtime=0,member=0,key=0;int index=-1;bool valid=false;};
inline thread_local Context context{};
inline void Trace(const char* kind,Address mission,Address caller,unsigned row=255,unsigned seat=255){
    if(!mission_audit::accepting.load() || !context.valid)return;
    auto e=mission_audit::Snapshot(kind,mission,caller);e.removalProbe=true;
    e.removedMember=context.member;e.removedFaction=context.key;e.removedIndex=context.index;
    e.removalRole=mission_audit::RecordName(At<Address>(context.member,0x318).value);
    e.removalRow=row;e.removalSeat=seat;mission_audit::Enqueue(e);
}
inline Context Identify(Address runtime,Address member){
    Context c{runtime,member};const auto key=At<Address>(member,0x178);
    const auto index=At<int>(member,0x174);const auto flags=At<std::uint64_t>(member,0x508);
    const auto faction=At<Address>(runtime,0xD8);const auto fs=mission_audit::world();
    if(!key.readable || !key.value || !index.readable || index.value<0 || index.value>65535 ||
        !flags.readable || !(flags.value&4) || !faction.readable || faction.value!=key.value ||
        At<Address>(fs,0x1B8).value!=key.value || !cheat_death::MainFaction(ReadRecord(key.value)) ||
        mission_audit::Resolve(fs,key.value,index.value)!=member)return c;
    c.key=key.value;c.index=index.value;c.valid=true;return c;
}
inline Address __fastcall RemoveMember(Address runtime,Address member,Address caller){
    struct Restore {Context saved=context;~Restore(){context=saved;}} restore;
    context=installed?Identify(runtime,member):Context{};
    Trace("hierarchy-remove-begin",0,caller);
    return originalRemove(runtime,member);
}
inline bool Ordinary(Address mission){
    const auto category=ReadRecord(At<Address>(mission,0x60).value);
    return category.Named("PowerStruggle") || category.Named("PowerStruggle_Act2") ||
        category.Named("Hunting") || category.Named("Hunting_Act2");
}
inline bool DefinitelyUnrelated(Address mission){
    if(At<Address>(mission,0x40).value!=context.key || !Ordinary(mission))return false;
    const auto begin=At<Address>(mission,0x18),end=At<Address>(mission,0x20);
    if(!begin.readable || !end.readable || !begin.value || end.value<=begin.value ||
        (end.value-begin.value)%0x40 || end.value-begin.value>64*0x40)return false;
    unsigned resolved=0;const auto fs=mission_audit::world();
    for(Address p=begin.value;p<end.value;p+=0x40){
        const auto key=At<Address>(p,0x28),builder=At<Address>(p,0x20);
        const auto index=At<int>(p,0x30);const auto position=At<std::uint16_t>(p,0x38);
        const auto flags=At<std::uint8_t>(p,0x3A);
        if(!key.readable || !index.readable || !position.readable || position.value!=0xFFFF)return false;
        // Do not reinterpret positional jobs or unknown bindings. Only strict
        // empty optional slots and fully resolved member-bound entries qualify.
        if(!key.value && index.value==-1 && builder.readable && !builder.value &&
            flags.readable && !(flags.value&0x21))continue;
        if(key.value!=context.key || index.value<0 || index.value>65535)return false;
        if(index.value==context.index)return false; // Real involvement retains native cleanup.
        const auto member=mission_audit::Resolve(fs,key.value,index.value);
        if(!member || member==context.member || At<int>(member,0x174).value!=index.value)return false;
        ++resolved;
    }
    return resolved!=0;
}
inline bool __fastcall PositionMatch(Address mission,Address query,Address caller){
    const bool native=originalMatch(mission,query);
    if(!installed || !native || !context.valid || caller!=image+0x61B57A)return native;
    const auto position=At<std::uint16_t>(query,8);const auto key=Read<Address>(query);
    const bool protect=position.readable && position.value==0xFFFF && key.readable &&
        key.value==context.key && DefinitelyUnrelated(mission);
    Trace(protect?"hierarchy-empty-position-protected":"hierarchy-position-match-native",mission,caller,
        position.readable?unsigned(position.value&255):255,position.readable?unsigned(position.value>>8):255);
    return protect?false:native;
}
inline bool Remove(){
    bool ok=true;for(auto& hook:hooks)if(hook){if(!hook->unHook()){ok=false;continue;}hook.reset();}
    if(!ok)return false;for(auto& gateway:gateways)ok=gateway.Remove()&&ok;
    if(ok){installed=false;context={};}return ok;
}
inline bool Install(Address base){
    if(installed)return false;for(const auto& hook:hooks)if(hook)return false;image=base;
    constexpr std::array<Address,2> rvas{0x61B274,0x61E930};
    constexpr std::array<std::array<unsigned char,12>,2> signatures{{
        {0x48,0x89,0x5c,0x24,0x18,0x48,0x89,0x74,0x24,0x20,0x55,0x57},
        {0x48,0x8b,0xc4,0x48,0x89,0x58,0x08,0x48,0x89,0x68,0x10,0x48}}};
    for(unsigned i=0;i<2;++i){const auto bytes=Read<std::array<unsigned char,12>>(image+rvas[i]);
        if(!bytes.readable || bytes.value!=signatures[i])return false;}
    constexpr std::array<unsigned char,13> call{0x48,0x8b,0x0b,0x48,0x8d,0x54,0x24,0x20,0xe8,0xb6,0x33,0,0};
    const auto bytes=Read<std::array<unsigned char,13>>(image+0x61B56D);
    if(!bytes.readable || bytes.value!=call)return false;
    const std::array<Address,2> callbacks{reinterpret_cast<Address>(&RemoveMember),reinterpret_cast<Address>(&PositionMatch)};
    for(unsigned i=0;i<2;++i){
        if(!gateways[i].Create(callbacks[i],false,true)){Remove();return false;}
        hooks[i]=std::make_unique<PLH::x64Detour>(image+rvas[i],gateways[i].entry,&trampolines[i]);
        if(!hooks[i]->hook()){hooks[i].reset();Remove();return false;}
        if(!i)originalRemove=PLH::FnCast(trampolines[i],static_cast<RemoveFn>(nullptr));
        else originalMatch=PLH::FnCast(trampolines[i],static_cast<MatchFn>(nullptr));
    }
    installed=true;sow::console::Print("[NemesisPreservation] v1 installed; scoped absent-position protection; removal identity trace follows Nemesis diagnostics\n");
    return true;
}
} // namespace sow::nemesis_preservation
