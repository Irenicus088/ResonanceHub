#pragma once

namespace ResonanceHub
{
    struct SuiteModState;
    struct ExternalModState;

    class HubUI
    {
    public:
        static HubUI& GetSingleton() noexcept;

        void InitThemeAndFonts();
        void ApplyThemePalette(const std::string& a_themeId);
        void Render();
        void RenderTabForSMF(int a_tab);
        void FocusArtisanServicesTab() noexcept { _activeTab = 15; _artisanSelectedNpc = 0; }

        [[nodiscard]] bool IsCapturingKeybind() const noexcept { return _capturingKeybind.load(); }
        void FinishKeybindCapture(std::uint32_t a_vk);
        void CancelKeybindCapture() noexcept { _capturingKeybind.store(false); }

    private:
        HubUI() = default;

        void DrawHeaderBar();
        void DrawNavRail();
        void DrawOverviewTab();
        void DrawTamrielWorldTab();
        void DrawWeaponResonanceTab();
        void DrawTrialsOfSkyrimTab();
        void DrawCombatFlowTab();
        void DrawArcaneResonanceTab();
        void DrawEchoesOfTheThuumTab();
        void DrawRelicResonanceTab();
        void DrawAegisResonanceTab();
        void DrawVanguardResonanceTab();
        void DrawForgeResonanceTab();
        void DrawShadowMaskTab();
        void DrawArtisanServicesTab();
        void DrawChroniclesTab();
        void DrawCodexTab();
        void DrawSettingsTab();
        void DrawFooterBar();
        static void DrawAdvancedJsonEditor(SuiteModState& a_mod);
        static void DrawExternalAdvancedJsonEditor(ExternalModState& a_mod, std::size_t a_index);

        static bool JsonCheckbox(nlohmann::json& a_obj, const char* a_key, const char* a_label, bool a_default, bool& a_dirty);
        static bool JsonSliderFloat(nlohmann::json& a_obj, const char* a_key, const char* a_label,
            float a_default, float a_min, float a_max, const char* a_fmt, bool& a_dirty);
        static bool JsonComboString(nlohmann::json& a_obj, const char* a_key, const char* a_label,
            const char* const* a_values, const char* const* a_labels, int a_count, const char* a_default, bool& a_dirty);
        static bool JsonSliderInt(nlohmann::json& a_obj, const char* a_key, const char* a_label,
            int a_default, int a_min, int a_max, bool& a_dirty);

        int               _activeTab{ 0 };
        int               _ledgerSubTab{ 0 };
        int               _artisanSelectedNpc{ 0 };
        int               _artisanSelectedGear{ 0 };
        int               _artisanSelectedSoulTier{ 5 };
        bool              _artisanUsePlayerGem{ false };
        char              _artisanEnchFilter[64]{ "" };
        char              _artisanCustomItemName[64]{ "" };
        int               _artisanForgeCategory{ 0 };
        char              _artisanForgeSearch[64]{ "" };
        bool              _artisanForgeOwnMats{ false };
        bool              _artisanForgeOnlyCraftable{ true };
        char              _smFilterInput[64]{ "" };
        std::atomic<bool> _capturingKeybind{ false };
        char              _presetNameBuf[64]{ "MySuitePreset" };
        ImFont*           _fontBody{ nullptr };
        ImFont*           _fontHeader{ nullptr };
        float             _lastWindowScale{ 0.0f };
    };
}
