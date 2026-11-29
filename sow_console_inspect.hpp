#pragma once
#include "sow_cheat_death_recovery.hpp"
#include <vector>

namespace sow::console_inspect {
namespace cd=cheat_death;
using IntelFn=void(__fastcall*)(Address,std::uint8_t,bool,bool);
using RankFn=Address(__fastcall*)(Address);
inline IntelFn setIntel=nullptr;
inline RankFn rank=nullptr;
inline Address image=0;
inline void Log(const char* format,...){char text[1600]{};va_list args;va_start(args,format);
    std::vsnprintf(text,sizeof(text),format,args);va_end(args);console::Print("[SoWInspect] %s\n",text);}
inline const char* Name(const Record& r){return r.nameComplete?r.name.data():"<unavailable>";}
inline bool Region(const Record& r){return cd::MainFaction(r) || (r.nameComplete && std::strncmp(r.name.data(),"InvasionFaction_",16)==0);}
struct Member {Address address=0,key=0,seed=0,id=0;std::uint64_t flags=0;};
struct Roster {std::vector<Member> members;bool available=false,complete=true;unsigned factions=0;};
inline Roster Members(bool all){
    Roster out;const auto fs=cd::world();
    const auto data=At<Address>(fs,0x98),owner=At<Address>(fs,0xA8),active=At<Address>(fs,0x1B8);
    const auto count=At<unsigned>(fs,0xA0);
    if(!fs || !data.readable || !data.value || !owner.readable || !owner.value || !active.readable ||
       !count.readable || count.value>256 || (!all && !Region(ReadRecord(active.value))))return out;
    out.available=true;std::vector<Address> seen;
    for(unsigned i=0;i<count.value;++i){
        const auto entry=data.value+Address(i)*0x290;const auto key=Read<Address>(entry);
        if(!key.readable){out.complete=false;continue;}if(!key.value)continue;
        if(!all && key.value!=active.value)continue;
        const auto name=ReadRecord(key.value);
        if(all && !cd::MainFaction(name) && !(key.value==active.value && Region(name)))continue;
        if(!Region(name) || At<Address>(key.value,0x18).value!=owner.value)continue;
        if(std::find(seen.begin(),seen.end(),key.value)!=seen.end()){out.complete=false;continue;}seen.push_back(key.value);
        const auto pool=At<Address>(entry,0x28),begin=At<Address>(pool.value,0x18),end=At<Address>(pool.value,0x20);
        if(!pool.readable || !pool.value || !begin.readable || !end.readable || end.value<begin.value ||
           (end.value-begin.value)%8 || (end.value-begin.value)/8>8192 || (!begin.value && end.value)){out.complete=false;continue;}
        ++out.factions;
        for(Address p=begin.value;p<end.value;p+=8){
            if(out.members.size()>=8192){out.complete=false;break;}
            const auto member=Read<Address>(p);if(!member.readable){out.complete=false;continue;}if(!member.value)continue;
            const auto token=At<std::array<Address,3>>(member.value,0x168);const auto flags=At<std::uint64_t>(member.value,0x508);
            if(!token.readable || !flags.readable){out.complete=false;continue;}
            // Main-game factions can share a pool. Foreign-key slots are
            // normal members of another region, not corruption or incompleteness.
            if(token.value[2]!=key.value)continue;
            if((token.value[1]>>32)!=(p-begin.value)/8){out.complete=false;continue;}
            if(token.value[0])out.members.push_back({member.value,key.value,token.value[0],token.value[1],flags.value});
        }
        if(At<Address>(pool.value,0x18).value!=begin.value || At<Address>(pool.value,0x20).value!=end.value)out.complete=false;
    }
    if(At<Address>(fs,0x98).value!=data.value || At<unsigned>(fs,0xA0).value!=count.value || At<Address>(fs,0xA8).value!=owner.value)out.complete=false;
    return out;
}
inline bool Same(const Member& m){const auto now=At<std::array<Address,3>>(m.address,0x168);
    return now.readable && now.value[0]==m.seed && now.value[1]==m.id && now.value[2]==m.key;}
inline void Reveal(bool all){
    if(!setIntel || !rank){Log("revealIntel unavailable: native intel helper not verified");return;}
    const auto roster=Members(all);
    if(!roster.available || !roster.complete){Log("revealIntel refused: roster unavailable or incomplete; no intel changed");return;}
    unsigned changed=0,unchanged=0,skipped=0;
    for(const auto& m:roster.members){
        if((m.flags&(4ull|(1ull<<21))) || !Same(m)){++skipped;continue;}
        const auto row=At<Address>(m.address,0x268);
        if(!row.readable || !ReadRecord(row.value).nameComplete){++skipped;continue;}
        const auto kind=ReadRecord(rank(row.value));
        if(!kind.Named("Captain") && !kind.Named("Warchief_Outer") && !kind.Named("Warchief_Inner") && !kind.Named("Overlord")){++skipped;continue;}
        const auto before=At<std::uint8_t>(m.address,0x51A);if(!before.readable){++skipped;continue;}
        // Native setter clamps 255 to this faction's highest supported intel
        // tier and updates visibility/UI. No force/downgrade or optional
        // faction intel-gain event is requested.
        setIntel(m.address,255,false,false);
        const auto after=At<std::uint8_t>(m.address,0x51A);
        if(!after.readable || !Same(m)){++skipped;continue;}
        if(after.value>before.value)++changed;else ++unchanged;
    }
    Log("revealIntel scope=%s factions=%u changed=%u unchanged=%u skipped=%u; native intel tiers/UI refresh retained",
        all?"all-loaded-main-regions":"current-region",roster.factions,changed,unchanged,skipped);
}
inline Address Resolve(Address key,unsigned index){
    if(!key || index>=8192)return 0;const auto fs=cd::world();
    const auto data=At<Address>(fs,0x98),owner=At<Address>(fs,0xA8);const auto count=At<unsigned>(fs,0xA0);
    if(!data.readable || !data.value || !owner.value || At<Address>(key,0x18).value!=owner.value || !count.readable || count.value>256)return 0;
    Address found=0;
    for(unsigned i=0;i<count.value;++i){const auto entry=data.value+Address(i)*0x290;if(Read<Address>(entry).value!=key)continue;
        const auto pool=At<Address>(entry,0x28).value;const auto begin=At<Address>(pool,0x18),end=At<Address>(pool,0x20);
        if(!begin.readable || !end.readable || !begin.value || end.value<begin.value || (end.value-begin.value)%8 ||
           (end.value-begin.value)/8>8192 || index>=(end.value-begin.value)/8)continue;
        const auto member=Read<Address>(begin.value+Address(index)*8).value;
        const auto token=At<std::array<Address,3>>(member,0x168);
        if(!token.readable || !token.value[0] || token.value[2]!=key || (token.value[1]>>32)!=index ||
           At<Address>(pool,0x18).value!=begin.value || At<Address>(pool,0x20).value!=end.value)continue;
        if(found)return 0;found=member;
    }
    return found;
}
struct Clock {bool valid=false;unsigned value=0;};
inline Clock ReadClock(){const auto system=At<Address>(image,0x2702598),instance=At<Address>(system.value,8);
    const auto now=At<unsigned>(instance.value,0x18);return {system.readable && system.value && instance.readable && instance.value && now.readable,now.value};}
inline Clock(*clock)()=&ReadClock;
struct Request {Address address=0,definition=0,origin=0,faction=0;unsigned index=~0u,due=0;bool staged=false,valid=false;};
struct Queues {bool available=false,complete=true;Address manager=0,active=0,activeDefinition=0;Clock now{};unsigned primary=0,staged=0;std::vector<Request> requests;};
inline void ReadQueue(Queues& out,Address offset,bool staged){
    const auto begin=At<Address>(out.manager,offset),end=At<Address>(out.manager,offset+8);
    if(!begin.readable || !end.readable || end.value<begin.value || (end.value-begin.value)%8 ||
       end.value-begin.value>4096 || (!begin.value && end.value)){out.complete=false;return;}
    (staged?out.staged:out.primary)=static_cast<unsigned>((end.value-begin.value)/8);
    for(Address p=begin.value;p<end.value;p+=8){
        Request item;item.address=Read<Address>(p).value;item.staged=staged;
        const auto raw=Read<std::array<unsigned char,0x40>>(item.address);
        if(raw.readable){
            std::memcpy(&item.origin,raw.value.data()+0x18,8);std::memcpy(&item.definition,raw.value.data()+0x20,8);
            std::memcpy(&item.faction,raw.value.data()+0x28,8);std::memcpy(&item.index,raw.value.data()+0x30,4);
            std::memcpy(&item.due,raw.value.data()+0x38,4);item.valid=true;
        }else out.complete=false;
        out.requests.push_back(item);
    }
    if(At<Address>(out.manager,offset).value!=begin.value || At<Address>(out.manager,offset+8).value!=end.value)out.complete=false;
}
inline Queues Snapshot(){
    Queues out;const auto fs=cd::world();const auto manager=At<Address>(fs,0x30);
    if(!fs || !manager.readable || !manager.value)return out;
    out.manager=manager.value;const auto active=Read<Address>(out.manager);if(!active.readable)return out;
    out.available=true;out.active=active.value;
    if(out.active)out.activeDefinition=At<Address>(out.active,0x90).value;
    out.now=clock();ReadQueue(out,0x338,false);ReadQueue(out,0x350,true);
    if(At<Address>(fs,0x30).value!=out.manager || Read<Address>(out.manager).value!=out.active)out.complete=false;
    return out;
}
inline bool ReturnRelated(Address definition){return cd::RetryAmbush(ReadRecord(definition));}
inline float Remaining(const Request& request,Clock now){return !request.valid || !now.valid?-1.0f:request.due>now.value?float(request.due-now.value)*0.001f:0.0f;}
inline unsigned ListQueues(const Queues& q,bool returnsOnly,unsigned page){
    if(!q.available){Log("ambush manager unavailable");return 0;}
    Log("native ambushes primary=%u staged=%u complete=%u worldClockReadable=%u page=%u; remaining seconds is earliest timing only, -1 means unreadable",
        q.primary,q.staged,unsigned(q.complete),unsigned(q.now.valid),page);
    if(q.active && (!returnsOnly || ReturnRelated(q.activeDefinition)))Log("active=%p definition=%s; active controller is separate from queued requests",reinterpret_cast<void*>(q.active),Name(ReadRecord(q.activeDefinition)));
    unsigned matching=0,printed=0;
    for(const auto& r:q.requests){if(returnsOnly && (!r.valid || !ReturnRelated(r.definition)))continue;
        if(matching++/25!=page)continue;
        if(!r.valid){Log("request=%p staging=%u unreadable",reinterpret_cast<void*>(r.address),unsigned(r.staged));++printed;continue;}
        const auto member=Resolve(r.faction,r.index);const auto role=ReadRecord(At<Address>(member,0x318).value);
        Log("%s request=%p definition=%s origin=%s memberRegion=%s index=%u member=%p role=%s remaining=%.3fs dueRaw=0x%08X",
            r.staged?"staged":"queued",reinterpret_cast<void*>(r.address),Name(ReadRecord(r.definition)),Name(ReadRecord(r.origin)),
            Name(ReadRecord(r.faction)),r.index,reinterpret_cast<void*>(member),Name(role),Remaining(r,q.now),r.due);++printed;
    }
    Log("%s matching requests=%u displayed=%u; page size=25; queue inspection made no scheduling changes",returnsOnly?"return-related":"all",matching,printed);return matching;
}
inline void ListCheatDeath(unsigned page){
    const auto q=Snapshot();ListQueues(q,true,page);
    const auto roster=Members(true);unsigned marked=0,shown=0;
    for(const auto& m:roster.members){if(!(m.flags&16) || !Same(m))continue;if(marked++/25!=page)continue;
        bool queued=false;for(const auto& r:q.requests)queued|=r.valid && r.faction==m.key && r.index==static_cast<unsigned>(m.id>>32) && ReturnRelated(r.definition);
        Log("marked member=%p role=%s region=%s index=%u dead=%u matchingNativeQueue=%u scar=%s personalReturns=%u",
            reinterpret_cast<void*>(m.address),Name(ReadRecord(At<Address>(m.address,0x318).value)),Name(ReadRecord(m.key)),static_cast<unsigned>(m.id>>32),
            unsigned((m.flags&4)!=0),unsigned(queued),Name(ReadRecord(At<Address>(m.address,0x348).value)),At<unsigned>(m.address,0x500).value);++shown;
    }
    Log("marked loaded members=%u displayed=%u rosterAvailable=%u complete=%u; marked does not itself mean queued",marked,shown,unsigned(roster.available),unsigned(roster.complete));
    std::array<cheat_death_recovery::Pending,32> retry;
    {std::lock_guard<std::mutex> lock(cheat_death_recovery::mutex);retry=cheat_death_recovery::pending;}
    unsigned pending=0,displayed=0;
    for(const auto& p:retry){if(!p.member)continue;if(pending++/25!=page)continue;
        Log("plugin retry member=%p region=%s definition=%s attempts=%u awaitingMark=%u scar=%s",
            reinterpret_cast<void*>(p.member),Name(ReadRecord(p.id.faction)),Name(ReadRecord(p.definition)),p.attempts,unsigned(p.awaitingMark),Name(ReadRecord(p.scar)));++displayed;}
    Log("plugin retry backlog=%u displayed=%u automaticRecovery=%u; separate from native queues",pending,displayed,unsigned(cheat_death_recovery::automaticRecovery));
}
inline bool Install(RankFn nativeRank){
    image=ring_might::Base();rank=nativeRank;setIntel=nullptr;
    constexpr std::array<unsigned char,12> signature{0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x18,0x55,0x57};
    const auto actual=Read<std::array<unsigned char,12>>(image+0x353EC4);
    if(!rank || !actual.readable || actual.value!=signature)return false;
    setIntel=reinterpret_cast<IntelFn>(image+0x353EC4);return true;
}
inline void Remove(){setIntel=nullptr;rank=nullptr;image=0;}
} // namespace sow::console_inspect
