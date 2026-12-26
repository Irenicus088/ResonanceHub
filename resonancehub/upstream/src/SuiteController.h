#pragma once

namespace ResonanceHub
{
    enum class SuiteModId : std::size_t
    {
        kWeaponResonance  = 0,
        kTrialsOfSkyrim   = 1,
        kCombatFlow       = 2,
        kArcaneResonance  = 3,
        kEchoesOfTheThuum = 4,
        kRelicResonance    = 5,
        kAegisResonance    = 6,
        kVanguardResonance = 7,
        kForgeResonance    = 8,
        kShadowMask        = 9,
        kArtisanServices   = 10,
        kCount             = 11
    };

    struct SuiteModState
    {
        SuiteModId  id{};
        const char* pluginName{};   // SKSE Messaging recipient & DLL base name
        const char* displayName{};
        const char* subtitle{};
        const char* defaultHotkey{};
        bool        dllLoaded{ false };
        bool        configExists{ false };
        nlohmann::json configJson = nlohmann::json::object();
        bool        dirty{ false };
    };

    struct ExternalModState
    {
        std::string    pluginName;      // SKSE Messaging recipient & DLL base name (e.g. "TamrielEstates")
        std::string    displayName;     // UI title (e.g. "Tamriel Estates")
        std::string    subtitle;
        std::string    category{ "world" };
        std::string    defaultHotkey;   // e.g. "F1", "F2", "F3", "F4"
        ImVec4         accent{ 0.89f, 0.74f, 0.34f, 1.0f };
        bool           hasOverlayUI{ true };
        bool           builtIn{ false };
        bool           bridgeRegistered{ false };
        std::string    primaryAction{ "open" };
        std::string    primaryLabel{ "Open Menu" };
        std::string    secondaryAction;
        std::string    secondaryLabel;
        bool           dllLoaded{ false };
        bool           configExists{ false };
        nlohmann::json configJson = nlohmann::json::object();
        bool           dirty{ false };
    };

    struct LedgerWeaponRow
    {
        RE::FormID               baseFormID{ 0 };
        std::uint16_t            uniqueID{ 0 };
        std::string              name;
        int                      rank{ 1 };
        float                    xp{ 0.0f };
        int                      kills{ 0 };
        float                    karma{ 0.0f };
        bool                     mythic{ false };
        std::string              dominantBane;
        int                      dominantBaneKills{ 0 };
        std::vector<std::string> seals;
    };

    struct LedgerNemesisRow
    {
        std::string name;
        std::string archetype;
        std::string location;
        int         rank{ 1 };
        int         defeats{ 0 };
        std::string profile;
    };

    struct LedgerSpellRow
    {
        std::string name;
        int         rank{ 1 };
        float       xp{ 0.0f };
        int         casts{ 0 };
        int         kills{ 0 };
        int         reactions{ 0 };
        bool        ascended{ false };
    };

    struct LedgerShoutRow
    {
        std::string name;
        int         rank{ 1 };
        int         infusionTier{ 0 };
        float       xp{ 0.0f };
        int         casts{ 0 };
        bool        sovereign{ false };
    };

    struct LedgerRelicRow
    {
        RE::FormID    baseFormID{ 0 };
        std::uint16_t uniqueID{ 0 };
        std::string   name;
        std::string   rarity;
        int           rarityLevel{ 1 };
        std::string   kind;
        std::string   primaryTrait;
        std::string   secondaryTrait;
        std::string   traits;
        std::string   awakening;
        bool          awakened{ false };
        bool          pureSuppressed{ false };
        int           kills{ 0 };
        int           threshold{ 0 };
        std::string   origin;
    };

    struct LedgerAegisRow
    {
        RE::FormID               baseFormID{ 0 };
        std::uint16_t            uniqueID{ 0 };
        std::string              name;
        std::string              armorClass;
        int                      rank{ 0 };
        float                    xp{ 0.0f };
        std::string              dominantMemory;
        int                      hits{ 0 };
        int                      blocks{ 0 };
        bool                     eternal{ false };
        std::vector<std::string> seals;
    };

    struct LedgerVanguardRow
    {
        std::string              name;
        std::string              role;
        int                      rank{ 0 };
        float                    xp{ 0.0f };
        int                      kills{ 0 };
        int                      crossStrikes{ 0 };
        int                      saviorIntercepts{ 0 };
        bool                     eternalOath{ false };
        std::vector<std::string> seals;
    };

    struct LedgerForgeRow
    {
        std::string discipline;
        int         rank{ 0 };
        float       xp{ 0.0f };
        int         crafts{ 0 };
        int         masterworks{ 0 };
        bool        grandArtificer{ false };
    };

