#pragma once
#include <array>
#include <string_view>

// Pure-color native items inspected in the shipped GameDB; no gear/trait grants.
namespace sow::spawn_tint {
enum class Kind : unsigned {Native,Gold,AllGold,AllBlack,AllBlack_RedLeather,AllDarkGreen,AllGray,AllRed,BlackMetalCloth_YellowLeather,BlackMetal_Gold_ClothTrim,BlackMetal_Orange_ClothTrim,Black_With_Gold_Trim,Blackguard_Tribe,Blackguard_Tribe_Follower,Brown,Bruz_Enemy,Bruz_Friendly,D4RES_Instructor,DLC3_GC_Island,DLC3_GC_MtnPass,DLC3_GC_SnowMtn,DLC3_GC_Volcano,DLC4_OasisCaps,Dark_Tribe,Dark_Tribe_Follower,Faction_Enemy,Faction_Friendly,Feral_Tribe,Feral_Tribe_Follower,GoldAndSilver,Gold_Trim,Green,GreenCloth,Hair_Black,Hair_White,Industrial_Tribe,Industrial_Tribe_Follower,LightBrown,Marauder_Tribe,Marauder_Tribe_Follower,MerchantSkin,Mystic_Tribe,Mystic_Tribe_Follower,PurpleGold,PurpleGold_GoldLeather,Purple_Warpaint,Red_GoldMetal_BluePaint,Sand_Cloth_Bronze_Metal,Shopkeeper,ShopkeeperAlt,Silver_GreenCloth,Silver_LightBlueCloth,Slaughter_Tribe,Slaughter_Tribe_Follower,Terror_Tribe,Terror_Tribe_Follower,Warbanner_Enemy,Warbanner_Friendly,Warmonger_Tribe,Warmonger_Tribe_Follower,Yellow_With_Black_Trim};
struct Spec {Kind kind;const char* alias;const char* item;unsigned channels;bool pairedOverride;const char* colours;};
inline constexpr std::array catalog{
    Spec{Kind::Native,"Native",nullptr,0,false,"generated colors (default)"},
    Spec{Kind::Gold,"Gold","IT_Gold_Tint",0x3E0u,true,"Orc_Metal_Gold, Orc_Trim_Gold, Orc_Cloth_Enemy, Orc_Leather_Enemy, Orc_Bone"},
    Spec{Kind::AllGold,"AllGold","IT_AllGold_Tint",0x13E0u,true,"Orc_Metal_Gold, Orc_Trim_Gold, Easterling_Cloth_Gold, Easterling_FactionCloth_Gold, Easterling_Leather_Gold, Orc_Bone"},
    Spec{Kind::AllBlack,"AllBlack","IT_AllBlack_Tint",0x92F0u,true,"Orc_Cloth_Black, Orc_FactionCloth_Black, Orc_Faction_Paint_Black, Orc_Leather_Black, Orc_Warpaint_Black, Rohan_Metal_Dark_Grey, Orc_Trim_Silver"},
    Spec{Kind::AllBlack_RedLeather,"AllBlack_RedLeather","IT_AllBlack_RedLeather_Tint",0x11F0u,true,"Easterling_Metal_Black, Orc_Bone, Orc_Leather_Red, Orc_Cloth_Black, Orc_FactionCloth_Black, Orc_Warpaint_Red"},
    Spec{Kind::AllDarkGreen,"AllDarkGreen","IT_AllDarkGreen_Tint",0x92F0u,true,"Orc_Cloth_DarkGreen, Orc_Faction_Cloth_DarkGreen, Orc_Faction_Paint_DarkGreen, Orc_Trim_Undead, Orc_Metal_Undead, Orc_Warpaint_DarkGreen, Orc_Leather_Black"},
    Spec{Kind::AllGray,"AllGray","IT_AllGray_Tint",0x92F0u,true,"Orc_Cloth_Grey, Orc_FactionCloth_Grey, Orc_Faction_Paint_Grey, Orc_Leather_Grey, Orc_Warpaint_Grey, Rohan_Metal_Dark_Grey, Orc_Trim_Silver"},
    Spec{Kind::AllRed,"AllRed","IT_AllRed_Tint",0x92F0u,true,"Orc_Cloth_Red, Orc_Faction_Cloth_Red, Orc_Faction_Paint_Red, Orc_Leather_Red, Orc_Warpaint_Red, Orc_Trim_Metal_Enemy, Orc_Metal_Enemy"},
    Spec{Kind::BlackMetalCloth_YellowLeather,"BlackMetalCloth_YellowLeather","IT_BlackMetalCloth_YellowLeather_Tint",0x93F0u,true,"Orc_Bone, Easterling_Metal_Black, DLC3_Orc_Trim_Metal_Black, Easterling_Leather_Gold, Orc_Cloth_Black, Orc_FactionCloth_Black, DLC3_Orc_Warpaint_Yellow, DLC3_Orc_FactionWarpaint_Yellow"},
    Spec{Kind::BlackMetal_Gold_ClothTrim,"BlackMetal_Gold_ClothTrim","IT_BlackMetal_Gold_ClothTrim_Tint",0x92F0u,true,"Easterling_Cloth_Gold, Easterling_FactionCloth_Gold, Orc_Leather_Black, Easterling_Metal_Black, Orc_Trim_Gold, Orc_Warpaint_Black, Orc_Faction_Paint_Black"},
    Spec{Kind::BlackMetal_Orange_ClothTrim,"BlackMetal_Orange_ClothTrim","IT_BlackMetal_Orange_ClothTrim_Tint",0x92F0u,true,"Easterling_Cloth_Orange, Easterling_FactionCloth_Black, Orc_Leather_Black, Easterling_Metal_Black, Orc_Trim_Gold, Orc_Warpaint_Black, Orc_Faction_Paint_Black"},
    Spec{Kind::Black_With_Gold_Trim,"Black_With_Gold_Trim","IT_Black_With_Gold_Trim_Tint",0x9AF0u,true,"Orc_Cloth_Enemy, Orc_FactionCloth_Black, Orc_FactionLeather_Undead, Orc_Leather_Black, Orc_Metal_Undead, Orc_Trim_Gold, Orc_Warpaint_Black, Orc_Faction_Paint_Black"},
    Spec{Kind::Blackguard_Tribe,"Blackguard_Tribe","IT_Blackguard_Tribe_Tint",0x93E0u,false,"Orc_Cloth_Enemy, Orc_Leather_Enemy, Orc_Metal_Enemy, Orc_Trim_Metal_Enemy, Orc_Faction_Cloth_Red, Orc_Faction_Paint_Red, Orc_Bone"},
    Spec{Kind::Blackguard_Tribe_Follower,"Blackguard_Tribe_Follower","IT_Blackguard_Tribe_Follower_Tint",0x93E0u,false,"Orc_Cloth_Friendly, Orc_Leather_Friendly, Orc_Metal_Friendly, Orc_Trim_Metal_Friendly, Orc_Faction_Cloth_Blue, Orc_Faction_Paint_Blue, Orc_Bone"},
    Spec{Kind::Brown,"Brown","IT_Brown_Tint",0x80F0u,true,"Dwarven_Cloth_Brown, Dwarven_Cloth_RedBrown, Dwarven_Metal_Drk_Red_Brown, Dwarven_Leather_ReddishBrown, Orc_Warpaint_Brown, Orc_Faction_Paint_Brown"},
    Spec{Kind::Bruz_Enemy,"Bruz_Enemy","IT_Bruz_Enemy_Tint",0x9000u,false,"Orc_Faction_Cloth_Red, Orc_Faction_Paint_Red"},
    Spec{Kind::Bruz_Friendly,"Bruz_Friendly","IT_Bruz_Friendly_Tint",0x9000u,false,"Orc_Faction_Cloth_Blue, Orc_Faction_Paint_Blue"},
    Spec{Kind::D4RES_Instructor,"D4RES_Instructor","IT_D4RES_Instructor_Tint",0x13F0u,true,"Orc_Metal_Gold, Orc_Trim_Metal_Enemy, Orc_Bone, Orc_Leather_Red, Orc_Cloth_Red, Orc_FactionCloth_Black, Orc_Warpaint_Red"},
    Spec{Kind::DLC3_GC_Island,"DLC3_GC_Island","IT_DLC3_GC_Island_Tint",0x93F0u,true,"Orc_Metal_Enemy, Orc_Trim_Metal_Enemy, Orc_Bone, DLC3_Orc_Leather_Orange, DLC3_Orc_Cloth_LightGreen, DLC3_Orc_FactionCloth_LightGreen, DLC3_Orc_Warpaint_Grey, DLC3_Orc_FactionWarpaint_Grey"},
    Spec{Kind::DLC3_GC_MtnPass,"DLC3_GC_MtnPass","IT_DLC3_GC_MtnPass_Tint",0x93F0u,true,"Orc_Bone, DLC3_Orc_Metal_Black, DLC3_Orc_Trim_Metal_Black, DLC3_Orc_Leather_Black, DLC3_Orc_Cloth_Yellow, DLC3_Orc_FactionCloth_Yellow, DLC3_Orc_Warpaint_Yellow, DLC3_Orc_FactionWarpaint_Yellow"},
    Spec{Kind::DLC3_GC_SnowMtn,"DLC3_GC_SnowMtn","IT_DLC3_GC_SnowMtn_Tint",0x93F0u,true,"Orc_Metal_Silver, DLC3_Orc_Trim_Metal_White, Orc_Bone, Orc_Leather_Grey, DLC3_Orc_Cloth_Light_Grey_Fur, DLC3_Orc_FactionCloth_White, DLC3_Orc_Warpaint_Grey, DLC3_Orc_FactionWarpaint_Grey"},
    Spec{Kind::DLC3_GC_Volcano,"DLC3_GC_Volcano","IT_DLC3_GC_Volcano_Tint",0x13F0u,true,"Orc_Metal_Enemy, Orc_Trim_Metal_Enemy, Orc_Bone, Orc_Leather_Red, Orc_Cloth_Black, Orc_FactionCloth_Black, Orc_Warpaint_Red"},
    Spec{Kind::DLC4_OasisCaps,"DLC4_OasisCaps","IT_DLC4_OasisCaps_Tint",0x13F0u,true,"Orc_Bone, DLC3_Orc_Metal_Black, DLC3_Orc_Trim_Metal_Black, Orc_Leather_Black, Orc_Cloth_DarkGreen, Orc_Faction_Cloth_Green, Orc_Warpaint_Green"},
    Spec{Kind::Dark_Tribe,"Dark_Tribe","IT_Dark_Tribe_Tint",0x93E0u,false,"Orc_Cloth_Black, Orc_Leather_Black, Orc_Metal_Enemy, Orc_Trim_Metal_Enemy, Orc_Faction_Cloth_Red, Orc_Faction_Paint_Red, Orc_Bone"},
    Spec{Kind::Dark_Tribe_Follower,"Dark_Tribe_Follower","IT_Dark_Tribe_Follower_Tint",0x93E0u,false,"Orc_Cloth_Black, Orc_Leather_Black, Orc_Metal_Friendly, Orc_Trim_Metal_Friendly, Orc_Faction_Cloth_Blue, Orc_Faction_Paint_Blue, Orc_Bone"},
    Spec{Kind::Faction_Enemy,"Faction_Enemy","IT_Faction_Enemy_TintItem",0x93E0u,false,"Orc_Cloth_Enemy, Orc_Leather_Enemy, Orc_Metal_Enemy, Orc_Trim_Metal_Enemy, Orc_Faction_Cloth_Red, Orc_Faction_Paint_Red, Orc_Bone"},
    Spec{Kind::Faction_Friendly,"Faction_Friendly","IT_Faction_Friendly_TintItem",0x93E0u,false,"Orc_Cloth_Friendly, Orc_Leather_Friendly, Orc_Metal_Friendly, Orc_Trim_Metal_Friendly, Orc_Faction_Cloth_Blue, Orc_Faction_Paint_Blue, Orc_Bone"},
    Spec{Kind::Feral_Tribe,"Feral_Tribe","IT_Feral_Tribe_Tint",0x93E0u,false,"Orc_Cloth_Enemy, Orc_Metal_Enemy, Orc_Leather_Brown, Orc_Trim_Metal_Enemy, Orc_Faction_Cloth_Red, Orc_Faction_Paint_Red, Orc_Bone"},
    Spec{Kind::Feral_Tribe_Follower,"Feral_Tribe_Follower","IT_Feral_Tribe_Follower_Tint",0x93E0u,false,"Orc_Leather_Brown, Orc_Cloth_Friendly, Orc_Metal_Friendly, Orc_Trim_Metal_Friendly, Orc_Faction_Cloth_Blue, Orc_Faction_Paint_Blue, Orc_Bone"},
    Spec{Kind::GoldAndSilver,"GoldAndSilver","IT_GoldAndSilver_Tint",0x13E0u,true,"Orc_Metal_Silver, Orc_Trim_Gold, Easterling_Leather_Gold, DLC3_Orc_FactionCloth_White, Easterling_Cloth_Gold, Orc_Bone"},
    Spec{Kind::Gold_Trim,"Gold_Trim","IT_Gold_Trim_Tint",0x83F0u,true,"Orc_Trim_Gold, Orc_Faction_Paint_Gold, Orc_Warpaint_Gold, Orc_Cloth_Black, Orc_Leather_Brown, Orc_Metal_Silver, Orc_Bone"},
    Spec{Kind::Green,"Green","IT_Green_Tint",0x9090u,true,"Elven_Cloth_Green, Orc_Faction_Cloth_Green, Orc_Faction_Paint_Green, Orc_Warpaint_Green"},
    Spec{Kind::GreenCloth,"GreenCloth","IT_GreenCloth_Tint",0x1080u,false,"Ranger_FactionCloth_Elt_Blue, Easterling_Cloth_Green, Easterling_FactionCloth_Gold"},
    Spec{Kind::Hair_Black,"Hair_Black","IT_Hair_Black_Tint",0x4u,false,"Orc_Hair_Black"},
    Spec{Kind::Hair_White,"Hair_White","IT_Hair_White_Tint",0x4u,false,"Orc_Hair_White"},
    Spec{Kind::Industrial_Tribe,"Industrial_Tribe","IT_Industrial_Tribe_Tint",0x93E0u,false,"Orc_Metal_Copper, Orc_Cloth_Enemy, Orc_Leather_Enemy, Orc_Trim_Metal_Enemy, Orc_Faction_Cloth_Red, Orc_Faction_Paint_Red, Orc_Bone"},
    Spec{Kind::Industrial_Tribe_Follower,"Industrial_Tribe_Follower","IT_Industrial_Tribe_Follower_Tint",0x93E0u,false,"Orc_Metal_Copper, Orc_Cloth_Friendly, Orc_Leather_Friendly, Orc_Trim_Metal_Friendly, Orc_Faction_Cloth_Blue, Orc_Faction_Paint_Blue, Orc_Bone"},
    Spec{Kind::LightBrown,"LightBrown","IT_LightBrown_Tint",0x90F0u,true,"Orc_Cloth_LightBrown, Orc_FactionCloth_LightBrown, Orc_Metal_LightBrown, Orc_Leather_LightBrown, Orc_Warpaint_Black, Orc_Faction_Paint_Black"},
    Spec{Kind::Marauder_Tribe,"Marauder_Tribe","IT_Marauder_Tribe_Tint",0x93E0u,false,"Orc_Trim_Gold, Orc_Metal_Enemy, Orc_Cloth_Enemy, Orc_Leather_Enemy, Orc_Faction_Cloth_Red, Orc_Faction_Paint_Red, Orc_Bone"},
    Spec{Kind::Marauder_Tribe_Follower,"Marauder_Tribe_Follower","IT_Marauder_Tribe_Follower_Tint",0x93E0u,false,"Orc_Trim_Gold, Orc_Cloth_Friendly, Orc_Leather_Friendly, Orc_Metal_Friendly, Orc_Faction_Cloth_Blue, Orc_Faction_Paint_Blue, Orc_Bone"},
    Spec{Kind::MerchantSkin,"MerchantSkin","IT_MerchantSkin_Tint",0x1u,false,"Orc_Skin_Merchant"},
    Spec{Kind::Mystic_Tribe,"Mystic_Tribe","IT_Mystic_Tribe_Tint",0x93E0u,false,"Orc_Metal_Silver, Orc_Cloth_Enemy, Orc_Leather_Enemy, Orc_Trim_Metal_Enemy, Orc_Faction_Cloth_Red, Orc_Faction_Paint_Red, Orc_Bone"},
    Spec{Kind::Mystic_Tribe_Follower,"Mystic_Tribe_Follower","IT_Mystic_Tribe_Follower_Tint",0x93E0u,false,"Orc_Metal_Silver, Orc_Cloth_Friendly, Orc_Leather_Friendly, Orc_Trim_Metal_Friendly, Orc_Faction_Cloth_Blue, Orc_Faction_Paint_Blue, Orc_Bone"},
    Spec{Kind::PurpleGold,"PurpleGold","IT_PurpleGold_Tint",0x92D0u,true,"Orc_Cloth_Purple, Orc_Faction_Paint_Purple, Orc_FactionCloth_Purple, Orc_Warpaint_Purple, Orc_Trim_Gold, Orc_Leather_Purple"},
    Spec{Kind::PurpleGold_GoldLeather,"PurpleGold_GoldLeather","IT_PurpleGold_GoldLeather_Tint",0x92D0u,true,"Easterling_Cloth_PurpleRed, Easterling_FactionCloth_PurpleRed, Orc_Faction_Paint_Purple, Orc_FactionCloth_Purple, Orc_Warpaint_Purple, Orc_Trim_Gold, Easterling_Leather_Gold"},
    Spec{Kind::Purple_Warpaint,"Purple_Warpaint","IT_Purple_Warpaint_Tint",0x8010u,true,"Orc_Warpaint_Purple, Orc_Faction_Paint_Purple"},
    Spec{Kind::Red_GoldMetal_BluePaint,"Red_GoldMetal_BluePaint","IT_Red_GoldMetal_BluePaint_Tint",0x90B0u,true,"Orc_Cloth_Red, Orc_Faction_Cloth_Red, Orc_Faction_Paint_Blue, Orc_Warpaint_Blue, Orc_Metal_Gold"},
    Spec{Kind::Sand_Cloth_Bronze_Metal,"Sand_Cloth_Bronze_Metal","IT_Sand_Cloth_Bronze_Metal_Tint",0x10E0u,false,"Easterling_FactionCloth_Sand, Easterling_Leather_Tan, Easterling_Cloth_White, Dwarven_Metal_Bronze"},
    Spec{Kind::Shopkeeper,"Shopkeeper","IT_Shopkeeper_Tint",0x13E0u,false,"Orc_Trim_Gold, Orc_Cloth_Purple, Orc_Leather_Brown, Orc_Bone, Orc_FactionCloth_Purple, Orc_Metal_Silver"},
    Spec{Kind::ShopkeeperAlt,"ShopkeeperAlt","IT_ShopkeeperAlt_Tint",0x13E8u,false,"Orc_Trim_Gold, Orc_Cloth_Purple, Orc_Leather_Brown, Orc_Bone, Orc_FactionCloth_Purple, Orc_Metal_Silver, Easterling_Tattoo_Black"},
    Spec{Kind::Silver_GreenCloth,"Silver_GreenCloth","IT_Silver_GreenCloth_Tint",0x10E0u,false,"Orc_Metal_Silver, Ranger_FactionCloth_Elt_Red, Easterling_Cloth_Green, Ranger_Leather_Red"},
    Spec{Kind::Silver_LightBlueCloth,"Silver_LightBlueCloth","IT_Silver_LightBlueCloth_Tint",0x10E0u,false,"Orc_Metal_Silver, Orc_Cloth_Friendly, Orc_Faction_Cloth_Blue, Orc_Leather_Friendly"},
    Spec{Kind::Slaughter_Tribe,"Slaughter_Tribe","IT_Slaughter_Tribe_Tint",0x93E0u,false,"Orc_Cloth_Enemy, Orc_Leather_YellowBrown, Orc_Metal_Enemy, Orc_Trim_Metal_Enemy, Orc_Faction_Cloth_Red, Orc_Faction_Paint_Red, Orc_Bone"},
    Spec{Kind::Slaughter_Tribe_Follower,"Slaughter_Tribe_Follower","IT_Slaughter_Tribe_Follower_Tint",0x93E0u,false,"Orc_Cloth_Friendly, Orc_Leather_YellowBrown, Orc_Metal_Friendly, Orc_Trim_Metal_Friendly, Orc_Faction_Cloth_Blue, Orc_Faction_Paint_Blue, Orc_Bone"},
    Spec{Kind::Terror_Tribe,"Terror_Tribe","IT_Terror_Tribe_Tint",0x93E0u,false,"Orc_Cloth_Enemy, Orc_Leather_Enemy, Orc_Metal_Enemy, Orc_Trim_Metal_Enemy, Orc_Faction_Cloth_Red, Orc_Faction_Paint_Red, Orc_Bone"},
    Spec{Kind::Terror_Tribe_Follower,"Terror_Tribe_Follower","IT_Terror_Tribe_Follower_Tint",0x93E0u,false,"Orc_Cloth_Friendly, Orc_Leather_Friendly, Orc_Metal_Friendly, Orc_Trim_Metal_Friendly, Orc_Faction_Cloth_Blue, Orc_Faction_Paint_Blue, Orc_Bone"},
    Spec{Kind::Warbanner_Enemy,"Warbanner_Enemy","IT_Warbanner_Enemy_Tint",0x4000u,false,"Warbanner_Enemy, Warbanner_Friendly_Clear"},
    Spec{Kind::Warbanner_Friendly,"Warbanner_Friendly","IT_Warbanner_Friendly_Tint",0x400u,false,"Warbanner_Friendly, Warbanner_Enemy_Clear"},
    Spec{Kind::Warmonger_Tribe,"Warmonger_Tribe","IT_Warmonger_Tribe_Tint",0x9BE0u,false,"Orc_FactionLeather_GreyFur_Range, Orc_Cloth_Enemy, Orc_Leather_Enemy, Orc_Metal_Enemy, Orc_Trim_Metal_Enemy, Orc_Faction_Cloth_Red, Orc_Faction_Paint_Red, Orc_Bone"},
    Spec{Kind::Warmonger_Tribe_Follower,"Warmonger_Tribe_Follower","IT_Warmonger_Tribe_Follower_Tint",0x9BE0u,false,"Orc_FactionLeather_GreyFur_Range, Orc_Cloth_Friendly, Orc_Leather_Friendly, Orc_Metal_Friendly, Orc_Trim_Metal_Friendly, Orc_Faction_Cloth_Blue, Orc_Faction_Paint_Blue, Orc_Bone"},
    Spec{Kind::Yellow_With_Black_Trim,"Yellow_With_Black_Trim","IT_Yellow_With_Black_Trim_Tint",0x12F0u,true,"Orc_Trim_Gold, Rohan_Cloth_Lt_Yellow, Orc_FactionCloth_Yellow, Orc_Leather_Black, Orc_Metal_Gold, Orc_Warpaint_Black"},
};
inline const Spec* Find(Kind kind){for(const auto& entry:catalog)if(entry.kind==kind)return &entry;return nullptr;}
inline bool EqualTint(std::string_view a,std::string_view b){
    if(a.size()!=b.size())return false;for(std::size_t i=0;i<a.size();++i){
        const auto lower=[](char c){return c>='A' && c<='Z'?char(c+('a'-'A')):c;};
        if(lower(a[i])!=lower(b[i]))return false;}return true;
}
inline bool Parse(std::string_view value,Kind& result){
    for(const auto& entry:catalog)if(EqualTint(value,entry.alias) || (entry.item && EqualTint(value,entry.item))){result=entry.kind;return true;}return false;
}
inline const char* Name(Kind tint){const auto* entry=Find(tint);return entry?entry->alias:"<unknown>";}
inline const char* ItemName(Kind tint){const auto* entry=Find(tint);return entry?entry->item:nullptr;}
inline constexpr unsigned SupportedChannels(){unsigned mask=0;for(const auto& entry:catalog)mask|=entry.channels;return mask;}
} // namespace sow::spawn_tint
