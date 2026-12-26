// SPDX-License-Identifier: GPL-3.0-or-later
// ResonanceHub — Copyright (C) 2026 SkyrimSECombatSuite Contributors
// Licensed under GNU GPL v3.0 or later (no warranty). See LICENSE.txt.

#include "SuiteController.h"
#include "CodexData.h"
#include "Config.h"
#include "OverlayRenderer.h"
#include "SMFBridge.h"

namespace ResonanceHub
{
    namespace
    {
        void DeepMergeJson(nlohmann::json& a_dst, const nlohmann::json& a_src)
        {
            if (!a_src.is_object()) return;
            if (!a_dst.is_object()) a_dst = nlohmann::json::object();
            for (auto it = a_src.begin(); it != a_src.end(); ++it) {
                if (it->is_object() && a_dst.contains(it.key()) && a_dst[it.key()].is_object()) {
                    DeepMergeJson(a_dst[it.key()], *it);
                } else {
                    a_dst[it.key()] = *it;
                }
            }
        }

        std::string FormatCurrentTimestamp()
        {
            SYSTEMTIME st{};
            GetLocalTime(&st);
            return std::format("{:04d}-{:02d}-{:02d} {:02d}:{:02d}",
                st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute);
        }

        constexpr const char* kAutoBackupName = "_AutoBackup_LastSaved";

        void ParseLedgerFormKey(const std::string& a_key, RE::FormID& a_outFormID, std::uint16_t& a_outUid)
        {
            a_outFormID = 0;
            a_outUid = 0;
            const auto p1 = a_key.find('|');
            if (p1 == std::string::npos) return;
            const auto p2 = a_key.find('|', p1 + 1);
            try {
                if (p2 == std::string::npos) {
                    a_outFormID = static_cast<RE::FormID>(std::stoul(a_key.substr(0, p1), nullptr, 0));
                    a_outUid    = static_cast<std::uint16_t>(std::stoul(a_key.substr(p1 + 1)));
                    return;
                }
                const std::string plugin = a_key.substr(0, p1);
                const RE::FormID localID = static_cast<RE::FormID>(std::stoul(a_key.substr(p1 + 1, p2 - p1 - 1), nullptr, 0));
                a_outUid = static_cast<std::uint16_t>(std::stoul(a_key.substr(p2 + 1)));
                if (auto* dh = RE::TESDataHandler::GetSingleton()) {
                    if (auto* form = dh->LookupForm(localID, plugin)) {
                        a_outFormID = form->GetFormID();
                    }
                }
            } catch (...) {}
        }
    }
    SuiteController& SuiteController::GetSingleton() noexcept
    {
        static SuiteController instance;
        return instance;
    }

    SuiteController::SuiteController()
    {
        _mods[0] = SuiteModState{ SuiteModId::kWeaponResonance,  "WeaponResonance",  "Weapon Resonance",   "Living Blades · Banes · Karma · Mythic Spirit", "F7" };
        _mods[1] = SuiteModState{ SuiteModId::kTrialsOfSkyrim,   "TrialsOfSkyrim",   "Trials of Skyrim",   "Dungeon Affixes · Champions · Delve · Nemesis", "F8" };
        _mods[2] = SuiteModState{ SuiteModId::kCombatFlow,       "CombatFlow",       "Combat Flow",        "Kinetic Meter · Perfect Parry · Overdrive",     "F9" };
        _mods[3] = SuiteModState{ SuiteModId::kArcaneResonance,  "ArcaneResonance",  "Arcane Resonance",   "Spell Mastery · 5 Elemental Reactions · Surge", "F10" };
        _mods[4] = SuiteModState{ SuiteModId::kEchoesOfTheThuum, "EchoesOfTheThuum", "Echoes of the Thu'um", "Shout Mastery · Dragon Soul Infusions · Tempo", "F11" };
        _mods[5] = SuiteModState{ SuiteModId::kRelicResonance,    "RelicResonance",    "Relic Resonance",    "Mythic Loot · Pure & Conduit Relics · Awakening", "Home" };
        _mods[6] = SuiteModState{ SuiteModId::kAegisResonance,    "AegisResonance",    "Aegis Resonance",    "Living Armor · Damage Adaptation · Shield Bastion", "End" };
        _mods[7] = SuiteModState{ SuiteModId::kVanguardResonance, "VanguardResonance", "Vanguard Resonance", "Living Followers · Party Roles · Cross-Strikes · Rally", "PageUp" };
        _mods[8] = SuiteModState{ SuiteModId::kForgeResonance,    "ForgeResonance",    "Forge Resonance",    "Living Craftsmanship · Masterwork · Runesmith · Alchemy", "PageDown" };
        _mods[9] = SuiteModState{ SuiteModId::kShadowMask,        "ShadowMask",        "ShadowMask",         "Masked Crimes - 8 Faction Disguises - Guild Secrecy", "Hub Only" };
        _mods[10] = SuiteModState{ SuiteModId::kArtisanServices,  "ArtisanServicesNG", "Artisan Services NG","Zero-ESP Honed Metal - Tempering, Enchanting & Courier Orders", "Hub Only" };

        // v2.0.0 Built-in Tamriel World & Economy Suite (auto-detected via DLL + dynamic bridge!)
        auto addWorldMod = [&](std::string a_plugin, std::string a_name, std::string a_sub, std::string a_key, ImVec4 a_accent, std::string a_openLbl) {
            ExternalModState em{};
            em.pluginName    = std::move(a_plugin);
            em.displayName   = std::move(a_name);
            em.subtitle      = std::move(a_sub);
            em.category      = "world";
            em.defaultHotkey = std::move(a_key);
            em.accent        = a_accent;
            em.hasOverlayUI  = true;
            em.builtIn       = true;
            em.primaryAction = "open";
            em.primaryLabel  = std::move(a_openLbl);
            _externalMods.push_back(std::move(em));
        };

        addWorldMod("TamrielBestiary", "Tamriel Bestiary",
            "Monster Codex · Weaknesses · Hunter's Edge · Live Target HUD", "F1",
            ImVec4(0.95f, 0.72f, 0.28f, 1.0f), "Open Bestiary");
        addWorldMod("TamrielRenown", "Tamriel Renown",
            "Hold-by-Hold Fame & Infamy · 6 Archetypes · Heraldry Codex", "F2",
            ImVec4(0.92f, 0.42f, 0.34f, 1.0f), "Open Heraldry");
        addWorldMod("TamrielEstates", "Tamriel Estates",
            "18 Purchasable Properties · Rental Income · Upgrades · Guild Charters", "F3",
            ImVec4(0.36f, 0.85f, 0.54f, 1.0f), "Open Ledger");
        addWorldMod("SkyrimExchange", "Skyrim Exchange",
            "Live Hold Commodity Markets · Trade Routes · Merchant Arbitrage", "F4",
            ImVec4(0.35f, 0.78f, 0.98f, 1.0f), "Open Exchange");
    }

    std::filesystem::path SuiteController::GetModConfigPath(const char* a_pluginName)
    {
        return std::filesystem::path("Data") / "SKSE" / "Plugins" / (std::string(a_pluginName) + ".json");
    }

    std::filesystem::path SuiteController::GetProfilesDir()
    {
        return std::filesystem::path("Data") / "SKSE" / "Plugins" / "ResonanceHub" / "Profiles";
    }

    std::string SuiteController::SanitizePresetName(std::string_view a_raw)
    {
        std::string out;
        out.reserve(a_raw.size());
        for (char c : a_raw) {
            const auto uc = static_cast<unsigned char>(c);
            if (std::isalnum(uc) || c == '_' || c == '-' || c == ' ') {
                out.push_back(c);
            }
        }
        while (!out.empty() && out.front() == ' ') out.erase(out.begin());
        while (!out.empty() && out.back() == ' ') out.pop_back();
        if (out.size() > 48) out.resize(48);
        return out;
    }

    bool SuiteController::ReadJsonFile(const std::filesystem::path& a_path, nlohmann::json& a_out)
    {
        if (!std::filesystem::exists(a_path)) return false;
        try {
            std::ifstream f(a_path);
            if (!f.is_open()) return false;
            f >> a_out;
            return a_out.is_object() || a_out.is_array();
        } catch (...) {
            return false;
        }
    }

    bool SuiteController::WriteJsonAtomic(const std::filesystem::path& a_path, const nlohmann::json& a_in)
    {
        try {
            std::filesystem::create_directories(a_path.parent_path());
            const auto tmp = a_path.string() + ".tmp";
            {
                std::ofstream out(tmp, std::ios::trunc);
                out << a_in.dump(2) << '\n';
            }
            std::error_code ec;
            std::filesystem::rename(tmp, a_path, ec);
            if (ec) {
                std::filesystem::copy_file(tmp, a_path, std::filesystem::copy_options::overwrite_existing, ec);
                std::filesystem::remove(tmp, ec);
            }
            return true;
        } catch (...) {
            return false;
        }
    }

    void SuiteController::RefreshAll()
    {
        std::scoped_lock lock(_dataMutex);
        for (auto& m : _mods) {
            std::wstring wname(m.pluginName, m.pluginName + std::strlen(m.pluginName));
            wname += L".dll";
            m.dllLoaded = (GetModuleHandleW(wname.c_str()) != nullptr);

            const auto cfgPath = GetModConfigPath(m.pluginName);
            nlohmann::json parsed;
            m.configExists = ReadJsonFile(cfgPath, parsed) && parsed.is_object();
            if (m.configExists) {
                m.configJson = std::move(parsed);
            } else if (!m.configJson.is_object()) {
                m.configJson = nlohmann::json::object();
            }
            m.dirty = false;
        }
        for (auto& em : _externalMods) {
            std::wstring wname(em.pluginName.begin(), em.pluginName.end());
            wname += L".dll";
            em.dllLoaded = (GetModuleHandleW(wname.c_str()) != nullptr);

            const auto cfgPath = GetModConfigPath(em.pluginName.c_str());
            nlohmann::json parsed;
            em.configExists = ReadJsonFile(cfgPath, parsed) && parsed.is_object();
            if (em.configExists) {
                em.configJson = std::move(parsed);
            } else if (!em.configJson.is_object()) {
                em.configJson = nlohmann::json::object();
            }
            em.dirty = false;
        }
        RefreshLedgers();
        RefreshPresets();
        RefreshEquippedGearOnGameThread();
        if (_mods[static_cast<std::size_t>(SuiteModId::kArtisanServices)].dllLoaded) {
            DispatchAction(SuiteModId::kArtisanServices, "refresh");
        }
    }

