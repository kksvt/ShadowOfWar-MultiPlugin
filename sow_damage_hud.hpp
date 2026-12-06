#pragma once
#include "sow_empress_chain_carry.hpp"
#include "sow_fell_rider_rewards.hpp"

namespace sow::damage_hud {
struct Config {bool enabled=true;float offsetY=-60,textSize=20,offsetX=-220;};
inline Config config{};inline Address image=0;inline bool installed=false;
// GFx::Value: unmanaged strings/numbers are valid input values. Returned
// managed values must be released through the native Value destructor.
struct Value {Address objectInterface=0;unsigned type=0,padding=0;std::uint64_t payload=0;};
static_assert(sizeof(Value)==24);
inline Value Number(double number){Value v;v.type=5;std::memcpy(&v.payload,&number,8);return v;}
inline Value Boolean(bool value){Value v;v.type=2;v.payload=value?1:0;return v;}
inline Value String(const char* value){Value v;v.type=6;v.payload=reinterpret_cast<Address>(value);return v;}
using HandleFn=Address(__fastcall*)(Address,Address);
using MemberFn=Address(__fastcall*)(Address,Address,const char*);
using AttachFn=Address(__fastcall*)(Address,Address,const char*,const char*);
using ReleaseFn=void(__fastcall*)(Address);
using GetFn=bool(__fastcall*)(Address,const char*,Value*);
using SetFn=bool(__fastcall*)(Address,const char*,const Value*);
using InvokeFn=bool(__fastcall*)(Address,const char*,Value*,const Value*,unsigned);
using FrameFn=void(__fastcall*)(Address,unsigned);
using UpdateFn=Address(__fastcall*)(Address);
inline HandleFn getNode=nullptr;inline MemberFn member=nullptr;inline AttachFn attach=nullptr;
inline ReleaseFn release=nullptr,releaseValue=nullptr;inline GetFn get=nullptr;inline SetFn set=nullptr;
inline InvokeFn invoke=nullptr;inline FrameFn stopFrame=nullptr;inline UpdateFn originalUpdate=nullptr;
inline std::unique_ptr<PLH::x64Detour> hook;inline QueryGateway gateway;inline std::uint64_t trampoline=0;
// Native handles contain pointers to themselves. Their storage never moves.
struct Handle {
    alignas(16) std::array<unsigned char,128> bytes{};bool initialized=false;
    Address Ptr(){return reinterpret_cast<Address>(bytes.data());}
    Address Node()const{return At<Address>(reinterpret_cast<Address>(bytes.data()),0x10).value;}
    void Clear(){if(initialized){release(Ptr());initialized=false;}bytes={};}
};
struct State {
    Address owner=0,countObject=0;
    Handle parent,clip,content;std::array<Handle,2> text;
    std::array<std::string,2> previous{};
    void Clear(){for(auto& t:text)t.Clear();content.Clear();clip.Clear();parent.Clear();owner=countObject=0;previous={};}
};
inline State state{};inline ULONGLONG nextAttempt=0;inline bool announced=false,warned=false;
inline thread_local bool updating=false;
inline void Log(const char* text){sow::console::Print("[DamageHUD] %s\n",text);}
inline bool Node(Address node){return node && Read<Address>(node).value==image+0x1DAB888 &&
    At<Address>(node,0x28).value && At<Address>(node,0x38).value;}
inline bool Set(Address node,const char* name,const Value& value){return Node(node)&&set(node+0x28,name,&value);}
inline bool GetNumber(Address node,const char* name,double& number){
    Value value;const bool ok=Node(node)&&get(node+0x28,name,&value);bool numeric=false;
    switch(value.type&0x8F){
    case 3:number=static_cast<std::int32_t>(value.payload);numeric=true;break;
    case 4:number=static_cast<unsigned>(value.payload);numeric=true;break;
    case 5:std::memcpy(&number,&value.payload,8);numeric=true;break;
    }
    releaseValue(reinterpret_cast<Address>(&value));return ok&&numeric&&std::isfinite(number);
}
inline bool Member(Address node,Handle& out,const char* name){
    out.Clear();if(!Node(node))return false;
    member(node,out.Ptr(),name);out.initialized=true;return Node(out.Node());
}
inline Address CurrentCombo(){
    const auto ui=At<Address>(image,0x26FFB08).value,hud=At<Address>(ui,0x30).value;
    const auto combo=At<Address>(hud,0xD0).value;
    return combo && Read<Address>(combo).value==image+0x1F85878?combo:0;
}
inline bool Create(Address combo,Address count){
    Handle donor;getNode(count,donor.Ptr());donor.initialized=true;
    if(!Node(donor.Node())){donor.Clear();return false;}
    const auto object=At<Address>(donor.Node(),0x38).value;
    const bool parentOK=Member(donor.Node(),state.parent,"_parent");donor.Clear();if(!parentOK)return false;
    attach(state.parent.Node(),state.clip.Ptr(),"SPH-ComboCount","SoWPluginDamageBonus");state.clip.initialized=true;
    if(!Node(state.clip.Node()))return false;
    stopFrame(state.clip.Node(),1);
    if(!Member(state.clip.Node(),state.content,"Content"))return false;
    // Keep an owned native HUD symbol for the correct movie/font library, but
    // hide its stock number/x. Our fields cannot change the real combo counter.
    Handle stock;
    if(!Member(state.content.Node(),stock,"Count")){stock.Clear();return false;}
    const bool hidden=Set(stock.Node(),"_visible",Boolean(false));stock.Clear();if(!hidden)return false;
    if(!Set(state.content.Node(),"_alpha",Number(100)) ||
       !Set(state.content.Node(),"_x",Number(0)) || !Set(state.content.Node(),"_y",Number(0)) ||
       !Set(state.content.Node(),"_xscale",Number(100)) || !Set(state.content.Node(),"_yscale",Number(100)))return false;
    for(unsigned i=0;i<state.text.size();++i){
        const char* name=i?"EmpressBonus":"FellRiderBonus";
        const std::array<Value,6> args{String(name),Number(100+i),Number(0),Number(0),Number(440),Number(64)};
        Value result;
        const bool ok=invoke(state.content.Node()+0x28,"createTextField",&result,args.data(),static_cast<unsigned>(args.size()));
        releaseValue(reinterpret_cast<Address>(&result));
        if(!ok || !Member(state.content.Node(),state.text[i],name))return false;
        if(!Set(state.text[i].Node(),"selectable",Boolean(false)) ||
           !Set(state.text[i].Node(),"multiline",Boolean(false)) ||
           !Set(state.text[i].Node(),"wordWrap",Boolean(false)) ||
           !Set(state.text[i].Node(),"_visible",Boolean(false)))return false;
    }
    state.owner=combo;state.countObject=object;
    if(!announced){Log("native hitstreak-font display created; active plugin bonuses only");announced=true;}
    return true;
}
inline std::array<float,2> Bonuses(){
    std::array<float,2> result{};
    const auto wearer=fell_rider_rewards::Wearer();
    if(wearer.instance && fell_rider_rewards::config.enabled){
        const auto health=At<float>(wearer.stats,0x42C);
        if(health.readable&&std::isfinite(health.value)&&health.value>0)result[0]=fell_rider_rewards::Bonus(wearer);
    }
    namespace ec=empress_chain_carry;
    std::unique_lock<std::recursive_mutex> lock(ec::stateMutex,std::try_to_lock);
    if(lock.owns_lock() && ec::installed && ec::config.enabled && ec::LiveState() && ec::state.until>ec::clock()){
        const auto health=At<float>(ec::state.wearer.stats,0x42C);
        if(health.readable&&std::isfinite(health.value)&&health.value>0)result[1]=ec::state.applied*100;
    }
    for(auto& amount:result)if(!std::isfinite(amount)||amount<=0)amount=0;
    return result;
}
inline std::array<float,2>(*bonuses)()=&Bonuses;
inline std::string Text(unsigned index,float percent){
    if(!std::isfinite(percent)||percent<=0)return {};
    char amount[64]{},html[320]{};
    if(std::fabs(percent-std::round(percent))<0.05f)std::snprintf(amount,sizeof(amount),"+%.0f%%",percent);
    else std::snprintf(amount,sizeof(amount),"+%.1f%%",percent);
    std::snprintf(html,sizeof(html),"<p align=\"center\"><font face=\"$HydraHUD\" size=\"%.0f\" color=\"#FFFFFF\" letterSpacing=\"1\" kerning=\"1\">%s %s</font></p>",
        config.textSize,index?"Empress":"Fell Rider",amount);
    return html;
}
inline void Tick(Address combo){
    if(!installed || !config.enabled || CurrentCombo()!=combo)return;
    const auto count=At<Address>(combo,0x318).value;
    if(!count){state.Clear();return;}
    Handle donor;getNode(count,donor.Ptr());donor.initialized=true;
    const auto countNode=donor.Node();
    if(!Node(countNode)){donor.Clear();state.Clear();return;}
    const auto object=At<Address>(countNode,0x38).value;
    if(state.owner!=combo || state.countObject!=object || !Node(state.clip.Node()) || !At<unsigned char>(state.clip.Node(),0x58).value){
        state.Clear();
        if(GetTickCount64()<nextAttempt){donor.Clear();return;}
        nextAttempt=GetTickCount64()+2000;
        if(!Create(combo,count)){donor.Clear();state.Clear();if(!warned){Log("native clip/text creation unavailable; gameplay bonuses retained");warned=true;}return;}
    }
    double x=0,y=0,sx=0,sy=0;
    const bool layout=GetNumber(countNode,"_x",x)&&GetNumber(countNode,"_y",y)&&
        GetNumber(countNode,"_xscale",sx)&&GetNumber(countNode,"_yscale",sy);
    donor.Clear();
    if(!layout){Set(state.clip.Node(),"_visible",Boolean(false));return;}
    const auto amounts=bonuses();
    const unsigned rows=unsigned(amounts[0]>0)+unsigned(amounts[1]>0);
    // AllowVisible is independent of the hitstreak's Active predicate. Thus
    // carry-over damage can stay visible after the hit counter itself fades.
    const bool visible=At<unsigned char>(count,0xF9).value==0xFF && At<unsigned char>(count,0xFB).value!=0;
    unsigned row=0;
    bool ok=Set(state.clip.Node(),"_visible",Boolean(visible&&(amounts[0]>0||amounts[1]>0))) &&
        Set(state.clip.Node(),"_alpha",Number(100)) && Set(state.clip.Node(),"_x",Number(x+config.offsetX*sx/100)) && Set(state.clip.Node(),"_y",Number(y+config.offsetY*sy/100)) &&
        Set(state.clip.Node(),"_xscale",Number(sx)) && Set(state.clip.Node(),"_yscale",Number(sy));
    for(unsigned i=0;i<amounts.size();++i){
        const auto text=Text(i,amounts[i]);const auto node=state.text[i].Node();
        ok=Set(node,"_visible",Boolean(visible&&!text.empty()))&&ok;
        if(!text.empty()){
            // Anchor the final active line above the level label; extra rows
            // grow upward rather than down into the minimap.
            ok=Set(node,"_y",Number((int(row++)-int(rows-1))*(config.textSize+6)))&&ok;
            if(state.previous[i]!=text){ok=Set(node,"htmlText",String(text.c_str()))&&ok;state.previous[i]=text;}
        }
    }
    if(!ok){state.Clear();nextAttempt=GetTickCount64()+2000;}
}
inline Address __fastcall Update(Address manager){
    // This is the main-thread movie advance/capture path, not the widget's
    // similarly placed debug-dump virtual method. Modify before frame capture.
    if(manager==At<Address>(image,0x26FFB08).value && !updating){
        struct Scope{Scope(){updating=true;}~Scope(){updating=false;}} scope;
        const auto combo=CurrentCombo();if(combo)Tick(combo);else state.Clear();
    }
    return originalUpdate(manager);
}
inline bool Remove(){
    if(hook){if(!hook->unHook())return false;hook.reset();}
    if(!gateway.Remove())return false;
    state.Clear();installed=false;image=0;originalUpdate=nullptr;announced=warned=false;nextAttempt=0;return true;
}
inline bool Install(Address base,Config requested={}){
    if(installed||hook||gateway.entry)return false;
    if(!requested.enabled)return true;
    if(!std::isfinite(requested.offsetY)||std::fabs(requested.offsetY)>500 ||
       !std::isfinite(requested.offsetX)||std::fabs(requested.offsetX)>1000 ||
       !std::isfinite(requested.textSize)||requested.textSize<12||requested.textSize>50)return false;
    struct Signature {Address rva;std::array<unsigned char,12> bytes;};
    const Signature required[]{
        {0x2A9228,{0x48,0x89,0x5C,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x57,0x48}},
        {0x468008,{0x40,0x53,0x48,0x83,0xEC,0x20,0x48,0x8B,0xDA,0x48,0x8D,0x51}},
        {0x1C2EE4,{0x48,0x89,0x5C,0x24,0x08,0x48,0x89,0x6C,0x24,0x10,0x48,0x89}},
        {0x474434,{0x48,0x8B,0xC4,0x48,0x89,0x58,0x08,0x48,0x89,0x68,0x10,0x48}},
        {0x1C68FC,{0x4C,0x8D,0x41,0x50,0x4C,0x8B,0xC9,0x4C,0x8D,0x15,0x16,0x41}},
        {0x220564,{0x48,0x83,0xEC,0x38,0x8A,0x41,0x08,0x24,0x8F,0x3C,0x0A,0x41}},
        {0x22077C,{0x48,0x83,0xEC,0x38,0x8A,0x41,0x08,0x24,0x8F,0x3C,0x0A,0x41}},
        {0x221F74,{0x40,0x53,0x48,0x83,0xEC,0x20,0xF6,0x41,0x08,0x40,0x48,0x8B}},
        {0x4676C0,{0x48,0x83,0xEC,0x48,0x8A,0x41,0x08,0x24,0x8F,0x3C,0x0A,0x48}},
        {0x16D9B8,{0x44,0x8B,0xC2,0x41,0xB1,0x01,0x48,0x8B,0x51,0x38,0x48,0x8B}}};
    if(!base)return false;for(const auto& sig:required){const auto bytes=Read<std::array<unsigned char,12>>(base+sig.rva);if(!bytes.readable||bytes.value!=sig.bytes)return false;}
    image=base;config=requested;
    getNode=reinterpret_cast<HandleFn>(base+0x468008);member=reinterpret_cast<MemberFn>(base+0x1C2EE4);
    attach=reinterpret_cast<AttachFn>(base+0x474434);release=reinterpret_cast<ReleaseFn>(base+0x1C68FC);
    releaseValue=reinterpret_cast<ReleaseFn>(base+0x221F74);get=reinterpret_cast<GetFn>(base+0x22077C);
    set=reinterpret_cast<SetFn>(base+0x220564);invoke=reinterpret_cast<InvokeFn>(base+0x4676C0);
    stopFrame=reinterpret_cast<FrameFn>(base+0x16D9B8);
    if(!gateway.Create(reinterpret_cast<Address>(&Update)))return false;
    hook=std::make_unique<PLH::x64Detour>(base+0x2A9228,gateway.entry,&trampoline);
    if(!hook->hook()){hook.reset();return false;}
    originalUpdate=PLH::FnCast(trampoline,static_cast<UpdateFn>(nullptr));installed=true;
    Log("native HUD installed; centered bonus text above level label; awaiting HUD");return true;
}
} // namespace sow::damage_hud
