#pragma once
#include "sow_cheat_death_recovery.hpp"
#include "sow_ring_might.hpp"
#include "sow_spawn_tint_catalog.hpp"

namespace sow::spawn_tint {
struct Records{Address palette=0,overrideItem=0;};
using GiveFn=bool(__fastcall*)(Address,Address,Address,unsigned char,Address);
using RefreshFn=Address(__fastcall*)(Address);
using ComposeFn=void(__fastcall*)(Address,Address);
inline GiveFn give=nullptr;inline RefreshFn refresh=nullptr;
inline ComposeFn compose=nullptr;
inline bool ready=false;inline thread_local bool applying=false;
inline Address Lookup(const char* name){return ring_might::Lookup(0x2700530,name);}
inline Address(*lookup)(const char*)=&Lookup;
inline Records Resolve(Kind tint){
    const auto name=ItemName(tint);if(!name)return {};
    Records r{lookup(name),lookup("TintOverride")};
    if(!ReadRecord(r.palette).Named(name) || !ReadRecord(r.overrideItem).Named("TintOverride") ||
        !At<Address>(r.palette,0x18).value || At<Address>(r.palette,0x18).value!=At<Address>(r.overrideItem,0x18).value)return {};
    return r;
}
inline bool Available(Kind tint){return tint==Kind::Native || (ready && give && compose && refresh && Resolve(tint).palette);}
inline bool MainMember(Address member){
    return cheat_death::MainMember(member) && !At<Address>(member,0x190).value &&
        At<Address>(member,0x178).value==At<Address>(cheat_death::world(),0x1B8).value;
}
inline bool(*mainMember)(Address)=&MainMember;
struct View{Address begin=0,end=0;bool valid=false;};
inline View Vector(Address object,Address offset){
    const auto b=At<Address>(object,offset),e=At<Address>(object,offset+8);
    if(!b.readable || !e.readable || e.value<b.value || (e.value-b.value)%8 ||
        e.value-b.value>4096*8 || (!b.value && e.value))return {};
    return {b.value,e.value,true};
}
inline bool Stored(Address member,Address item){
    // Native inventory nonequipment records, serialized independently of armor.
    const auto view=Vector(member+0x50,0xE0);if(!view.valid)return false;
    for(Address at=view.begin;at<view.end;at+=8){const auto r=Read<Address>(at);if(!r.readable)return false;if(r.value==item)return true;}
    return false;
}
struct Channel{bool valid=false;unsigned source=0,colour=0;};
struct Explicit {bool valid=false;unsigned mask=0;std::array<unsigned,17> colours{};};
inline Explicit ReadExplicit(Address member){
    const auto view=Vector(member+0x50,0xC8);if(!view.valid)return {};
    Explicit out;unsigned seen=0;
    for(Address at=view.begin;at<view.end;at+=8){
        const auto entry=Read<Address>(at);if(!entry.readable || !entry.value)return {};
        const auto type=At<unsigned>(entry.value,4);const auto source=Read<unsigned char>(entry.value);
        if(!type.readable || type.value>=17 || !source.readable || (seen&(1u<<type.value)))return {};
        seen|=1u<<type.value;
        if(source.value!=9)continue;
        const auto colour=At<unsigned>(entry.value,8);if(!colour.readable)return {};
        out.mask|=1u<<type.value;out.colours[type.value]=colour.value;
    }
    if(At<Address>(member+0x50,0xC8).value!=view.begin || At<Address>(member+0x50,0xD0).value!=view.end)return {};
    out.valid=true;return out;
}
inline Channel ReadChannel(Address member,unsigned type){
    const auto view=Vector(member+0x50,0xC8);if(!view.valid)return {};
    Channel found;
    for(Address at=view.begin;at<view.end;at+=8){const auto entry=Read<Address>(at);if(!entry.readable || !entry.value)return {};
        const auto channel=At<unsigned>(entry.value,4);if(!channel.readable)return {};
        if(channel.value==type){
            if(found.valid)return {}; // Ambiguous duplicated channel: do not claim confirmation.
            const auto source=Read<unsigned char>(entry.value);const auto colour=At<unsigned>(entry.value,8);
            if(!source.readable || !colour.readable)return {};found={true,source.value,colour.value};
        }
    }
    return found;
}
inline bool ChannelsConfirmed(Address member,Kind tint){
    const auto* spec=Find(tint);const auto colours=ReadExplicit(member);
    if(!spec || !spec->channels || !colours.valid || (colours.mask&spec->channels)!=spec->channels)return false;
    for(unsigned c=0;c<17;++c)if((spec->channels&(1u<<c)) && (colours.colours[c]>>24)!=255)return false;
    return true; // Native state confirmation, not a rendered-pixel observation.
}
inline bool AppearanceConfirmed(Address member,Address appearance){
    const auto view=Vector(member+0x50,0xC8);if(!view.valid || view.begin==view.end)return false;
    for(Address at=view.begin;at<view.end;at+=8){const auto entry=Read<Address>(at);if(!entry.readable || !entry.value)return false;
        const auto type=At<unsigned>(entry.value,4),colour=At<unsigned>(entry.value,8);
        if(!type.readable || type.value>=17 || !colour.readable)return false;
        const auto applied=At<unsigned>(appearance,0x178+Address(type.value)*4);
        if(!applied.readable || applied.value!=colour.value)return false;
    }
    return true;
}
struct Result{bool called=false,accepted=false,stored=false,channels=false,composed=false,appearanceConfirmed=false,refreshed=false;};
inline Result Apply(Address member,Kind tint){
    Result out;if(tint==Kind::Native || applying || !Available(tint) || !mainMember(member))return out;
    const auto id=cheat_death_recovery::Token(member);const auto appearance=At<Address>(member,0x2D8);
    const auto flags=At<std::uint64_t>(member,0x508);const auto records=Resolve(tint);
    if(!id.seed || !appearance.readable || !appearance.value || !flags.readable || (flags.value&4) ||
        !Vector(member+0x50,0xC8).valid || !Vector(member+0x50,0xE0).valid || !records.palette)return out;
    struct Guard{Guard(){applying=true;}~Guard(){applying=false;}}guard;
    out.called=true;out.accepted=give(member+0x50,member,records.palette,9,appearance.value);
    if(!cheat_death_recovery::Same(id,cheat_death_recovery::Token(member)) || !mainMember(member) ||
        At<Address>(member,0x2D8).value!=appearance.value)return out;
    out.stored=Stored(member,records.palette)&&(!Find(tint)->pairedOverride || Stored(member,records.overrideItem));
    out.channels=ChannelsConfirmed(member,tint);
    // The item routine updates inventory colours only. Native composition copies
    // those values into the appearance consumed by profile/live model creation.
    compose(member+0x50,appearance.value);out.composed=true;
    if(!cheat_death_recovery::Same(id,cheat_death_recovery::Token(member)) || !mainMember(member) ||
        At<Address>(member,0x2D8).value!=appearance.value)return out;
    out.appearanceConfirmed=AppearanceConfirmed(member,appearance.value);
    refresh(member); // Presentation notification only; model colors are handled by spawn_tint_models.
    out.refreshed=cheat_death_recovery::Same(id,cheat_death_recovery::Token(member)) && mainMember(member);
    return out;
}
inline void Remove(){ready=false;give=nullptr;compose=nullptr;refresh=nullptr;}
inline bool Initialize(Address base){
    Remove();if(!base)return false;
    constexpr std::array<unsigned char,12> grant{0x48,0x8b,0xc4,0x48,0x89,0x58,0x08,0x44,0x88,0x48,0x20,0x4c};
    constexpr std::array<unsigned char,12> notify{0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x8b,0xd9,0xe8,0xfe,0xeb};
    constexpr std::array<unsigned char,16> copy{0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x6c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x57};
    const auto a=Read<std::array<unsigned char,12>>(base+0x355474),b=Read<std::array<unsigned char,12>>(base+0x61B744);
    const auto c=Read<std::array<unsigned char,16>>(base+0x61BAD4);
    if(!a.readable || a.value!=grant || !b.readable || b.value!=notify || !c.readable || c.value!=copy)return false;
    give=reinterpret_cast<GiveFn>(base+0x355474);compose=reinterpret_cast<ComposeFn>(base+0x61BAD4);
    refresh=reinterpret_cast<RefreshFn>(base+0x61B744);ready=true;return true;
}
} // namespace sow::spawn_tint
