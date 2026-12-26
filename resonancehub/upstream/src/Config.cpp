#include "Config.h"

namespace ResonanceHub
{
    Config& Config::GetSingleton() noexcept
    {
        static Config instance;
        return instance;
    }

    std::filesystem::path Config::GetConfigPath()
    {
        return std::filesystem::path("Data") / "SKSE" / "Plugins" / "ResonanceHub.json";
    }

    void Config::Load()
    {
        const auto path = GetConfigPath();
        if (!std::filesystem::exists(path)) {
            SKSE::log::info("ResonanceHub: {} not found; using built-in defaults (F6).", path.string());
            return;
        }
        try {
            std::ifstream f(path);
            nlohmann::json j;
            f >> j;
            if (j.contains("toggleKeyVK") && j["toggleKeyVK"].is_number_unsigned()) {
                toggleKeyVK = std::clamp(j["toggleKeyVK"].get<std::uint32_t>(), 0x08u, 0xFEu);
            }
            if (j.contains("muteIndividualHotkeys") && j["muteIndividualHotkeys"].is_boolean()) {
                muteIndividualHotkeys = j["muteIndividualHotkeys"].get<bool>();
            }
            if (j.contains("hideUninstalledOnOverview") && j["hideUninstalledOnOverview"].is_boolean()) {
                hideUninstalledOnOverview = j["hideUninstalledOnOverview"].get<bool>();
            }
            if (j.contains("pauseGameWhenOpen") && j["pauseGameWhenOpen"].is_boolean()) {
                pauseGameWhenOpen = j["pauseGameWhenOpen"].get<bool>();
            }
            if (j.contains("enableItemTooltips") && j["enableItemTooltips"].is_boolean()) {
                enableItemTooltips = j["enableItemTooltips"].get<bool>();
            }
            if (j.contains("tooltipCorner") && j["tooltipCorner"].is_number_integer()) {
                tooltipCorner = std::clamp(j["tooltipCorner"].get<int>(), 0, 2);
            }
            if (j.contains("enableFlowBar") && j["enableFlowBar"].is_boolean()) {
                enableFlowBar = j["enableFlowBar"].get<bool>();
            }
            if (j.contains("flowBarPosition") && j["flowBarPosition"].is_number_integer()) {
                flowBarPosition = std::clamp(j["flowBarPosition"].get<int>(), 0, 3);
            }
            if (j.contains("shadowMaskHudPosition") && j["shadowMaskHudPosition"].is_number_integer()) {
                shadowMaskHudPosition = std::clamp(j["shadowMaskHudPosition"].get<int>(), 0, 5);
            }
            if (j.contains("shadowMaskHudOffsetX") && j["shadowMaskHudOffsetX"].is_number()) {
                shadowMaskHudOffsetX = std::clamp(j["shadowMaskHudOffsetX"].get<float>(), -1200.0f, 1200.0f);
            }
            if (j.contains("shadowMaskHudOffsetY") && j["shadowMaskHudOffsetY"].is_number()) {
                shadowMaskHudOffsetY = std::clamp(j["shadowMaskHudOffsetY"].get<float>(), -800.0f, 800.0f);
            }
            if (j.contains("uiScale") && j["uiScale"].is_number()) {
                uiScale = std::clamp(j["uiScale"].get<float>(), 0.80f, 1.80f);
            }
            if (j.contains("fontScale") && j["fontScale"].is_number()) {
                fontScale = std::clamp(j["fontScale"].get<float>(), 0.50f, 2.20f);
            }
            if (j.contains("uiTheme") && j["uiTheme"].is_string()) {
                const auto th = j["uiTheme"].get<std::string>();
                if (th == "obsidian_gold" || th == "dragonborn_nordic" || th == "minimal_slate" || th == "daedric_crimson") {
                    uiTheme = th;
                }
            }
            if (j.contains("renderTargetMode") && j["renderTargetMode"].is_string()) {
                const auto m = j["renderTargetMode"].get<std::string>();
                if (m == "auto" || m == "framebuffer" || m == "backbuffer") {
                    renderTargetMode = m;
                }
            }
            if (j.contains("language") && j["language"].is_string()) {
                language = j["language"].get<std::string>();
            }
            SKSE::log::info("ResonanceHub: Loaded config (key={}, singleKeyMode={}, renderMode={}, pause={}, uiScale={:.2f}, fontScale={:.2f}, lang={}).",
                VirtualKeyToLabel(toggleKeyVK), muteIndividualHotkeys, renderTargetMode, pauseGameWhenOpen, uiScale, fontScale, language);
        } catch (const std::exception& e) {
            SKSE::log::error("ResonanceHub: Failed parsing {}: {}", path.string(), e.what());
        }
    }

