#include "CodexData.h"

namespace ResonanceHub::Codex
{
    namespace
    {
        bool ContainsCI(std::string_view a_hay, std::string_view a_needle) noexcept
        {
            if (a_needle.empty() || a_hay.size() < a_needle.size()) return false;
            auto it = std::search(a_hay.begin(), a_hay.end(), a_needle.begin(), a_needle.end(),
                [](char a, char b) {
                    return std::tolower(static_cast<unsigned char>(a)) == std::tolower(static_cast<unsigned char>(b));
                });
            return it != a_hay.end();
        }
    }

    const char* DescribeRelicTrait(std::string_view a_name) noexcept
    {
        if (ContainsCI(a_name, "Quicksilver"))    return "PURE (Unenchantable): +24% to +32% attack/draw speed & Stamina refund per strike. Must stay unenchanted!";
        if (ContainsCI(a_name, "Arcane Conduit")) return "Amplifies BOTH built-in/unique AND player-crafted weapon enchantments by +35% (+50% on Mythic) per-instance (including Harkon's Sword, Trollsbane, Ghostblade) and refunds charge on hit.";
        if (ContainsCI(a_name, "Fistbound") || ContainsCI(a_name, "Iron Draw"))
                                                  return "Scales weapon & bow damage purely off your live Unarmed Damage rating (synergizes with Giant's Grip & Khajiit/brawler builds).";
        if (ContainsCI(a_name, "Executioner"))    return "Deals heavy bonus damage to enemies below 40% Health and refunds Stamina on kills.";
        if (ContainsCI(a_name, "Sundering"))      return "Shreds enemy Armor Rating and pierces defense on every hit (stacks up to 4 times, melting heavily armored bosses).";
        if (ContainsCI(a_name, "Spell-Cleaver"))  return "Drains enemy Magicka with arcane burn damage on hit and deals bonus damage against spellcasters.";
        if (ContainsCI(a_name, "Bloodthirsty"))   return "Restores a percentage of all weapon damage dealt directly as Health (life-leech).";
        if (ContainsCI(a_name, "Gale-Forged") || ContainsCI(a_name, "Featherweight"))
                                                  return "Refunds Stamina on Power Attacks & Bow Draws and boosts agile combat momentum.";
        if (ContainsCI(a_name, "Stormcaller") || ContainsCI(a_name, "Stormforged"))
                                                  return "Every 4th strike or heavy attack unleashes a crackling Shock lightning surge.";
        if (ContainsCI(a_name, "Adamant Shell"))  return "PURE (Unenchantable): Huge flat Armor Rating (+55 to +85) and -14% incoming physical damage. Must stay unenchanted!";
        if (ContainsCI(a_name, "Runic Vessel"))   return "Amplifies BOTH built-in/unique AND player-crafted enchantments on this armor, shield, ring, amulet, or circlet by +30% (+45% on Mythic) per-instance with zero global edits.";
        if (ContainsCI(a_name, "Thornguard"))     return "Reflects incoming melee damage back onto attackers (reflection is DOUBLED while blocking!).";
        if (ContainsCI(a_name, "Spell-Eater"))    return "Grants bonus Magic Resistance and converts incoming hostile magic damage into Magicka.";
        if (ContainsCI(a_name, "Windrunner"))     return "Increases Movement Speed and accelerates Stamina regeneration during combat.";
        if (ContainsCI(a_name, "Giant"))          return "Grants flat bonus Unarmed Damage & stronger bash/stagger impact (direct synergy with Fistbound weapons!).";
        if (ContainsCI(a_name, "Unyielding"))     return "Boosts Max Health and triggers heavy damage mitigation whenever you drop below 35% HP.";
        return "Intrinsic Relic trait (independent from enchantments).";
    }

