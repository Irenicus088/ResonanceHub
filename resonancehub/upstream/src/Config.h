#pragma once

namespace ResonanceHub
{
    struct Config
    {
        std::uint32_t toggleKeyVK{ VK_F6 };  // Default F6 (0x75) — one key for the entire series
        bool          muteIndividualHotkeys{ true };  // v2.0.0: ON by default — frees F1-F4, F7-F11, Home/End/PgUp/PgDn!
        bool          hideUninstalledOnOverview{ false };
        bool          pauseGameWhenOpen{ true };
        bool          enableItemTooltips{ true };
        int           tooltipCorner{ 0 };    // 0 = Top-Right, 1 = Bottom-Right, 2 = Top-Left
        bool          enableFlowBar{ true };
        int           flowBarPosition{ 0 };  // 0 = Bottom-Center, 1 = Bottom-Left, 2 = Top-Left, 3 = Top-Center
        int           shadowMaskHudPosition{ 0 };  // 0 = Top-Center, 1 = Top-Left, 2 = Top-Right, 3 = Bottom-Left, 4 = Bottom-Center, 5 = Bottom-Right
        float         shadowMaskHudOffsetX{ 0.0f };
        float         shadowMaskHudOffsetY{ 0.0f };
        float         uiScale{ 1.0f };
        float         fontScale{ 1.0f };
        std::string   uiTheme{ "obsidian_gold" };  // "obsidian_gold", "dragonborn_nordic", "minimal_slate", "daedric_crimson"
        std::string   renderTargetMode{ "auto" };  // "auto" (TRP + HDR/FG safe), "framebuffer", or "backbuffer"
        std::string   language{ "en" };

        static Config& GetSingleton() noexcept;
        static std::filesystem::path GetConfigPath();

        void Load();
        void Save() const;
        [[nodiscard]] static std::string   VirtualKeyToLabel(std::uint32_t a_vk);
        [[nodiscard]] static std::uint32_t VirtualKeyToDXScanCode(std::uint32_t a_vk);
        [[nodiscard]] static std::uint32_t DXScanCodeToVirtualKey(std::uint32_t a_scanCode);
    };
}