    void Config::Save() const
    {
        try {
            const auto path = GetConfigPath();
            std::filesystem::create_directories(path.parent_path());
            nlohmann::json j = {
                { "toggleKeyVK", toggleKeyVK },
                { "muteIndividualHotkeys", muteIndividualHotkeys },
                { "hideUninstalledOnOverview", hideUninstalledOnOverview },
                { "pauseGameWhenOpen", pauseGameWhenOpen },
                { "enableItemTooltips", enableItemTooltips },
                { "tooltipCorner", tooltipCorner },
                { "enableFlowBar", enableFlowBar },
                { "flowBarPosition", flowBarPosition },
                { "shadowMaskHudPosition", shadowMaskHudPosition },
                { "shadowMaskHudOffsetX", shadowMaskHudOffsetX },
                { "shadowMaskHudOffsetY", shadowMaskHudOffsetY },
                { "uiScale", uiScale },
                { "fontScale", fontScale },
                { "uiTheme", uiTheme },
                { "renderTargetMode", renderTargetMode },
                { "language", language }
            };
            const auto tmp = path.string() + ".tmp";
            {
                std::ofstream out(tmp, std::ios::trunc);
                out << j.dump(2) << '\n';
            }
            std::error_code ec;
            std::filesystem::rename(tmp, path, ec);
            if (ec) {
                std::filesystem::copy_file(tmp, path, std::filesystem::copy_options::overwrite_existing, ec);
                std::filesystem::remove(tmp, ec);
            }
        } catch (const std::exception& e) {
            SKSE::log::error("ResonanceHub: Failed saving config: {}", e.what());
        }
    }

    std::string Config::VirtualKeyToLabel(std::uint32_t a_vk)
    {
        if (a_vk >= VK_F1 && a_vk <= VK_F12) {
            return std::format("F{}", (a_vk - VK_F1) + 1);
        }
        switch (a_vk) {
        case VK_INSERT:   return "Insert";
        case VK_DELETE:   return "Delete";
        case VK_HOME:     return "Home";
        case VK_END:      return "End";
        case VK_PRIOR:    return "PageUp";
        case VK_NEXT:     return "PageDown";
        case VK_OEM_3:    return "Tilde";
        case VK_TAB:      return "Tab";
        case VK_BACK:     return "Backspace";
        case VK_SPACE:    return "Space";
        case VK_RETURN:   return "Enter";
        default:
            if (a_vk >= 'A' && a_vk <= 'Z') return std::string(1, static_cast<char>(a_vk));
            if (a_vk >= '0' && a_vk <= '9') return std::string(1, static_cast<char>(a_vk));
            return std::format("VK 0x{:02X}", a_vk);
        }
    }

    std::uint32_t Config::VirtualKeyToDXScanCode(std::uint32_t a_vk)
    {
        if (a_vk >= VK_F1 && a_vk <= VK_F10) {
            return 0x3Bu + (a_vk - VK_F1);  // DIK_F1..DIK_F10 (F6 = 0x40)
        }
        switch (a_vk) {
        case VK_F11:    return 0x57u;
        case VK_F12:    return 0x58u;
        case VK_ESCAPE: return 0x01u;
        case VK_TAB:    return 0x0Fu;
        case VK_BACK:   return 0x0Eu;
        case VK_RETURN: return 0x1Cu;
        case VK_SPACE:  return 0x39u;
        case VK_OEM_3:  return 0x29u;
        case VK_INSERT: return 0xD2u;
        case VK_DELETE: return 0xD3u;
        case VK_HOME:   return 0xC7u;
        case VK_END:    return 0xCFu;
        case VK_PRIOR:  return 0xC9u;
        case VK_NEXT:   return 0xD1u;
        default:
            return static_cast<std::uint32_t>(MapVirtualKeyW(a_vk, MAPVK_VK_TO_VSC));
        }
    }

    std::uint32_t Config::DXScanCodeToVirtualKey(std::uint32_t a_scanCode)
    {
        if (a_scanCode >= 0x3Bu && a_scanCode <= 0x44u) {
            return VK_F1 + (a_scanCode - 0x3Bu);
        }
        switch (a_scanCode) {
        case 0x57u: return VK_F11;
        case 0x58u: return VK_F12;
        case 0x01u: return VK_ESCAPE;
        case 0x0Fu: return VK_TAB;
        case 0x0Eu: return VK_BACK;
        case 0x1Cu: return VK_RETURN;
        case 0x39u: return VK_SPACE;
        case 0x29u: return VK_OEM_3;
        case 0xD2u: return VK_INSERT;
        case 0xD3u: return VK_DELETE;
        case 0xC7u: return VK_HOME;
        case 0xCFu: return VK_END;
        case 0xC9u: return VK_PRIOR;
        case 0xD1u: return VK_NEXT;
        default: {
            const auto vk = static_cast<std::uint32_t>(MapVirtualKeyW(a_scanCode & 0x7Fu, MAPVK_VSC_TO_VK_EX));
            return vk != 0 ? vk : 0;
        }
        }
    }
}