    const char* DescribeRelicAwakening(std::string_view a_name) noexcept
    {
        if (ContainsCI(a_name, "Soul Nova"))      return "Every 3rd kill triggers an arcane AoE shockwave nova and restores 12% Max Health.";
        if (ContainsCI(a_name, "Tempest Arc"))    return "Power attacks and full bow draws arc bonus Shock lightning directly into the target.";
        if (ContainsCI(a_name, "Aegis Pulse"))    return "Dropping below 30% HP automatically triggers a 30% heal pulse + 5s protective Ward (45s CD).";
        if (ContainsCI(a_name, "Crimson Frenzy")) return "Every kill unleashes a 6-second surge of Attack Speed and Movement Speed.";
        if (ContainsCI(a_name, "Titan Breaker"))  return "Power attacks & heavy strikes deal massive bonus damage against Dragons, Giants, and Bosses.";
        return "Kill-unlocked Relic Awakening power.";
    }

    const char* DescribeWeaponSeal(std::string_view a_name) noexcept
    {
        if (ContainsCI(a_name, "Bloodletter"))  return "Applies a stacking Bleed DoT on strike and grants passive lifesteal.";
        if (ContainsCI(a_name, "Gale Edge"))    return "Boosts weapon swing speed and refunds Stamina on rapid combo strikes.";
        if (ContainsCI(a_name, "Spellbreaker")) return "Drains enemy Magicka, pierces magical wards, and deals extra damage to casters.";
        if (ContainsCI(a_name, "Earthshaker"))  return "Inflicts heavy stagger and armor-piercing shockwaves on power attacks & counters.";
        if (ContainsCI(a_name, "Soulreaper"))   return "Kills restore vitals and overcharge your next strike with bonus damage.";
        if (ContainsCI(a_name, "Executioner"))  return "Scales critical chance and finishing damage heavily against wounded foes.";
        return "Organic Weapon Resonance Combat Seal.";
    }

    const char* DescribeWeaponBane(std::string_view a_name) noexcept
    {
        if (ContainsCI(a_name, "Undead"))  return "Bane of the Undead: permanent bonus damage & stagger against Draugr, Skeletons, Vampires & Dragon Priests.";
        if (ContainsCI(a_name, "Dragon"))  return "Dragonslayer Bane: permanent bonus damage & armor pierce against Dragons.";
        if (ContainsCI(a_name, "Daedra"))  return "Banisher Bane: permanent bonus damage against Daedra, Dremora & Atronachs.";
        if (ContainsCI(a_name, "Dwarven")) return "Automaton Bane: permanent armor-shredding bonus damage against Dwemer Centurions & Spheres.";
        if (ContainsCI(a_name, "Beast"))   return "Hunter's Bane: permanent bonus damage against Wolves, Bears, Sabre Cats, Trolls & Chaurus.";
        if (ContainsCI(a_name, "Mortal"))  return "Duellist's Bane: permanent bonus damage against Bandits, Forsworn, Soldiers & humanoids.";
        return "Enemy-affinity Bane forged through repeated kills.";
    }

    const char* AegisSealNameById(int a_id) noexcept
    {
        switch (a_id) {
        case 1: return "Bulwark";
        case 2: return "Phoenix Weave";
        case 3: return "Mirrorplate";
        case 4: return "Spell-Siphon";
        case 5: return "Gale-Step";
        case 6: return "Vengeance";
        default: return "";
        }
    }

    const char* DescribeAegisSeal(std::string_view a_name) noexcept
    {
        if (ContainsCI(a_name, "Bulwark"))       return "+22 Bonus Armor Rating (scales at Eternal VI) and +12 Stamina refunded on every block.";
        if (ContainsCI(a_name, "Phoenix"))       return "Boosts combat Health regeneration and triggers an automatic 18% emergency heal pulse below 40% HP (30s CD).";
        if (ContainsCI(a_name, "Mirrorplate"))   return "Reflects up to 18% of incoming melee damage directly back onto attackers.";
        if (ContainsCI(a_name, "Spell-Siphon"))  return "Grants Magic Resistance and converts incoming hostile spell damage into Magicka.";
        if (ContainsCI(a_name, "Gale-Step"))     return "Absorbing or glancing a hit bursts Movement Speed (+11%) and refunds Stamina for 4 seconds.";
        if (ContainsCI(a_name, "Vengeance"))     return "Absorbing blows charges Retribution — empowering your next counter-strike by up to +25% damage.";
        return "Organic Aegis Seal awakened through battle scars.";
    }