    void SuiteController::RefreshLedgers()
    {
        std::scoped_lock lock(_dataMutex);
        _weapons.clear();
        _nemeses.clear();
        _spells.clear();
        _shouts.clear();
        _relics.clear();
        _armors.clear();
        _vanguard.clear();
        _forgeRows.clear();
        _forgeSummary = LedgerForgeSummary{};
        _shadowMaskStatus = ShadowMaskStatusSnapshot{};

        // 1. Weapon Resonance Ledger
        {
            nlohmann::json j;
            if (ReadJsonFile(std::filesystem::path("Data/SKSE/Plugins/WeaponResonance/weapon_ledger.json"), j) &&
                j.is_object() && j.contains("weapons") && j["weapons"].is_object()) {
                for (auto& [k, v] : j["weapons"].items()) {
                    if (!v.is_object()) continue;
                    LedgerWeaponRow r{};
                    ParseLedgerFormKey(k, r.baseFormID, r.uniqueID);
                    r.name   = v.value("weaponName", v.value("name", k));
                    r.rank   = v.value("rank", 1);
                    r.xp     = v.value("xp", 0.0f);
                    r.kills  = v.value("totalKills", v.value("kills", 0));
                    r.karma  = v.value("karma", 0.0f);
                    r.mythic = v.value("mythicAscended", r.rank >= 6);
                    if (v.contains("seals") && v["seals"].is_array()) {
                        for (const auto& s : v["seals"]) {
                            if (s.is_string()) {
                                const auto str = s.get<std::string>();
                                if (!str.empty() && str != "Empty" && str != "None") {
                                    r.seals.push_back(str);
                                }
                            }
                        }
                    }
                    if (v.contains("affinityKills") && v["affinityKills"].is_object()) {
                        int bestK = 0;
                        std::string bestName;
                        for (auto& [ak, av] : v["affinityKills"].items()) {
                            if (av.is_number_integer()) {
                                const int c = av.get<int>();
                                if (c > bestK) {
                                    bestK = c;
                                    bestName = ak;
                                }
                            }
                        }
                        if (bestK > 0 && !bestName.empty()) {
                            bestName[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(bestName[0])));
                            r.dominantBane = bestName;
                            r.dominantBaneKills = bestK;
                        }
                    }
                    _weapons.push_back(std::move(r));
                }
                std::sort(_weapons.begin(), _weapons.end(), [](const auto& a, const auto& b) { return a.xp > b.xp; });
            }
        }

        // 2. Trials of Skyrim Nemesis Ledger
        {
            nlohmann::json j;
            if (ReadJsonFile(std::filesystem::path("Data/SKSE/Plugins/TrialsOfSkyrim/nemesis_ledger.json"), j)) {
                auto parseArr = [&](const nlohmann::json& arr, const std::string& prof) {
                    if (!arr.is_array()) return;
                    for (const auto& v : arr) {
                        if (!v.is_object() || v.value("defeated", false)) continue;
                        LedgerNemesisRow r{};
                        r.name      = v.value("name", "Warlord");
                        r.archetype = v.value("archetypeId", "berserker");
                        r.location  = v.value("locationName", "Skyrim");
                        r.rank      = v.value("rank", 1);
                        r.defeats   = v.value("playerDefeats", 0);
                        r.profile   = prof;
                        _nemeses.push_back(std::move(r));
                    }
                };
                if (j.is_array()) {
                    parseArr(j, "Legacy");
                } else if (j.is_object() && j.contains("profiles") && j["profiles"].is_object()) {
                    for (auto& [pk, pv] : j["profiles"].items()) {
                        if (pv.is_object() && pv.contains("nemeses")) {
                            parseArr(pv["nemeses"], pv.value("characterName", pk));
                        }
                    }
                }
            }
        }

        // 3. Arcane Resonance Grimoire Ledger
        {
            nlohmann::json j;
            if (ReadJsonFile(std::filesystem::path("Data/SKSE/Plugins/ArcaneResonance/grimoire_ledger.json"), j) &&
                j.is_object() && j.contains("spells") && j["spells"].is_object()) {
                for (auto& [k, v] : j["spells"].items()) {
                    if (!v.is_object()) continue;
                    LedgerSpellRow r{};
                    r.name      = v.value("name", k);
                    r.rank      = v.value("rank", 1);
                    r.xp        = v.value("xp", 0.0f);
                    r.casts     = v.value("casts", 0);
                    r.kills     = v.value("kills", 0);
                    r.reactions = v.value("reactionsTriggered", 0);
                    r.ascended  = v.value("ascended", false);
                    _spells.push_back(std::move(r));
                }
                std::sort(_spells.begin(), _spells.end(), [](const auto& a, const auto& b) { return a.xp > b.xp; });
            }
        }

        // 4. Echoes of the Thu'um Ledger
        {
            nlohmann::json j;
            if (ReadJsonFile(std::filesystem::path("Data/SKSE/Plugins/EchoesOfTheThuum/thuum_ledger.json"), j) &&
                j.is_object() && j.contains("shouts") && j["shouts"].is_object()) {
                for (auto& [k, v] : j["shouts"].items()) {
                    if (!v.is_object()) continue;
                    LedgerShoutRow r{};
                    r.name         = v.value("name", k);
                    r.rank         = v.value("rank", 1);
                    r.infusionTier = v.value("infusionTier", 0);
                    r.xp           = v.value("xp", 0.0f);
                    r.casts        = v.value("shoutsCast", 0);
                    r.sovereign    = v.value("sovereign", false);
                    _shouts.push_back(std::move(r));
                }
                std::sort(_shouts.begin(), _shouts.end(), [](const auto& a, const auto& b) { return a.xp > b.xp; });
            }
        }

        // 5. Relic Resonance Vault Ledger
        {
            nlohmann::json j;
            if (ReadJsonFile(std::filesystem::path("Data/SKSE/Plugins/RelicResonance/relic_ledger.json"), j) &&
                j.is_object() && j.contains("relics") && j["relics"].is_array()) {
                for (const auto& v : j["relics"]) {
                    if (!v.is_object()) continue;
                    LedgerRelicRow r{};
                    r.baseFormID     = v.value("baseFormID", static_cast<RE::FormID>(0));
                    r.uniqueID       = static_cast<std::uint16_t>(v.value("uniqueID", 0));
                    r.name           = v.value("name", "Relic");
                    r.rarity         = v.value("rarity", "Tempered");
                    r.rarityLevel    = v.value("rarityLevel", 1);
                    r.kind           = v.value("kind", "Weapon");
                    r.primaryTrait   = v.value("primaryTrait", "");
                    r.secondaryTrait = v.value("secondaryTrait", "");
                    r.traits         = r.primaryTrait;
                    if (!r.secondaryTrait.empty()) {
                        r.traits += " + " + r.secondaryTrait;
                    }
                    r.awakening      = v.value("awakening", "");
                    r.awakened       = v.value("awakened", false);
                    r.pureSuppressed = v.value("pureSuppressed", false);
                    r.kills          = v.value("kills", 0);
                    r.threshold      = v.value("awakenThreshold", 0);
                    r.origin         = v.value("origin", "Skyrim");
                    _relics.push_back(std::move(r));
                }
                std::sort(_relics.begin(), _relics.end(), [](const auto& a, const auto& b) {
                    if (a.rarityLevel != b.rarityLevel) return a.rarityLevel > b.rarityLevel;
                    return a.kills > b.kills;
                });
            }
        }

        // 6. Aegis Resonance Living Armory Ledger
        {
            nlohmann::json j;
            if (ReadJsonFile(std::filesystem::path("Data/SKSE/Plugins/AegisResonance/aegis_ledger.json"), j) &&
                j.is_object() && j.contains("armors") && j["armors"].is_object()) {
                for (auto& [k, v] : j["armors"].items()) {
                    if (!v.is_object()) continue;
                    LedgerAegisRow r{};
                    ParseLedgerFormKey(k, r.baseFormID, r.uniqueID);
                    r.name           = v.value("name", k);
                    r.armorClass     = v.value("classLabel", "Armor");
                    r.rank           = v.value("rank", 0);
                    r.xp             = v.value("xp", 0.0f);
                    r.dominantMemory = v.value("dominantMemory", "Ironhide");
                    r.hits           = v.value("hitsAbsorbed", 0);
                    r.blocks         = v.value("blocksLanded", 0);
                    r.eternal        = v.value("eternalAscended", r.rank >= 6);
                    if (v.contains("seals") && v["seals"].is_array()) {
                        for (const auto& sl : v["seals"]) {
                            if (sl.is_number_integer()) {
                                const char* sn = Codex::AegisSealNameById(sl.get<int>());
                                if (sn && sn[0]) r.seals.emplace_back(sn);
                            } else if (sl.is_string()) {
                                const auto s = sl.get<std::string>();
                                if (!s.empty() && s != "None") r.seals.push_back(s);
                            }
                        }
                    }
                    _armors.push_back(std::move(r));
                }
                std::sort(_armors.begin(), _armors.end(), [](const auto& a, const auto& b) { return a.xp > b.xp; });
            }
        }