    struct LedgerForgeSummary
    {
        std::vector<std::string> seals;
        int totalMasterworks{ 0 };
        int totalSoulGemsSaved{ 0 };
        int totalDoubleBrews{ 0 };
        int totalMaterialsRefunded{ 0 };
        int totalVenomChargesAdded{ 0 };
        int totalSoulSiphons{ 0 };
    };

    struct ShadowMaskHoldRow
    {
        std::string hold;
        int         realBounty{ 0 };
        int         maskedBounty{ 0 };
    };

    struct ShadowMaskWornItemRow
    {
        std::string name;
        std::string formIdHex;
        std::string slotLabel;
        bool        countedAsMask{ false };
        bool        blacklisted{ false };
        bool        whitelisted{ false };
    };

    struct ShadowMaskStatusSnapshot
    {
        bool                                valid{ false };
        bool                                isMasked{ false };
        std::string                         maskItemName;
        std::string                         disguiseFaction{ "None" };
        int                                 disguisePieces{ 0 };
        std::string                         secretGuild{ "None" };
        bool                                coverBlown{ false };
        float                               suspicionPct{ 0.0f };
        std::string                         currentHold{ "Wilderness" };
        int                                 totalRealBounty{ 0 };
        int                                 totalMaskedBounty{ 0 };
        std::vector<ShadowMaskHoldRow>      holds;
        std::vector<ShadowMaskWornItemRow>  wornHeadItems;
        std::vector<std::string>            maskBlacklist;
        std::vector<std::string>            maskWhitelist;
    };

    struct ArtisanNpcRow
    {
        int         index{ 0 };
        std::string name;
        int         role{ 0 };
        std::string roleLabel;
        int         smithingSkill{ 0 };
        int         enchantingSkill{ 0 };
        float       distanceMeters{ 0.0f };
        bool        canTemperEnchanted{ false };
        float       maxTemperHealth{ 1.0f };
        std::string maxTemperLabel;
    };

    struct ArtisanGearRow
    {
        int              scanIdx{ 0 };
        std::string      displayName;
        bool             isWeapon{ false };
        bool             isEquipped{ false };
        bool             isEnchanted{ false };
        bool             disallowEnchanting{ false };
        float            currentHealth{ 1.0f };
        std::string      currentTemperLabel;
        std::string      targetTemperLabel;
        bool             canTemper{ false };
        int              temperGoldCost{ 0 };
        std::string      materialSummary;
        int              enchantGoldFull{ 0 };
        int              enchantGoldWithGem{ 0 };
        std::array<int, 5> enchantGoldByTierFull{};
        std::array<int, 5> enchantGoldByTierGem{};
        std::vector<int> compatEnchantFamilies;
    };

    struct ArtisanEnchVariantRow
    {
        std::string formIdHex;
        std::string displayName;
        std::string effectSummary;
        std::string description;
        std::string sourceItem;
        int         tier{ 1 };
    };

    struct ArtisanEnchFamilyRow
    {
        int                                familyIndex{ 0 };
        std::string                        familyKey;
        std::string                        name;
        std::string                        pluginName;
        std::string                        sourceItem;
        bool                               isVanilla{ true };
        bool                               isWeapon{ false };
        bool                               isDisallowedUnique{ false };
        bool                               isUniqueSpecial{ false };
        bool                               playerKnown{ false };
        int                                maxTierNow{ 1 };
        std::vector<ArtisanEnchVariantRow> variants;
    };

    struct ArtisanBlacklistRow
    {
        std::string key;
        std::string label;
    };

    struct ArtisanEnchPluginRow
    {
        std::string plugin;
        bool        isVanilla{ true };
        int         familyCount{ 0 };
        bool        disabled{ false };
    };

    struct ArtisanOrderRow
    {
        std::uint32_t orderId{ 0 };
        std::string   serviceKind;
        std::string   itemName;
        std::string   artisanName;
        std::string   resultSummary;
        int           goldPaid{ 0 };
        float         hoursRemaining{ 0.0f };
        bool          isReady{ false };
    };

    struct ArtisanForgeRecipeRow
    {
        std::string recipeFormIdHex;
        std::string itemName;
        std::string pluginName;
        int         category{ 0 };  // 0=Weapon, 1=HeavyArmor, 2=LightArmor, 3=Jewelry
        bool        isSkyforgeOnly{ false };
        bool        isVanilla{ true };
        int         outputCount{ 1 };
        int         requiredSmithing{ 15 };
        int         baseGoldValue{ 50 };
        int         materialGoldValue{ 20 };
        std::string materialSummary;
    };