    const char* DescribeAegisMemory(std::string_view a_name) noexcept
    {
        if (ContainsCI(a_name, "Ironhide") || ContainsCI(a_name, "Physical"))
            return "Physical Scar Memory: permanently fortifies Armor Rating from melee & arrow impacts.";
        if (ContainsCI(a_name, "Cinderproof") || ContainsCI(a_name, "Fire"))
            return "Fire Scar Memory: permanently builds Fire Resistance from surviving flames & Dragon breath.";
        if (ContainsCI(a_name, "Glacierborn") || ContainsCI(a_name, "Frost"))
            return "Frost Scar Memory: permanently builds Frost Resistance from surviving ice spells & cold.";
        if (ContainsCI(a_name, "Storm-Grounded") || ContainsCI(a_name, "Shock"))
            return "Shock Scar Memory: permanently builds Shock Resistance from surviving lightning.";
        if (ContainsCI(a_name, "Venom-Inured") || ContainsCI(a_name, "Poison"))
            return "Poison Scar Memory: permanently builds Poison & Disease Resistance from Falmer, Spiders & toxins.";
        if (ContainsCI(a_name, "Spell-Forged") || ContainsCI(a_name, "Arcane"))
            return "Arcane Scar Memory: permanently builds raw Magic Resistance from hostile spells & Shouts.";
        return "Permanent damage adaptation memory.";
    }

    const char* DescribeAegisClass(std::string_view a_name) noexcept
    {
        if (ContainsCI(a_name, "Heavy"))  return "Juggernaut Bastion: highest Armor scaling per Rank; 3+ Heavy pieces grant -10% physical damage & combat HP regen.";
        if (ContainsCI(a_name, "Light"))  return "Winddancer Skirmisher: scaling Move Speed, Stamina regen & Glancing Blows (-40% dmg + Stamina while moving).";
        if (ContainsCI(a_name, "Arcane") || ContainsCI(a_name, "Cloth"))
                                          return "Arcane Mantle: generates passive Armor Rating on unarmored robes, boosts Magicka regen & siphons hostile spells.";
        if (ContainsCI(a_name, "Shield")) return "Living Bulwark: blocking builds Bulwark Charges (0-5); Rank III+ deflects spells; bash at 3+ charges unleashes Shockwave!";
        return "Armor-class evolution tree.";
    }

    const char* VanguardSealNameById(int a_id) noexcept
    {
        switch (a_id) {
        case 1: return "Shieldwall";
        case 2: return "Twin Fang";
        case 3: return "Lifebinder";
        case 4: return "Spellweaver";
        case 5: return "Windrunner";
        case 6: return "Dragonheart";
        default: return "";
        }
    }

    const char* DescribeVanguardRole(std::string_view a_name) noexcept
    {
        if (ContainsCI(a_name, "Warden"))   return "Shield Tank: scaling Health & Armor, incoming damage mitigation, Shield-Wall barrier pulse for the Dragonborn (-12% dmg), and bash staggers.";
        if (ContainsCI(a_name, "Striker"))  return "Melee Executioner: boosted Stamina & movement speed, plus +10% to +22% execution burst against wounded foes below 40% Health.";
        if (ContainsCI(a_name, "Ranger"))   return "Deadeye Marksman: arrows & bolts apply Hunter's Mark (+18% follow-up Dragonborn damage) and boost squad mobility.";
        if (ContainsCI(a_name, "Arcanist")) return "Aether Battlemage: automatically channels Battlefield Mending when you drop below 55% HP and marks enemies with Resonant Conduit (healing explosions!).";
        return "Dynamic loadout-detected companion combat role.";
    }

