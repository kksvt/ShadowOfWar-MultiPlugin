#pragma once
#include "sow_empress_chain_carry.hpp"

namespace sow::fell_rider_domination {
using PredicateFn=empress_chain_carry::PredicateFn;
inline bool installed=false,shared=false;
inline bool(*previousPolicy)(Address,Address,Address)=nullptr;
inline PredicateFn original=nullptr;
inline std::unique_ptr<PLH::x64Detour> hook;inline QueryGateway gateway;inline std::uint64_t trampoline=0;
inline bool Clause(const Record& name){
    return name.Named("IsBroken_OR_FeralSetTroll") || name.Named("IsBroken_OR_FeralSetFellBeast") ||
        name.Named("IsFollower_OR_Branded_OR_Broken_OR_FeralTroll") || name.Named("IsFollower_OR_Branded_OR_Broken_OR_FeralFB") ||
        name.Named("IsBroken_OR_WargSK") || name.Named("IsPlayerFollower_OR_Branded_OR_Broken_OR_WargSk");
}
inline bool Allowed(Address record,Address subjectVariables,Address attackerVariables){
    if(!installed || !fell_rider::active.load(std::memory_order_relaxed) || !record)return false;
    const auto wearer=fell_rider_rewards::Wearer();
    // These are PredicateStatPredicateTarget entries: native VariableSource 0
    // is the subject (A2), 1 is the attacker (A3). Never swap their identities.
    if(!wearer.instance || attackerVariables!=wearer.variables || !subjectVariables || subjectVariables==attackerVariables)return false;
    const auto health=At<float>(wearer.stats,0x42C);
    if(!health.readable || !std::isfinite(health.value) || health.value<=0)return false;
    const auto name=ReadRecord(record);if(!Clause(name))return false;
    std::lock_guard<std::mutex> lock(fell_rider_rewards::beastMutex);
    for(const auto& beast:fell_rider_rewards::beasts)if(beast.actor && At<Address>(beast.stats,0x318).value==subjectVariables && fell_rider_rewards::Alive(beast)){
        const auto type=ReadRecord(At<Address>(beast.stats,0x60).value);
        if(type.Named("AI_FellBeast"))return name.Named("IsBroken_OR_FeralSetFellBeast") || name.Named("IsFollower_OR_Branded_OR_Broken_OR_FeralFB");
        if(std::strncmp(type.name.data(),"Troll_",6)==0)return name.Named("IsBroken_OR_FeralSetTroll") || name.Named("IsFollower_OR_Branded_OR_Broken_OR_FeralTroll");
        if(std::strncmp(type.name.data(),"Warg_",5)==0)return name.Named("IsBroken_OR_WargSK") || name.Named("IsPlayerFollower_OR_Branded_OR_Broken_OR_WargSk");
    }
    return false;
}
inline bool Policy(Address record,Address subject,Address attacker){
    return Allowed(record,subject,attacker) || (previousPolicy && previousPolicy(record,subject,attacker));
}
inline bool __fastcall Predicate(Address record,Address subject,Address attacker){return Allowed(record,subject,attacker) || original(record,subject,attacker);}
inline bool Remove(){
    if(shared && empress_chain_carry::additionalPredicate==&Policy)empress_chain_carry::additionalPredicate=previousPolicy;
    if(hook){if(!hook->unHook())return false;hook.reset();}if(!gateway.Remove())return false;
    installed=shared=false;previousPolicy=nullptr;original=nullptr;return true;
}
inline bool Install(Address base,bool enabled){
    if(installed || hook)return false;if(!enabled)return true;
    if(!fell_rider_rewards::installed)return false;
    if(empress_chain_carry::predicateHook){shared=true;previousPolicy=empress_chain_carry::additionalPredicate;
        empress_chain_carry::additionalPredicate=&Policy;installed=true;return true;}
    constexpr std::array<unsigned char,12> bytes{0x48,0x8B,0xC4,0x48,0x89,0x58,0x10,0x48,0x89,0x70,0x18,0x48};
    if(!base || Read<std::array<unsigned char,12>>(base+0x276AEC).value!=bytes || !gateway.Create(reinterpret_cast<Address>(&Predicate)))return false;
    hook=std::make_unique<PLH::x64Detour>(base+0x276AEC,gateway.entry,&trampoline);
    if(!hook->hook()){hook.reset();gateway.Remove();return false;}
    original=PLH::FnCast(trampoline,static_cast<PredicateFn>(nullptr));installed=true;return true;
}
} // namespace sow::fell_rider_domination