    struct ArtisanStateSnapshot
    {
        bool                               valid{ false };
        int                                playerGold{ 0 };
        int                                playerSpeech{ 15 };
        float                              currentGameHour{ 0.0f };
        bool                               inDialogueWithArtisan{ false };
        std::string                        dialogueArtisanName;
        int                                forgeCatalogCount{ 0 };
        std::array<int, 6>                 soulGems{};
        std::vector<ArtisanNpcRow>         artisans;
        std::vector<ArtisanGearRow>        gear;
        std::vector<ArtisanEnchFamilyRow>  enchantCatalog;
        std::vector<ArtisanEnchPluginRow>  enchantPlugins;
        std::vector<std::string>           enchantmentBlacklist;
        std::vector<ArtisanBlacklistRow>   enchantmentBlacklistEntries;
        std::vector<ArtisanOrderRow>       orders;
    };

    struct SuitePresetInfo
    {
        std::string name;
        std::string savedAt;
        int         modCount{ 0 };
        bool        isAutoBackup{ false };
    };

    struct EquippedWeaponInspect
    {
        bool                     equipped{ false };
        std::string              slotLabel;
        std::string              itemName;
        RE::FormID               baseFormID{ 0 };
        std::uint16_t            uniqueID{ 0 };
        bool                     foundInLedger{ false };
        int                      rank{ 0 };
        float                    xp{ 0.0f };
        float                    nextRankXp{ 100.0f };
        int                      kills{ 0 };
        float                    karma{ 0.0f };
        bool                     mythic{ false };
        float                    rankDamagePct{ 0.0f };
        float                    rankCritPct{ 0.0f };
        float                    rankSpeedPct{ 0.0f };
        std::string              dominantBane;
        int                      dominantBaneKills{ 0 };
        float                    dominantBanePct{ 0.0f };
        std::vector<std::string> seals;
    };

    struct EquippedRelicInspect
    {
        std::string   slotLabel;
        std::string   name;
        std::string   rarity;
        int           rarityLevel{ 1 };
        std::string   kind;
        std::string   primaryTrait;
        std::string   secondaryTrait;
        std::string   awakening;
        bool          awakened{ false };
        bool          pureSuppressed{ false };
        int           kills{ 0 };
        int           threshold{ 0 };
        std::string   origin;
    };

    struct EquippedAegisInspect
    {
        std::string              name;
        std::string              armorClass;
        int                      rank{ 0 };
        float                    xp{ 0.0f };
        std::string              dominantMemory;
        int                      hits{ 0 };
        int                      blocks{ 0 };
        bool                     eternal{ false };
        std::vector<std::string> seals;
    };

    struct EquippedGearSnapshot
    {
        bool                              valid{ false };
        EquippedWeaponInspect             rightWeapon;
        EquippedWeaponInspect             leftWeapon;
        std::vector<EquippedRelicInspect> relics;
        std::vector<EquippedAegisInspect> armors;
    };

    class SuiteController
    {
    public:
        static SuiteController& GetSingleton() noexcept;

        void RefreshAll();
        void RefreshLedgers();
        void RefreshShadowMaskStatusFromDisk();
        void PollShadowMaskStatusIfUpdated();
        void RefreshArtisanStateFromDisk();
        void RefreshArtisanForgeCatalogFromDisk();
        void PollArtisanStateIfUpdated();
        void RefreshPresets();
        void RefreshEquippedGearOnGameThread();
        void RequestRefreshEquippedGearAsync();
        void ApplyMuteHotkeys(bool a_muted);
        void SetAllNotificationsEnabled(bool a_enabled);
        void SyncLanguageToSuite(const std::string& a_lang);

        bool DispatchAction(SuiteModId a_mod, std::string_view a_action);
        bool SaveAndReloadMod(SuiteModId a_mod);
        void SaveAndReloadAll();

        // v2.0.0 Universal All-Mods & Dynamic Plugin Registration API (Tamriel World + Future Mods)
        bool RegisterExternalModFromJson(std::string_view a_jsonUtf8);
        void BroadcastDiscovery();
        bool LaunchExternalOverlay(std::size_t a_index);
        bool DispatchExternalAction(std::size_t a_index, std::string_view a_action);
        bool SaveAndReloadExternalMod(std::size_t a_index);
        [[nodiscard]] std::vector<ExternalModState>&       GetExternalMods() noexcept { return _externalMods; }
        [[nodiscard]] const std::vector<ExternalModState>& GetExternalMods() const noexcept { return _externalMods; }

        // Update-proof Suite Preset Backup & Smart-Merge Restore (Data\SKSE\Plugins\ResonanceHub\Profiles\)
        bool SaveSuitePreset(std::string_view a_name, bool a_silent = false);
        bool LoadSuitePreset(std::string_view a_name);
        bool DeleteSuitePreset(std::string_view a_name);
        [[nodiscard]] const std::vector<SuitePresetInfo>& GetPresets() const noexcept { return _presets; }
        [[nodiscard]] bool HasAutoBackup() const noexcept;
        [[nodiscard]] bool HasPreset(std::string_view a_name) const noexcept;