    const char* DescribeVanguardSeal(std::string_view a_name) noexcept
    {
        if (ContainsCI(a_name, "Shieldwall"))  return "Grants the Dragonborn +45 Armor Rating & -8% incoming physical damage while your companion fights nearby.";
        if (ContainsCI(a_name, "Twin Fang"))   return "Tag-Team Cross-Strikes inflict a 4-second Crimson Bleed DoT on the target for heavy sustained damage.";
        if (ContainsCI(a_name, "Lifebinder"))  return "Kills by the Dragonborn heal nearby Lifebinder companions for 8% Max HP, and companion kills heal you for 8% Max HP.";
        if (ContainsCI(a_name, "Spellweaver")) return "Companion strikes restore 8% of your Max Magicka and grant +10% Magic Resistance against hostile spells.";
        if (ContainsCI(a_name, "Windrunner"))  return "Shared +8% Movement Speed & +25% Stamina Regeneration for both Dragonborn and companion in battle.";
        if (ContainsCI(a_name, "Dragonheart")) return "+18% Damage & -15% Incoming Damage for both Dragonborn and companion against Dragons, Giants & Bosses.";
        return "Shared party Oath Seal unlocked at Bond Ranks II and IV.";
    }

    const char* ForgeSealNameById(int a_id) noexcept
    {
        switch (a_id) {
        case 1: return "Dragonforge";
        case 2: return "Soul Preserver";
        case 3: return "Venom Fang";
        case 4: return "Aether Alembic";
        case 5: return "Thrifty Kiln";
        case 6: return "Artificer's Might";
        default: return "";
        }
    }

    const char* DescribeForgeSeal(std::string_view a_name) noexcept
    {
        if (ContainsCI(a_name, "Dragonforge"))      return "+12% Masterwork Forge & Temper chance plus +0.15 extra Masterwork temper quality step (safe with CCOR & Honed Metal).";
        if (ContainsCI(a_name, "Soul Preserver"))   return "+12% Soul Gem Preservation chance at the Arcane Enchanter & +50% stronger Combat Soul Siphon charge restoration on kills.";
        if (ContainsCI(a_name, "Venom Fang"))       return "+1 extra Venom Persistence poison charge on applied poisons (stackable up to 12) & +10% weapon damage while a poison is coated.";
        if (ContainsCI(a_name, "Aether Alembic"))   return "+12% Critical Double-Brew potion chance & +15% stronger Alchemical Clarity Health/Magicka/Stamina regeneration.";
        if (ContainsCI(a_name, "Thrifty Kiln"))     return "+10% rare smithing ingot & alchemy ingredient conservation chance (anti-exploit guarded against smelting/ammo/cooking).";
        if (ContainsCI(a_name, "Artificer"))        return "+8% weapon damage when wielding tempered or enchanted gear & +35 passive Armor Rating in combat.";
        return "Organic Artisan Seal awakened at Craft Mastery Ranks II and IV.";
    }

    const std::vector<CodexEntry>& GetRelicCodex()
    {
        static const std::vector<CodexEntry> kList = {
            { "Tempered / Rare / Relic / Mythic", "Rarity Tiers", "4 escalating Diablo-style tiers dropped in dungeon chests, boss chests, Dragons & strong foes. Relic & Mythic roll 2nd traits and Kill-Awakened Powers." },
            { "Quicksilver (Pure)",    "Weapon Trait",  DescribeRelicTrait("Quicksilver") },
            { "Arcane Conduit",        "Weapon Trait",  DescribeRelicTrait("Arcane Conduit") },
            { "Fistbound / Iron-Draw", "Weapon Trait",  DescribeRelicTrait("Fistbound") },
            { "Executioner",           "Weapon Trait",  DescribeRelicTrait("Executioner") },
            { "Sundering",             "Weapon Trait",  DescribeRelicTrait("Sundering") },
            { "Spell-Cleaver",         "Weapon Trait",  DescribeRelicTrait("Spell-Cleaver") },
            { "Bloodthirsty",          "Weapon Trait",  DescribeRelicTrait("Bloodthirsty") },
            { "Gale-Forged",           "Weapon Trait",  DescribeRelicTrait("Gale-Forged") },
            { "Stormcaller",           "Weapon Trait",  DescribeRelicTrait("Stormcaller") },
            { "Adamant Shell (Pure)",  "Armor Trait",   DescribeRelicTrait("Adamant Shell") },
            { "Runic Vessel",          "Armor Trait",   DescribeRelicTrait("Runic Vessel") },
            { "Thornguard",            "Armor Trait",   DescribeRelicTrait("Thornguard") },
            { "Spell-Eater",           "Armor Trait",   DescribeRelicTrait("Spell-Eater") },
            { "Windrunner",            "Armor Trait",   DescribeRelicTrait("Windrunner") },
            { "Giant's Grip",          "Armor Trait",   DescribeRelicTrait("Giant's Grip") },
            { "Unyielding",            "Armor Trait",   DescribeRelicTrait("Unyielding") },
            { "Soul Nova",             "Awakening Power", DescribeRelicAwakening("Soul Nova") },
            { "Tempest Arc",           "Awakening Power", DescribeRelicAwakening("Tempest Arc") },
            { "Aegis Pulse",           "Awakening Power", DescribeRelicAwakening("Aegis Pulse") },
            { "Crimson Frenzy",        "Awakening Power", DescribeRelicAwakening("Crimson Frenzy") },
            { "Titan Breaker",         "Awakening Power", DescribeRelicAwakening("Titan Breaker") }
        };
        return kList;
    }