        // 7. Vanguard Resonance Companion Bonds Ledger
        {
            nlohmann::json j;
            if (ReadJsonFile(std::filesystem::path("Data/SKSE/Plugins/VanguardResonance/vanguard_ledger.json"), j) &&
                j.is_object() && j.contains("companions") && j["companions"].is_object()) {
                for (auto& [k, v] : j["companions"].items()) {
                    if (!v.is_object()) continue;
                    LedgerVanguardRow r{};
                    r.name             = v.value("name", k);
                    r.role             = v.value("roleLabel", "Vanguard");
                    r.rank             = v.value("rank", 0);
                    r.xp               = v.value("xp", 0.0f);
                    r.kills            = v.value("kills", 0);
                    r.crossStrikes     = v.value("crossStrikes", 0);
                    r.saviorIntercepts = v.value("saviorIntercepts", 0);
                    r.eternalOath      = v.value("eternalOath", r.rank >= 6);
                    if (v.contains("sealNames") && v["sealNames"].is_array()) {
                        for (const auto& sl : v["sealNames"]) {
                            if (sl.is_string()) {
                                const auto s = sl.get<std::string>();
                                if (!s.empty() && s != "None") r.seals.push_back(s);
                            }
                        }
                    } else if (v.contains("seals") && v["seals"].is_array()) {
                        for (const auto& sl : v["seals"]) {
                            if (sl.is_number_integer()) {
                                const char* sn = Codex::VanguardSealNameById(sl.get<int>());
                                if (sn && sn[0]) r.seals.emplace_back(sn);
                            }
                        }
                    }
                    _vanguard.push_back(std::move(r));
                }
                std::sort(_vanguard.begin(), _vanguard.end(), [](const auto& a, const auto& b) { return a.xp > b.xp; });
            }
        }

        // 8. Forge Resonance Artisan Ledger
        {
            nlohmann::json j;
            if (ReadJsonFile(std::filesystem::path("Data/SKSE/Plugins/ForgeResonance/forge_ledger.json"), j) && j.is_object()) {
                if (j.contains("disciplines") && j["disciplines"].is_object()) {
                    const std::array<std::pair<const char*, const char*>, 3> order = {{
                        { "smithing",   "Forgemaster (Smithing)" },
                        { "enchanting", "Runesmith (Enchanting)" },
                        { "alchemy",    "Alchemical Savant (Alchemy)" }
                    }};
                    for (const auto& [key, fallbackLabel] : order) {
                        if (!j["disciplines"].contains(key) || !j["disciplines"][key].is_object()) continue;
                        const auto& d = j["disciplines"][key];
                        LedgerForgeRow r{};
                        r.discipline     = d.value("label", fallbackLabel);
                        r.rank           = d.value("rank", 0);
                        r.xp             = d.value("xp", 0.0f);
                        r.crafts         = d.value("crafts", 0);
                        r.masterworks    = d.value("masterworks", 0);
                        r.grandArtificer = d.value("grandArtificer", r.rank >= 6);
                        _forgeRows.push_back(std::move(r));
                    }
                }
                if (j.contains("sealNames") && j["sealNames"].is_array()) {
                    for (const auto& sl : j["sealNames"]) {
                        if (sl.is_string()) {
                            const auto s = sl.get<std::string>();
                            if (!s.empty() && s != "None") _forgeSummary.seals.push_back(s);
                        }
                    }
                } else if (j.contains("seals") && j["seals"].is_array()) {
                    for (const auto& sl : j["seals"]) {
                        if (sl.is_number_integer()) {
                            const char* sn = Codex::ForgeSealNameById(sl.get<int>());
                            if (sn && sn[0]) _forgeSummary.seals.emplace_back(sn);
                        }
                    }
                }
                if (j.contains("stats") && j["stats"].is_object()) {
                    const auto& st = j["stats"];
                    _forgeSummary.totalMasterworks       = st.value("totalMasterworks", 0);
                    _forgeSummary.totalSoulGemsSaved     = st.value("totalSoulGemsSaved", 0);
                    _forgeSummary.totalDoubleBrews       = st.value("totalDoubleBrews", 0);
                    _forgeSummary.totalMaterialsRefunded = st.value("totalMaterialsRefunded", 0);
                    _forgeSummary.totalVenomChargesAdded = st.value("totalVenomChargesAdded", 0);
                    _forgeSummary.totalSoulSiphons       = st.value("totalSoulSiphons", 0);
                }
            }
        }

        // 9. ShadowMask Live Identity, Worn Accessories, Blacklist/Whitelist & 10-Hold Bounty Ledger
        RefreshShadowMaskStatusFromDisk();

