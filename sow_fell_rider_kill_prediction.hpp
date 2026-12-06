#pragma once
#include "sow_fell_rider_rewards.hpp"

namespace sow::fell_rider_kill_prediction {
using FormulaFn=float(__fastcall*)(Address,Address,Address);
inline FormulaFn original=nullptr;
inline Address image=0;
inline std::unique_ptr<PLH::x64Detour> hook;
inline QueryGateway gateway;
inline std::uint64_t trampoline=0;

// PredicateDamageFormulaWillKill evaluates a formula directly, bypassing
// G_CalculateDamage. Match its health prediction to the existing hit multiplier.
// Other callers, NPCs, healing and all native predicate restrictions stay native.
inline float __fastcall Formula(Address formula,Address source,Address target,Address caller){
    const float native=original(formula,source,target);
    if(caller!=image+0xED7915)return native;
    return fell_rider_rewards::Damage(source,native,formula,target,"kill-prediction");
}
inline bool Remove(){
    if(hook){if(!hook->unHook())return false;hook.reset();}
    if(!gateway.Remove())return false;
    original=nullptr;image=0;return true;
}
inline bool Install(Address base,bool requested=true){
    if(hook || gateway.entry)return false;
    if(!requested)return true;
    constexpr std::array<unsigned char,12> signature{0x48,0x8B,0xC4,0x48,0x89,0x58,0x08,0x48,0x89,0x50,0x10,0x55};
    constexpr std::array<unsigned char,5> call{0xE8,0x37,0x79,0x77,0xFF};
    const auto entry=Read<std::array<unsigned char,12>>(base+0x64F24C);
    const auto site=Read<std::array<unsigned char,5>>(base+0xED7910);
    if(!base || !entry.readable || entry.value!=signature || !site.readable || site.value!=call)return false;
    image=base;
    if(!gateway.Create(reinterpret_cast<Address>(&Formula),true,false,true))return false;
    hook=std::make_unique<PLH::x64Detour>(base+0x64F24C,gateway.entry,&trampoline);
    if(!hook->hook()){hook.reset();return false;}
    original=PLH::FnCast(trampoline,static_cast<FormulaFn>(nullptr));
    fell_rider_rewards::DamageLog("kill-prediction bridge installed; native execution selection includes the same beast multiplier as the hit");
    return true;
}
} // namespace sow::fell_rider_kill_prediction