    const std::vector<CodexEntry>& GetAegisCodex()
    {
        static const std::vector<CodexEntry> kList = {
            { "Ironhide (Physical)",      "Damage Memory", DescribeAegisMemory("Ironhide") },
            { "Cinderproof (Fire)",       "Damage Memory", DescribeAegisMemory("Cinderproof") },
            { "Glacierborn (Frost)",      "Damage Memory", DescribeAegisMemory("Glacierborn") },
            { "Storm-Grounded (Shock)",   "Damage Memory", DescribeAegisMemory("Storm-Grounded") },
            { "Venom-Inured (Poison)",    "Damage Memory", DescribeAegisMemory("Venom-Inured") },
            { "Spell-Forged (Arcane)",    "Damage Memory", DescribeAegisMemory("Spell-Forged") },
            { "Live Mid-Battle Stacks",   "Adaptation",    "Repeated hits of the same damage type build up to 5 stacks (+3% resist per stack for 12s)." },
            { "Heavy — Juggernaut Bastion","Class Tree",   DescribeAegisClass("Heavy") },
            { "Light — Winddancer",       "Class Tree",    DescribeAegisClass("Light") },
            { "Robes — Arcane Mantle",    "Class Tree",    DescribeAegisClass("Arcane") },
            { "Shield — Living Bulwark",  "Class Tree",    DescribeAegisClass("Shield") },
            { "Seal of Bulwark",          "Aegis Seal",    DescribeAegisSeal("Bulwark") },
            { "Seal of Phoenix Weave",    "Aegis Seal",    DescribeAegisSeal("Phoenix") },
            { "Seal of Mirrorplate",      "Aegis Seal",    DescribeAegisSeal("Mirrorplate") },
            { "Seal of Spell-Siphon",     "Aegis Seal",    DescribeAegisSeal("Spell-Siphon") },
            { "Seal of Gale-Step",        "Aegis Seal",    DescribeAegisSeal("Gale-Step") },
            { "Seal of Vengeance",        "Aegis Seal",    DescribeAegisSeal("Vengeance") },
            { "Rank VI — Eternal Aegis",  "Ascension",     "Ascend a Rank V cuirass/shield (1,800 XP) via Alt+End or F6 Hub to unlock Last Stand Bastion: shatters fatal damage at 15% HP with a Ward nova (90s CD)." }
        };
        return kList;
    }