        [[nodiscard]] SuiteModState& GetMod(SuiteModId a_mod) noexcept;
        [[nodiscard]] const SuiteModState& GetMod(SuiteModId a_mod) const noexcept;
        [[nodiscard]] int LoadedCount() const noexcept;
        [[nodiscard]] int LoadedCombatCount() const noexcept;
        [[nodiscard]] int LoadedExternalCount() const noexcept;
        [[nodiscard]] int TotalTrackedCount() const noexcept;

        [[nodiscard]] const std::vector<LedgerWeaponRow>&  GetWeapons() const noexcept { return _weapons; }
        [[nodiscard]] const std::vector<LedgerNemesisRow>& GetNemeses() const noexcept { return _nemeses; }
        [[nodiscard]] const std::vector<LedgerSpellRow>&   GetSpells() const noexcept  { return _spells; }
        [[nodiscard]] const std::vector<LedgerShoutRow>&   GetShouts() const noexcept  { return _shouts; }
        [[nodiscard]] const std::vector<LedgerRelicRow>&    GetRelics() const noexcept   { return _relics; }
        [[nodiscard]] const std::vector<LedgerAegisRow>&    GetArmors() const noexcept   { return _armors; }
        [[nodiscard]] const std::vector<LedgerVanguardRow>& GetVanguard() const noexcept { return _vanguard; }
        [[nodiscard]] const std::vector<LedgerForgeRow>&    GetForgeRows() const noexcept { return _forgeRows; }
        [[nodiscard]] const LedgerForgeSummary&             GetForgeSummary() const noexcept { return _forgeSummary; }
        [[nodiscard]] const ShadowMaskStatusSnapshot&           GetShadowMaskStatus() const noexcept { return _shadowMaskStatus; }
        [[nodiscard]] const ArtisanStateSnapshot&               GetArtisanState() const noexcept { return _artisanState; }
        [[nodiscard]] const std::vector<ArtisanForgeRecipeRow>& GetArtisanForgeCatalog() const noexcept { return _artisanForgeCatalog; }
        [[nodiscard]] const EquippedGearSnapshot&           GetEquippedGear() const noexcept { return _equippedGear; }

        [[nodiscard]] std::string GetLastStatus() const;
        void SetLastStatus(std::string a_status);
        [[nodiscard]] std::uint64_t GetLedgerGeneration() const noexcept { return _ledgerGen.load(std::memory_order_acquire); }
        [[nodiscard]] std::unique_lock<std::recursive_mutex> LockData() const { return std::unique_lock<std::recursive_mutex>(_dataMutex); }

    private:
        SuiteController();

        static std::filesystem::path GetModConfigPath(const char* a_pluginName);
        static std::filesystem::path GetProfilesDir();
        static std::string           SanitizePresetName(std::string_view a_raw);
        static bool ReadJsonFile(const std::filesystem::path& a_path, nlohmann::json& a_out);
        static bool WriteJsonAtomic(const std::filesystem::path& a_path, const nlohmann::json& a_in);

        mutable std::recursive_mutex _dataMutex;
        std::array<SuiteModState, static_cast<std::size_t>(SuiteModId::kCount)> _mods;
        std::vector<ExternalModState>  _externalMods;
        std::vector<LedgerWeaponRow>   _weapons;
        std::vector<LedgerNemesisRow> _nemeses;
        std::vector<LedgerSpellRow>   _spells;
        std::vector<LedgerShoutRow>   _shouts;
        std::vector<LedgerRelicRow>    _relics;
        std::vector<LedgerAegisRow>    _armors;
        std::vector<LedgerVanguardRow> _vanguard;
        std::vector<LedgerForgeRow>    _forgeRows;
        LedgerForgeSummary             _forgeSummary{};
        ShadowMaskStatusSnapshot             _shadowMaskStatus{};
        std::filesystem::file_time_type      _shadowMaskMtime{};
        bool                                 _hasShadowMaskMtime{ false };
        std::chrono::steady_clock::time_point _lastShadowMaskPoll{};
        ArtisanStateSnapshot                 _artisanState{};
        std::vector<ArtisanForgeRecipeRow>   _artisanForgeCatalog;
        std::filesystem::file_time_type      _artisanStateMtime{};
        bool                                 _hasArtisanMtime{ false };
        std::filesystem::file_time_type      _artisanForgeMtime{};
        bool                                 _hasArtisanForgeMtime{ false };
        std::chrono::steady_clock::time_point _lastArtisanPoll{};
        std::vector<SuitePresetInfo>   _presets;
        EquippedGearSnapshot           _equippedGear{};

        mutable std::mutex _statusMutex;
        std::string        _lastStatus{ "Ready — Press F6 anytime to toggle Resonance Hub." };
        std::atomic<std::uint64_t> _ledgerGen{ 1 };
    };
}
