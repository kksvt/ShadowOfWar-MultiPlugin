#pragma once
#include "sow_empress_chain_carry.hpp"
#include "sow_text_overlay.hpp"
#include "sow_damage_overlay_catalog.hpp"
#include <limits>
#include <vector>

namespace sow::damage_overlay {
inline constexpr std::size_t statCount=sizeof(nativeStats)/sizeof(nativeStats[0]);
struct Config {bool enabled=true,native=false;int right=24,top=160,fontPixels=16;unsigned opacity=220;};
inline Config config{};inline bool installed=false;inline void(*previous)(Address)=nullptr;
inline ULONGLONG nextSample=0;inline Address lastPlayer=0;
struct Slot {Address record=0;unsigned index=UINT32_MAX;};
struct Cache {Address stats=0,variables=0,owner=0,table=0;unsigned count=0,cursor=0;ULONGLONG rescan=0;std::array<Slot,statCount> slots{};};
inline Cache cache{};
struct Row {std::size_t id=0;float value=0;};
// Mirrors native float lookup 0x140362144: 80-byte entries, record at +0,
// current float at +0xC; variables table +0x60, count +0x68, owner +0x70.
// Checked snapshots only: no formula evaluation, native calls or game writes.
struct Entry {Address record=0;unsigned reserved=0;float value=0;};static_assert(sizeof(Entry)==16);
inline bool ReadNative(Address stats,ULONGLONG now,std::vector<Row>& rows,bool& scanning){
    const auto variables=At<Address>(stats,0x318).value;
    const auto owner=At<Address>(variables,0x70),table=At<Address>(variables,0x60);const auto count=At<unsigned>(variables,0x68);
    if(!variables || !owner.readable || !owner.value || !table.readable || !table.value || !count.readable || !count.value || count.value>16384){cache={};return false;}
    if(cache.stats!=stats || cache.variables!=variables || cache.owner!=owner.value || cache.table!=table.value || cache.count!=count.value){
        cache={};cache.stats=stats;cache.variables=variables;cache.owner=owner.value;cache.table=table.value;cache.count=count.value;}
    if(cache.cursor==cache.count && now>=cache.rescan)cache.cursor=0;
    // Bound name discovery per update. Do not traverse every stat in one frame.
    const unsigned end=(std::min)(cache.count,cache.cursor+32U);
    for(;cache.cursor<end;++cache.cursor){
        const auto entry=Read<Entry>(cache.table+Address(cache.cursor)*80);
        if(!entry.readable || !entry.value.record || At<Address>(entry.value.record,0x18).value!=cache.owner)continue;
        const auto record=ReadRecord(entry.value.record);if(!record.nameComplete)continue;
        for(std::size_t i=0;i<statCount;++i)if(record.Named(nativeStats[i].record)){cache.slots[i]={entry.value.record,cache.cursor};break;}
    }
    if(cache.cursor==cache.count && end>0 && (cache.rescan==0 || now>=cache.rescan))cache.rescan=now+10000;
    scanning=cache.cursor<cache.count;
    for(std::size_t i=0;i<statCount;++i){const auto& slot=cache.slots[i];if(slot.index>=cache.count || !slot.record)continue;
        const auto entry=Read<Entry>(cache.table+Address(slot.index)*80);
        if(!entry.readable || entry.value.record!=slot.record || !std::isfinite(entry.value.value) || std::fabs(entry.value.value)<0.00005f || std::fabs(entry.value.value)>10000)continue;
        rows.push_back({i,entry.value.value*100});}
    return true;
}
inline void Line(std::wstring& text,const wchar_t* label,float percent,const wchar_t* suffix=L""){
    wchar_t buffer[220]{};std::swprintf(buffer,sizeof(buffer)/sizeof(buffer[0]),L"%ls: %+.1f%%%ls",label,static_cast<double>(percent),suffix);
    if(!text.empty())text+=L'\n';text+=buffer;
}
inline std::wstring Format(const std::vector<Row>& rows,bool valid,bool scanning,ULONGLONG now,const std::wstring& active){
    std::wstring text=L"Damage bonuses";text+=active;
    if(config.native){
        constexpr std::size_t perPage=4;const auto pages=(rows.size()+perPage-1)/perPage;
        const auto page=pages?static_cast<std::size_t>((now/6000)%pages):0;
        wchar_t title[120]{};std::swprintf(title,120,L"\nNative stats - conditions apply%ls",scanning?L" (scanning)":L"");text+=title;
        if(pages>1){std::swprintf(title,120,L" [%zu/%zu]",page+1,pages);text+=title;}
        if(!valid)text+=L"\nNative stats unavailable";
        else if(rows.empty())text+=scanning?L"\nReading native percentage stats...":L"\nNo nonzero catalogued percentage stats";
        for(auto i=page*perPage;i<(std::min)(rows.size(),(page+1)*perPage);++i)if(rows[i].id<statCount)Line(text,nativeStats[rows[i].id].label,rows[i].value);
    }
    return text;
}
inline std::wstring ModRows(Address stats,ULONGLONG now){
    std::wstring text;
    namespace rider=fell_rider_rewards;const auto wearer=rider::Wearer();
    if(wearer.instance && wearer.stats==stats){const auto count=rider::NearBeasts(wearer);if(count){
        const auto percent=rider::damagePercent.load()*(rider::stackDamage.load()?count:1U);Line(text,L"Fell Rider",percent);}}
    namespace empress=empress_chain_carry;
    if(empress::installed && empress::config.enabled && empress::active.load()){
        const auto current=empress::Wearer(stats);std::lock_guard<std::mutex> lock(empress::stateMutex);const auto& state=empress::state;
        if(current.instance && empress::Same(state.wearer,current,state.handle) && state.until>now && std::isfinite(state.bonus)){
            wchar_t suffix[80]{};std::swprintf(suffix,80,L" (melee/ranged, %.1fs)",static_cast<double>(state.until-now)/1000);
            Line(text,L"Empress",state.bonus*100,suffix);}}
    if(text.empty())return L"\nNo active mod damage bonus";return L"\n"+text;
}
inline void Sample(Address stats){
    if(previous)previous(stats);if(!installed)return;
    const auto now=GetTickCount64();if(stats==lastPlayer && now<nextSample)return;nextSample=now+250;lastPlayer=stats;
    const auto actor=At<Address>(stats,0x28).value;const auto health=At<float>(stats,0x42C);
    if(!ring_might::IsPlayer(stats) || !actor || At<Address>(actor,0x26A8).value!=stats || !health.readable || !std::isfinite(health.value) || health.value<=0){cache={};text_overlay::Publish({},0);return;}
    try{std::vector<Row> rows;if(config.native)rows.reserve(statCount);bool scanning=false;
        const bool valid=config.native?ReadNative(stats,now,rows,scanning):false;
        text_overlay::Publish(Format(rows,valid,scanning,now,ModRows(stats,now)),now);
    }catch(...){text_overlay::Publish({},0);}
}
inline void Remove(){
    if(grunt_command::onPlayerStatsUpdate==&Sample)grunt_command::onPlayerStatsUpdate=previous;
    installed=false;text_overlay::Remove();previous=nullptr;cache={};nextSample=0;lastPlayer=0;
}
inline bool Install(Config requested={}){
    if(installed)return false;config=requested;if(!config.enabled)return true;
    if(!grunt_command::updateHook || !text_overlay::Install({config.right,config.top,config.fontPixels,config.opacity}))return false;
    previous=grunt_command::onPlayerStatsUpdate;grunt_command::onPlayerStatsUpdate=&Sample;installed=true;
    sow::console::Puts(config.native?"[DamageOverlay] v1 installed; active mod bonuses and conditional native percentage stats":
        "[DamageOverlay] v1 installed; plugin-only damage bonuses");return true;
}
} // namespace sow::damage_overlay
