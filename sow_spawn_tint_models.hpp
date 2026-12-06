#pragma once
#include "sow_spawn_tint.hpp"
#include "sow_console_inspect.hpp"
#include <atomic>
#include <memory>
#include <vector>
#include <polyhook2/Detour/x64Detour.hpp>
#include <polyhook2/Misc.hpp>

namespace sow::spawn_tint_models {
namespace tint=spawn_tint;
namespace recovery=cheat_death_recovery;
using Parts=std::array<Address,23>;
using Colours=std::array<unsigned,17>;
struct Entry {Address member=0;recovery::Identity id{};Parts parts{};Colours colours{};unsigned mask=0;};
struct Snapshot {Address world=0,faction=0;std::vector<Entry> entries;};
inline std::atomic<std::shared_ptr<const Snapshot>> snapshot{nullptr};
inline std::atomic<bool> enabled{false};
inline ULONGLONG nextPoll=0;
using BuildFn=Address(__fastcall*)(Address,Address,Address);
using QueueFn=Address(__fastcall*)(Address,Address);
inline BuildFn originalBuild=nullptr;inline QueueFn queue=nullptr;
inline std::unique_ptr<PLH::x64Detour> buildHook;
inline std::uint64_t buildTrampoline=0;

inline bool Capture(Address member,Entry& out){
    const auto id=recovery::Token(member);const auto flags=At<std::uint64_t>(member,0x508);
    if(!id.seed || !flags.readable || (flags.value&4))return false;
    const auto colours=tint::ReadExplicit(member);
    const auto mask=colours.mask&tint::SupportedChannels();
    if(!colours.valid || !mask || !tint::mainMember(member))return false;
    const auto appearance=At<Address>(member,0x2D8);if(!appearance.readable || !appearance.value)return false;
    const auto parts=At<Parts>(appearance.value,0x20);
    if(!parts.readable || !parts.value[0] || !parts.value[1])return false;
    Entry value;value.member=member;value.id=id;value.parts=parts.value;
    for(unsigned channel=0;channel<17;++channel){
        if(!(mask&(1u<<channel)))continue;
        const auto stored=At<unsigned>(appearance.value,0x178+Address(channel)*4);
        if(!stored.readable || stored.value!=colours.colours[channel] || (stored.value>>24)!=255)return false;
        value.colours[channel]=stored.value;value.mask|=1u<<channel;
    }
    if(!recovery::Same(id,recovery::Token(member)) || At<Address>(member,0x2D8).value!=appearance.value ||
        At<Parts>(appearance.value,0x20).value!=parts.value)return false;
    out=value;return true;
}
inline bool Current(const Snapshot& s){
    return s.world && cheat_death::world()==s.world && At<Address>(s.world,0x1B8).value==s.faction;
}
inline Address MatchingRoot(Address model,const Entry& entry){
    const auto seed=At<Address>(model,0x98),root=At<Address>(model,0xB8);
    if(!seed.readable || seed.value!=entry.id.seed || !root.readable || !root.value ||
        !recovery::Same(entry.id,recovery::Token(entry.member)))return 0;
    const auto parts=At<Parts>(root.value,0x20);
    return parts.readable && parts.value==entry.parts?root.value:0;
}
inline bool Different(Address root,const Entry& entry){
    const auto colours=At<Colours>(root,0x178);if(!colours.readable)return false;
    for(unsigned c=0;c<17;++c)if((entry.mask&(1u<<c)) && colours.value[c]!=entry.colours[c])return true;
    return false;
}
inline void Synchronize(Address cache,Address model){
    if(!enabled.load(std::memory_order_relaxed) || !cache || At<Address>(model,0xC0).value!=cache)return;
    const auto saved=snapshot.load();if(!saved || !Current(*saved))return;
    const auto seed=At<Address>(model,0x98);if(!seed.readable || !seed.value)return;
    const Entry* match=nullptr;
    for(const auto& entry:saved->entries)if(entry.id.seed==seed.value){if(match)return;match=&entry;}
    if(!match)return;
    const auto root=MatchingRoot(model,*match);if(!root || !Different(root,*match))return;
    // Called on the engine's model/material update path, before its own rebuild.
    // Only packed colour words change; no armor pointers or material handles do.
    for(unsigned c=0;c<17;++c)if(match->mask&(1u<<c))
        std::memcpy(reinterpret_cast<void*>(root+0x178+Address(c)*4),&match->colours[c],4);
}
inline Address __fastcall Build(Address cache,Address model,Address weapons){
    Synchronize(cache,model);return originalBuild(cache,model,weapons);
}
inline bool RequestLive(const Entry& entry){
    if(!queue)return false;
    const auto actor=At<Address>(entry.member,0x48);
    if(!actor.readable || !actor.value || At<Address>(actor.value,0x2708).value!=entry.id.faction ||
        At<unsigned>(actor.value,0x2710).value!=static_cast<unsigned>(entry.id.value>>32))return false;
    const auto model=At<Address>(actor.value,0x2340);
    if(!model.readable || !model.value || At<Address>(model.value,0x38).value!=actor.value ||
        At<unsigned char>(model.value,0xB2).value!=1)return false;
    const auto root=MatchingRoot(model.value,entry);
    if(!root || !Different(root,entry))return false;
    queue(0,model.value); // Native deduplicated tracked-reference queue; RCX unused.
    return true;
}
inline void Publish(std::shared_ptr<const Snapshot> next){
    snapshot.store(next);
    if(next && Current(*next))for(const auto& entry:next->entries)RequestLive(entry);
}
inline void Tick(){
    if(!enabled.load(std::memory_order_relaxed))return;
    const auto world=cheat_death::world(),faction=At<Address>(world,0x1B8).value;
    const auto previous=snapshot.load();
    if(previous && (previous->world!=world || previous->faction!=faction))snapshot.store(nullptr);
    const auto now=GetTickCount64();if(now<nextPoll)return;nextPoll=now+2000;
    if(!cheat_death::MainCampaign()){snapshot.store(nullptr);return;}
    auto next=std::make_shared<Snapshot>();next->world=world;next->faction=faction;
    const auto roster=console_inspect::Members(false);
    if(!roster.available || !roster.complete || roster.members.size()>8192){snapshot.store(nullptr);return;}
    for(const auto& member:roster.members){
        Entry entry;if(!Capture(member.address,entry))continue;
        if(next->entries.size()==128){snapshot.store(nullptr);return;}
        next->entries.push_back(entry);
    }
    if(!Current(*next)){snapshot.store(nullptr);return;}
    Publish(next);
}
inline bool Remove(){
    enabled=false;
    if(buildHook){if(!buildHook->unHook())return false;buildHook.reset();}
    snapshot.store(nullptr);nextPoll=0;originalBuild=nullptr;queue=nullptr;return true;
}
inline bool Install(Address base){
    if(enabled || buildHook || !base)return false;
    constexpr std::array<unsigned char,16> build{0x48,0x8B,0xC4,0x48,0x89,0x58,0x08,0x48,0x89,0x68,0x10,0x48,0x89,0x70,0x18,0x48};
    constexpr std::array<unsigned char,14> enqueue{0x48,0x89,0x4C,0x24,0x08,0x55,0x53,0x48,0x8B,0xEC,0x48,0x83,0xEC,0x58};
    const auto a=Read<std::array<unsigned char,16>>(base+0x36B430);
    const auto b=Read<std::array<unsigned char,14>>(base+0x4C6D8C);
    if(!a.readable || a.value!=build || !b.readable || b.value!=enqueue)return false;
    buildHook=std::make_unique<PLH::x64Detour>(base+0x36B430,reinterpret_cast<Address>(&Build),&buildTrampoline);
    if(!buildHook->hook()){buildHook.reset();return false;}
    originalBuild=PLH::FnCast(buildTrampoline,static_cast<BuildFn>(nullptr));
    queue=reinterpret_cast<QueueFn>(base+0x4C6D8C);nextPoll=0;enabled=true;return true;
}
} // namespace sow::spawn_tint_models