    const std::vector<CodexEntry>& GetVanguardCodex()
    {
        static const std::vector<CodexEntry> kList = {
            { "Party Bond Ranks I–V",        "Progression",   "Every vanilla or modded follower (NFF, Inigo, Lucien, Kaidan, SDA, Remiel, Xelzaz...) gains Bond XP fighting beside you — scaling Health, Stamina, Magicka & shared Critical Chance." },
            { "Tag-Team Cross-Strikes",      "Combo",         "Strike a foe within 4s of your companion (or vice versa) to trigger +18–36% burst damage, Stamina/Magicka refund, stagger & Party Synergy charge!" },
            { "Savior Instinct & Rescue",    "Clutch Defense","Companions stagger enemies who strike you and hit +20% harder when you drop below 35% HP. Slaying a foe while a companion is in bleedout immediately revives them!" },
            { "Vanguard Rally (Ultimate)",   "Party Ultimate","At 75%+ Synergy (Shift+PageUp or F6 Hub), unleash a 10s battle cry healing/reviving your party and granting +20% damage & +12% speed." },
            { "Vanguard Warden (Shield)",    "Organic Role",  DescribeVanguardRole("Warden") },
            { "Bloodbound Striker (Melee)",  "Organic Role",  DescribeVanguardRole("Striker") },
            { "Deadeye Ranger (Bow/XBow)",   "Organic Role",  DescribeVanguardRole("Ranger") },
            { "Aether Arcanist (Magic/Staff)","Organic Role", DescribeVanguardRole("Arcanist") },
            { "Oath of the Shieldwall",      "Oath Seal",     DescribeVanguardSeal("Shieldwall") },
            { "Oath of the Twin Fang",       "Oath Seal",     DescribeVanguardSeal("Twin Fang") },
            { "Oath of the Lifebinder",      "Oath Seal",     DescribeVanguardSeal("Lifebinder") },
            { "Oath of the Spellweaver",     "Oath Seal",     DescribeVanguardSeal("Spellweaver") },
            { "Oath of the Windrunner",      "Oath Seal",     DescribeVanguardSeal("Windrunner") },
            { "Oath of the Dragonheart",     "Oath Seal",     DescribeVanguardSeal("Dragonheart") },
            { "Rank VI — Eternal Oath",      "Ascension",     "At Rank V & 2,600 XP, swear the Eternal Oath in F6 Hub: unlocks Undying Devotion — intercepts a lethal blow on the Dragonborn at 20% HP and blasts back surrounding foes (90s CD)!" }
        };
        return kList;
    }

    const std::vector<CodexEntry>& GetForgeCodex()
    {
        static const std::vector<CodexEntry> kList = {
            { "3 Living Craft Disciplines",  "Progression",   "Earn Mastery XP (Ranks I–V + Rank VI Grand Artificer) organically across Forgemaster (Smithing), Runesmith (Enchanting) & Alchemical Savant (Alchemy)." },
            { "Masterwork Forging & Temper", "Smithing",      "Forging or tempering weapons & armor can critically proc Masterwork — boosting temper tier (+ExtraHealth) without overwriting custom or Relic names!" },
            { "Soul Gem Preservation",       "Enchanting",    "Enchanting gear can preserve the consumed filled Soul Gem back into your inventory, while Runesmith Mastery amplifies new dynamic enchantments (Resto-Loop capped)." },
            { "Combat Soul Siphon",          "Enchanting",    "Slaying enemies with an enchanted weapon siphons residual soul energy straight back into your weapon's charge — scaling with Runesmith Rank." },
            { "Critical Double-Brew",        "Alchemy",       "Brewing potions or poisons can critically double-yield an extra vial (safely ignores Cooking Pot foods & Survival Mode rations!)." },
            { "Venom Persistence & Clarity", "Alchemy",       "Applied weapon poisons gain +1 to +3 extra charges (compatible with Concentrated Poison & CACO); drinking potions triggers 12s Alchemical Clarity regen!" },
            { "Seal of the Dragonforge",     "Artisan Seal",  DescribeForgeSeal("Dragonforge") },
            { "Seal of the Soul Preserver",  "Artisan Seal",  DescribeForgeSeal("Soul Preserver") },
            { "Seal of the Venom Fang",      "Artisan Seal",  DescribeForgeSeal("Venom Fang") },
            { "Seal of the Aether Alembic",  "Artisan Seal",  DescribeForgeSeal("Aether Alembic") },
            { "Seal of the Thrifty Kiln",    "Artisan Seal",  DescribeForgeSeal("Thrifty Kiln") },
            { "Seal of Artificer's Might",   "Artisan Seal",  DescribeForgeSeal("Artificer's Might") },
            { "Rank VI — Grand Artificer's Trance", "Ascension", "At Rank V & 2,500 XP in any craft, ascend via Shift+PageDown or F6 Hub to unlock a 60s crafting trance: massive Masterwork, Double-Brew & Soul Preservation surge!" }
        };
        return kList;
    }