        // 10. Artisan Services NG Live State & Custom Forging Catalog
        RefreshArtisanStateFromDisk();
        RefreshArtisanForgeCatalogFromDisk();
        _ledgerGen.fetch_add(1, std::memory_order_release);
    }

    void SuiteController::RefreshShadowMaskStatusFromDisk()
    {
        std::scoped_lock lock(_dataMutex);
        _shadowMaskStatus = ShadowMaskStatusSnapshot{};
        const auto path = std::filesystem::path("Data/SKSE/Plugins/ShadowMask/status.json");
        std::error_code ec;
        if (std::filesystem::exists(path, ec)) {
            _shadowMaskMtime = std::filesystem::last_write_time(path, ec);
            _hasShadowMaskMtime = !ec;
        }
        nlohmann::json j;
        if (!ReadJsonFile(path, j) || !j.is_object()) {
            return;
        }
        _shadowMaskStatus.valid             = true;
        _shadowMaskStatus.isMasked          = j.value("isMasked", false);
        _shadowMaskStatus.maskItemName      = j.value("maskItemName", "");
        _shadowMaskStatus.disguiseFaction   = j.value("disguiseFaction", "None");
        _shadowMaskStatus.disguisePieces    = j.value("disguisePieces", 0);
        _shadowMaskStatus.secretGuild       = j.value("secretGuild", "None");
        _shadowMaskStatus.coverBlown        = j.value("coverBlown", false);
        _shadowMaskStatus.suspicionPct      = j.value("suspicionPct", 0.0f);
        _shadowMaskStatus.currentHold       = j.value("currentHold", "Wilderness");
        _shadowMaskStatus.totalRealBounty   = j.value("totalRealBounty", 0);
        _shadowMaskStatus.totalMaskedBounty = j.value("totalMaskedBounty", 0);
        if (j.contains("holds") && j["holds"].is_array()) {
            for (const auto& hv : j["holds"]) {
                if (!hv.is_object()) continue;
                ShadowMaskHoldRow hr{};
                hr.hold         = hv.value("hold", "Hold");
                hr.realBounty   = hv.value("realBounty", 0);
                hr.maskedBounty = hv.value("maskedBounty", 0);
                _shadowMaskStatus.holds.push_back(std::move(hr));
            }
        }
        if (j.contains("wornHeadItems") && j["wornHeadItems"].is_array()) {
            for (const auto& wv : j["wornHeadItems"]) {
                if (!wv.is_object()) continue;
                ShadowMaskWornItemRow wr{};
                wr.name          = wv.value("name", "Item");
                wr.formIdHex     = wv.value("formIdHex", "");
                wr.slotLabel     = wv.value("slotLabel", "Head");
                wr.countedAsMask = wv.value("countedAsMask", false);
                wr.blacklisted   = wv.value("blacklisted", false);
                wr.whitelisted   = wv.value("whitelisted", false);
                _shadowMaskStatus.wornHeadItems.push_back(std::move(wr));
            }
        }
        if (j.contains("maskBlacklist") && j["maskBlacklist"].is_array()) {
            for (const auto& bv : j["maskBlacklist"]) {
                if (bv.is_string()) _shadowMaskStatus.maskBlacklist.push_back(bv.get<std::string>());
            }
        }
        if (j.contains("maskWhitelist") && j["maskWhitelist"].is_array()) {
            for (const auto& wv : j["maskWhitelist"]) {
                if (wv.is_string()) _shadowMaskStatus.maskWhitelist.push_back(wv.get<std::string>());
            }
        }
    }

    void SuiteController::PollShadowMaskStatusIfUpdated()
    {
        const auto now = std::chrono::steady_clock::now();
        if (std::chrono::duration_cast<std::chrono::milliseconds>(now - _lastShadowMaskPoll).count() < 250) {
            return;
        }
        _lastShadowMaskPoll = now;
        const auto path = std::filesystem::path("Data/SKSE/Plugins/ShadowMask/status.json");
        std::error_code ec;
        if (!std::filesystem::exists(path, ec)) return;
        const auto mtime = std::filesystem::last_write_time(path, ec);
        if (ec) return;
        if (!_hasShadowMaskMtime || mtime != _shadowMaskMtime) {
            RefreshShadowMaskStatusFromDisk();
        }
    }

    void SuiteController::RefreshArtisanForgeCatalogFromDisk()
    {
        std::scoped_lock lock(_dataMutex);
        const auto path = std::filesystem::path("Data/SKSE/Plugins/ArtisanServicesNG/forge_catalog.json");
        std::error_code ec;
        if (!std::filesystem::exists(path, ec)) {
            _artisanForgeCatalog.clear();
            _hasArtisanForgeMtime = false;
            return;
        }
        const auto mtime = std::filesystem::last_write_time(path, ec);
        if (!ec && _hasArtisanForgeMtime && mtime == _artisanForgeMtime && !_artisanForgeCatalog.empty()) {
            return;  // Unchanged since last parse!
        }

        nlohmann::json j;
        if (!ReadJsonFile(path, j) || !j.is_object()) return;

        _artisanForgeCatalog.clear();
        if (!ec) {
            _artisanForgeMtime = mtime;
            _hasArtisanForgeMtime = true;
        }
        if (j.contains("recipes") && j["recipes"].is_array()) {
            _artisanForgeCatalog.reserve(j["recipes"].size());
            for (const auto& rv : j["recipes"]) {
                if (!rv.is_object()) continue;
                ArtisanForgeRecipeRow r{};
                r.recipeFormIdHex   = rv.value("recipeFormIdHex", "");
                r.itemName          = rv.value("itemName", "Equipment");
                r.pluginName        = rv.value("pluginName", "Skyrim.esm");
                r.category          = rv.value("category", 0);
                r.isSkyforgeOnly    = rv.value("isSkyforgeOnly", false);
                r.isVanilla         = rv.value("isVanilla", true);
                r.outputCount       = rv.value("outputCount", 1);
                r.requiredSmithing  = rv.value("requiredSmithing", 15);
                r.baseGoldValue     = rv.value("baseGoldValue", 50);
                r.materialGoldValue = rv.value("materialGoldValue", 20);
                r.materialSummary   = rv.value("materialSummary", "");
                _artisanForgeCatalog.push_back(std::move(r));
            }
        }
    }

    void SuiteController::RefreshArtisanStateFromDisk()
    {
        std::scoped_lock lock(_dataMutex);
        _artisanState = ArtisanStateSnapshot{};
        const auto path = std::filesystem::path("Data/SKSE/Plugins/ArtisanServicesNG/state.json");
        std::error_code ec;
        if (std::filesystem::exists(path, ec)) {
            _artisanStateMtime = std::filesystem::last_write_time(path, ec);
            _hasArtisanMtime = !ec;
        }
        nlohmann::json j;
        if (!ReadJsonFile(path, j) || !j.is_object()) {
            return;
        }

        _artisanState.valid                 = true;
        _artisanState.playerGold            = j.value("playerGold", 0);
        _artisanState.playerSpeech          = j.value("playerSpeech", 15);
        _artisanState.currentGameHour       = j.value("currentGameHour", 0.0f);
        _artisanState.inDialogueWithArtisan = j.value("inDialogueWithArtisan", false);
        _artisanState.dialogueArtisanName   = j.value("dialogueArtisanName", "");
        _artisanState.forgeCatalogCount     = j.value("forgeCatalogCount", 0);
        if (j.contains("soulGems") && j["soulGems"].is_object()) {
            const auto& sg = j["soulGems"];
            _artisanState.soulGems[1] = sg.value("petty", 0);
            _artisanState.soulGems[2] = sg.value("lesser", 0);
            _artisanState.soulGems[3] = sg.value("common", 0);
            _artisanState.soulGems[4] = sg.value("greater", 0);
            _artisanState.soulGems[5] = sg.value("grand", 0);
        }
        if (j.contains("artisans") && j["artisans"].is_array()) {
            for (const auto& av : j["artisans"]) {
                if (!av.is_object()) continue;
                ArtisanNpcRow r{};
                r.index              = av.value("index", 0);
                r.name               = av.value("name", "Artisan");
                r.role               = av.value("role", 0);
                r.roleLabel          = av.value("roleLabel", "Artisan");
                r.smithingSkill      = av.value("smithingSkill", 0);
                r.enchantingSkill    = av.value("enchantingSkill", 0);
                r.distanceMeters     = av.value("distanceMeters", 0.0f);
                r.canTemperEnchanted = av.value("canTemperEnchanted", false);
                r.maxTemperHealth    = av.value("maxTemperHealth", 1.0f);
                r.maxTemperLabel     = av.value("maxTemperLabel", "Standard");
                _artisanState.artisans.push_back(std::move(r));
            }
        }
        if (j.contains("gear") && j["gear"].is_array()) {
            for (const auto& gv : j["gear"]) {
                if (!gv.is_object()) continue;
                ArtisanGearRow r{};
                r.scanIdx            = gv.value("scanIdx", 0);
                r.displayName        = gv.value("displayName", "Equipment");
                r.isWeapon           = gv.value("isWeapon", false);
                r.isEquipped         = gv.value("isEquipped", false);
                r.isEnchanted        = gv.value("isEnchanted", false);
                r.disallowEnchanting = gv.value("disallowEnchanting", false);
                r.currentHealth      = gv.value("currentHealth", 1.0f);
                r.currentTemperLabel = gv.value("currentTemperLabel", "Standard");
                r.targetTemperLabel  = gv.value("targetTemperLabel", "Standard");
                r.canTemper          = gv.value("canTemper", false);
                r.temperGoldCost     = gv.value("temperGoldCost", 0);
                r.materialSummary    = gv.value("materialSummary", "");
                r.enchantGoldFull    = gv.value("enchantGoldFull", 0);
                r.enchantGoldWithGem = gv.value("enchantGoldWithGem", 0);
                r.enchantGoldByTierFull.fill(r.enchantGoldFull);
                r.enchantGoldByTierGem.fill(r.enchantGoldWithGem);
                if (gv.contains("enchantGoldByTierFull") && gv["enchantGoldByTierFull"].is_array()) {
                    for (std::size_t ti = 0; ti < 5 && ti < gv["enchantGoldByTierFull"].size(); ++ti) {
                        if (gv["enchantGoldByTierFull"][ti].is_number_integer()) {
                            r.enchantGoldByTierFull[ti] = gv["enchantGoldByTierFull"][ti].get<int>();
                        }
                    }
                }
                if (gv.contains("enchantGoldByTierGem") && gv["enchantGoldByTierGem"].is_array()) {
                    for (std::size_t ti = 0; ti < 5 && ti < gv["enchantGoldByTierGem"].size(); ++ti) {
                        if (gv["enchantGoldByTierGem"][ti].is_number_integer()) {
                            r.enchantGoldByTierGem[ti] = gv["enchantGoldByTierGem"][ti].get<int>();
                        }
                    }
                }
                if (gv.contains("compatEnchantFamilies") && gv["compatEnchantFamilies"].is_array()) {
                    for (const auto& cf : gv["compatEnchantFamilies"]) {
                        if (cf.is_number_integer()) r.compatEnchantFamilies.push_back(cf.get<int>());
                    }
                }
                _artisanState.gear.push_back(std::move(r));
            }
        }
        if (j.contains("enchantCatalog") && j["enchantCatalog"].is_array()) {
            for (const auto& ev : j["enchantCatalog"]) {
                if (!ev.is_object()) continue;
                ArtisanEnchFamilyRow fam{};
                fam.familyIndex        = ev.value("familyIndex", 0);
                fam.familyKey          = ev.value("familyKey", "");
                fam.name               = ev.value("name", "Enchantment");
                fam.pluginName         = ev.value("pluginName", "Skyrim.esm");
                fam.sourceItem         = ev.value("sourceItem", "");
                fam.isVanilla          = ev.value("isVanilla", true);
                fam.isWeapon           = ev.value("isWeapon", false);
                fam.isDisallowedUnique = ev.value("isDisallowedUnique", false);
                fam.isUniqueSpecial    = ev.value("isUniqueSpecial", false);
                fam.playerKnown        = ev.value("playerKnown", false);
                fam.maxTierNow         = ev.value("maxTierNow", 1);
                if (ev.contains("variants") && ev["variants"].is_array()) {
                    for (const auto& vv : ev["variants"]) {
                        if (!vv.is_object()) continue;
                        ArtisanEnchVariantRow vr{};
                        vr.formIdHex     = vv.value("formIdHex", "");
                        vr.displayName   = vv.value("displayName", "");
                        vr.effectSummary = vv.value("effectSummary", "");
                        vr.description   = vv.value("description", "");
                        vr.sourceItem    = vv.value("sourceItem", "");
                        vr.tier          = vv.value("tier", 1);
                        fam.variants.push_back(std::move(vr));
                    }
                }
                _artisanState.enchantCatalog.push_back(std::move(fam));
            }
        }
        if (j.contains("enchantPlugins") && j["enchantPlugins"].is_array()) {
            for (const auto& pv : j["enchantPlugins"]) {
                if (!pv.is_object()) continue;
                ArtisanEnchPluginRow pr{};
                pr.plugin      = pv.value("plugin", "");
                pr.isVanilla   = pv.value("isVanilla", true);
                pr.familyCount = pv.value("familyCount", 0);
                pr.disabled    = pv.value("disabled", false);
                if (!pr.plugin.empty()) {
                    _artisanState.enchantPlugins.push_back(std::move(pr));
                }
            }
        }
        if (j.contains("enchantmentBlacklist") && j["enchantmentBlacklist"].is_array()) {
            for (const auto& bv : j["enchantmentBlacklist"]) {
                if (bv.is_string()) {
                    const auto s = bv.get<std::string>();
                    if (!s.empty()) _artisanState.enchantmentBlacklist.push_back(s);
                }
            }
        }
        if (j.contains("enchantmentBlacklistEntries") && j["enchantmentBlacklistEntries"].is_array()) {
            for (const auto& bev : j["enchantmentBlacklistEntries"]) {
                if (!bev.is_object()) continue;
                ArtisanBlacklistRow br{};
                br.key   = bev.value("key", "");
                br.label = bev.value("label", br.key);
                if (!br.key.empty()) {
                    _artisanState.enchantmentBlacklistEntries.push_back(std::move(br));
                }
            }
        } else {
            for (const auto& s : _artisanState.enchantmentBlacklist) {
                _artisanState.enchantmentBlacklistEntries.push_back({ s, s });
            }
        }
        if (j.contains("orders") && j["orders"].is_array()) {
            for (const auto& ov : j["orders"]) {
                if (!ov.is_object()) continue;
                ArtisanOrderRow r{};
                r.orderId        = ov.value("orderId", 0u);
                r.serviceKind    = ov.value("serviceKind", "Temper");
                r.itemName       = ov.value("itemName", "Gear");
                r.artisanName    = ov.value("artisanName", "Artisan");
                r.resultSummary  = ov.value("resultSummary", "");
                r.goldPaid       = ov.value("goldPaid", 0);
                r.hoursRemaining = ov.value("hoursRemaining", 0.0f);
                r.isReady        = ov.value("isReady", false);
                _artisanState.orders.push_back(std::move(r));
            }
        }
    }

    void SuiteController::PollArtisanStateIfUpdated()
    {
        const auto now = std::chrono::steady_clock::now();
        if (std::chrono::duration_cast<std::chrono::milliseconds>(now - _lastArtisanPoll).count() < 250) {
            return;
        }
        _lastArtisanPoll = now;
        const auto path = std::filesystem::path("Data/SKSE/Plugins/ArtisanServicesNG/state.json");
        std::error_code ec;
        if (!std::filesystem::exists(path, ec)) return;
        const auto mtime = std::filesystem::last_write_time(path, ec);
        if (ec) return;
        if (!_hasArtisanMtime || mtime != _artisanStateMtime) {
            RefreshArtisanStateFromDisk();
        }
        RefreshArtisanForgeCatalogFromDisk();
    }

    void SuiteController::RefreshEquippedGearOnGameThread()
    {
        // Strictly runs on Skyrim's main game thread (called from RefreshAll / AddTask — never from D3D11 Present!)
        EquippedGearSnapshot snap{};
        auto* player = RE::PlayerCharacter::GetSingleton();
        if (!player || !player->Is3DLoaded()) {
            std::scoped_lock lock(_dataMutex);
            _equippedGear = std::move(snap);
            return;
        }

        std::scoped_lock lock(_dataMutex);
        snap.valid = true;

        const auto& weapCfg = _mods[static_cast<std::size_t>(SuiteModId::kWeaponResonance)].configJson;
        auto readArrFloat = [&](const char* a_sec, const char* a_key, int a_idx, float a_def) -> float {
            if (weapCfg.is_object() && weapCfg.contains(a_sec) && weapCfg[a_sec].is_object() &&
                weapCfg[a_sec].contains(a_key) && weapCfg[a_sec][a_key].is_array()) {
                const auto& arr = weapCfg[a_sec][a_key];
                if (a_idx >= 0 && static_cast<std::size_t>(a_idx) < arr.size() && arr[a_idx].is_number()) {
                    return arr[a_idx].get<float>();
                }
            }
            return a_def;
        };
        auto readSecFloat = [&](const char* a_sec, const char* a_key, float a_def) -> float {
            if (weapCfg.is_object() && weapCfg.contains(a_sec) && weapCfg[a_sec].is_object() &&
                weapCfg[a_sec].contains(a_key) && weapCfg[a_sec][a_key].is_number()) {
                return weapCfg[a_sec][a_key].get<float>();
            }
            return a_def;
        };

        const int   killsForMaxAff = std::max(1, static_cast<int>(readSecFloat("affinity", "killsForMaxAffinity", 40.0f)));
        const float maxAffBonus    = readSecFloat("affinity", "maxAffinityDamageBonus", 0.25f);
        const float mythicDmg      = readSecFloat("mythicAscension", "damageBonus", 0.30f);
        const float mythicCrit     = readSecFloat("mythicAscension", "critBonus", 15.0f);
        const float mythicSpd      = readSecFloat("mythicAscension", "speedBonus", 0.12f);

        static constexpr float kDefThresholds[5] = { 100.0f, 350.0f, 800.0f, 1600.0f, 3000.0f };
        static constexpr float kDefDmg[5]        = { 0.04f, 0.08f, 0.12f, 0.16f, 0.22f };
        static constexpr float kDefCrit[5]       = { 0.0f, 2.0f, 4.0f, 6.0f, 10.0f };
        static constexpr float kDefSpd[5]        = { 0.0f, 0.0f, 0.03f, 0.05f, 0.08f };

        auto extractWornUid = [](RE::InventoryEntryData* a_entry, bool a_left) -> std::uint16_t {
            if (!a_entry || !a_entry->extraLists) return 0;
            for (auto* xl : *a_entry->extraLists) {
                if (!xl) continue;
                const bool worn = a_left ? xl->HasType<RE::ExtraWornLeft>() : xl->HasType<RE::ExtraWorn>();
                if (!worn) continue;
                if (auto* xUid = xl->GetByType<RE::ExtraUniqueID>()) {
                    return xUid->uniqueID;
                }
            }
            return 0;
        };

        auto findWeaponRow = [&](RE::FormID a_baseID, std::uint16_t a_uid) -> const LedgerWeaponRow* {
            const LedgerWeaponRow* fallbackBase = nullptr;
            for (const auto& w : _weapons) {
                if (w.baseFormID != a_baseID) continue;
                if (w.uniqueID == a_uid) return &w;
                if (w.uniqueID == 0 || !fallbackBase) fallbackBase = &w;
            }
            return fallbackBase;
        };

        auto findRelicRow = [&](RE::FormID a_baseID, std::uint16_t a_uid) -> const LedgerRelicRow* {
            const LedgerRelicRow* fallbackBase = nullptr;
            for (const auto& r : _relics) {
                if (r.baseFormID != a_baseID) continue;
                if (r.uniqueID == a_uid) return &r;
                if (!fallbackBase) fallbackBase = &r;
            }
            return fallbackBase;
        };

        auto findAegisRow = [&](RE::FormID a_baseID, std::uint16_t a_uid) -> const LedgerAegisRow* {
            const LedgerAegisRow* fallbackBase = nullptr;
            for (const auto& a : _armors) {
                if (a.baseFormID != a_baseID) continue;
                if (a.uniqueID == a_uid) return &a;
                if (a.uniqueID == 0 || !fallbackBase) fallbackBase = &a;
            }
            return fallbackBase;
        };

        auto inspectHand = [&](bool a_left, EquippedWeaponInspect& a_out) {
            a_out.slotLabel = a_left ? "Left Hand" : "Right Hand";
            auto* entry = player->GetEquippedEntryData(a_left);
            if (!entry || !entry->object || !entry->object->Is(RE::FormType::Weapon)) {
                return;
            }
            a_out.equipped   = true;
            a_out.baseFormID = entry->object->GetFormID();
            a_out.uniqueID   = extractWornUid(entry, a_left);
            const char* dn   = entry->GetDisplayName();
            a_out.itemName   = (dn && dn[0]) ? dn : (entry->object->GetName() ? entry->object->GetName() : "Equipped Weapon");

            if (const auto* w = findWeaponRow(a_out.baseFormID, a_out.uniqueID)) {
                a_out.foundInLedger     = true;
                a_out.rank              = w->rank;
                a_out.xp                = w->xp;
                a_out.kills             = w->kills;
                a_out.karma             = w->karma;
                a_out.mythic            = w->mythic || w->rank >= 6;
                a_out.dominantBane      = w->dominantBane;
                a_out.dominantBaneKills = w->dominantBaneKills;
                a_out.seals             = w->seals;

                if (a_out.mythic) {
                    a_out.rankDamagePct = mythicDmg * 100.0f;
                    a_out.rankCritPct   = mythicCrit;
                    a_out.rankSpeedPct  = mythicSpd * 100.0f;
                    a_out.nextRankXp    = readArrFloat("ranks", "thresholds", 4, kDefThresholds[4]);
                } else if (a_out.rank >= 1 && a_out.rank <= 5) {
                    const int idx = a_out.rank - 1;
                    a_out.rankDamagePct = readArrFloat("ranks", "damageBonus", idx, kDefDmg[idx]) * 100.0f;
                    a_out.rankCritPct   = readArrFloat("ranks", "critChanceBonus", idx, kDefCrit[idx]);
                    a_out.rankSpeedPct  = readArrFloat("ranks", "speedBonus", idx, kDefSpd[idx]) * 100.0f;
                    a_out.nextRankXp    = (a_out.rank < 5)
                        ? readArrFloat("ranks", "thresholds", a_out.rank, kDefThresholds[a_out.rank])
                        : readArrFloat("ranks", "thresholds", 4, kDefThresholds[4]);
                } else {
                    a_out.nextRankXp = readArrFloat("ranks", "thresholds", 0, kDefThresholds[0]);
                }

                if (a_out.dominantBaneKills > 0) {
                    const float ratio = std::min(1.0f, static_cast<float>(a_out.dominantBaneKills) / static_cast<float>(killsForMaxAff));
                    a_out.dominantBanePct = ratio * maxAffBonus * 100.0f;
                }
            }

            if (const auto* r = findRelicRow(a_out.baseFormID, a_out.uniqueID)) {
                EquippedRelicInspect ri{};
                ri.slotLabel      = a_out.slotLabel;
                ri.name           = r->name;
                ri.rarity         = r->rarity;
                ri.rarityLevel    = r->rarityLevel;
                ri.kind           = r->kind;
                ri.primaryTrait   = r->primaryTrait;
                ri.secondaryTrait = r->secondaryTrait;
                ri.awakening      = r->awakening;
                ri.awakened       = r->awakened;
                ri.pureSuppressed = r->pureSuppressed;
                ri.kills          = r->kills;
                ri.threshold      = r->threshold;
                ri.origin         = r->origin;
                snap.relics.push_back(std::move(ri));
            }
        };

        inspectHand(false, snap.rightWeapon);
        inspectHand(true, snap.leftWeapon);

        // Scan worn armor, shields, and jewelry (read-only GetInventoryChanges(false))
        if (auto* inv = player->GetInventoryChanges(false); inv && inv->entryList) {
            for (auto* entry : *inv->entryList) {
                if (!entry || !entry->object || !entry->object->Is(RE::FormType::Armor) || !entry->extraLists) {
                    continue;
                }
                const RE::FormID baseID = entry->object->GetFormID();
                for (auto* xl : *entry->extraLists) {
                    if (!xl || !xl->GetWorn()) continue;
                    std::uint16_t uid = 0;
                    if (auto* xUid = xl->GetByType<RE::ExtraUniqueID>()) {
                        uid = xUid->uniqueID;
                    }
                    if (const auto* r = findRelicRow(baseID, uid)) {
                        EquippedRelicInspect ri{};
                        ri.slotLabel      = "Worn Gear";
                        ri.name           = r->name;
                        ri.rarity         = r->rarity;
                        ri.rarityLevel    = r->rarityLevel;
                        ri.kind           = r->kind;
                        ri.primaryTrait   = r->primaryTrait;
                        ri.secondaryTrait = r->secondaryTrait;
                        ri.awakening      = r->awakening;
                        ri.awakened       = r->awakened;
                        ri.pureSuppressed = r->pureSuppressed;
                        ri.kills          = r->kills;
                        ri.threshold      = r->threshold;
                        ri.origin         = r->origin;
                        snap.relics.push_back(std::move(ri));
                    }
                    if (const auto* a = findAegisRow(baseID, uid)) {
                        EquippedAegisInspect ai{};
                        ai.name           = a->name;
                        ai.armorClass     = a->armorClass;
                        ai.rank           = a->rank;
                        ai.xp             = a->xp;
                        ai.dominantMemory = a->dominantMemory;
                        ai.hits           = a->hits;
                        ai.blocks         = a->blocks;
                        ai.eternal        = a->eternal;
                        ai.seals          = a->seals;
                        snap.armors.push_back(std::move(ai));
                    }
                    break;
                }
            }
        }

        _equippedGear = std::move(snap);
    }

    void SuiteController::RequestRefreshEquippedGearAsync()
    {
        if (auto* tasks = SKSE::GetTaskInterface()) {
            tasks->AddTask([]() {
                auto& sc = SuiteController::GetSingleton();
                sc.RefreshLedgers();
                sc.RefreshEquippedGearOnGameThread();
            });
        }
    }

    void SuiteController::SetAllNotificationsEnabled(bool a_enabled)
    {
        std::vector<SuiteModId> toReload;
        int updated = 0;
        {
            std::scoped_lock lock(_dataMutex);
            for (auto& m : _mods) {
                if (!m.configExists && !m.dllLoaded) continue;
                if (!m.configJson.is_object()) m.configJson = nlohmann::json::object();
                m.configJson["enableNotifications"] = a_enabled;
                if (m.id == SuiteModId::kTrialsOfSkyrim && a_enabled) {
                    m.configJson["quietNotifications"] = false;
                }
                if (WriteJsonAtomic(GetModConfigPath(m.pluginName), m.configJson)) {
                    m.configExists = true;
                    m.dirty = false;
                    updated++;
                    if (m.dllLoaded) {
                        toReload.push_back(m.id);
                    }
                }
            }
        }
        for (auto id : toReload) {
            DispatchAction(id, "reload");
        }
        SaveSuitePreset(kAutoBackupName, true);
        SetLastStatus(a_enabled
            ? std::format("Restored HUD notifications across {} Suite mods & live-reloaded!", updated)
            : std::format("Muted HUD notifications across {} Suite mods & live-reloaded!", updated));
    }

    void SuiteController::SyncLanguageToSuite(const std::string& a_lang)
    {
        std::vector<SuiteModId> toReloadSuite;
        std::vector<std::size_t> toReloadExt;
        int updated = 0;
        {
            std::scoped_lock lock(_dataMutex);
            for (auto& m : _mods) {
                if (!m.configExists && !m.dllLoaded) continue;
                if (!m.configJson.is_object()) m.configJson = nlohmann::json::object();
                m.configJson["language"] = a_lang;
                if (WriteJsonAtomic(GetModConfigPath(m.pluginName), m.configJson)) {
                    m.configExists = true;
                    m.dirty = false;
                    updated++;
                    if (m.dllLoaded) toReloadSuite.push_back(m.id);
                }
            }
            for (std::size_t i = 0; i < _externalMods.size(); ++i) {
                auto& em = _externalMods[i];
                if (!em.configExists && !em.dllLoaded) continue;
                if (!em.configJson.is_object()) continue;
                if (em.configJson.contains("language") || em.pluginName == "WildlandTrials") {
                    em.configJson["language"] = a_lang;
                    if (WriteJsonAtomic(GetModConfigPath(em.pluginName.c_str()), em.configJson)) {
                        em.configExists = true;
                        em.dirty = false;
                        updated++;
                        if (em.dllLoaded) toReloadExt.push_back(i);
                    }
                }
            }
        }
        for (auto id : toReloadSuite) DispatchAction(id, "reload");
        for (auto idx : toReloadExt) DispatchExternalAction(idx, "reload");
        SaveSuitePreset(kAutoBackupName, true);
        SetLastStatus(std::format("Synced language '{}' across {} installed Suite mods & live-reloaded!", a_lang, updated));
    }

    void SuiteController::ApplyMuteHotkeys(bool a_muted)
    {
        std::vector<std::string> targets;
        {
            std::scoped_lock lock(_dataMutex);
            for (const auto& m : _mods) {
                if (m.dllLoaded) targets.emplace_back(m.pluginName);
            }
            for (const auto& em : _externalMods) {
                if (em.dllLoaded) targets.push_back(em.pluginName);
            }
        }
        if (auto* tasks = SKSE::GetTaskInterface()) {
            tasks->AddTask([targets = std::move(targets), a_muted]() {
                if (auto* mi = SKSE::GetMessagingInterface()) {
                    std::uint8_t flag = a_muted ? 1u : 0u;
                    for (const auto& target : targets) {
                        mi->Dispatch(kHubMsgSetHotkeysMuted, &flag, sizeof(flag), target.c_str());
                    }
                }
            });
        } else if (auto* mi = SKSE::GetMessagingInterface()) {
            std::uint8_t flag = a_muted ? 1u : 0u;
            for (const auto& target : targets) {
                mi->Dispatch(kHubMsgSetHotkeysMuted, &flag, sizeof(flag), target.c_str());
            }
        }
        SetLastStatus(a_muted
            ? "Single-Key Mode ON — Individual hotkeys muted across all Suite & Tamriel World mods!"
            : "Single-Key Mode OFF — Individual mod hotkeys restored.");
    }

    bool SuiteController::RegisterExternalModFromJson(std::string_view a_jsonUtf8)
    {
        try {
            const auto j = nlohmann::json::parse(a_jsonUtf8.begin(), a_jsonUtf8.end());
            if (!j.is_object() || !j.contains("pluginName") || !j["pluginName"].is_string()) {
                return false;
            }
            const std::string plugin = j["pluginName"].get<std::string>();
            if (plugin.empty() || plugin.size() > 64) {
                return false;
            }

            auto parseHexAccent = [](const std::string& a_hex, ImVec4 a_fallback) -> ImVec4 {
                if (a_hex.size() == 7 && a_hex[0] == '#') {
                    try {
                        const unsigned int v = std::stoul(a_hex.substr(1), nullptr, 16);
                        return ImVec4(
                            static_cast<float>((v >> 16) & 0xFFu) / 255.0f,
                            static_cast<float>((v >> 8) & 0xFFu) / 255.0f,
                            static_cast<float>(v & 0xFFu) / 255.0f,
                            1.0f);
                    } catch (...) {}
                }
                return a_fallback;
            };

            std::string displayNameCopy;
            {
                std::scoped_lock lock(_dataMutex);
                ExternalModState* target = nullptr;
                for (auto& em : _externalMods) {
                    if (em.pluginName == plugin) {
                        target = &em;
                        break;
                    }
                }
                if (!target) {
                    _externalMods.emplace_back();
                    target = &_externalMods.back();
                    target->pluginName = plugin;
                    target->builtIn = false;
                }

                target->bridgeRegistered = true;
                if (j.contains("displayName") && j["displayName"].is_string() && !j["displayName"].get<std::string>().empty()) {
                    target->displayName = j["displayName"].get<std::string>();
                } else if (target->displayName.empty()) {
                    target->displayName = plugin;
                }
                if (j.contains("subtitle") && j["subtitle"].is_string()) {
                    target->subtitle = j["subtitle"].get<std::string>();
                }
                if (j.contains("category") && j["category"].is_string()) {
                    target->category = j["category"].get<std::string>();
                }
                if (j.contains("defaultHotkey") && j["defaultHotkey"].is_string()) {
                    target->defaultHotkey = j["defaultHotkey"].get<std::string>();
                }
                if (j.contains("hasOverlayUI") && j["hasOverlayUI"].is_boolean()) {
                    target->hasOverlayUI = j["hasOverlayUI"].get<bool>();
                }
                if (j.contains("primaryAction") && j["primaryAction"].is_string()) {
                    target->primaryAction = j["primaryAction"].get<std::string>();
                }
                if (j.contains("primaryLabel") && j["primaryLabel"].is_string()) {
                    target->primaryLabel = j["primaryLabel"].get<std::string>();
                }
                if (j.contains("secondaryAction") && j["secondaryAction"].is_string()) {
                    target->secondaryAction = j["secondaryAction"].get<std::string>();
                }
                if (j.contains("secondaryLabel") && j["secondaryLabel"].is_string()) {
                    target->secondaryLabel = j["secondaryLabel"].get<std::string>();
                }
                if (j.contains("accentHex") && j["accentHex"].is_string()) {
                    target->accent = parseHexAccent(j["accentHex"].get<std::string>(), target->accent);
                }

                std::wstring wname(target->pluginName.begin(), target->pluginName.end());
                wname += L".dll";
                target->dllLoaded = (GetModuleHandleW(wname.c_str()) != nullptr);

                const auto cfgPath = GetModConfigPath(target->pluginName.c_str());
                nlohmann::json parsed;
                target->configExists = ReadJsonFile(cfgPath, parsed) && parsed.is_object();
                if (target->configExists) {
                    target->configJson = std::move(parsed);
                }
                displayNameCopy = target->displayName;
            }

            // Immediately sync Single-Key Mode mute state to newly registered mod
            if (Config::GetSingleton().muteIndividualHotkeys) {
                if (auto* tasks = SKSE::GetTaskInterface()) {
                    tasks->AddTask([plugin]() {
                        if (auto* mi = SKSE::GetMessagingInterface()) {
                            std::uint8_t flag = 1u;
                            mi->Dispatch(kHubMsgSetHotkeysMuted, &flag, sizeof(flag), plugin.c_str());
                        }
                    });
                } else if (auto* mi = SKSE::GetMessagingInterface()) {
                    std::uint8_t flag = 1u;
                    mi->Dispatch(kHubMsgSetHotkeysMuted, &flag, sizeof(flag), plugin.c_str());
                }
            }

            SKSE::log::info("ResonanceHub v2.0.0: Dynamically bridged external plugin '{}' ({}).", displayNameCopy, plugin);
            return true;
        } catch (const std::exception& e) {
            SKSE::log::warn("ResonanceHub: Failed parsing external mod registration JSON: {}", e.what());
            return false;
        }
    }

    void SuiteController::BroadcastDiscovery()
    {
        if (auto* mi = SKSE::GetMessagingInterface()) {
            std::uint32_t ver = 2u;
            mi->Dispatch(kHubMsgDiscoverMods, &ver, sizeof(ver), nullptr);
        }
    }

    bool SuiteController::LaunchExternalOverlay(std::size_t a_index)
    {
        std::string pluginName;
        std::string displayName;
        std::string action;
        {
            std::scoped_lock lock(_dataMutex);
            if (a_index >= _externalMods.size()) return false;
            const auto& em = _externalMods[a_index];
            if (!em.dllLoaded) {
                SetLastStatus(std::format("{} is not installed/loaded in this session.", em.displayName));
                return false;
            }
            pluginName  = em.pluginName;
            displayName = em.displayName;
            action      = em.primaryAction.empty() ? "open" : em.primaryAction;
        }

        // 1. Close ResonanceHub cleanly FIRST (and close SMF main panel if launched from inside SMF)
        OverlayRenderer::GetSingleton().SetOpen(false);
        if (SMFBridge::IsInSmfRender()) {
            SMFBridge::CloseMainMenu();
        }

        // 2. Dispatch "open" on game thread right after Hub releases its focus lock
        if (auto* tasks = SKSE::GetTaskInterface()) {
            tasks->AddTask([pluginName, displayName, action]() {
                if (auto* mi = SKSE::GetMessagingInterface()) {
                    std::string buf(action);
                    const bool ok = mi->Dispatch(kHubMsgExecuteAction, buf.data(),
                        static_cast<std::uint32_t>(buf.size() + 1), pluginName.c_str());
                    SuiteController::GetSingleton().SetLastStatus(
                        ok ? std::format("Launched {} overlay via Resonance Hub.", displayName)
                           : std::format("[{}] Bridge listener N/A — update {} to v1.1.0+ for Hub Launch!", displayName, displayName));
                }
            });
            return true;
        }
        return false;
    }

    bool SuiteController::DispatchExternalAction(std::size_t a_index, std::string_view a_action)
    {
        std::string pluginName;
        std::string displayName;
        {
            std::scoped_lock lock(_dataMutex);
            if (a_index >= _externalMods.size()) return false;
            const auto& em = _externalMods[a_index];
            if (!em.dllLoaded) {
                SetLastStatus(std::format("{} is not installed/loaded in this session.", em.displayName));
                return false;
            }
            pluginName  = em.pluginName;
            displayName = em.displayName;
        }

        std::string payload(a_action);
        if (auto* tasks = SKSE::GetTaskInterface()) {
            SetLastStatus(std::format("[{}] Queued '{}' on game thread...", displayName, payload));
            tasks->AddTask([pluginName, displayName, payload]() {
                if (auto* mi = SKSE::GetMessagingInterface()) {
                    std::string buf(payload);
                    const bool ok = mi->Dispatch(kHubMsgExecuteAction, buf.data(),
                        static_cast<std::uint32_t>(buf.size() + 1), pluginName.c_str());
                    SuiteController::GetSingleton().SetLastStatus(
                        std::format("[{}] Dispatched '{}' -> {}", displayName, payload,
                            ok ? "Executed" : "Listener N/A (update mod to v1.1.0+)"));
                }
            });
            return true;
        }
        return false;
    }

    bool SuiteController::SaveAndReloadExternalMod(std::size_t a_index)
    {
        std::filesystem::path path;
        nlohmann::json copy;
        bool loaded = false;
        std::string pluginName;
        std::string displayName;
        {
            std::scoped_lock lock(_dataMutex);
            if (a_index >= _externalMods.size()) return false;
            auto& em = _externalMods[a_index];
            path        = GetModConfigPath(em.pluginName.c_str());
            copy        = em.configJson;
            loaded      = em.dllLoaded;
            pluginName  = em.pluginName;
            displayName = em.displayName;
        }
        if (!WriteJsonAtomic(path, copy)) {
            SetLastStatus(std::format("Failed writing {}.json!", pluginName));
            return false;
        }
        {
            std::scoped_lock lock(_dataMutex);
            if (a_index < _externalMods.size()) {
                _externalMods[a_index].configExists = true;
                _externalMods[a_index].dirty = false;
            }
        }
        if (loaded) {
            DispatchExternalAction(a_index, "reload");
            SetLastStatus(std::format("Saved {}.json & live-reloaded {}! (Auto-backup updated)", pluginName, displayName));
        } else {
            SetLastStatus(std::format("Saved {}.json on disk (mod not loaded).", pluginName));
        }
        SaveSuitePreset(kAutoBackupName, true);
        return true;
    }

    bool SuiteController::DispatchAction(SuiteModId a_mod, std::string_view a_action)
    {
        const char* pluginName = nullptr;
        const char* displayName = nullptr;
        {
            std::scoped_lock lock(_dataMutex);
            auto& m = GetMod(a_mod);
            if (!m.dllLoaded) {
                SetLastStatus(std::format("{} is not installed/loaded in this session.", m.displayName));
                return false;
            }
            pluginName = m.pluginName;
            displayName = m.displayName;
        }

        std::string payload(a_action);
        if (auto* tasks = SKSE::GetTaskInterface()) {
            SetLastStatus(std::format("[{}] Queued '{}' on game thread...", displayName, payload));
            tasks->AddTask([pluginName, displayName, payload]() {
                if (auto* mi = SKSE::GetMessagingInterface()) {
                    std::string buf(payload);
                    const bool ok = mi->Dispatch(kHubMsgExecuteAction, buf.data(),
                        static_cast<std::uint32_t>(buf.size() + 1), pluginName);
                    SuiteController::GetSingleton().SetLastStatus(
                        std::format("[{}] Dispatched '{}' -> {}", displayName, payload,
                            ok ? "Executed" : "Listener N/A (update mod to latest)"));
                }
            });
            return true;
        }
        return false;
    }

    bool SuiteController::SaveAndReloadMod(SuiteModId a_mod)
    {
        std::filesystem::path path;
        nlohmann::json copy;
        bool loaded = false;
        const char* pluginName = nullptr;
        const char* displayName = nullptr;
        {
            std::scoped_lock lock(_dataMutex);
            auto& m = GetMod(a_mod);
            path = GetModConfigPath(m.pluginName);
            copy = m.configJson;
            loaded = m.dllLoaded;
            pluginName = m.pluginName;
            displayName = m.displayName;
        }
        if (!WriteJsonAtomic(path, copy)) {
            SetLastStatus(std::format("Failed writing {}.json!", pluginName));
            return false;
        }
        {
            std::scoped_lock lock(_dataMutex);
            auto& m = GetMod(a_mod);
            m.configExists = true;
            m.dirty = false;
        }
        if (loaded) {
            DispatchAction(a_mod, "reload");
            SetLastStatus(std::format("Saved {}.json & live-reloaded {}! (Auto-backup updated)", pluginName, displayName));
        } else {
            SetLastStatus(std::format("Saved {}.json on disk (mod not loaded).", pluginName));
        }
        SaveSuitePreset(kAutoBackupName, true);
        return true;
    }

    void SuiteController::SaveAndReloadAll()
    {
        std::vector<std::pair<SuiteModId, bool>> work;
        std::vector<std::pair<std::size_t, bool>> extWork;
        {
            std::scoped_lock lock(_dataMutex);
            for (std::size_t i = 0; i < _mods.size(); ++i) {
                if (_mods[i].dirty || _mods[i].dllLoaded) {
                    work.emplace_back(static_cast<SuiteModId>(i), _mods[i].dirty);
                }
            }
            for (std::size_t i = 0; i < _externalMods.size(); ++i) {
                if (_externalMods[i].dirty || _externalMods[i].dllLoaded) {
                    extWork.emplace_back(i, _externalMods[i].dirty);
                }
            }
        }
        for (const auto& [id, dirty] : work) {
            if (dirty) {
                SaveAndReloadMod(id);
            } else {
                DispatchAction(id, "reload");
            }
        }
        for (const auto& [idx, dirty] : extWork) {
            if (dirty) {
                SaveAndReloadExternalMod(idx);
            } else {
                DispatchExternalAction(idx, "reload");
            }
        }
        SaveSuitePreset(kAutoBackupName, true);
        if (auto* tasks = SKSE::GetTaskInterface()) {
            tasks->AddTask([]() {
                SuiteController::GetSingleton().RefreshLedgers();
            });
        }
        SetLastStatus(std::format("Applied & hot-reloaded {} active mods! (Auto-backup updated)",
            static_cast<int>(work.size() + extWork.size())));
    }

    void SuiteController::RefreshPresets()
    {
        std::scoped_lock lock(_dataMutex);
        _presets.clear();
        const auto dir = GetProfilesDir();
        if (!std::filesystem::exists(dir)) {
            return;
        }
        std::error_code ec;
        for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
            if (!entry.is_regular_file() || entry.path().extension() != ".json") {
                continue;
            }
            nlohmann::json j;
            if (!ReadJsonFile(entry.path(), j) || !j.is_object() || !j.contains("mods") || !j["mods"].is_object()) {
                continue;
            }
            SuitePresetInfo info{};
            info.name         = entry.path().stem().string();
            info.savedAt      = j.value("savedAt", "");
            info.modCount     = static_cast<int>(j["mods"].size());
            info.isAutoBackup = (info.name == kAutoBackupName);
            _presets.push_back(std::move(info));
        }
        std::sort(_presets.begin(), _presets.end(), [](const auto& a, const auto& b) {
            if (a.isAutoBackup != b.isAutoBackup) return a.isAutoBackup;
            return a.name < b.name;
        });
    }

    bool SuiteController::HasAutoBackup() const noexcept
    {
        std::scoped_lock lock(_dataMutex);
        for (const auto& p : _presets) {
            if (p.isAutoBackup) return true;
        }
        return false;
    }

    bool SuiteController::HasPreset(std::string_view a_name) const noexcept
    {
        std::scoped_lock lock(_dataMutex);
        for (const auto& p : _presets) {
            if (p.name == a_name) return true;
        }
        return false;
    }

    bool SuiteController::SaveSuitePreset(std::string_view a_name, bool a_silent)
    {
        const std::string clean = (a_name == kAutoBackupName) ? std::string(kAutoBackupName) : SanitizePresetName(a_name);
        if (clean.empty()) {
            if (!a_silent) SetLastStatus("Enter a valid preset name (letters, numbers, spaces, _ or -).");
            return false;
        }

        nlohmann::json root = {
            { "schemaVersion", 1 },
            { "savedAt", FormatCurrentTimestamp() },
            { "mods", nlohmann::json::object() }
        };

        {
            std::scoped_lock lock(_dataMutex);
            for (const auto& m : _mods) {
                if (m.configJson.is_object() && !m.configJson.empty()) {
                    root["mods"][m.pluginName] = m.configJson;
                }
            }
            for (const auto& em : _externalMods) {
                if (em.configJson.is_object() && !em.configJson.empty()) {
                    root["mods"][em.pluginName] = em.configJson;
                }
            }
        }

        const auto& hubCfg = Config::GetSingleton();
        root["mods"]["ResonanceHub"] = {
            { "toggleKeyVK", hubCfg.toggleKeyVK },
            { "muteIndividualHotkeys", hubCfg.muteIndividualHotkeys },
            { "hideUninstalledOnOverview", hubCfg.hideUninstalledOnOverview },
            { "pauseGameWhenOpen", hubCfg.pauseGameWhenOpen },
            { "enableItemTooltips", hubCfg.enableItemTooltips },
            { "tooltipCorner", hubCfg.tooltipCorner },
            { "enableFlowBar", hubCfg.enableFlowBar },
            { "flowBarPosition", hubCfg.flowBarPosition },
            { "uiScale", hubCfg.uiScale },
            { "renderTargetMode", hubCfg.renderTargetMode },
            { "language", hubCfg.language }
        };

        const auto outPath = GetProfilesDir() / (clean + ".json");
        if (!WriteJsonAtomic(outPath, root)) {
            if (!a_silent) SetLastStatus(std::format("Failed saving Suite Preset '{}'!", clean));
            return false;
        }

        RefreshPresets();
        if (!a_silent) {
            SetLastStatus(std::format("Saved Suite Preset '{}' ({} configs) to ResonanceHub\\Profiles\\ — safe across mod updates!",
                clean, root["mods"].size()));
        }
        return true;
    }

    bool SuiteController::LoadSuitePreset(std::string_view a_name)
    {
        const std::string clean = (a_name == kAutoBackupName) ? std::string(kAutoBackupName) : SanitizePresetName(a_name);
        if (clean.empty()) return false;

        const auto path = GetProfilesDir() / (clean + ".json");
        nlohmann::json root;
        if (!ReadJsonFile(path, root) || !root.is_object() || !root.contains("mods") || !root["mods"].is_object()) {
            SetLastStatus(std::format("Could not read Suite Preset '{}'.", clean));
            return false;
        }

        const auto& modsObj = root["mods"];
        int restoredMods = 0;
        std::vector<SuiteModId> toReload;
        std::vector<std::size_t> extToReload;

        {
            std::scoped_lock lock(_dataMutex);
            for (auto& m : _mods) {
                if (!modsObj.contains(m.pluginName) || !modsObj[m.pluginName].is_object()) {
                    continue;
                }
                // Re-read current disk JSON first so any brand-new keys from a mod update are preserved!
                nlohmann::json merged = nlohmann::json::object();
                const auto cfgPath = GetModConfigPath(m.pluginName);
                if (!ReadJsonFile(cfgPath, merged) || !merged.is_object()) {
                    merged = m.configJson.is_object() ? m.configJson : nlohmann::json::object();
                }
                DeepMergeJson(merged, modsObj[m.pluginName]);

                if (WriteJsonAtomic(cfgPath, merged)) {
                    m.configJson = std::move(merged);
                    m.configExists = true;
                    m.dirty = false;
                    restoredMods++;
                    if (m.dllLoaded) {
                        toReload.push_back(m.id);
                    }
                }
            }
            for (std::size_t i = 0; i < _externalMods.size(); ++i) {
                auto& em = _externalMods[i];
                if (!modsObj.contains(em.pluginName) || !modsObj[em.pluginName].is_object()) {
                    continue;
                }
                nlohmann::json merged = nlohmann::json::object();
                const auto cfgPath = GetModConfigPath(em.pluginName.c_str());
                if (!ReadJsonFile(cfgPath, merged) || !merged.is_object()) {
                    merged = em.configJson.is_object() ? em.configJson : nlohmann::json::object();
                }
                DeepMergeJson(merged, modsObj[em.pluginName]);

                if (WriteJsonAtomic(cfgPath, merged)) {
                    em.configJson = std::move(merged);
                    em.configExists = true;
                    em.dirty = false;
                    restoredMods++;
                    if (em.dllLoaded) {
                        extToReload.push_back(i);
                    }
                }
            }
        }

        if (modsObj.contains("ResonanceHub") && modsObj["ResonanceHub"].is_object()) {
            const auto& hj = modsObj["ResonanceHub"];
            auto& cfg = Config::GetSingleton();
            if (hj.contains("toggleKeyVK") && hj["toggleKeyVK"].is_number_unsigned()) cfg.toggleKeyVK = std::clamp(hj["toggleKeyVK"].get<std::uint32_t>(), 0x08u, 0xFEu);
            if (hj.contains("muteIndividualHotkeys") && hj["muteIndividualHotkeys"].is_boolean()) cfg.muteIndividualHotkeys = hj["muteIndividualHotkeys"].get<bool>();
            if (hj.contains("hideUninstalledOnOverview") && hj["hideUninstalledOnOverview"].is_boolean()) cfg.hideUninstalledOnOverview = hj["hideUninstalledOnOverview"].get<bool>();
            if (hj.contains("pauseGameWhenOpen") && hj["pauseGameWhenOpen"].is_boolean()) cfg.pauseGameWhenOpen = hj["pauseGameWhenOpen"].get<bool>();
            if (hj.contains("enableItemTooltips") && hj["enableItemTooltips"].is_boolean()) cfg.enableItemTooltips = hj["enableItemTooltips"].get<bool>();
            if (hj.contains("tooltipCorner") && hj["tooltipCorner"].is_number_integer()) cfg.tooltipCorner = std::clamp(hj["tooltipCorner"].get<int>(), 0, 2);
            if (hj.contains("enableFlowBar") && hj["enableFlowBar"].is_boolean()) cfg.enableFlowBar = hj["enableFlowBar"].get<bool>();
            if (hj.contains("flowBarPosition") && hj["flowBarPosition"].is_number_integer()) cfg.flowBarPosition = std::clamp(hj["flowBarPosition"].get<int>(), 0, 3);
            if (hj.contains("uiScale") && hj["uiScale"].is_number()) cfg.uiScale = std::clamp(hj["uiScale"].get<float>(), 0.80f, 1.40f);
            if (hj.contains("renderTargetMode") && hj["renderTargetMode"].is_string()) {
                const auto m = hj["renderTargetMode"].get<std::string>();
                if (m == "auto" || m == "framebuffer" || m == "backbuffer") cfg.renderTargetMode = m;
            }
            if (hj.contains("language") && hj["language"].is_string()) cfg.language = hj["language"].get<std::string>();
            cfg.Save();
            ApplyMuteHotkeys(cfg.muteIndividualHotkeys);
        }

        for (auto id : toReload) {
            DispatchAction(id, "reload");
        }
        for (auto idx : extToReload) {
            DispatchExternalAction(idx, "reload");
        }

        SetLastStatus(std::format("Restored Preset '{}' ({} mod configs merged & live-reloaded, new update keys preserved)!",
            clean == kAutoBackupName ? "Auto-Backup" : clean, restoredMods));
        return true;
    }

    bool SuiteController::DeleteSuitePreset(std::string_view a_name)
    {
        const std::string clean = SanitizePresetName(a_name);
        if (clean.empty() || clean == kAutoBackupName) return false;
        std::error_code ec;
        const bool removed = std::filesystem::remove(GetProfilesDir() / (clean + ".json"), ec);
        RefreshPresets();
        if (removed) {
            SetLastStatus(std::format("Deleted Suite Preset '{}'.", clean));
        }
        return removed;
    }

    SuiteModState& SuiteController::GetMod(SuiteModId a_mod) noexcept
    {
        return _mods[static_cast<std::size_t>(a_mod)];
    }

    const SuiteModState& SuiteController::GetMod(SuiteModId a_mod) const noexcept
    {
        return _mods[static_cast<std::size_t>(a_mod)];
    }

    int SuiteController::LoadedCount() const noexcept
    {
        return LoadedCombatCount() + LoadedExternalCount();
    }

    int SuiteController::LoadedCombatCount() const noexcept
    {
        int c = 0;
        for (const auto& m : _mods) {
            if (m.dllLoaded) c++;
        }
        return c;
    }

    int SuiteController::LoadedExternalCount() const noexcept
    {
        int c = 0;
        for (const auto& em : _externalMods) {
            if (em.dllLoaded) c++;
        }
        return c;
    }

    int SuiteController::TotalTrackedCount() const noexcept
    {
        return static_cast<int>(_mods.size() + _externalMods.size());
    }

    std::string SuiteController::GetLastStatus() const
    {
        std::scoped_lock lock(_statusMutex);
        return _lastStatus;
    }

    void SuiteController::SetLastStatus(std::string a_status)
    {
        std::scoped_lock lock(_statusMutex);
        _lastStatus = std::move(a_status);
    }
}