    const std::vector<CodexEntry>& GetWeaponCodex()
    {
        static const std::vector<CodexEntry> kList = {
            { "Ranks I–V & Mythic VI",    "Mastery",     "Weapons gain XP from strikes, kills, crits, bosses & grindstone tempering. Rank VI Spiritblade unlocks ultimate ascension." },
            { "Bloodletter",              "Combat Seal", DescribeWeaponSeal("Bloodletter") },
            { "Gale Edge",                "Combat Seal", DescribeWeaponSeal("Gale Edge") },
            { "Spellbreaker",             "Combat Seal", DescribeWeaponSeal("Spellbreaker") },
            { "Earthshaker",              "Combat Seal", DescribeWeaponSeal("Earthshaker") },
            { "Soulreaper",               "Combat Seal", DescribeWeaponSeal("Soulreaper") },
            { "Executioner",              "Combat Seal", DescribeWeaponSeal("Executioner") },
            { "Undead / Dragon / Daedra / Dwarven / Beast / Mortal Banes", "Enemy Banes", "Slaying enemies of a category permanently forges scaling Bane damage & counter-effects against that foe type." },
            { "Purifier vs Bloodreaver",  "Weapon Karma","Slaying Undead, Daedra & wicked cults sanctifies Purifier Karma; ruthless slaughter awakens Bloodreaver Karma." }
        };
        return kList;
    }

    const std::vector<CodexEntry>& GetArcaneCodex()
    {
        static const std::vector<CodexEntry> kList = {
            { "Thermal Shatter",   "Reaction (Fire + Frost)",  "Detonates a brittle shock explosion dealing heavy burst damage & staggering chilled foes." },
            { "Superconduct",      "Reaction (Frost + Shock)", "Shatters enemy Armor Rating & unleashes an electric arc wave." },
            { "Overload",          "Reaction (Fire + Shock)",  "Explosive thermal-arc detonation blasting enemies and draining Magicka." },
            { "Toxic Ignition",    "Reaction (Poison + Fire)", "Ignites poisoned targets into a searing corrosive burn." },
            { "Solar Annihilation","Reaction (Sun + Fire/Shock)", "Radiant burst dealing devastating bonus damage vs Undead & Vampires." },
            { "Pyromancer Brand",  "Arcane Seal", "Fire spells ignite a 3-second Scorch Burn damage-over-time." },
            { "Cryomancer Lock",   "Arcane Seal", "Frost spells slow enemy movement and sap Stamina." },
            { "Stormcaller Arc",   "Arcane Seal", "Shock spells burn extra Magicka and have a 20% chain-spark chance." },
            { "Aether Siphon",     "Arcane Seal", "Spell kills restore 15% Magicka and 6% Health." },
            { "Spellweaver Haste", "Arcane Seal", "Alternating schools/elements grants +10% Move Speed & +35% Magicka Regen." },
            { "Archmage Ward",     "Arcane Seal", "+12% Magic Resistance while casting & 15% hostile spell Aether-Absorb." },
            { "Active Overchannel","Ultimate",    "Surges spell power & elemental reaction potency for a burst window." }
        };
        return kList;
    }

    const std::vector<CodexEntry>& GetThuumCodex()
    {
        static const std::vector<CodexEntry> kList = {
            { "Dragon Soul Infusions (I–III)", "Progression", "Channel spare Dragon Souls directly into a Shout for permanent power & cooldown mastery." },
            { "Rank VI Sovereign Voice",       "Ascension",   "At Rank V + Tier III Infusion, spend 2 Dragon Souls to ascend a Shout to Sovereign status." },
            { "Voice of Fury",                 "Aspect",      "Hostile Shouts deal bonus sonic shockwave damage & stagger." },
            { "Breath of the Wyrm",            "Aspect",      "Elemental Shouts leave a 4-second Wyrmfire / Permafrost burn DoT." },
            { "Aegis of Kyne",                 "Aspect",      "Shouting grants +120 Armor Rating & +20% Magic Resistance for 6 seconds." },
            { "Dovah's Tempo",                 "Aspect",      "Shouting grants +12% Movement Speed & +10% Weapon Speed for 6 seconds." },
            { "Word-Breaker",                  "Aspect",      "+50% stronger Combat Cooldown Refund & drains enemy Stamina/Magicka." },
            { "Greybeard's Stillness",         "Aspect",      "Utility/self Shouts last +30% longer and restore 12% Health, Magicka & Stamina." }
        };
        return kList;
    }

    const std::vector<CodexEntry>& GetCombatFlowCodex()
    {
        static const std::vector<CodexEntry> kList = {
            { "Flow Meter (0–100) & Visual Bar",  "Core Loop", "Build Flow through strikes, style variety, dodges & parries. Escalates through Tier I (25+), Tier II (55+), Tier III (85+). Displays live on-screen via Resonance Hub's Visual Flow Bar!" },
            { "Perfect Parry",                    "Defense",   "Blocking just before impact triggers a Perfect Parry — spiking Flow, refunding Stamina & staggering the attacker." },
            { "Smart & Controller Overdrive",     "Ultimate",  "Trigger Overdrive at 85+ Flow via Shift+F9, a dedicated keyboard key, or a native Controller button (L3/R3/LB/RB/D-Pad). Smart Auto-Overdrive only triggers while living foes remain!" },
            { "6 Weapon-Class Passives",          "Style",     "Swords (3rd-hit burst), Daggers (chain damage), Axes (Bleed + Power Detonation), Maces (Armor Sunder), Bows (Deadeye streak) & Spellswords (Arcane Surge)." }
        };
        return kList;
    }

    const std::vector<CodexEntry>& GetTrialsCodex()
    {
        static const std::vector<CodexEntry> kList = {
            { "Blood Oath",         "Dungeon Affix", "All combatants deal +35% damage, but healing is reduced by 50% (1.40x reward)." },
            { "Brittle Steel",      "Dungeon Affix", "Power attacks deal +35% damage and shatter blocks with heavy stagger (1.35x reward)." },
            { "Arcane Tempest",     "Dungeon Affix", "Elemental magic hits +30% harder; slain casters unleash a shockwave nova (1.45x reward)." },
            { "Relentless Horde",   "Dungeon Affix", "Enemies move +12% faster & hit +20% harder, but every kill heals 18% HP/Stamina (1.35x reward)." },
            { "Ironclad Bastion",   "Dungeon Affix", "Enemies gain +120 Armor & +25% HP; player power attacks deal +25% bonus damage (1.40x reward)." },
            { "Vampiric Eclipse",   "Dungeon Affix", "Enemies lifesteal 20% of damage; player heals 15% HP on every kill (1.45x reward)." },
            { "Frenzied Bloodlust", "Dungeon Affix", "Below 45% HP, both player & foes gain +45% damage and +15% attack speed (1.50x reward)." },
            { "Cursed Fortune",     "Dungeon Affix", "Doubles Champion spawns (+25% enemy damage) and DOUBLES dungeon bounty rewards (2.00x)." },
            { "Warbanner / Spellbreaker / Berserker / Juggernaut / Shadow Reaver", "Core Champions", "Classic elite dungeon commanders with morale auras, elemental adaptation, bloodrage, melee thorns, and stamina drain — automatically displayed on TrueHUD Boss Bars!" },
            { "Plaguebringer / Pyromancer / Frostwarden / Executioner / Soulbinder", "v1.5 Bosses", "5 new specialized Champions: toxic aura & blight DoT, searing fire burn + ember nova, glacial stamina drain & frost resist, +30% execute damage below 50% HP, and Magicka siphon + lifesteal!" },
            { "Chance-Based Trials & Economy", "Tunable Rules", "Adjust dungeonTrialChance (0–100%) for surprise encounters and lootRewardMultiplier (0–3x) to fine-tune gold & spoils." },
            { "Persistent Nemesis", "Rivalry",       "Enemies who defeat you ascend into named Nemeses with TrueHUD Boss Bars & Technique Mimicry — slaying them guarantees a Mythic Relic with Relic Resonance!" }
        };
        return kList;
    }
}
